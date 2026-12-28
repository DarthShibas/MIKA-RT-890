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
#include "app/css.h"
#include "app/fm.h"
#include "app/radio.h"
#include "driver/audio.h"
#include "driver/key.h"
#include "driver/serial-flash.h"
#include "helper/inputbox.h"
#include "misc.h"
#include "radio/channels.h"
#include "radio/scheduler.h"
#include "radio/settings.h"
#include "ui/noaa.h"
#include "ui/vfo.h"

static const ChannelInfo_t VfoTemplate[2] = {
	{
		.RX = { .Frequency = 14652000, .Code = 0x000, .CodeType = CODE_TYPE_OFF, },
		.TX = { .Frequency = 14652000, .Code = 0x000, .CodeType = CODE_TYPE_OFF, },
		.Golay = 0x000000,

		.Unknown0 = 0,
		.bIs24Bit = 0,
		.bMuteEnabled = 0,
		.Encrypt = 0,

		.Available = 0,
		.gModulationType = 0,
		.BCL = BUSY_LOCK_OFF,
		.ScanAdd = 1,
		.bIsLowPower = 0,
		.bIsNarrow = 0,

		.Power = 0x11,
		.Scramble = 0x00,
		.Zones = 0,
		._0x14 = 0xFF,
		._0x15 = 0xFF,
		.Name = "----------",
	},
	{

		.RX = { .Frequency = 44600000, .Code = 0x000, .CodeType = CODE_TYPE_OFF, },
		.TX = { .Frequency = 44600000, .Code = 0x000, .CodeType = CODE_TYPE_OFF, },
		.Golay = 0x00,

		.Unknown0 = 0,
		.bIs24Bit = 0,
		.bMuteEnabled = 0,
		.Encrypt = 0,

		.Available = 0,
		.gModulationType = 0,
		.BCL = BUSY_LOCK_OFF,
		.ScanAdd = 1,
		.bIsLowPower = 0,
		.bIsNarrow = 0,

		.Power = 0x11,
		.Scramble = 0x00,
		.Zones = 0,
		._0x14 = 0xFF,
		._0x15 = 0xFF,
		.Name = "----------",
	},
};

// WX1 to WX7
const uint32_t NOAA_Frequencies[NOAA_COUNT] = { 16255000, 16240000, 16247500, 16242500, 16245000, 16250000, 16252500 };

uint8_t CHANNELS_GetPower(const ChannelInfo_t *pInfo)
{
	return !pInfo->bIsLowPower ? POWER_HIGH : pInfo->Power == POWER_MEDIUM ? POWER_MED : POWER_LOW;
}

void CHANNELS_SetPower(ChannelInfo_t *pInfo, uint8_t Power)
{
	pInfo->bIsLowPower = Power != POWER_HIGH;
	pInfo->Power = Power == POWER_MED ? POWER_MEDIUM : 0x11;
}

uint16_t gFreeChannelsCount;
uint8_t gZonesUsed;

// The zone chosen counts for A and B
static bool InZone(const ChannelInfo_t *pInfo)
{
	return gExtendedSettings.AllChannels || ((pInfo->Zones >> gExtendedSettings.Zone) & 1);
}

// To the next channel in the zone, for a scan to the next one marked for it. False: there is none, and nothing changes
static bool Step(uint8_t Vfo, uint8_t Key, bool bScan)
{
	uint16_t Channel = gSettings.VfoChNo[Vfo];
	uint16_t i;

	for (i = 0; i < 999; i++) {	// the one it is on comes last
		Channel = (Channel + (Key == KEY_UP ? 1 : 998)) % 999;
		if (!CHANNELS_LoadChannel(Channel, Vfo) && InZone(&gVfoState[Vfo]) && (!bScan || gVfoState[Vfo].ScanAdd)) {
			gSettings.VfoChNo[Vfo] = Channel;
			return true;
		}
	}

	return false;
}

