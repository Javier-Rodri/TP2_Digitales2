/*
 * mma8451.c
 *
 *  Created on: Jun 2024
 *      Author: Fede
 */

/*==================[inclusions]=============================================*/

#include <stdio.h>
#include <stdbool.h>
#include "mma8451.h"
#include "fsl_i2c.h"
#include "fsl_port.h"
#include "fsl_gpio.h"
#include "fsl_debug_console.h"
#include "power_management.h"

/*==================[macros and definitions]=================================*/
#define MAX_DECELERATION_COUNT 	10
#define MIN_ACC2_THS			9000
#define MAX_ACC2_THS			11000

/* Al tener Low Noise activo la resolucion sera ~ 31mg
 * Adoptamos 10 cuentas lo que equivale a 0.31g de threshold */
#define FF_THS					10

/* Cuentas necesarias para representar el tiempo de la caida, 25 cuentas son
 * aproximadamente 250ms, lo cual representa una caida de ~ 30cm */
#define FF_COUNT				25

#define MMA8451_I2C_ADDRESS     (0x1D)

/* PORTC5 (pin 81) is connected to INT1_ACCEL */
#define INT1_PORT       PORTC
#define INT1_GPIO       GPIOC
#define INT1_PIN        5

/* PORTD1 (pin 81) is connected to INT2_ACCEL */
#define INT2_PORT       PORTD
#define INT2_GPIO       GPIOD
#define INT2_PIN        1

/* System Interrupt Status Register. (Read Only) */
typedef union {
    struct
	{
        unsigned SRC_DRDY:	 1;
        unsigned :			 1;
        unsigned SRC_FF_MT:	 1;
        unsigned SRC_PULSE:	 1;
        unsigned SRC_LNDPRT: 1;
        unsigned SRC_TRANS:	 1;
        unsigned SRC_FIFO:	 1;
        unsigned SRC_ASLP:	 1;
    };
    uint8_t data;
} INT_SOURCE_t;
#define INT_SOURCE_ADDRESS  0X0C

/* Data Status Register. (Read Only) */
typedef union {
    struct
    {
        unsigned XDR:	1;
        unsigned YDR:	1;
        unsigned ZDR:	1;
        unsigned ZYXDR:	1;
        unsigned XOW:	1;
        unsigned YOW:	1;
        unsigned ZOW:	1;
        unsigned ZYXOW:	1;
    };
    uint8_t data;
} STATUS_t;
#define STATUS_ADDRESS      0X00

/* System Control Register 1. (Read/Write) */
typedef union {
    struct
    {
        unsigned ACTIVE:	1;
        unsigned F_READ:	1;
        unsigned LNOISE:	1;
        unsigned DR:		3;
        unsigned ASLP_RATE:	2;
    };
    uint8_t data;
} CTRL_REG1_t;
#define CTRL_REG1_ADDRESS   0X2A

/* System Control Register 4, Interrupt Enable Register. (Read/Write) */
typedef union {
    struct
    {
        unsigned INT_EN_DRDY:	1;
        unsigned :				1;
        unsigned INT_EN_FF_MT:	1;
        unsigned INT_EN_PULSE:	1;
        unsigned INT_EN_LNDPRT:	1;
        unsigned INT_EN_TRANS:	1;
        unsigned INT_EN_FIFO:	1;
        unsigned INT_EN_ASLP:	1;
    };
    uint8_t data;
} CTRL_REG4_t;
#define CTRL_REG4_ADDRESS   0X2D

/* System Control Register 5, Interrupt Configuration Register. (Read/Write) */
typedef union {
    struct
    {
        unsigned INT_CFG_DRDY:		1;
        unsigned :					1;
        unsigned INT_CFG_FF_MT:		1;
        unsigned INT_CFG_PULSE:		1;
        unsigned INT_CFG_LNDPRT:	1;
        unsigned INT_CFG_TRANS:		1;
        unsigned INT_CFG_FIFO:		1;
        unsigned INT_CFG_ASLP:		1;
    };
    uint8_t data;
} CTRL_REG5_t;
#define CTRL_REG5_ADDRESS   0X2E

/* Freefall/Motion Configuration Register. (Read/Write) */
typedef union {
    struct
    {
        unsigned :		3;
        unsigned XEFE:	1;
        unsigned YEFE:	1;
        unsigned ZEFE:	1;
        unsigned OAE:	1;
        unsigned ELE:	1;
    };
    uint8_t data;
} FF_MT_CFG_t	;
#define FF_MT_CFG_ADDRESS	0x15

