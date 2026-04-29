/*
 * mma8451.c
 *
 *  Created on: Jun 2024
 *      Author: Fede
 */

#ifndef MMA8451_H_
#define MMA8451_H_

/*==================[inclusions]=============================================*/
#include "stdint.h"

/*==================[cplusplus]==============================================*/
#ifdef __cplusplus
extern "C" {
#endif

/*==================[macros]=================================================*/

typedef enum {
    DR_800hz = 0b000,
    DR_400hz = 0b001,
    DR_200hz = 0b010,
    DR_100hz = 0b011,
    DR_50hz = 0b100,
    DR_12p5hz = 0b101,
    DR_6p25hz = 0b110,
    DR_1p56hz = 0b111
} DR_enum;

typedef struct {
	int16_t acc_X;
	int16_t acc_Y;
	int16_t acc_Z;
} acc_t;

/* Puerto I2C utilizado en el acelerómetro  */
#define MMA8451_I2C     I2C0

/*==================[typedef]================================================*/

/*==================[external data declaration]==============================*/

/*==================[external functions definition]==========================*/

/* Lectura del acelerometro en el eje X, Y, Z en centecimas de g */
int16_t mma8451_get_acc_X(void);
int16_t mma8451_get_acc_Y(void);
int16_t mma8451_get_acc_Z(void);

/* Configura acelerometro MMA8451 */
void mma8451_init(void);
void mma8451_init_measure_mode(void);
void mma8451_init_freefall_mode(void);

void mma8451_setDataRate(DR_enum rate);

void mma8451_set_freefall_status(bool status);
bool mma8451_get_freefall_status(void);

void mma8451_set_max_acc2(int16_t value);
int16_t mma8451_get_max_acc2(void);

int16_t mma8451_get_acc2(void);
void mma8451_save_max_acc2(void);

void mma8451_set_deceleration_counter(int8_t value);
void mma8451_evaluate_max_acc2(void);

/*==================[cplusplus]==============================================*/
#ifdef __cplusplus
}
#endif

/*==================[end of file]============================================*/
#endif /* MMA8451_H_ */