bool CHANNELS_NextChannelMr(uint8_t Key, bool bScan)
{
	if (!Step(gSettings.CurrentVfo, Key, bScan)) {
		return false;
	}
	RADIO_Tune(gSettings.CurrentVfo);
	if (gFM_Mode < FM_MODE_PLAY) {
		UI_DrawVfo(gSettings.CurrentVfo);
	}
	return true;
}

void CHANNELS_NextChannelVfo(uint8_t Key)
{
	ChannelInfo_t *pInfo = &gVfoState[gSettings.CurrentVfo];

	if (!gFrequencyReverse) {
		if (Key == KEY_UP) {
			pInfo->RX.Frequency += gFrequencyStep;
			if (pInfo->RX.Frequency > 130000000) {
				pInfo->RX.Frequency = 130000000;
			}
		} else {
			pInfo->RX.Frequency -= gFrequencyStep;
			if (pInfo->RX.Frequency < 1000000) {
				pInfo->RX.Frequency = 1000000;
			}
		}
		pInfo->TX.Frequency = pInfo->RX.Frequency;
		gVfoInfo[gSettings.CurrentVfo].Frequency = pInfo->RX.Frequency;
	} else {
		if (Key == KEY_UP) {
			pInfo->TX.Frequency += gFrequencyStep;
			if (pInfo->TX.Frequency > 130000000) {
				pInfo->TX.Frequency = 130000000;
			}
		} else {
			pInfo->TX.Frequency -= gFrequencyStep;
			if (pInfo->TX.Frequency < 1000000) {
				pInfo->TX.Frequency = 1000000;
			}
		}
		gVfoInfo[gSettings.CurrentVfo].Frequency = pInfo->TX.Frequency;
	}
	if (gFM_Mode < FM_MODE_PLAY) {
		UI_DrawVfo(gSettings.CurrentVfo);
	}
}

void CHANNELS_NextNOAA(uint8_t Key)
{
	if (gRadioMode == RADIO_MODE_RX) {
		RADIO_EndAudio();
	}
	if (Key == KEY_UP) {
		gNOAA_ChannelNow = (gNOAA_ChannelNow + 1) % NOAA_COUNT;
	} else {
		gNOAA_ChannelNow = (gNOAA_ChannelNow + NOAA_COUNT - 1) % NOAA_COUNT;
	}
	UI_DrawNOAA(gNOAA_ChannelNow);
	CHANNELS_SetNoaaChannel(gNOAA_ChannelNow);
	RADIO_Tune(2);
}

void CHANNELS_NextFM(uint8_t Key)
{
	FM_Step(Key == KEY_UP);
	SETTINGS_SaveLater();
	FM_Play();
}

void CHANNELS_UpdateChannel(void)
{
	uint16_t Channel = 0;
	uint8_t i;

	for (i = 0; i < 3; i++) {
		Channel = (Channel * 10) + gInputBox[i];
	}
	gInputBoxWriteIndex = 0;
	INPUTBOX_Pad(0, 10);
	if (Channel != 0) {
		Channel--;
		if (!CHANNELS_LoadChannel(Channel, gSettings.CurrentVfo)) {
			if (gSettings.VfoChNo[gSettings.CurrentVfo] != Channel) {
				gMonitorMode = false;
				gSettings.VfoChNo[gSettings.CurrentVfo] = Channel;
				SETTINGS_SaveGlobals();
				RADIO_Tune(gSettings.CurrentVfo);
				UI_DrawVfo(gSettings.CurrentVfo);
			}
			return;
		}
	}
	CHANNELS_LoadChannel(gSettings.VfoChNo[gSettings.CurrentVfo], gSettings.CurrentVfo);
	RADIO_Tune(gSettings.CurrentVfo);
	UI_DrawVfo(gSettings.CurrentVfo);
}

