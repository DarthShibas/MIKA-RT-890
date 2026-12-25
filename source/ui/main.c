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
#include "app/radio.h"
#include "driver/battery.h"
#include "helper/dtmf.h"
#include "helper/inputbox.h"
#include "helper/helper.h"
#include "misc.h"
#include "radio/settings.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/main.h"
#include "ui/theme.h"
#include "ui/vfo.h"

void DrawStatusBar(void)
{
	DISPLAY_Fill(0, 159, 83, 96, COLOR_BACKGROUND);
	UI_DrawStatusIcon(4, ICON_LOCK, gSettings.Lock, COLOR_RED);
	UI_DrawStatusIcon(56, ICON_DUAL_WATCH, gSettings.DualStandby, COLOR_BLUE);
	UI_DrawStatusIcon(80, ICON_VOX, gSettings.Vox, COLOR_GREEN);
	UI_DrawRoger();
	UI_DrawRepeaterMode();
	UI_DrawStatusIcon(139, ICON_BATTERY, true, COLOR_INK);
	UI_DrawBattery(!gSettings.RepeaterMode);
}

void UI_DrawMain(bool bSkipStatus)
{
	THEME_Layout(LAYOUT_MAIN);
	DISPLAY_Fill(0, 159, 0, 82, COLOR_BACKGROUND);
	if (!bSkipStatus) {
		DrawStatusBar();
	}

	if (gSettings.DualDisplay == 0 && (gRadioMode != RADIO_MODE_RX || gSettings.CurrentVfo == gCurrentVfo)) {
		UI_DrawVfo(gSettings.CurrentVfo);
		UI_DrawVoltage(!gSettings.CurrentVfo);
	} else if (gSettings.DualDisplay == 0) {
		UI_DrawVfo(gCurrentVfo);
		UI_DrawVoltage(!gCurrentVfo);
	} else {
		UI_DrawVfo(!gCurrentVfo);
		UI_DrawVfo(gCurrentVfo);
	}

	if (gInputBoxWriteIndex != 0) {
		if (WORKMODE(gSettings.CurrentVfo)) {
			UI_DrawDigits(gInputBox, gSettings.CurrentVfo);
		} else {
			UI_DrawFrequencyEx(gInputBox, gSettings.CurrentVfo, gFrequencyReverse);
		}
	}
	if (gRadioMode == RADIO_MODE_RX && gDTMF_WriteIndex != 0) {
		gDataDisplay = false;
		UI_DrawDTMFString();
		if (gDTMF_Settings.Display) {
			gDataDisplay = true;
		}
	}
}

// All of the main screen or the FM radio's, after the colors changed
void UI_Repaint(void)
{
	if (gFM_Mode >= FM_MODE_PLAY && gRadioMode != RADIO_MODE_RX && gRadioMode != RADIO_MODE_TX) {
		UI_DrawFM();
		UI_DrawFMFrequency(gSettings.FmFrequency);
		DrawStatusBar();
	} else {
		UI_DrawMain(false);
	}
	UI_DrawScan();
}

void UI_DrawRepeaterMode(void)
{
	if (gSettings.RepeaterMode) {
		DISPLAY_DrawRectangle0(109, 86, 30, 8, gColorBackground);
		UI_DrawStatusIcon(109, gSettings.RepeaterMode == 1 ? ICON_TR : ICON_RR, true, COLOR_VIOLET);
	}
}

void UI_DrawBattery(bool bDisplayVoltage)
{
	uint8_t i;

	for (i = 15; i > 0; i--) {
		if (gBatteryVoltage > gCalibration.BatteryCalibration[i - 1]) {
			break;
		}
	}
	DISPLAY_DrawRectangle0(142, 86, 15 - i, 8, gColorBackground);
	if (i) {
		DISPLAY_DrawRectangle0(157 - i, 86, i, 8, THEME_Meter(15 - i, 15));
	}

	if (bDisplayVoltage){
		UI_DrawStatusIcon(109, ICON_RR, false, 0);	// Clear Repeater icon
		gColorForeground = COLOR_INK;
		Int2Ascii(gBatteryVoltage, 2);
		gShortString[2] = gShortString[1];
		gShortString[1] = '.';
		gShortString[3] = 'V';
		UI_DrawSmallString(109, 86, gShortString, 4);
	}
}
