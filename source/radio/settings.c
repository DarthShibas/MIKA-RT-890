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
#include "driver/key.h"
#include "driver/pins.h"
#include "driver/serial-flash.h"
#include "helper/dtmf.h"
#include "misc.h"
#include "radio/channels.h"
#include "radio/scheduler.h"
#include "radio/settings.h"
#include "task/keyaction.h"
#include "task/scanner.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/theme.h"
#include "ui/vfo.h"

Calibration_t gCalibration;
char gDeviceName[16];
gSettings_t gSettings;
char WelcomeString[32];
uint32_t gFrequencyStep = 25;
gExtendedSettings_t gExtendedSettings;

static void RestoreCalibration(void)
{
	SFLASH_Read(gFlashBuffer, 0x3C0000, 0x1000);
	SFLASH_Update(gFlashBuffer, 0x3BF000, 0x1000);
}

void SETTINGS_BackupCalibration(void)
{
	SFLASH_Read(gFlashBuffer, 0x3BF000, 0x1000);
	SFLASH_Update(gFlashBuffer, 0x3C0000, 0x1000);
}

void SETTINGS_LoadCalibration(void)
{
	// EXIT and the upper side key while switching on: the copy of the calibration
	if (!gpio_input_data_bit_read(GPIOF, BOARD_GPIOF_KEY_SIDE1) && KEY_GetButton() == KEY_EXIT) {
		RestoreCalibration();
	}

	SFLASH_Read(&gCalibration, 0x3BF000, 0x20);
	if (gCalibration._0x00 != 0x9A) {
		SFLASH_Read(&gCalibration, 0x3C0000, 0x20);
		if (gCalibration._0x00 == 0x9A) {
			RestoreCalibration();
		} else {
			// Nothing to work with. Both lights on, and only the update mode is left
			gpio_bits_set(GPIOA, BOARD_GPIOA_LED_RED);
			gpio_bits_set(GPIOA, BOARD_GPIOA_LED_GREEN);
			while (1) {
			}
		}
	}
}

// Once, with V3.0: the buttons and settings all MIKA and KITSUNE radios share. The squelch, the theme, the lists and the VFOs stay
static void ShareSettings(void)
{
	gExtendedSettings.Shared = 1;
	gExtendedSettings.ScanResume = 1;
	gExtendedSettings.MicGainLevel = 19;
	gExtendedSettings.Standby = 2;
	gSettings.TimeoutTimer = 14;	// 3 minutes
	gSettings.DisplayTimer = 4;	// 30 seconds
	gSettings.LockTimer = 0;
	gSettings.KeyBeep = 1;
	gSettings.VoicePrompt = 0;
	gSettings.RogerBeep = 0;
	gSettings.TailTone = 1;
	gSettings.SaveMode = 1;
	gSettings.NoaaAlarm = 0;
	gSettings.RepeaterMode = 0;
	gSettings.DualDisplay = 1;
	gSettings.DualStandby = 1;
	gSettings.Lock = 0;
	gSettings.Vox = 0;
	SetDefaultKeyShortcuts();	// saves everything
}

// The first start of MIKA: nothing that another firmware left behind decides how it works.
// Channels, VFO frequencies, contacts, band permissions and calibration stay
static void FirstStart(void)
{
	memset(&gExtendedSettings, 0, sizeof(gExtendedSettings));
	gExtendedSettings.OldAll = 1;
	gExtendedSettings.AmFixEnabled = 1;
	gExtendedSettings.SqRSSIBase = 0x5E;
	gExtendedSettings.SqNoiseBase = 0x44;
	gExtendedSettings.SqGlitchBase = 0x11;
	gExtendedSettings.SqMode = 3;
	gExtendedSettings.ScanDelay = 35;
	gExtendedSettings.Magic = MIKA_MAGIC;

	if (gSettings.Squelch == 0) {
		gSettings.Squelch = 3;
	}
	gSettings.StartupRingTone = 1;
	gSettings.DisplayLogo = 1;
	gSettings.DisplayLabel = 1;
	gSettings.DisplayVoltage = 1;
	gSettings.TxPriority = 0;
	gSettings.Zoned = 0;
	gSettings._0x3C = 0;
}

static uint8_t Within(uint8_t Value, uint8_t Max, uint8_t Otherwise)
{
	return Value > Max ? Otherwise : Value;
}

