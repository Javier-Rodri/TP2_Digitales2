/**
 * @file SD2_board.h
 * @author Federico Scheytt
 * @version 1.0
 * @date 04-2024
 *
 */

#ifndef SD2_BOARD_H_
#define SD2_BOARD_H_

/*==================[inclusions]=============================================*/
#include "MKL46Z4.h"
#include "stdbool.h"

/*==================[cplusplus]==============================================*/
#ifdef __cplusplus
extern "C" {
#endif

/*==================[macros]=================================================*/

typedef enum {
    BOARD_LED_ID_ROJO = 0,
    BOARD_LED_ID_VERDE,
    BOARD_LED_ID_TOTAL
} board_ledId_enum;

typedef enum {
    BOARD_SW_ID_1 = 0,
    BOARD_SW_ID_3,
    BOARD_SW_ID_TOTAL
} board_swId_enum;

typedef enum {
    BOARD_LED_MSG_OFF = 0,
    BOARD_LED_MSG_ON,
    BOARD_LED_MSG_TOGGLE
} board_ledMsg_enum;

typedef enum {
	OLED_RST_PIN = 0,
    OLED_DATA_CMD_PIN,
	OLED_TOTAL
} board_oledPin_enum;

typedef struct {
    PORT_Type *port;
    GPIO_Type *gpio;
    uint32_t pin;
} board_gpioInfo_type;

/*==================[typedef]================================================*/

/*==================[external data declaration]==============================*/

/*==================[external functions definition]==========================*/

/** \brief inicializaci�n del hardware
 **
 **/
void board_init(void);

/** \brief setea estado del led indicado
 **
 **/
void board_setLed(board_ledId_enum id, board_ledMsg_enum msg);

/** \brief Devuelve estado del pulsador indicado
 **
 ** \return true: si el pulsdor est� apretado
 **         false: si el pulsador no est� apretado
 **/
bool board_getSw(board_swId_enum id);

/** \brief Inicializa el SPI0
 **
 **/
void board_configSPI0();

/** \Envia un dato por SPI
 **
 **/
void board_SPISend(uint8_t* buf, size_t len);

/** \Setea al valor indicado el pin del OLED indicado
 **
 **/
void board_setOledPin(board_oledPin_enum oledPin, uint8_t state);

void TP2_board_init(void);

/*==================[cplusplus]==============================================*/
#ifdef __cplusplus
}
#endif

/*==================[end of file]============================================*/
#endif /* SD2_BOARD_H_ */
