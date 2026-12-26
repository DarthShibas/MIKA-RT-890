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
#include "app/fm.h"
#include "app/radio.h"
#include "driver/beep.h"
#include "driver/bk1080.h"
#include "driver/delay.h"
#include "driver/pins.h"
#include "driver/speaker.h"
#include "driver/st7735s.h"
#include "helper/helper.h"
#include "helper/inputbox.h"
#include "misc.h"
#include "radio/settings.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/main.h"
#include "ui/theme.h"

static bool bLowerBand;
static uint8_t Volume;

FM_Mode_t gFM_Mode;
bool gFmList;

// Private

static uint16_t AdjustFrequency(uint32_t Frequency)
{
	int16_t Base;

	if (bLowerBand) {
		Base = 640;
	} else {
		Base = 760;
	}

	// TODO: Original has some dodgy signed division by 1
	return (uint16_t)(Frequency - Base);
}

void FM_PowerOff(void)
{
	FM_SetVolume(0);
	gpio_bits_reset(GPIOB, BOARD_GPIOB_BK1080_SDA);
	gpio_bits_reset(GPIOC, BOARD_GPIOC_BK1080_SCL);
	gpio_bits_set(GPIOC, BOARD_GPIOC_BK1080_SEN);
	SPEAKER_TurnOff(SPEAKER_OWNER_FM);
}

// Public

void FM_Play(void)
{
	if (gScreenMode == SCREEN_MAIN && gFM_Mode < FM_MODE_PLAY) {
		UI_DrawFM();
		UI_DrawFMFrequency(gSettings.FmFrequency);
		BK1080_Init();
	} else {
		gpio_bits_reset(GPIOC, BOARD_GPIOC_BK1080_SEN);
		DELAY_WaitMS(10);
	}

	if (gFM_Mode > FM_MODE_PLAY) {
		SETTINGS_SaveGlobals();
	}

	gInputBoxWriteIndex = 0;
	FM_Tune(gSettings.FmFrequency);
	FM_SetVolume(15);
	gFM_Mode = FM_MODE_PLAY;
	SPEAKER_TurnOn(SPEAKER_OWNER_FM);
}

void FM_Resume(void)
{
	if (gFM_Mode != FM_MODE_OFF) {
		FM_Play();
	}
}

void FM_UpdateFrequency(void)
{
	uint16_t Frequency = 0;
	uint8_t i;

	for (i = 0; i < 4; i++) {
		Frequency = (Frequency * 10) + gInputBox[i];
	}
	if (Frequency >= 875 && Frequency <= 1080) {
		gSettings.FmFrequency = Frequency;
	}
	UI_DrawFMFrequency(gSettings.FmFrequency);
	SETTINGS_SaveGlobals();
	FM_Play();
}

void FM_Disable(bool bStandby)
{
	if (gFM_Mode != FM_MODE_OFF) {
		FM_PowerOff();
		if (gFM_Mode > FM_MODE_PLAY) {
			SETTINGS_SaveGlobals();
		}
		gFM_Mode = bStandby ? FM_MODE_STANDBY : FM_MODE_OFF;
		if (gRadioMode != RADIO_MODE_RX && gRadioMode != RADIO_MODE_TX) {
			RADIO_Tune(gSettings.CurrentVfo);
		}
		UI_DrawMain(true);
	}
}

static bool TryTune(uint16_t Frequency)
{
	uint8_t Values[4];

	bLowerBand = Frequency <= 760;
	FM_SetVolume(Volume);
	BK1080_ReadRegisters(0x02, Values, 4);

	Frequency = AdjustFrequency(Frequency);
	Values[0] &= 0xFE; // Clear Seek bit
	Values[2] = (Frequency >> 8) & 0x03;
	Values[3] = (Frequency >> 0) & 0xFF;
	BK1080_WriteRegisters(0x02, Values, 4);
	Values[2] |= 0x80;
	BK1080_WriteRegisters(0x02, Values, 4);

	return BK1080_WaitTuned(Frequency);
}