/* Freefall/Motion Source Register. (Read) */
typedef union {
	struct
	{
		unsigned XHP:	1;
		unsigned XHE:	1;
		unsigned YHP:	1;
		unsigned YHE:	1;
		unsigned ZHP:	1;
		unsigned ZHE:	1;
		unsigned :		1;
		unsigned EA:	1;
	};
	uint8_t data;
} FF_MT_SRC_t;
#define FF_MT_SRC_ADDRESS   		0X16

/* Freefall/Motion Threshold Register. (Read/Write) */
typedef union {
    struct
    {
        unsigned THS:		7;
        unsigned DBCNTM:	1;
    };
    uint8_t data;
} FF_MT_THS_t	;
#define FF_MT_THS_ADDRESS	0x17

/* Debounce count register */
typedef union {
	struct
	{
		unsigned D:	8;
	};
	uint8_t data;
} FF_MT_COUNT_t;
#define FF_MT_COUNT_ADRESS	0x18

/* XYZ Data Configuration Register (FS: Scale (Default: 2G)) */
typedef union {
    struct
    {
        unsigned FS:		2;
        unsigned :			2;
        unsigned HPF_OUT:	1;
        unsigned :			3;
    };
    uint8_t data;
} XYZ_DATA_CFG_t;
#define XYZ_DATA_CFG_ADDRESS	0x0E

/*==================[internal data declaration]==============================*/

static int16_t readX, readY, readZ;

static bool freefall_status;
static int16_t max_acc2;
static uint8_t deceleration_counter;

/*==================[internal functions declaration]=========================*/

static uint8_t mma8451_read_reg(uint8_t addr) {
	i2c_master_transfer_t masterXfer;
    uint8_t ret;

    /* Set everything to zero (sizeof()) */
	memset(&masterXfer, 0, sizeof(masterXfer));

	masterXfer.slaveAddress = MMA8451_I2C_ADDRESS;
	masterXfer.direction = kI2C_Read;
	masterXfer.subaddress = addr;
	masterXfer.subaddressSize = 1;
	masterXfer.data = &ret;
	masterXfer.dataSize = 1;
	masterXfer.flags = kI2C_TransferDefaultFlag;

	I2C_MasterTransferBlocking(I2C0, &masterXfer);

	return ret;
}

static void mma8451_only_read_reg(uint8_t addr) {
	i2c_master_transfer_t masterXfer;
    uint8_t ret;

    /* Set everything to zero (sizeof()) */
	memset(&masterXfer, 0, sizeof(masterXfer));
	masterXfer.slaveAddress = MMA8451_I2C_ADDRESS;
	masterXfer.direction = kI2C_Read;
	masterXfer.subaddress = addr;
	masterXfer.subaddressSize = 1;
	masterXfer.data = &ret;
	masterXfer.dataSize = 1;
	masterXfer.flags = kI2C_TransferDefaultFlag;

	I2C_MasterTransferBlocking(I2C0, &masterXfer);
}

static void mma8451_write_reg(uint8_t addr, uint8_t data) {
	i2c_master_transfer_t masterXfer;

	/* Set everything to zero (sizeof()) */
    memset(&masterXfer, 0, sizeof(masterXfer));

    masterXfer.slaveAddress = MMA8451_I2C_ADDRESS;
	masterXfer.direction = kI2C_Write;
	masterXfer.subaddress = addr;
	masterXfer.subaddressSize = 1;
	masterXfer.data = &data;
	masterXfer.dataSize = 1;
	masterXfer.flags = kI2C_TransferDefaultFlag;

    I2C_MasterTransferBlocking(I2C0, &masterXfer);
}

/*==================[internal functions definition]==========================*/

