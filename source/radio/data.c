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

#include <string.h>
#include "app/radio.h"
#include "driver/bk4819.h"
#include "driver/delay.h"
#include "helper/dtmf.h"
#include "helper/helper.h"
#include "misc.h"
#include "radio/data.h"
#include "radio/hardware.h"
#include "radio/settings.h"
#include "ui/gfx.h"
#include "ui/helper.h"

static char FSK[16];


static void DrawText(const char *pTop, const char *pBottom, uint8_t Size)
{
	UI_DrawDialog();
	gColorBackground = COLOR_PANEL;
	gColorForeground = COLOR_YELLOW;
	UI_DrawString(10, 54, pTop, strlen(pTop));
	gColorForeground = COLOR_INK;
	UI_DrawString(10, 38, pBottom, Size);
	gColorBackground = COLOR_BACKGROUND;
}


static void DrawReceivedFSKID(void)
{
	uint8_t i;

	if (gScreenMode == SCREEN_MAIN && !gReceptionMode && !gFlashlightMode) {
		for (i = 0; i < sizeof(FSK); i++) {	// it came over the air: anything may be in it
			if (FSK[i] < ' ' || FSK[i] > '~') {
				FSK[i] = ' ';
			}
		}
		DrawText(gCurrentVfo ? "VFO B: ID" : "VFO A: ID", FSK, sizeof(FSK));
	}
}


bool DATA_ReceiverCheck(void)
{
	uint16_t Result;
	uint8_t i;

	Result = BK4819_ReadRegister(0x0B);
	BK4819_WriteRegister(2, 0);

	if (Result & 0x0010U) {
		for (i = 0; i < 8; i++) {
			const uint16_t Data = BK4819_ReadRegister(0x5F);
			FSK[(i * 2) + 0] = (Data >> 8) & 0xFFU;
			FSK[(i * 2) + 1] = (Data >> 0) & 0xFFU;
		}
		// BK4819_SetAF(BK4819_AF_MUTE);
		DrawReceivedFSKID();
		gFskDataReceived = true;
		BK4819_WriteRegister(0x3F, 0x0000);
		BK4819_WriteRegister(0x59, 0x0028);
	} else if (Result & 0x1000U) {
		if (gDTMF_WriteIndex > 13) {
			gDTMF_WriteIndex = 13;
			// The original overflows!
			for (i = 0; i < 13; i++) {
				gDTMF_String[i] = gDTMF_String[i + 1];
			}
			gDTMF_String[i] = 0;
		}
		gDTMF_String[gDTMF_WriteIndex++] = DTMF_GetCharacterFromKey((Result >> 8) & 0xFU);

		if (gScreenMode == SCREEN_MAIN && !gFrequencyDetectMode) {
			UI_DrawDTMFString();
			if (gDTMF_Settings.Display) {
				gDataDisplay = true;
			}
		}

		return true;
	}

	return false;
}

void DATA_SendDeviceName(void)
{
	uint8_t i;

	BK4819_WriteRegister(0x3F, 0x8000);
	BK4819_WriteRegister(0x59, 0x8028);
	BK4819_WriteRegister(0x59, 0x0028);

	for (i = 0; i < 16; i += 2) {
		BK4819_WriteRegister(0x5F, (gDeviceName[i] << 8) | gDeviceName[i + 1]);
	}

	BK4819_WriteRegister(0x59, 0x2828);

	for (i = 0; i < 200; i++) {
		const uint16_t Value = BK4819_ReadRegister(0x0C);

		DELAY_WaitMS(5);

		if (Value & 1U) {
			break;
		}
	}

	BK4819_WriteRegister(0x02, 0x0000);
}

bool DATA_WasDataReceived(void)
{
	if (gFskDataReceived) {
		gRedrawScreen = false;
		gFskDataReceived = false;
		return true;
	}

	return false;
}