void CHANNELS_UpdateVFO(void)
{
	uint32_t Frequency = 0;
	uint8_t i;

	RADIO_CancelMode();
	for (i = 0; i < 8; i++) {
		Frequency = (Frequency * 10) + gInputBox[i];
	}

	gInputBoxWriteIndex = 0;
	INPUTBOX_Pad(0, 10);

	CHANNELS_UpdateVFOFreq(Frequency);
}

void CHANNELS_UpdateVFOFreq(uint32_t Frequency)
{
	if (Frequency >= 1000000 && Frequency <= 130000000) {
		if (!gFrequencyReverse) {
			gVfoState[gSettings.CurrentVfo].RX.Frequency = Frequency;
		}
		gVfoState[gSettings.CurrentVfo].TX.Frequency = Frequency;
		CHANNELS_SaveChannel(gSettings.CurrentVfo ? 1000 : 999, &gVfoState[gSettings.CurrentVfo]);
		CHANNELS_LoadChannel(gSettings.CurrentVfo ? 1000 : 999, gSettings.CurrentVfo);
		RADIO_Tune(gSettings.CurrentVfo);
	}
	UI_DrawVfo(gSettings.CurrentVfo);
}

// True if there is nothing usable in it
bool CHANNELS_LoadChannel(uint16_t ChNo, uint8_t Vfo)
{
	const ChannelInfo_t *pInfo = &gVfoState[Vfo];

	if (ChNo >= 999) {
		CHANNELS_FlushVfo();
	}
	SFLASH_Read(&gVfoState[Vfo], 0x3C2000 + (ChNo * sizeof(ChannelInfo_t)), sizeof(ChannelInfo_t));
	if (gVfoState[Vfo].Zones == 0xFF) {	// never put into any: up to V3.13 new channels were in all eight
		gVfoState[Vfo].Zones = 0;
	}

	return pInfo->Available || pInfo->RX.Frequency < 1000000 || pInfo->RX.Frequency > 130000000;
}

void CHANNELS_CheckFreeChannels(void)
{
	uint16_t i;

	gFreeChannelsCount = 0;
	gZonesUsed = 0;
	for (i = 0; i < 999; i++) {
		if (!CHANNELS_LoadChannel(i, 2)) {	// the weather channel's place, which is filled anew at every use
			gFreeChannelsCount++;
			if (gVfoState[2].ScanAdd) {
				gZonesUsed |= gVfoState[2].Zones;
			}
		}
	}
	if (gFreeChannelsCount == 0) {
		// No memory channels exist: force both VFOs to frequency mode.
		WORKMODE_SET(0, 0);
		WORKMODE_SET(1, 0);
		SETTINGS_SaveGlobals();
		CHANNELS_LoadVfoMode();
	}
}

// Voice prompt for the mode of the current VFO: channel number in memory
// mode, "frequency mode" sample otherwise.
void CHANNELS_PlayModePrompt(void)
{
	if (gScreenMode == SCREEN_MAIN) {
		if (WORKMODE(gSettings.CurrentVfo)) {
			AUDIO_PlayChannelNumber();
		} else {
			AUDIO_PlaySampleOptional(0);
		}
	}
}

// Load a single VFO from its saved memory channel (memory mode). If that is gone, the next one, and if it isn't in the zone, the
// first one that is
void CHANNELS_LoadWorkModeVfo(uint8_t Vfo)
{
	const uint16_t Channel = gSettings.VfoChNo[Vfo];
	const bool bGone = CHANNELS_LoadChannel(Channel, Vfo);

	if (bGone || !InZone(&gVfoState[Vfo])) {
		if (!bGone) {
			gSettings.VfoChNo[Vfo] = 998;
		}
		if (!Step(Vfo, KEY_UP, false)) {	// an empty zone isn't kept
			gExtendedSettings.AllChannels = 1;
			gSettings.VfoChNo[Vfo] = Channel + 998;
			Step(Vfo, KEY_UP, false);
		}
		SETTINGS_SaveGlobals();
	}
}