static void config_port_int1(void) {
	const port_pin_config_t port_int1_config = {
			/* Internal pull-up/down resistor is disabled */
			.pullSelect = kPORT_PullDisable,
			/* Slow slew rate is configured */
			.slewRate = kPORT_SlowSlewRate,
			/* Passive filter is disabled */
			.passiveFilterEnable = kPORT_PassiveFilterDisable,
			/* Low drive strength is configured */
			.driveStrength = kPORT_LowDriveStrength,
			/* Pin is configured as PTC5 */
			.mux = kPORT_MuxAsGpio
		};

	const gpio_pin_config_t gpio_int1_config = {
			.pinDirection = kGPIO_DigitalInput,
			.outputLogic = 0U
		};

	PORT_SetPinConfig(INT1_PORT, INT1_PIN, &port_int1_config);
	GPIO_PinInit(INT1_GPIO, INT1_PIN, &gpio_int1_config);

	/* Interrupt polarity active high, or active low. Default value: 0.
	   0: Active low; 1: Active high. VER REGISTRO CTRL_REG3 */
	PORT_SetPinInterruptConfig(INT1_PORT, INT1_PIN, kPORT_InterruptLogicZero);

	NVIC_EnableIRQ(PORTC_PORTD_IRQn);
	NVIC_SetPriority(PORTC_PORTD_IRQn, 0);
}

/* Funcion de lectura del acelerometro para el eje X donde devuelve un valor
 * porcentual, de 0 a 100 en el intervalor de mas menos 2G */
int16_t mma8451_get_acc_X(void) {
	/* Acceder al dato readX en cuentas y transformarlo a un valor de entre
	 * mas menos 2G */
	return (int16_t)(((int32_t)readX * 100) / (int32_t)4096);
}

int16_t mma8451_get_acc_Y(void) {
	return (int16_t)(((int32_t)readY * 100) / (int32_t)4096);
}

int16_t mma8451_get_acc_Z(void) {
	return (int16_t)(((int32_t)readZ * 100) / (int32_t)4096);
}

acc_t mma8451_get_acc(void) {
	acc_t acc;

	acc.acc_X = (int16_t)(((int32_t)readX * 100) / (int32_t)4096);
	acc.acc_Y = (int16_t)(((int32_t)readY * 100) / (int32_t)4096);
	acc.acc_Z = (int16_t)(((int32_t)readZ * 100) / (int32_t)4096);

	return acc;
}

/*==================[external functions definition]==========================*/

void mma8451_init(void) {
	CTRL_REG1_t ctrl_reg1;
	CTRL_REG4_t ctrl_reg4;
	CTRL_REG5_t ctrl_reg5;

	FF_MT_CFG_t ff_mt_cfg;
	FF_MT_THS_t ff_mt_ths;
	FF_MT_COUNT_t ff_mt_count;

	/* Set the device to Standby Mode */
	ctrl_reg1.ACTIVE = 		0;
	ctrl_reg1.F_READ = 		0;
	ctrl_reg1.LNOISE = 		0;
	ctrl_reg1.DR = 			DR_100hz;
	ctrl_reg1.ASLP_RATE = 	0B00;
	mma8451_write_reg(CTRL_REG1_ADDRESS, ctrl_reg1.data);

	ctrl_reg4.INT_EN_DRDY = 	0;
	/* Enable Motion/Freefall Interrupt Function */
	ctrl_reg4.INT_EN_FF_MT = 	1;
	ctrl_reg4.INT_EN_PULSE = 	0;
	ctrl_reg4.INT_EN_LNDPRT = 	0;
	ctrl_reg4.INT_EN_TRANS = 	0;
	ctrl_reg4.INT_EN_FIFO = 	0;
	ctrl_reg4.INT_EN_ASLP = 	0;
	mma8451_write_reg(CTRL_REG4_ADDRESS, ctrl_reg4.data);

	/* Data Ready Interrupt is routed to INT1 pin */
	ctrl_reg5.INT_CFG_DRDY = 	1;
	/* Motion Interrupt is routed to INT1 pin */
	ctrl_reg5.INT_CFG_FF_MT = 	1;
	ctrl_reg5.INT_CFG_PULSE = 	0;
	ctrl_reg5.INT_CFG_LNDPRT = 	0;
	ctrl_reg5.INT_CFG_TRANS = 	0;
	ctrl_reg5.INT_CFG_FIFO = 	0;
	ctrl_reg5.INT_CFG_ASLP = 	0;
	mma8451_write_reg(CTRL_REG5_ADDRESS, ctrl_reg5.data);

	/* Set conditions of freefall */
	ff_mt_cfg.XEFE = 1;
	ff_mt_cfg.YEFE = 1;
	ff_mt_cfg.ZEFE = 1;
	ff_mt_cfg.OAE =  0;
	ff_mt_cfg.ELE =  0;
	mma8451_write_reg(FF_MT_CFG_ADDRESS, ff_mt_cfg.data);

	/* Set the threshold value for freefall */
	ff_mt_ths.THS = FF_THS;
	ff_mt_ths.DBCNTM = 1;
	mma8451_write_reg(FF_MT_THS_ADDRESS, ff_mt_ths.data);

	/* Set the debounce counter to eliminate false positive.
	 * (Must be modified if ODR frequency value is changed) */
	ff_mt_count.D = FF_COUNT;
	mma8451_write_reg(FF_MT_COUNT_ADRESS, ff_mt_count.data);

	/* Set the device to Active Mode, Normal Mode, 100 Hz ODR */
	ctrl_reg1.ACTIVE = 		1;
	ctrl_reg1.F_READ = 		0;
	ctrl_reg1.LNOISE = 		1;
	ctrl_reg1.DR = 			DR_100hz;
	ctrl_reg1.ASLP_RATE = 	0B00;
	mma8451_write_reg(CTRL_REG1_ADDRESS, ctrl_reg1.data);

	/* Set up INT1 interrupt configuration */
	config_port_int1();
}