// Everything that picks a line from a table, whoever wrote it: a damaged or foreign value must not lead anywhere else
static void Tidy(void)
{
	uint8_t i;

	gSettings.Squelch = Within(gSettings.Squelch, 9, 3);
	gSettings.VoxLevel = Within(gSettings.VoxLevel, 9, 5);
	gSettings.VoxDelay = Within(gSettings.VoxDelay, 9, 5);
	gSettings.FrequencyStep = Within(gSettings.FrequencyStep, 14, 6);
	gSettings.DisplayTimer = Within(gSettings.DisplayTimer, 42, 0);
	gSettings.LockTimer = Within(gSettings.LockTimer, 42, 0);
	gSettings.TimeoutTimer = Within(gSettings.TimeoutTimer, 42, 14);
	gSettings.RepeaterMode = Within(gSettings.RepeaterMode, 2, 0);
	if (gSettings.FmFrequency < 640 || gSettings.FmFrequency > 1080) {
		gSettings.FmFrequency = 1000;
	}
	for (i = 0; i < 2; i++) {
		if (gSettings.VfoChNo[i] > 998) {
			gSettings.VfoChNo[i] = 0;
		}
	}
	for (i = 0; i < 4; i++) {
		gSettings.Actions[i] = Within(gSettings.Actions[i], ACTIONS_COUNT - 1, ACTION_NONE);
	}
	for (i = 0; i < sizeof(gExtendedSettings.KeyShortcut); i++) {
		gExtendedSettings.KeyShortcut[i] = Within(gExtendedSettings.KeyShortcut[i], ACTIONS_COUNT - 1, ACTION_NONE);
	}
	gExtendedSettings.Theme = Within(gExtendedSettings.Theme, THEME_COUNT - 1, THEME_DEFAULT);
	gExtendedSettings.Standby = Within(gExtendedSettings.Standby, 4, 2);
	gExtendedSettings.ScanDelay = Within(gExtendedSettings.ScanDelay, 61, 35);
	gExtendedSettings.MicGainLevel = Within(gExtendedSettings.MicGainLevel, 31, 19);
	if (gExtendedSettings.ScanResume == 0) {
		gExtendedSettings.ScanResume = 1;
	}

	gDTMF_Settings.Delay = Within(gDTMF_Settings.Delay, 20, 3);
	gDTMF_Settings.Interval = Within(gDTMF_Settings.Interval, 17, 5);
	gDTMF_Settings.Mode = Within(gDTMF_Settings.Mode, 3, 0);
	gDTMF_Settings.Select = Within(gDTMF_Settings.Select, 15, 0);
}

void SETTINGS_LoadSettings(void)
{
	SFLASH_Read(WelcomeString, 0x3C1000, sizeof(WelcomeString));
	SFLASH_Read(gDeviceName, 0x3C1020, sizeof(gDeviceName));
	SFLASH_Read(&gSettings, ADDRESS_SETTINGS, sizeof(gSettings));
	SFLASH_Read(&gDTMF_Settings, 0x3C9D20, sizeof(gDTMF_Settings));
	SFLASH_Read(&gDTMF_Contacts, 0x3C9D30, sizeof(gDTMF_Contacts));
	SFLASH_Read(&gExtendedSettings, ADDRESS_EXTENDED, sizeof(gExtendedSettings));
	if (gExtendedSettings.Magic != MIKA_MAGIC) {
		SFLASH_Read(&gExtendedSettings, ADDRESS_EXTENDED_OLD, sizeof(gExtendedSettings));
		if (gExtendedSettings.Magic != MIKA_MAGIC) {
			FirstStart();
		} else {
			// Sunset, Amber, Green, Halloween, Shiba Inu, Christmas, Neon, Arctic, Night Red
			static const uint8_t NewTheme[9] = {
				THEME_SUNSET, THEME_AUTUMN, THEME_SPRING, THEME_HALLOWEEN, THEME_SHIBA, THEME_HOLIDAYS, THEME_NEON,
				THEME_WINTER, THEME_RED,
			};

			gExtendedSettings.Theme = gExtendedSettings.Theme < 9 ? NewTheme[gExtendedSettings.Theme] : THEME_DEFAULT;
			gExtendedSettings.Shared = 0;
		}
	}
	if (!gExtendedSettings.Shared) {
		ShareSettings();
	}
	if (gSettings.Zoned != 3) {
		gSettings.Zoned = 3;
		gSettings.Zone[0] = gSettings.Zone[1] = gExtendedSettings.OldAll ? 0 : gExtendedSettings.OldZone + 1;
		if (gExtendedSettings.KeyShortcut[10] == ACTION_TX_FREQ) {	// unless it had been given something else
			gExtendedSettings.KeyShortcut[10] = ACTION_ZONES;
		}
		SETTINGS_SaveGlobals();
	}
	Tidy();

	gFrequencyStep = FREQUENCY_GetStep(gSettings.FrequencyStep);

	UI_SetColors();

	gSettings.bEnableDisplay = 1;
}

static bool bPending;

void SETTINGS_SaveGlobals(void)
{
	bPending = false;
	SFLASH_Update(&gSettings, ADDRESS_SETTINGS, sizeof(gSettings));
	SFLASH_Update(&gExtendedSettings, ADDRESS_EXTENDED, sizeof(gExtendedSettings));
}

// For what changes with every key press: once, when the keys rest
void SETTINGS_SaveLater(void)
{
	bPending = true;
	gSaveTimer = 1500;
}