void FM_Tune(uint16_t Frequency)
{
	uint8_t i;

	for (i = 0; i < 4 && !TryTune(Frequency); i++) {
		if (i == 1) {
			// It doesn't listen: off, on, and from the beginning
			gpio_bits_set(GPIOC, BOARD_GPIOC_BK1080_SEN);
			DELAY_WaitMS(50);
			BK1080_Init();
		}
	}

	if (gFM_Mode < FM_MODE_SCROLL_UP) {
		if (SPEAKER_State == 0) {
			gpio_bits_set(GPIOA, BOARD_GPIOA_SPEAKER);
		}
		SPEAKER_TurnOn(SPEAKER_OWNER_FM);
	}
}

// The same register holds the band: it has to stay as it is, or the chip ends up on another frequency
void FM_SetVolume(uint8_t NewVolume)
{
	uint8_t Values[2];

	Volume = NewVolume;
	Values[0] = 0x0A;
	Values[1] = Volume | (bLowerBand ? 0xD0 : 0x50);
	BK1080_WriteRegisters(0x05, Values, 2);
}

// Presets: up to 30, in the order of the list

#define PRESETS		30

typedef struct __attribute__((packed)) {
	uint16_t Frequency;	// 0.1 MHz, 0xFFFF for an empty line
	char Name[10];
} Preset_t;

static bool LoadPreset(uint8_t Index, Preset_t *pPreset)
{
	return SETTINGS_ReadLists(LISTS_FM + (Index * sizeof(*pPreset)), pPreset, sizeof(*pPreset))
		&& pPreset->Frequency >= 640 && pPreset->Frequency <= 1080;
}

static uint8_t FindPreset(Preset_t *pPreset)
{
	uint8_t i;

	for (i = 0; i < PRESETS; i++) {
		if (LoadPreset(i, pPreset) && pPreset->Frequency == gSettings.FmFrequency) {
			break;
		}
	}

	return i;
}

bool FM_GetPresetName(char *pName)
{
	Preset_t Preset;

	if (FindPreset(&Preset) == PRESETS) {
		return false;
	}
	memcpy(pName, Preset.Name, sizeof(Preset.Name));

	return true;
}

// The next station up or down: Task_CheckScannerFM goes on from here
void FM_Seek(bool bUp)
{
	if (gFmList) {
		FM_ToggleList();
	}
	gFM_Mode = bUp ? FM_MODE_SCROLL_UP : FM_MODE_SCROLL_DOWN;
	FM_SeekStep();
}

// One step of 0.1 MHz, around the end of the band
void FM_Step(bool bUp)
{
	uint16_t Frequency = gSettings.FmFrequency + (bUp ? 1 : -1);

	if (Frequency > 1080) {
		Frequency = 875;
	} else if (Frequency < 875) {
		Frequency = 1080;
	}
	gSettings.FmFrequency = Frequency;
	UI_DrawFMFrequency(Frequency);
}

void FM_SeekStep(void)
{
	do {	// US stations are on odd tenths
		FM_Step(gFM_Mode == FM_MODE_SCROLL_UP);
	} while (!(gSettings.FmFrequency & 1));
	FM_Tune(gSettings.FmFrequency);
	FM_SetVolume(0);
	SPEAKER_TurnOff(SPEAKER_OWNER_FM);
}

// The next or previous line of the list that isn't empty, PRESETS if there is none
static uint8_t Step(uint8_t Index, uint8_t Way, Preset_t *pPreset)
{
	uint8_t i;

	for (i = 0; i < PRESETS; i++) {
		Index = (Index + Way) % PRESETS;
		if (LoadPreset(Index, pPreset)) {
			return Index;
		}
	}

	return PRESETS;
}

