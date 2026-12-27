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
#include "app/radio.h"
#include "app/uart.h"
#include "driver/beep.h"
#include "driver/crm.h"
#include "driver/delay.h"
#include "driver/key.h"
#include "driver/uart.h"
#include "helper/helper.h"
#include "misc.h"
#include "radio/data.h"
#include "radio/hardware.h"
#include "radio/scheduler.h"
#include "radio/settings.h"
#include "task/am-fix.h"
#include "task/alarm.h"
#include "task/battery.h"
#include "task/cursor.h"
#include "task/encrypt.h"
	#include "task/fmscanner.h"
#include "task/idle.h"
#include "task/incoming.h"
#include "task/keys.h"
#include "task/lock.h"
	#include "task/noaa.h"
#include "task/ptt.h"
#include "task/rssi.h"
#include "task/scanner.h"
#include "task/screen.h"
#include "task/sidekeys.h"
#include "task/timeout.h"
#include "task/voice.h"
#include "task/vox.h"

#include "app/menu.h"
#include "ui/helper.h"
#include "ui/main.h"
#include "ui/noaa.h"
#include "radio/frequencies.h"

extern const uint8_t StackVector[];

void Main(void) __attribute__((noreturn));

// While a computer reads or writes the memory. The work itself is done by the interrupt, see app/uart.c
static void ShowLink(void)
{
	bool bShow;

	if (gScreenMode == SCREEN_MENU || gScreenMode == SCREEN_SETTING) {
		MENU_Close();
	}
	bShow = gScreenMode == SCREEN_NOAA || (gScreenMode == SCREEN_MAIN && !gReceptionMode && !gFlashlightMode);
	if (bShow) {
		SCREEN_TurnOn();
		UI_DrawLink(false);
	}
	while (UART_IsRunning) {
	}
	if (gScreenMode == SCREEN_NOAA) {
		UI_DrawSky();
		DrawStatusBar();
		UI_DrawNOAA(gNOAA_ChannelNow);
	} else if (bShow) {
		gRedrawScreen = true;
	}
}

void Main(void)
{

	CRM_GetCoreClock();
	SCB->VTOR = (uint32_t)StackVector;
	DELAY_Init();
	DELAY_WaitMS(200);
	HARDWARE_Init();
	RADIO_Init();

	while (1) {
		// A computer is reading or writing the memory
		if (UART_IsRunning) {
			ShowLink();
		}
		gStuckTimer = 0;
		Task_VoicePlayer();
		Task_CheckKeyPad();
		Task_CheckSideKeys();
		Task_UpdateScreen();
		Task_BlinkCursor();
		Task_AM_fix();
		Task_Scanner();
		Task_CheckPTT();
		Task_CheckIncoming();
		Task_CheckRSSI();
		Task_CheckDisplayTimeout();
		Task_Encrypt();
		Task_CheckLockScreen();
		Task_VoxUpdate();
		Task_Idle();
		Task_CheckBattery();
		Task_CheckScannerFM();
		Task_CheckNOAA();
		Task_LocalAlarm();
		Task_Beep();
		Task_SaveSettings();
	}
}
