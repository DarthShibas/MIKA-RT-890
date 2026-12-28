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

#ifndef TASK_KEYACTION_H
#define TASK_KEYACTION_H

enum {
	ACTION_NONE = 0,
	ACTION_MONITOR,
	ACTION_FREQUENCY_DETECT,
	ACTION_REPEATER_MODE,
	ACTION_FM_STATIONS,
	ACTION_LOCAL_ALARM,
	ACTION_REMOTE_ALARM,
	ACTION_NOAA_CHANNEL,
	ACTION_SEND_TONE,
	ACTION_ROGER_BEEP,
	ACTION_FM_RADIO,
	ACTION_SCAN,
	ACTION_FLASHLIGHT,
	ACTION_AM_FIX,
	ACTION_VOX,
	ACTION_TX_POWER,
	ACTION_SQ_LEVEL,
	ACTION_DUAL_STANDBY,
	ACTION_BACKLIGHT,
	ACTION_FREQ_STEP,
	ACTION_BEEP,
	ACTION_IN_ZONE,		// puts the channel into the zone, or takes it out
	ACTION_DTMF_DECODE,
	ACTION_DUAL_DISPLAY,
	ACTION_TX_FREQ,
	ACTION_LOCK,
	ACTION_SPECTRUM,
	ACTION_DARK_MODE,
	ACTION_AGC_MODE,
	ACTION_NIGHT,
	ACTION_MIC_GAIN,
	ACTION_MODULATION,
	ACTION_BANDWIDTH,
	ACTION_AB,
	ACTION_VFO_MR,
	ACTION_ZONES,
	ACTIONS_COUNT,	// used to count the number of actions, keep this last
};

void SetDefaultKeyShortcuts(void);
void KeypressAction(uint8_t Action);

#endif
