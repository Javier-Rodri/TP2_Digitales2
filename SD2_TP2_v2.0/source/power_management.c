/*
 * power_management.c
 *
 *  Created on: Jun 2024
 *      Author: Fede
 */

#include "power_management.h"
#include "fsl_debug_console.h"

uint32_t freq = 0;

void APP_Init(void) {
	/* Init board hardware. */
	BOARD_InitBootClocks();

	/* Se habilita la posibilidad de operar con todos los modos de bajo consumo */
	SMC_SetPowerModeProtection(SMC, kSMC_AllowPowerModeAll);
}

void APP_SetClockVlpr(void) {
    const sim_clock_config_t simConfig = {
        .pllFllSel = 0U,        /* PLLFLLSEL select FLL */
        .er32kSrc = 3U,         /* ERCLK32K selection, use LPO */
        .clkdiv1 = 0x00040000U, /* SIM_CLKDIV1 */
    };

    CLOCK_SetSimSafeDivs();
    CLOCK_SetInternalRefClkConfig(kMCG_IrclkEnable, kMCG_IrcFast, 0U);

    /* MCG works in PEE mode now, will switch to BLPI mode. */

    CLOCK_ExternalModeToFbeModeQuick();  /* Enter FBE. */
    CLOCK_SetFbiMode(kMCG_Dmx32Default, kMCG_DrsLow, NULL); /* Enter FBI. */
    CLOCK_SetLowPowerEnable(true);       /* Enter BLPI. */

    CLOCK_SetSimConfig(&simConfig);

    SMC_SetPowerModeVlpr(SMC);
}

void APP_SetClockRunFromVlpr(void) {
    const sim_clock_config_t simConfig = {
        .pllFllSel = 1U,        /* PLLFLLSEL select PLL */
        .er32kSrc = 3U,         /* ERCLK32K selection, use LPO */
        .clkdiv1 = 0x10010000U, /* SIM_CLKDIV1 */
    };

    const mcg_pll_config_t pll0Config = {
        .enableMode = 0U,
		.prdiv = 0x1U,
		.vdiv = 0x0U,
    };

    SMC_SetPowerModeRun(SMC);

    CLOCK_SetSimSafeDivs();

    /* Currently in BLPI mode, will switch to PEE mode. */
    /* Enter FBI. */
    CLOCK_SetLowPowerEnable(false);
    /* Enter FBE. */
    CLOCK_SetFbeMode(3U, kMCG_Dmx32Default, kMCG_DrsLow, NULL);
    /* Enter PBE. */
    CLOCK_SetPbeMode(kMCG_PllClkSelPll0, &pll0Config);
    /* Enter PEE. */
    CLOCK_SetPeeMode();

    CLOCK_SetSimConfig(&simConfig);
}

void APP_ShowPowerMode(smc_power_state_t currentPowerState) {
    switch (currentPowerState)
    {
        case kSMC_PowerStateRun:
            PRINTF("    Power mode: RUN\r\n");
            freq = CLOCK_GetFreq(kCLOCK_CoreSysClk);
            PRINTF("    Core Clock = %dHz \r\r", freq);
            break;
        case kSMC_PowerStateVlpr:
            PRINTF("    Power mode: VLPR\r\n");
            freq = CLOCK_GetFreq(kCLOCK_CoreSysClk);
            PRINTF("    Core Clock = %dHz \r\r", freq);
            break;
        default:
            PRINTF("    Power mode wrong\r\n");
            break;
    }
}