void mma8451_init_measure_mode(void) {
    CTRL_REG1_t ctrl_reg1;
    CTRL_REG4_t ctrl_reg4;

    /* Set the device to Standby Mode */
	ctrl_reg1.ACTIVE = 		0;
	ctrl_reg1.F_READ = 		0;
	ctrl_reg1.LNOISE = 		1;
	ctrl_reg1.DR = 			DR_100hz;
	ctrl_reg1.ASLP_RATE = 	0B00;
    mma8451_write_reg(CTRL_REG1_ADDRESS, ctrl_reg1.data);

    /* Enable Data-Ready Interrupt Function */
	ctrl_reg4.INT_EN_DRDY = 	1;
	ctrl_reg4.INT_EN_FF_MT = 	0;
	ctrl_reg4.INT_EN_PULSE = 	0;
	ctrl_reg4.INT_EN_LNDPRT = 	0;
	ctrl_reg4.INT_EN_TRANS = 	0;
	ctrl_reg4.INT_EN_FIFO = 	0;
	ctrl_reg4.INT_EN_ASLP = 	0;
	mma8451_write_reg(CTRL_REG4_ADDRESS, ctrl_reg4.data);

	/* Set the device to Active Mode, Normal Mode, 12.5 Hz ODR */
	ctrl_reg1.ACTIVE = 		1;
	ctrl_reg1.F_READ = 		0;
	ctrl_reg1.LNOISE = 		1;
	ctrl_reg1.DR = 			DR_100hz;
	ctrl_reg1.ASLP_RATE = 	0B00;
    mma8451_write_reg(CTRL_REG1_ADDRESS, ctrl_reg1.data);
}

void mma8451_init_freefall_mode(void) {
    CTRL_REG1_t ctrl_reg1;
    CTRL_REG4_t ctrl_reg4;

    /* Set the device to Standby Mode */
	ctrl_reg1.ACTIVE = 		0;
	ctrl_reg1.F_READ = 		0;
	ctrl_reg1.LNOISE = 		1;
	ctrl_reg1.DR = 			DR_100hz;
	ctrl_reg1.ASLP_RATE = 	0B00;
    mma8451_write_reg(CTRL_REG1_ADDRESS, ctrl_reg1.data);

    /* Enable Motion/Freefall Interrupt Function */
	ctrl_reg4.INT_EN_DRDY = 	0;
	ctrl_reg4.INT_EN_FF_MT = 	1;
	ctrl_reg4.INT_EN_PULSE = 	0;
	ctrl_reg4.INT_EN_LNDPRT = 	0;
	ctrl_reg4.INT_EN_TRANS = 	0;
	ctrl_reg4.INT_EN_FIFO = 	0;
	ctrl_reg4.INT_EN_ASLP = 	0;
	mma8451_write_reg(CTRL_REG4_ADDRESS, ctrl_reg4.data);

	/* Set the device to Active Mode, Normal Mode, 12.5 Hz ODR */
	ctrl_reg1.ACTIVE = 		1;
	ctrl_reg1.F_READ = 		0;
	ctrl_reg1.LNOISE = 		0;
	ctrl_reg1.DR = 			DR_100hz;
	ctrl_reg1.ASLP_RATE = 	0B00;
    mma8451_write_reg(CTRL_REG1_ADDRESS, ctrl_reg1.data);
}

