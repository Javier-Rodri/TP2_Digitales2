/*
 * power_management.h
 *
 *  Created on: Jun 2024
 *      Author: Fede
 */

#ifndef POWER_MANAGEMENT_H_
#define POWER_MANAGEMENT_H_

#include "clock_config.h"
#include "fsl_smc.h"
#include "MKL46Z4.h"
#include "fsl_debug_console.h"

void APP_Init(void);
void APP_SetClockVlpr(void);
void APP_SetClockRunFromVlpr(void);
void APP_ShowPowerMode(smc_power_state_t currentPowerState);

#endif /* POWER_MANAGEMENT_H_ */