// Load a single VFO from its frequency-mode slot (999 for VFO 0, 1000 for VFO 1).
void CHANNELS_LoadVfoModeVfo(uint8_t Vfo)
{
	ChannelInfo_t VfoState;
	uint16_t Channel = Vfo ? 1000 : 999;
	uint32_t Address = Vfo ? 0x3C9D00 : 0x3C9CE0;

	memcpy(&VfoState, &VfoTemplate[Vfo], sizeof(VfoState));

	while (CHANNELS_LoadChannel(Channel, Vfo)) {
		SFLASH_Update(&VfoState, Address, sizeof(VfoState));
	}

	CHANNELS_LoadChannel(Channel, Vfo);
}

void CHANNELS_LoadVfoMode(void)
{
	ChannelInfo_t VfoState[2];

	memcpy(&VfoState[0], &VfoTemplate, sizeof(VfoState));

	while (CHANNELS_LoadChannel(999, 0)) {
		SFLASH_Update(&VfoState[0], 0x3C9CE0, sizeof(VfoState[0]));
	}

	while (CHANNELS_LoadChannel(1000, 1)) {
		SFLASH_Update(&VfoState[1], 0x3C9D00, sizeof(VfoState[1]));
	}

	if (gSettings.CurrentVfo) {
		CHANNELS_LoadChannel(1000, 1);
	} else {
		CHANNELS_LoadChannel(999, 0);
	}
	if (gScreenMode == SCREEN_MAIN) {
		AUDIO_PlaySampleOptional(0);
	}
}

void CHANNELS_LoadWorkMode(void)
{
	// Load each VFO according to its own mode (memory or frequency).
	for (uint8_t Vfo = 0; Vfo < 2; Vfo++) {
		if (WORKMODE(Vfo)) {
			CHANNELS_LoadWorkModeVfo(Vfo);
		} else {
			CHANNELS_LoadVfoModeVfo(Vfo);
		}
	}
	CHANNELS_PlayModePrompt();
}

// Stepping through frequencies is saved when it stops, not at every step: that spares the memory and the waiting
static uint8_t PendingVfo;

void CHANNELS_SaveVfoLater(uint8_t Vfo)
{
	PendingVfo |= 1U << Vfo;
	gSaveTimer = 1500;
}

void CHANNELS_FlushVfo(void)
{
	uint8_t Vfo;

	for (Vfo = 0; Vfo < 2; Vfo++) {
		if (PendingVfo & (1U << Vfo)) {
			PendingVfo &= ~(1U << Vfo);
			CHANNELS_SaveChannel(999 + Vfo, &gVfoState[Vfo]);
		}
	}
}

void CHANNELS_SaveChannel(uint16_t Channel, const ChannelInfo_t *pChannel)
{
	SFLASH_Update(pChannel, 0x3C2000 + (Channel * sizeof(*pChannel)), sizeof(*pChannel));
}

void CHANNELS_SetNoaaChannel(uint8_t Channel)
{
	memset(&gVfoState[2], 0, sizeof(gVfoState[2]));
	gVfoState[2].RX.Frequency = NOAA_Frequencies[Channel];
	gVfoState[2].TX = gVfoState[2].RX;
	gVfoState[2].RX.CodeType = CODE_TYPE_OFF;
	gVfoState[2].TX.CodeType = CODE_TYPE_OFF;
}

void CHANNELS_SaveVfo(void)
{
	if (WORKMODE(gSettings.CurrentVfo)) {
		CHANNELS_SaveChannel(gSettings.VfoChNo[gSettings.CurrentVfo], &gVfoState[gSettings.CurrentVfo]);
	} else {
		CHANNELS_SaveChannel(gSettings.CurrentVfo ? 1000 : 999, &gVfoState[gSettings.CurrentVfo]);
	}

	RADIO_Tune(gSettings.CurrentVfo);
}