void FM_NextPreset(uint8_t Way)
{
	Preset_t Preset;
	uint8_t Index = FindPreset(&Preset);

	if (Index == PRESETS && Way == FM_FORWARD) {
		Index--;	// begins with the first
	}
	if (Step(Index, Way, &Preset) != PRESETS) {
		gSettings.FmFrequency = Preset.Frequency;
		SETTINGS_SaveLater();
		FM_Play();
	}
	UI_DrawFMFrequency(gSettings.FmFrequency);
}

// Memory and frequency mode, as # does with channels
void FM_ToggleList(void)
{
	Preset_t Preset;

	gInputBoxWriteIndex = 0;
	gFmList = !gFmList;
	UI_Repaint();
	if (gFmList && FindPreset(&Preset) == PRESETS) {
		FM_NextPreset(FM_FORWARD);
	}
}

// Memory mode: like in the menu the middle row is the chosen one
void FM_DrawList(void)
{
	Preset_t Preset;
	const uint8_t Now = FindPreset(&Preset);
	uint8_t i;

	for (i = 0; i < 3; i++) {
		uint8_t Index = Now;

		if (i != 1 && Now < PRESETS) {
			Index = Step(Now, i ? FM_FORWARD : FM_BACK, &Preset);
		}
		if (Index == PRESETS || (i != 1 && Index == Now)) {
			memcpy(Preset.Name, i == 1 ? "MENU = add" : "          ", sizeof(Preset.Name));
			memset(gShortString, ' ', 5);
		} else {
			LoadPreset(Index, &Preset);
			UI_FormatFM(Preset.Frequency);
		}
		gColorForeground = i == 1 ? COLOR_YELLOW : gAccent;
		UI_DrawString(116, 72 - (i * 24), gShortString, 5);
		gColorForeground = COLOR_FOREGROUND;
		UI_DrawString(24, 72 - (i * 24), Preset.Name, 10);
	}
}

// Take the station into the list, or out of it. True if it is in it now
bool FM_TogglePreset(void)
{
	Preset_t Preset;
	uint8_t Index = FindPreset(&Preset);
	const bool bAdd = Index == PRESETS;

	if (bAdd) {
		for (Index = 0; Index < PRESETS && LoadPreset(Index, &Preset); Index++) {
		}
		if (Index == PRESETS) {
			return false;	// full
		}
		memcpy(Preset.Name, "Station   ", sizeof(Preset.Name));
		Preset.Name[8] = '0' + ((Index + 1) / 10);
		Preset.Name[9] = '0' + ((Index + 1) % 10);
		Preset.Frequency = gSettings.FmFrequency;
	} else {
		memset(&Preset, 0xFF, sizeof(Preset));
	}
	SETTINGS_WriteLists(LISTS_FM + (Index * sizeof(Preset)), &Preset, sizeof(Preset));
	if (gFmList && !bAdd) {
		FM_NextPreset(FM_FORWARD);
	} else {
		UI_DrawFMFrequency(gSettings.FmFrequency);
	}

	return bAdd;
}

// How strong the station is: nine bars at the top right
void FM_DrawSignal(void)
{
	uint8_t Values[2];
	uint8_t i;

	BK1080_ReadRegisters(0x0A, Values, 2);
	for (i = 0; i < 9; i++) {
		DISPLAY_Fill(112 + (i * 3), 113 + (i * 3), 50, 52 + i, Values[1] >= 15 + (i * 5) ? COLOR_GREEN : COLOR_GREY);
	}
}

bool FM_CheckSignal(void)
{
	uint8_t Values[8];
	uint16_t Deviation;

	BK1080_ReadRegisters(0x07, Values, 8);

	Deviation = (Values[0] << 4) | ((Values[1] >> 4) & 0xF);

	// AFC railed
	if (Values[6] & 0x10U) {
		return false;
	}

	// SNR < 2
	if ((Values[1] & 0xF) < 2) {
		return false;
	}

	if (Deviation >= 280 && Deviation < 3816) {
		return false;
	}

	return true;
}

