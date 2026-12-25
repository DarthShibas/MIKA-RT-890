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

#include "driver/key.h"
#include "app/radio.h"
#include "driver/key.h"
#include "misc.h"
#include "radio/channels.h"
#include "task/noaa.h"

volatile uint16_t NOAA_NextChannelCountdown;
volatile uint32_t gAlertTimer;
uint16_t gNoaaTone;
uint8_t gNoaaHeard;

void Task_CheckNOAA(void)
{
	static bool bAlert;

	if (gAlertTimer) {
		bAlert = true;	// the station that gave the alert, no other
		return;
	}
	if (bAlert) {
		bAlert = false;
		if (gReceptionMode) {
			RADIO_NoaaRetune();
			return;
		}
	}
	if (gReceptionMode && !gReceivingAudio && NOAA_NextChannelCountdown == 0) {
		CHANNELS_NextNOAA(KEY_UP);
		NOAA_NextChannelCountdown = 300;
	}
}
