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

#include "app/fm.h"
#include "driver/backlight.h"
#include "driver/pins.h"
#include "driver/st7735s.h"
#include "helper/helper.h"
#include "misc.h"
#include "radio/scheduler.h"
#include "radio/settings.h"
#include "ui/main.h"
#include "ui/theme.h"

char gShortString[10];

void Int2Ascii(uint32_t Number, uint8_t Size)
{
	uint32_t Divider = 1;

	for (; Size != 0; Size--) {
		gShortString[Size - 1] = '0' + ((Number / Divider) - ((Number / Divider) / 10) * 10);
		Divider *= 10;
	}
}

uint16_t TIMER_Calculate(uint16_t Setting)
{
	if (Setting < 4) {
		return Setting * 5;
	} else {
		return (Setting - 2) * 15;
	}
}

static bool bRepaint;
static bool bFewColors;

// The backlight's time is over: nothing more to see, or a very dim screen, white on black
void SCREEN_Standby(void)
{
	if (gExtendedSettings.Standby) {
		if (gScreenMode == SCREEN_MAIN && !gReceptionMode) {
			gDimmed = true;
			THEME_Set(gTheme);
			BACKLIGHT_Set(BACKLIGHT_OFF);
			UI_Repaint();
			bRepaint = false;
		} else {
			// A menu stays as it is. The display's own mode of eight colors makes its background black
			ST7735S_SendCommand(ST7735S_CMD_IDMON);
			bFewColors = true;
		}
	}
	BACKLIGHT_Set(gExtendedSettings.Standby);
}

// From the main loop: the colors are back at once, the picture as soon as there is time
void SCREEN_Update(void)
{
	if (bRepaint) {
		bRepaint = false;
		if (gScreenMode == SCREEN_MAIN && !gReceptionMode && !gFlashlightMode) {
			UI_Repaint();
		}
	}
}

void SCREEN_TurnOn(void)
{
	if (gSettings.bEnableDisplay) {
		gEnableBlink = false;
		STANDBY_Counter = 0;
		if (bFewColors) {
			bFewColors = false;
			ST7735S_SendCommand(ST7735S_CMD_IDMOFF);
		}
		if (gDimmed) {
			gDimmed = false;
			THEME_Set(gTheme);
			bRepaint = true;
		}
		BACKLIGHT_Set(BACKLIGHT_FULL);
	}
}

void STANDBY_BlinkGreen(void)
{
	if (STANDBY_Counter > 5000 && !gExtendedSettings.StandbyDark) {
		STANDBY_Counter = 0;
		gpio_bits_set(GPIOA, BOARD_GPIOA_LED_GREEN);
		gBlinkGreen = 1;
		gGreenLedTimer = 0;
	}
	if (gBlinkGreen && gGreenLedTimer > 199) {
		if ((!gScannerMode || gExtendedSettings.ScanDark) && gRadioMode != RADIO_MODE_RX) {
			gpio_bits_reset(GPIOA, BOARD_GPIOA_LED_GREEN);
		}
		gBlinkGreen = false;
		gGreenLedTimer = 0;
	}
}