void Task_SaveSettings(void)
{
	if (gSaveTimer == 0 && gRadioMode != RADIO_MODE_TX) {
		CHANNELS_FlushVfo();
		if (bPending) {
			SETTINGS_SaveGlobals();
		}
	}
}

void SETTINGS_SaveState(void)
{
	gScannerMode = false;
	gpio_bits_reset(GPIOA, BOARD_GPIOA_LED_GREEN);
	SCANNER_Countdown = 0;
	if (WORKMODE(gSettings.CurrentVfo)) {
		SETTINGS_SaveGlobals();
	} else {
		CHANNELS_SaveChannel(gSettings.CurrentVfo ? 1000 : 999, &gVfoState[gSettings.CurrentVfo]);
	}
	UI_DrawScan();
	if (gScreenMode == SCREEN_MAIN && gFM_Mode < FM_MODE_PLAY) {
		UI_DrawVfo(gSettings.CurrentVfo);	// without the word SCAN
	}
}

void SETTINGS_SaveDTMF(void)
{
	SFLASH_Update(&gDTMF_Settings, 0x3C9D20, sizeof(gDTMF_Settings));
}

// Settings as on the first start. Without bAll the channels, band permissions and what the VFOs show stay
void SETTINGS_FactoryReset(bool bAll)
{
	const gSettings_t Old = gSettings;
	uint8_t i;

	memset(&gSettings, 0, sizeof(gSettings));
	if (bAll) {
		for (i = 0; i < 10; i++) {
			SFLASH_Erase((ADDRESS_SETTINGS >> 12) + i);
		}
		memset(WelcomeString, ' ', sizeof(WelcomeString));
		SFLASH_Update(WelcomeString, 0x3C1000, sizeof(WelcomeString));
		memcpy(gDeviceName, "MIKA            ", sizeof(gDeviceName));
		SETTINGS_SaveDeviceName();
		memset(gDTMF_Contacts, 0, sizeof(gDTMF_Contacts));
		SFLASH_Update(gDTMF_Contacts, 0x3C9D30, sizeof(gDTMF_Contacts));
		// Transmitting is allowed on 136 to 174 and 400 to 480 MHz
		memset(gSettings.BandInfo + 2, 0xFF, sizeof(gSettings.BandInfo) - 2);
	} else {
		memcpy(gSettings.BandInfo, Old.BandInfo, sizeof(Old.BandInfo));
		memcpy(gSettings.VfoChNo, Old.VfoChNo, sizeof(Old.VfoChNo));
		gSettings.WorkMode = Old.WorkMode;
		gSettings.WorkModeB = Old.WorkModeB;
		gSettings.CurrentVfo = Old.CurrentVfo;
	}
	gDTMF_Settings = (DTMF_Settings_t){ .Delay = 5, .Interval = 7, .EncodeGain = 0x40, .DecodeThreshold = 0x18 };
	SETTINGS_SaveDTMF();
	gSettings.bEnableDisplay = 1;
	gSettings.SaveMode = 1;
	gSettings.TailTone = 1;
	gSettings.FrequencyStep = 3;	// 5 kHz
	gSettings.VoxLevel = 5;
	gSettings.VoxDelay = 5;
	gSettings.ToneFrequency = 1750;
	gSettings.FmFrequency = 1000;
	FirstStart();
}

void SETTINGS_SaveDeviceName(void)
{
	SFLASH_Update(gDeviceName, 0x3C1020, sizeof(gDeviceName));
}

bool SETTINGS_ReadLists(uint16_t Offset, void *pBuffer, uint16_t Size)
{
	uint16_t Magic;

	SFLASH_Read(&Magic, ADDRESS_LISTS, sizeof(Magic));
	SFLASH_Read(pBuffer, ADDRESS_LISTS + Offset, Size);

	return Magic == MIKA_MAGIC;
}

void SETTINGS_WriteLists(uint16_t Offset, const void *pBuffer, uint16_t Size)
{
	uint16_t Magic;

	SFLASH_Read(&Magic, ADDRESS_LISTS, sizeof(Magic));
	if (Magic != MIKA_MAGIC) {
		Magic = MIKA_MAGIC;
		SFLASH_Erase(ADDRESS_LISTS >> 12);
		SFLASH_Write(&Magic, ADDRESS_LISTS, sizeof(Magic));
	}
	SFLASH_Update(pBuffer, ADDRESS_LISTS + Offset, Size);
}

void SETTINGS_GetZoneName(uint8_t Zone, char *pName)
{
	uint8_t i;

	if (Zone && SETTINGS_ReadLists(LISTS_ZONES + (Zone * 10) - 10, pName, 10) && pName[0] > ' ' && pName[0] <= '~') {
		for (i = 0; i < 10; i++) {
			if (pName[i] < ' ' || pName[i] > '~') {
				pName[i] = ' ';
			}
		}
		return;
	}
	memcpy(pName, Zone ? "Zone      " : "All       ", 10);
	if (Zone) {
		pName[5] = '0' + Zone;
	}
}
