/* Copyright 2023 Dual Tachyon
 * https://github.com/DualTachyon
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 *     Unless required by applicable law or agreed to in writing, software
 *     distributed under the License is distributed on an "AS IS" BASIS,
 *     WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *     See the License for the specific language governing permissions and
 *     limitations under the License.
 */

#include <at32f421.h>
#include "driver/crm.h"

uint32_t gSystemCoreClock;

static const uint8_t gClockShiftTable[] = {
	0, 0, 0, 0,
	0, 0, 0, 0,
	1, 2, 3, 4,
	6, 7, 8, 9,
};

//

void CRM_GetCoreClock(void)
{
	switch (CRM->cfg_bit.sclksts) {
	case CRM_SCLK_HICK:
		if (CRM->misc1_bit.hickdiv && CRM->misc2_bit.hick_to_sclk) {
			gSystemCoreClock = 48000000;
		} else {
			gSystemCoreClock = 8000000;
		}
		break;

	case CRM_SCLK_HEXT:
		gSystemCoreClock = 8000000;
		break;

	case CRM_SCLK_PLL:
		if (CRM->pll_bit.pllcfgen) {
			uint32_t Base;
			uint32_t Multiplier;

			switch (CRM->pll_bit.pllfr) {
			case 0: Multiplier = 1; break;
			case 1: Multiplier = 2; break;
			case 2: Multiplier = 4; break;
			case 3: Multiplier = 8; break;
			case 4: Multiplier = 16; break;
			case 5: Multiplier = 32; break;
			default: Multiplier = 1; break;
			}
			Base = 4000000;
			if (CRM->cfg_bit.pllrcs) {
				Base = 8000000;
				if (CRM->cfg_bit.pllhextdiv) {
					Base = 4000000;
				}
			}
			gSystemCoreClock = (Base * CRM->pll_bit.pllns) / (Multiplier * CRM->pll_bit.pllms);
		} else {
			uint32_t Multiplier;

			if (CRM->cfg_bit.pllmult_h == 0 && CRM->cfg_bit.pllmult_l != CRM_PLL_MULT_16) {
				Multiplier = 2;
			} else {
				Multiplier = 1;
			}
			Multiplier += (CRM->cfg_bit.pllmult_h << 4) | CRM->cfg_bit.pllmult_l;
			if (CRM->cfg_bit.pllrcs == 0) {
				gSystemCoreClock = 4000000 * Multiplier;
			} else if (CRM->cfg_bit.pllhextdiv) {
				gSystemCoreClock = 4000000 * Multiplier;
			} else {
				gSystemCoreClock = 8000000 * Multiplier;
			}
		}
		break;

	default:
		gSystemCoreClock = 8000000;
		break;
	}

	gSystemCoreClock >>= gClockShiftTable[CRM->cfg_bit.ahbdiv];
}

void CRM_InitPeripherals(void)
{
	crm_adc_clock_div_set(CRM_ADC_DIV_6);
	crm_periph_clock_enable(CRM_GPIOA_PERIPH_CLOCK, TRUE);
	crm_periph_clock_enable(CRM_GPIOB_PERIPH_CLOCK, TRUE);
	crm_periph_clock_enable(CRM_GPIOC_PERIPH_CLOCK, TRUE);
	crm_periph_clock_enable(CRM_GPIOF_PERIPH_CLOCK, TRUE);
	crm_periph_clock_enable(CRM_DMA1_PERIPH_CLOCK, TRUE);
	crm_periph_clock_enable(CRM_ADC1_PERIPH_CLOCK, TRUE);
	crm_periph_clock_enable(CRM_USART1_PERIPH_CLOCK, TRUE);
	crm_periph_clock_enable(CRM_TMR1_PERIPH_CLOCK, TRUE);
	crm_periph_clock_enable(CRM_TMR3_PERIPH_CLOCK, TRUE);
	crm_periph_clock_enable(CRM_TMR6_PERIPH_CLOCK, TRUE);
}

