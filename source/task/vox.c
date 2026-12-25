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
#include "driver/bk4819.h"
#include "driver/speaker.h"
#include "helper/helper.h"
#include "misc.h"
#include "radio/scheduler.h"
#include "radio/settings.h"
#include "task/vox.h"
#include "ui/helper.h"

// How far above the background a voice has to be
static const uint16_t gVoxTable[10] = {
	0x0000, 0x0002, 0x0004, 0x0006, 0x000A, 0x003C, 0x006E, 0x00A0, 0x00D2, 0x0104,
};

volatile uint16_t gVoxRssiUpdateTimer;
volatile uint16_t gVoxHold;
uint16_t VOX_Counter;
bool VOX_IsTransmitting;

// What the microphone hears when nobody speaks. A fixed limit instead of this kept the radio transmitting wherever it is
// louder than the limit, and with that deaf to its keys
static uint16_t Background = 0xFFFF;

static bool CheckStatus(void)
{
	const uint16_t Value = BK4819_ReadRegister(0x64);
	const uint16_t Margin = gVoxTable[gSettings.VoxLevel] + 150;
	static uint8_t Slow;

	if (Value < Background) {
		Background -= (Background - Value + 3) / 4;	// down at once, in every pause between words
	} else if (Background < 20000 && (gRadioMode != RADIO_MODE_TX || (++Slow & 1) == 0)) {
		Background += 1 + (Background / 256);
	}
	if (VOX_IsTransmitting) {
		return Value > Background + (Background / 2) + Margin - 5;
	}

	return Value >= (Background * 2) + Margin;
}

// Public

void VOX_Stop(uint16_t Hold)
{
	gVoxHold = Hold;
	if (VOX_IsTransmitting) {
		VOX_IsTransmitting = false;
		VOX_Counter = 0;
		if (gRadioMode == RADIO_MODE_TX) {
			RADIO_EndTX();
		}
	}
}

void VOX_Update(void)
{
	if (gVoxRssiUpdateTimer == 0) {
		uint16_t Vox;

		gVoxRssiUpdateTimer = 100;
		Vox = BK4819_ReadRegister(0x64);
		if (Vox > 5000) {
			Vox = 5000;
		}
		UI_DrawBar(Vox / 50, gSettings.CurrentVfo);
	}
}

void Task_VoxUpdate(void)
{
	bool bVoice;

	if (!gSettings.Vox || !SCHEDULER_CheckTask(TASK_VOX)) {
		return;
	}
	SCHEDULER_ClearTask(TASK_VOX);

	if (gRadioMode == RADIO_MODE_TX) {
		if (!VOX_IsTransmitting) {
			return;		// PTT
		}
		bVoice = CheckStatus();
		VOX_Update();
		if (bVoice) {
			VOX_Counter = 0;
		} else if (VOX_Counter++ / 64 >= gSettings.VoxDelay) {
			VOX_Stop(300);
		}
		return;
	}
	VOX_IsTransmitting = false;

	if (gRadioMode != RADIO_MODE_QUIET || SPEAKER_State) {
		// Not by what comes out of the radio's own speaker
		VOX_Counter = 0;
		if (gVoxHold < 500) {
			gVoxHold = 500;
		}
		return;
	}
	if (gSaveMode || gPttLock || gVoxHold || VOX_Timer || gScreenMode != SCREEN_MAIN || gFM_Mode != FM_MODE_OFF
			|| gDTMF_InputMode || gScannerMode || gReceptionMode || gFlashlightMode || gEnableLocalAlarm) {
		VOX_Counter = 0;
		if (!gSaveMode) {
			CheckStatus();
		}
		return;
	}
	if (!CheckStatus()) {
		VOX_Counter = 0;
	} else if (VOX_Counter++ > 4) {
		VOX_Counter = 0;
		VOX_IsTransmitting = true;
		SCREEN_TurnOn();
		RADIO_StartTX(true);
		if (gRadioMode != RADIO_MODE_TX) {
			VOX_Stop(5000);	// not allowed here
		}
	}
}
