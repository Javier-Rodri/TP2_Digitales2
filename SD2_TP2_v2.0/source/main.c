/**
 * @file main.c
 * @author Federico Scheytt
 * @version 1.0
 * @date 04-2024
 *
 */

/*===============================[ Inclusions ]===============================*/

#include <stdio.h>
#include "SD2_board.h"
#include "board.h"
#include "oled.h"
#include "MEF_acelerometro.h"
#include "power_management.h"

/*===================================[ Main ]=================================*/
int main(void){
	/* Init clock in RUN mode */
	APP_Init();
	/* Show power mode on console */
	APP_ShowPowerMode(SMC_GetPowerModeState(SMC));

	/* Init board hardware and required drivers */
	TP2_board_init();

    /* Inicializar MEF acelerometro */
	MEF_acelerometro_init();

    /* Enter an infinite loop */
    while(true) {
    	MEF_acelerometro();
    }

    return 0 ;
}

/*===========================[ Function implementation ]======================*/
void SysTick_Handler(void) {
	/* Tareas periodicas relacionada con SW */
	key_periodicTask1ms();

	/* Se descuentan los contadores correspondientes */
	MEF_acelerometro_task_1ms();
}