void mma8451_setDataRate(DR_enum rate) {
    CTRL_REG1_t ctr_reg1;
    bool estAct;

    /* Set the device to Standby Mode */
    ctr_reg1.data = mma8451_read_reg(CTRL_REG1_ADDRESS);

    /* Saves the value ACTIVE and then sets it to zero */
    estAct = ctr_reg1.ACTIVE;
    ctr_reg1.ACTIVE = 0;

	mma8451_write_reg(CTRL_REG1_ADDRESS, ctr_reg1.data);

	/* Update DR and restore the value of ACTIVE */
	ctr_reg1.DR = rate;
	ctr_reg1.ACTIVE = estAct;

	mma8451_write_reg(CTRL_REG1_ADDRESS, ctr_reg1.data);

	/* Verification */
	ctr_reg1.data = mma8451_read_reg(0x2a);
}

void PORTC_PORTD_IRQHandler(void) {
    int16_t readG;
    INT_SOURCE_t intSource;
    STATUS_t status;

    intSource.data = mma8451_read_reg(INT_SOURCE_ADDRESS);

    if (intSource.SRC_DRDY && mma8451_get_freefall_status()) {
    	status.data = mma8451_read_reg(STATUS_ADDRESS);

        if (status.XDR) {
            readG   = (int16_t)mma8451_read_reg(0x01)<<8;
            readG  |= mma8451_read_reg(0x02);
            readX = readG >> 2;
        }

        if (status.YDR) {
            readG   = (int16_t)mma8451_read_reg(0x03)<<8;
            readG  |= mma8451_read_reg(0x04);
            readY = readG >> 2;
        }

        if (status.ZDR) {
            readG   = (int16_t)mma8451_read_reg(0x05)<<8;
            readG  |= mma8451_read_reg(0x06);
            readZ = readG >> 2;
        }

        PORT_ClearPinsInterruptFlags(INT1_PORT, 1<<INT1_PIN);
    }

    if (intSource.SRC_FF_MT && !mma8451_get_freefall_status()) {
    		/* Cambio el clock a modo RUN */
    		APP_SetClockRunFromVlpr();

    		/* Muestro la frecuencia del clock*/
			APP_ShowPowerMode(SMC_GetPowerModeState(SMC));

    		/* Limpio la bandera de freefall leyendo el registro FF_MT_SRC */
			mma8451_only_read_reg(FF_MT_SRC_ADDRESS);

    		/* Activo el modo medicion de aceleracion */
    		mma8451_init_measure_mode();

			/* Inicializo el contador de desaceleracion */
			mma8451_set_deceleration_counter(0);

    		/* Levanto la bandera de freefall */
    		mma8451_set_freefall_status(true);

    		PORT_ClearPinsInterruptFlags(INT1_PORT, 1<<INT1_PIN);
    }
}

void mma8451_set_freefall_status(bool status) {
	freefall_status = status;
}

bool mma8451_get_freefall_status(void) {
	return freefall_status;
}

void mma8451_set_max_acc2(int16_t value) {
	max_acc2 = value;
}

int16_t mma8451_get_max_acc2(void) {
	return max_acc2;
}

void mma8451_set_deceleration_counter(int8_t value) {
	deceleration_counter = value;
}

uint8_t mma8451_get_deceleration_counter(void) {
	return deceleration_counter;
}

void mma8451_increase_deceleration_counter(void) {
	deceleration_counter++;
}

int16_t mma8451_get_acc2(void) {
	acc_t acc;

	acc = mma8451_get_acc();

	return acc.acc_X*acc.acc_X + acc.acc_Y*acc.acc_Y + acc.acc_Z*acc.acc_Z;
}

void mma8451_evaluate_max_acc2(void) {
	int16_t acc2;

	acc2 = mma8451_get_acc2();

	if(acc2 > mma8451_get_max_acc2()) {
		mma8451_set_max_acc2(acc2);
	}

	if(acc2 > MIN_ACC2_THS && acc2 < MAX_ACC2_THS) {
		/* Aumento el contador de desaceleracion */
		mma8451_increase_deceleration_counter();
	} else {
		mma8451_set_deceleration_counter(0);
	}

	if(mma8451_get_deceleration_counter() > MAX_DECELERATION_COUNT) {
		/* Seteo el estatus de caida como falso */
		mma8451_set_freefall_status(false);

		/* Activo el modo medicion de caida */
		mma8451_init_freefall_mode();
	}
}

/*==================[end of file]============================================*/
