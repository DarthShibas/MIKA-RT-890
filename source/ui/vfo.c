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

#include "app/radio.h"
#include "misc.h"
#include "radio/settings.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/theme.h"
#include "ui/vfo.h"

static void DrawCard(uint8_t Vfo)
{
	const bool bActive = Vfo == gCurrentVfo && (gRadioMode == RADIO_MODE_RX || gRadioMode == RADIO_MODE_TX);
	const FrequencyInfo_t *pInfo = &gVfoInfo[Vfo];
	uint16_t Color = COLOR_FOREGROUND;

	UI_DrawBadge(Vfo);
	UI_DrawName(Vfo, WORKMODE(Vfo) ? gVfoState[Vfo].Name : "Frequency ");
	UI_DrawChannel(WORKMODE(Vfo) ? gSettings.VfoChNo[Vfo] : 999, Vfo);

	if (gSettings.CurrentVfo == Vfo && gFrequencyReverse) {
		pInfo = &gVfoState[Vfo].TX;
		Color = COLOR_RED;
	}
	UI_DrawFrequency(pInfo->Frequency, Vfo, Color);
	UI_DrawCss(pInfo->CodeType, pInfo->Code, gVfoState[Vfo].Encrypt, gVfoState[Vfo].bMuteEnabled, Vfo);

	UI_DrawVfoFrame(Vfo);
	if (WORKMODE(Vfo) && !bActive) {
		DISPLAY_Fill(20, 129, 43 - (Vfo * 41), 48 - (Vfo * 41), COLOR_BACKGROUND);
		UI_DrawScanLists(Vfo);
	}
	if (bActive && gRadioMode == RADIO_MODE_TX) {
		UI_DrawBar(35 + 65 * CHANNELS_GetPower(&gVfoState[Vfo]) / 2, Vfo);
	}
	UI_DrawModulation(Vfo);
	UI_DrawTxPower(Vfo);
	if (gVfoState[Vfo].bIsNarrow) {
		THEME_Chip(149, 43 - (Vfo * 41), "N", 1, COLOR_RGB(17, 10, 26));
	} else {
		THEME_Chip(149, 43 - (Vfo * 41), "W", 1, COLOR_RGB(2, 28, 22));
	}
	gColorForeground = COLOR_FOREGROUND;
}

void UI_DrawVfo(uint8_t Vfo)
{
	// Both, as one VFO becomes active when the other one stops being it
	const bool bOther = THEME_Card(!Vfo);

	THEME_Card(Vfo);
	DrawCard(Vfo);
	if (bOther) {
		if (gSettings.DualDisplay) {
			DrawCard(!Vfo);
		} else {
			UI_DrawVoltage(!Vfo);
		}
	}
}
