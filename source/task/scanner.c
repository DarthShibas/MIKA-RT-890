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
#include "bsp/gpio.h"
#include "driver/key.h"
#include "driver/pins.h"
#include "misc.h"
#include "radio/channels.h"
#include "radio/scheduler.h"
#include "radio/settings.h"
#include "task/scanner.h"
#include "ui/dialog.h"
#include "ui/helper.h"

volatile uint16_t SCANNER_Countdown;

void Task_Scanner(void) {
	// The lamp flashes meanwhile. A signal has it for itself
	if (gScannerMode && gRadioMode != RADIO_MODE_RX && !gExtendedSettings.ScanDark && gGreenLedTimer > 124) {
		gGreenLedTimer = 0;
		gpio_bits_flip(GPIOA, BOARD_GPIOA_LED_GREEN);
	}
	if ((gRadioMode < (gExtendedSettings.ScanResume == 2 ? RADIO_MODE_TX : RADIO_MODE_RX) 	// Allows Task_Scanner in RX mode if ScanResume is set to Time Operated
			&& gScannerMode
			&& SCANNER_Countdown == 0
			&& !gScanParked
			&& KEY_CurrentKey == KEY_NONE	// it waits while a key is held
			&& SCHEDULER_CheckTask(TASK_SCANNER)
			)
			|| gForceScan) {
		SCHEDULER_ClearTask(TASK_SCANNER);
		gForceScan = false;
		if (gRadioMode == RADIO_MODE_RX) {	// Scanner timeout
			RADIO_EndRX();
		}
		gScanParked = false;
		if (WORKMODE(gSettings.CurrentVfo)) {
			if(!CHANNELS_NextChannelMr(gManualScanDirection ? KEY_DOWN : KEY_UP, true)) {
				SETTINGS_SaveState();
				RADIO_Tune(gSettings.CurrentVfo);
				UI_DrawDialogText(DIALOG_SCAN_EMPTY, true);
				return;
			}
		} else {
			CHANNELS_NextChannelVfo(gManualScanDirection ? KEY_DOWN : KEY_UP);
			RADIO_Tune(gSettings.CurrentVfo);
		}
		// we have to slow down the scan speed in FM broadcast mode
		// because we do not redraw VFO so the chip does not have time
		// to catch incoming signal
		SCANNER_Countdown =
				gFM_Mode > FM_MODE_OFF ? 50 :
				gExtendedSettings.ScanDelay;
	}
}

// All, 1 to 8, all: only the lists that have channels
void Next_ScanList(void)
{
	uint8_t List = gExtendedSettings.ScanAll ? 0 : gExtendedSettings.CurrentScanList + 1;

	while (List < 8 && !((gListsUsed >> List) & 1)) {
		List++;
	}
	gExtendedSettings.ScanAll = List == 8;
	if (List < 8) {
		gExtendedSettings.CurrentScanList = List;
	}
	UI_DrawScan();
}
