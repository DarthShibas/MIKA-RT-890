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

#include "app/css.h"
#include <string.h>
#include "app/menu.h"
#include "app/radio.h"
#include "app/t9.h"
#include "driver/audio.h"
#include "driver/beep.h"
#include "driver/bk4819.h"
#include "driver/key.h"
#include "driver/speaker.h"
#include "helper/dtmf.h"
#include "helper/helper.h"
#include "helper/inputbox.h"
#include "misc.h"
#include "radio/hardware.h"
#include "radio/scheduler.h"
#include "radio/settings.h"
#include "task/cursor.h"
#include "task/keyaction.h"
#include "task/sidekeys.h"
#include "ui/dialog.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/main.h"
#include "ui/menu.h"
#include "ui/theme.h"
#include "ui/version.h"

static const char Menu[][14] = {
	"SQL Level     ",
	"VFO Step      ",
	"Modulation    ",
	"Bandwidth     ",
	"TX Power      ",
	"Repeater Mode ",
	"CTCSS/DCS     ",
	"RX CTCSS/DCS  ",
	"TX CTCSS/DCS  ",
	"DCS Mute Code ",
	"DCS Encrypt   ",
	"Scrambler     ",
	"CH Name       ",
	"Save CH       ",
	"Delete CH     ",
	"Mic Gain      ",
	"Dual Display  ",
	"TX Priority   ",
	"TX Tail Tone  ",
	"Roger Beep    ",
	"TOT           ",
	"PTT Busy Lock ",
	"VOX Level     ",
	"VOX Delay     ",
	"RX Save Mode  ",
	"Scan Direction",
	"Scan Delay    ",
	"Scan Resume   ",
	"Scan Blink    ",
	"Squelch Mode  ",
	"Squelch RSSI  ",
	"Squelch Noise ",
	"Squelch Glitch",
	"DTMF Delay    ",
	"DTMF Interval ",
	"DTMF Mode     ",
	"DTMF Select   ",
	"DTMF Display  ",
	"Personal ID   ",
	"FM Standby    ",
	"NOAA Monitor  ",
	"Color Theme   ",
	"Screen Timer  ",
	"Key Lock Timer",
	"Startup Logo  ",
	"Startup Volt. ",
	"Startup Tone  ",
	"Startup Text  ",
	"Voice Prompt  ",
	"Key Beep      ",
	"Side 1 Long   ",
	"Side 1 Short  ",
	"Side 2 Long   ",
	"Side 2 Short  ",
	"Key 0 Long    ",
	"Key 1 Long    ",
	"Key 2 Long    ",
	"Key 3 Long    ",
	"Key 4 Long    ",
	"Key 5 Long    ",
	"Key 6 Long    ",
	"Key 7 Long    ",
	"Key 8 Long    ",
	"Key 9 Long    ",
	"Key * Long    ",
	"Key # Long    ",
	"Key Menu Long ",
	"Key Exit Long ",
	"Reset Keys    ",
	"Reset         ",
	"Version       ",
	"CH In List 1  ",
	"CH In List 2  ",
	"CH In List 3  ",
	"CH In List 4  ",
	"CH In List 5  ",
	"CH In List 6  ",
	"CH In List 7  ",
	"CH In List 8  ",
	"Scan List     ",
	"List Name     ",
	"Scan This CH  ",
	"Standby Screen",
	"Low Power VHF ",
	"Low Power UHF ",
};

static const ChannelInfo_t EmptyChannel = {
	.RX = { .Frequency = 0xFFFFFFFF, .Code = 0xFFF, .CodeType = 15, },
	.TX = { .Frequency = 0xFFFFFFFF, .Code = 0xFFF, .CodeType = 15, },
	.Golay = 0xFFFFFF,

	.Unknown0 = 15,
	.bIs24Bit = 1,
	.bMuteEnabled = 1,
	.Encrypt = 3,

	.Available = 1,
	.gModulationType = 2,
	.BCL = BUSY_LOCK_INVALID,
	.ScanAdd = 1,
	.bIsLowPower = 1,
	.bIsNarrow = 1,

	._0x11 = 0xFF,
	.Scramble = 0xFF,
	.IsInscanList = 0xFF,
	._0x14 = 0xFF,
	._0x15 = 0xFF,
	.Name = "          ",
};

static uint16_t gSettingMaxValues;
static uint16_t gSettingCurrentValue;
static uint8_t gSettingCodeType;
static uint16_t gSettingCode;
static uint8_t EditSize;
static bool bSure;	// "Erase all?" is on the screen

uint32_t gSettingGolay;

uint8_t gMenuIndex;
uint8_t gSettingIndex;
uint8_t gSettingsCount = sizeof(Menu) / sizeof(Menu[0]);

static void DrawMenu(uint8_t Index)
{
	uint8_t i;

	for (i = 0; i < 3; i++) {
		const uint8_t Entry = (Index + gSettingsCount - 1 + i) % gSettingsCount;
		const uint8_t Y = 72 - (i * 24);

		gColorForeground = i == 1 ? COLOR_YELLOW : gAccent;
		Int2Ascii(Entry + 1, 2);
		UI_DrawString(140, Y, gShortString, 2);
		gColorForeground = COLOR_FOREGROUND;
		UI_DrawString(24, Y, Menu[Entry], 14);
	}
}

static void EnableTextEditor(void)
{
	gCursorCountdown = 500;
	gCursorEnabled = true;
	gCursorBlink = true;
	gCursorPosition = 0;
	if (gMenuIndex == MENU_PERSONAL_ID) {
		gCursorPosition = 16;
	}
	if (gMenuIndex == MENU_CH_NAME || gMenuIndex == MENU_LIST_NAME) {
		gCursorPosition = 10;
	}
	UI_DrawCursor(gCursorPosition, true);
}

static void DrawSettingName(uint8_t Index)
{
	gColorForeground = COLOR_INK;
	UI_DrawString(8, 74, Menu[Index], 14);
	gColorForeground = COLOR_YELLOW;
	Int2Ascii((Index + 1), 2);
	UI_DrawString(140, 74, gShortString, 2);
	gColorForeground = COLOR_FOREGROUND;
}

static void DrawNewSetting(void)
{
	uint8_t Index;
	uint8_t i;

	Index = 0;
	for (i = 0; i < 2; i++) {
		Index = (Index * 10) + gInputBox[i];
	}
	gInputBoxWriteIndex = 0;
	INPUTBOX_Pad(0, 10);
	UI_DrawSettingArrow(0);
	if (Index && Index <= gSettingsCount) {
		gMenuIndex = Index - 1;
		MENU_Redraw(false);
	}
}

static void MENU_Digit(uint8_t Digit)
{
	if (gInputBoxWriteIndex == 0) {
		INPUTBOX_Pad(0, '-');
	}
	gInputBox[gInputBoxWriteIndex++] = (char)Digit;
	gInputBoxWriteIndex %= 2U;
	UI_DrawMenuPosition(gInputBox);

	if (gInputBoxWriteIndex == 0) {
		DrawNewSetting();
	}
}

static void DrawCss(uint8_t CodeType, uint16_t Code)
{
	switch (CodeType) {
	case CODE_TYPE_CTCSS:
		Int2Ascii(Code, 4);
		gShortString[4] = gShortString[3];
		gShortString[3] = '.';
		UI_DrawString(24, 48, gShortString, 5);
		break;

	case CODE_TYPE_DCS_N:
	case CODE_TYPE_DCS_I:
		Int2Ascii(CSS_ConvertCode(Code), 3);
		gShortString[3] = gShortString[2];
		gShortString[2] = gShortString[1];
		gShortString[1] = gShortString[0];
		gShortString[0] = 'D';
		if (gSettingCodeType == CODE_TYPE_DCS_N) {
			gShortString[4] = 'N';
		} else {
			gShortString[4] = 'I';
		}
		UI_DrawString(24, 48, gShortString, 5);
		break;

	case CODE_TYPE_OFF:
		UI_DrawString(24, 48, "Off  ", 5);
		break;
	}
}

static void CSS_KeyHandler(KEY_t Key)
{
	if (Key == KEY_STAR) {
		gSettingCurrentValue = 0;
		if (gSettingCodeType == CODE_TYPE_OFF) {
			gSettingCodeType = CODE_TYPE_CTCSS;
			gSettingCode = 0x29E;
		} else if (gSettingCodeType == CODE_TYPE_DCS_I) {
			gSettingCodeType = CODE_TYPE_OFF;
			gSettingCode = 0xFFF;
		} else {
			gSettingCodeType++;
			gSettingCode = DCS_GetOption(0);
		}
		MENU_SetMaxCssValues();
		DrawCss(gSettingCodeType, gSettingCode);
	}
}

static void DrawEditChannel(void)
{
	uint16_t Channel;
	uint8_t i;

	Channel = 0;
	for (i = 0; i < 3; i++) {
		Channel = (Channel * 10) + gInputBox[i];
	}
	gInputBoxWriteIndex = 0;
	INPUTBOX_Pad(0, 10);
	UI_DrawString(132, 48, "   ", 3);
	if (Channel && Channel < 1000) {
		gSettingCurrentValue = Channel - 1;
		UI_DrawChannelName(gSettingCurrentValue);
	}
}

static void CHANNEL_KeyHandler(KEY_t Key)
{
	if (Key != KEY_STAR && Key != KEY_HASH) {
		if (gInputBoxWriteIndex == 0) {
			INPUTBOX_Pad(0, '-');
		}
		gInputBox[gInputBoxWriteIndex++] = (char)Key;
		gInputBoxWriteIndex %= 3;
		UI_DrawChannelNumber(gInputBox);
		if (gInputBoxWriteIndex == 0) {
			DrawEditChannel();
		}
	}
}

static void MUTE_KeyHandler(uint8_t Key)
{
	if (Key < 10) {
		if (gInputBoxWriteIndex == 0) {
			INPUTBOX_Pad(0, '-');
		}
		gInputBox[gInputBoxWriteIndex] = Key + 0x30;
		gInputBoxWriteIndex = (gInputBoxWriteIndex + 1) % 8;
		UI_DrawString(24, 24, gInputBox, 8);
		if (gInputBoxWriteIndex == 0) {
			UI_DrawGolay();
		}
	}
}

//

void MENU_SetMaxCssValues(void)
{
	uint8_t i;

	gSettingMaxValues = gSettingCodeType == CODE_TYPE_OFF ? 0 : gSettingCodeType == CODE_TYPE_CTCSS ? 50 : 105;

	// UP and DOWN go on from the code that is set
	gSettingCurrentValue = 0;
	for (i = 0; i < gSettingMaxValues; i++) {
		if (gSettingCode == (gSettingCodeType == CODE_TYPE_CTCSS ? CTCSS_GetOption(i) : DCS_GetOption(i))) {
			gSettingCurrentValue = i;
			break;
		}
	}
}

// A new channel outside the US amateur bands is receive only: like in the CPS its transmit frequency is one that is refused
static void SaveAsChannel(uint16_t Channel)
{
	ChannelInfo_t Info = gVfoState[gSettings.CurrentVfo];
	const uint16_t MHz = Info.TX.Frequency / 100000;

	if (!((MHz >= 144 && MHz < 148) || (MHz >= 222 && MHz < 225) || (MHz >= 420 && MHz < 450))) {
		Info.TX.Frequency = 1000000;
	}
	CHANNELS_SaveChannel(Channel, &Info);
}

void MENU_AcceptSetting(void)
{
	uint16_t Channel;
	uint8_t i;

	switch (gMenuIndex) {
	case MENU_STARTUP_LOGO:
		gSettings.DisplayLogo = gSettingIndex;
		SETTINGS_SaveGlobals();
		break;

	case MENU_VOLTAGE:
		gSettings.DisplayVoltage = gSettingIndex;
		SETTINGS_SaveGlobals();
		break;

	case MENU_RINGTONE:
		gSettings.StartupRingTone = gSettingIndex;
		SETTINGS_SaveGlobals();
		break;

	case MENU_PROMPT_TEXT:
		gSettings.DisplayLabel = gSettingIndex;
		SETTINGS_SaveGlobals();
		break;

	case MENU_VOICE_PROMPT:
		gSettings.VoicePrompt = gSettingIndex;
		if (!gSettings.VoicePrompt) {
			SPEAKER_TurnOff(SPEAKER_OWNER_VOICE);
		}
		SETTINGS_SaveGlobals();
		break;

	case MENU_KEY_BEEP:
		gSettings.KeyBeep = gSettingIndex;
		if (!gSettings.KeyBeep) {
			SPEAKER_TurnOff(SPEAKER_OWNER_SYSTEM);
		}
		SETTINGS_SaveGlobals();
		break;

	case MENU_LOW_VHF:
	case MENU_LOW_UHF:
		gExtendedSettings.LowPower[gMenuIndex - MENU_LOW_VHF] = 10 + (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		SETTINGS_SaveGlobals();
		break;

	case MENU_STANDBY:
		gExtendedSettings.Standby = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		SETTINGS_SaveGlobals();
		break;

	case MENU_ROGER_BEEP:
		gSettings.RogerBeep = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		UI_DrawRoger();
		SETTINGS_SaveGlobals();
		break;

	case MENU_DUAL_DISPLAY:
		gSettings.DualDisplay = gSettingIndex;
		SETTINGS_SaveGlobals();
		break;

	case MENU_TX_PRIORITY:
		gSettings.TxPriority = gSettingIndex;
		SETTINGS_SaveGlobals();
		break;

	case MENU_SAVE_MODE:
		gSettings.SaveMode = gSettingIndex;
		SETTINGS_SaveGlobals();
		break;

	case MENU_FREQ_STEP:
		gSettings.FrequencyStep = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		gFrequencyStep = FREQUENCY_GetStep(gSettings.FrequencyStep);
		SETTINGS_SaveGlobals();
		break;

	case MENU_SQ_LEVEL:
		gSettings.Squelch = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		SETTINGS_SaveGlobals();
		break;

	case MENU_LED_TIMER:
		gSettings.DisplayTimer = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		SETTINGS_SaveGlobals();
		break;

	case MENU_LOCK_TIMER:
		gSettings.LockTimer = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		SETTINGS_SaveGlobals();
		break;

	case MENU_TOT:
		gSettings.TimeoutTimer = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		SETTINGS_SaveGlobals();
		break;

	case MENU_VOX_LEVEL:
		gSettings.VoxLevel = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		SETTINGS_SaveGlobals();
		break;

	case MENU_VOX_DELAY:
		gSettings.VoxDelay = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		SETTINGS_SaveGlobals();
		break;
	case MENU_NOAA_MONITOR:
		gSettings.NoaaAlarm = gSettingIndex;
		SETTINGS_SaveGlobals();
		break;
	case MENU_FM_STANDBY:
		gSettings.FmStandby = gSettingIndex;
		SETTINGS_SaveGlobals();
		break;
	case MENU_TAIL_TONE:
		gSettings.TailTone = gSettingIndex;
		SETTINGS_SaveGlobals();
		break;

	case MENU_SCAN_DIR:
		gSettings.ScanDirection = gSettingIndex;
		SETTINGS_SaveGlobals();
		break;

	case MENU_PERSONAL_ID:
		for (i = 0; i < 16; i++) {
			gDeviceName[i] = gBigString[i];
		}
		SETTINGS_SaveDeviceName();
		break;

	case MENU_REPEATER_MODE:
		gSettings.RepeaterMode = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		UI_DrawRepeaterMode();
		SETTINGS_SaveGlobals();
		break;

	case MENU_SCAN_DELAY:
		gExtendedSettings.ScanDelay = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		SETTINGS_SaveGlobals();
		break;

	case MENU_SCAN_RESUME:
		gExtendedSettings.ScanResume = ((gSettingCurrentValue + gSettingIndex) % gSettingMaxValues) + 1;
		SETTINGS_SaveGlobals();
		break;

	case MENU_SCAN_BLINK:
		gExtendedSettings.ScanBlink = gSettingIndex;
		SETTINGS_SaveGlobals();
		break;

	case MENU_CTCSS_DCS:
		gVfoState[gSettings.CurrentVfo].TX.CodeType = gSettingCodeType;
		gVfoState[gSettings.CurrentVfo].TX.Code = gSettingCode;
		gVfoState[gSettings.CurrentVfo].RX.CodeType = gSettingCodeType;
		gVfoState[gSettings.CurrentVfo].RX.Code = gSettingCode;
		CHANNELS_SaveVfo();
		break;

	case MENU_RX_CTCSS_DCS:
		gVfoState[gSettings.CurrentVfo].RX.CodeType = gSettingCodeType;
		gVfoState[gSettings.CurrentVfo].RX.Code = gSettingCode;
		CHANNELS_SaveVfo();
		break;

	case MENU_TX_CTCSS_DCS:
		gVfoState[gSettings.CurrentVfo].TX.CodeType = gSettingCodeType;
		gVfoState[gSettings.CurrentVfo].TX.Code = gSettingCode;
		CHANNELS_SaveVfo();
		break;

	case MENU_TX_POWER:
		gVfoState[gSettings.CurrentVfo].bIsLowPower = gSettingIndex;
		CHANNELS_SaveVfo();
		break;

	case MENU_MIC_GAIN:
		gExtendedSettings.MicGainLevel = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		SETTINGS_SaveGlobals();
		BK4819_SetMicSensitivityTuning();
		break;

	case MENU_SQUELCH_MODE:
		gExtendedSettings.SqMode = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		SETTINGS_SaveGlobals();
		BK4819_SetSquelchMode();
		break;

	case MENU_SQUELCH_RSSI:
	case MENU_SQUELCH_NOISE:
	case MENU_SQUELCH_GLITCH:
		if (gMenuIndex == MENU_SQUELCH_RSSI) {
			gExtendedSettings.SqRSSIBase = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		} else if (gMenuIndex == MENU_SQUELCH_NOISE) {
			gExtendedSettings.SqNoiseBase = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		} else {
			gExtendedSettings.SqGlitchBase = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		}
		SETTINGS_SaveGlobals();
		BK4819_SetSquelchGlitch();
		BK4819_SetSquelchNoise(gMainVfo->bIsNarrow);
		BK4819_SetSquelchRSSI();
		break;

	case MENU_MODULATION:
		gVfoState[gSettings.CurrentVfo].gModulationType = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		CHANNELS_SaveVfo();
		break;

	case MENU_BAND_WIDTH:
		gVfoState[gSettings.CurrentVfo].bIsNarrow = gSettingIndex;
		CHANNELS_SaveVfo();
		break;

	case MENU_LIST_TO_SCAN:
		gExtendedSettings.ScanAll = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues == 8;
		if (!gExtendedSettings.ScanAll) {
			gExtendedSettings.CurrentScanList = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		}
		SETTINGS_SaveGlobals();
		break;

	case MENU_SCANLIST_1:
	case MENU_SCANLIST_2:
	case MENU_SCANLIST_3:
	case MENU_SCANLIST_4:
	case MENU_SCANLIST_5:
	case MENU_SCANLIST_6:
	case MENU_SCANLIST_7:
	case MENU_SCANLIST_8:
		gVfoState[gSettings.CurrentVfo].IsInscanList =
				(gVfoState[gSettings.CurrentVfo].IsInscanList & ~(1 << (gMenuIndex - MENU_SCANLIST_1)))	// cleaning the bit corresponding to the scanlist
				| (gSettingIndex << (gMenuIndex - MENU_SCANLIST_1));									// set the bit to 1 if gSettingIndex = "On"
		CHANNELS_SaveVfo();
		CHANNELS_CheckFreeChannels();
		break;

	case MENU_CH_SCAN:
		gVfoState[gSettings.CurrentVfo].ScanAdd = gSettingIndex;
		CHANNELS_SaveVfo();
		CHANNELS_CheckFreeChannels();
		break;

	case MENU_LIST_NAME:
		SETTINGS_WriteLists(LISTS_NAMES + (gExtendedSettings.CurrentScanList * 10), gBigString, 10);
		break;

	case MENU_BUSY_LOCK:
		gVfoState[gSettings.CurrentVfo].BCL = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		CHANNELS_SaveVfo();
		break;

	case MENU_SCRAMBLER:
		BEEP_Disable();
		gVfoState[gSettings.CurrentVfo].Scramble = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		CHANNELS_SaveVfo();
		break;

	case MENU_DCS_ENCRYPT:
		gVfoState[gSettings.CurrentVfo].Encrypt = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		CHANNELS_SaveVfo();
		break;

	case MENU_MUTE_CODE:
		if (gInputBoxWriteIndex) {
			gSettingGolay = 0;
			for (i = 0; i < 8; i++) {
				gSettingGolay = (gSettingGolay * 10) + (gInputBox[i] - '0');
			}
			if (gSettingGolay < 0x1000000) {
				return;
			}
			// Illegal code
			gSettingGolay &= 0xFFFFFF;
			Int2Ascii(gSettingGolay, 8);
			UI_DrawString(24, 24, gShortString, 8);
			return;
		}
		if (gSettingCurrentValue == 0) {
			gVfoState[gSettings.CurrentVfo].bMuteEnabled = 0;
			gVfoState[gSettings.CurrentVfo].bIs24Bit = 0;
		} else if (gSettingCurrentValue == 1) {
			gVfoState[gSettings.CurrentVfo].bMuteEnabled = 1;
			gVfoState[gSettings.CurrentVfo].bIs24Bit = 0;
		} else {
			gVfoState[gSettings.CurrentVfo].bMuteEnabled = 1;
			gVfoState[gSettings.CurrentVfo].bIs24Bit = 1;
		}
		gVfoState[gSettings.CurrentVfo].Golay = gSettingGolay;
		CHANNELS_SaveVfo();
		break;

	case MENU_CH_NAME:
		for (i = 0; i < 10; i++) {
			gVfoState[gSettings.CurrentVfo].Name[i] = gBigString[i];
		}
		CHANNELS_SaveVfo();
		break;

	case MENU_SAVE_CH:
		SaveAsChannel((gSettingCurrentValue + gSettingIndex) % gSettingMaxValues);
		CHANNELS_CheckFreeChannels();
		RADIO_Retune();
		break;

	case MENU_DELETE_CH:
		Channel = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		CHANNELS_SaveChannel(Channel, &EmptyChannel);
		CHANNELS_CheckFreeChannels();
		if (WORKMODE(0) || WORKMODE(1)) {
			if (WORKMODE(0) && gSettings.VfoChNo[0] == Channel) {
				gSettings.VfoChNo[0] = CHANNELS_GetChannelUp(Channel, 0);
			}
			if (WORKMODE(1) && gSettings.VfoChNo[1] == Channel) {
				gSettings.VfoChNo[1] = CHANNELS_GetChannelUp(Channel, 1);
			}
			SETTINGS_SaveGlobals();
		}
		if (WORKMODE(!gSettings.CurrentVfo)) {
			CHANNELS_LoadChannel(gSettings.VfoChNo[!gSettings.CurrentVfo], !gSettings.CurrentVfo);
		} else {
			CHANNELS_LoadChannel(gSettings.CurrentVfo ? 999 : 1000, !gSettings.CurrentVfo);
		}
		RADIO_Retune();
		break;

	case MENU_K1_LONG:
	case MENU_K1_SHORT:
	case MENU_K2_LONG:
	case MENU_K2_SHORT:
	case MENU_0_LONG:
	case MENU_1_LONG:
	case MENU_2_LONG:
	case MENU_3_LONG:
	case MENU_4_LONG:
	case MENU_5_LONG:
	case MENU_6_LONG:
	case MENU_7_LONG:
	case MENU_8_LONG:
	case MENU_9_LONG:
	case MENU_STAR_LONG:
	case MENU_HASH_LONG:
	case MENU_MENU_LONG:
	case MENU_EXIT_LONG:
		if (gMenuIndex >= MENU_0_LONG) {
			gExtendedSettings.KeyShortcut[gMenuIndex - MENU_0_LONG] = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		} else {
			gSettings.Actions[gMenuIndex - MENU_K1_LONG] = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		}
		SETTINGS_SaveGlobals();
		break;

	case MENU_DTMF_DELAY:
		gDTMF_Settings.Delay = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		SETTINGS_SaveDTMF();
		break;

	case MENU_DTMF_INTERVAL:
		gDTMF_Settings.Interval = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		SETTINGS_SaveDTMF();
		break;

	case MENU_DTMF_MODE:
		gDTMF_Settings.Mode = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		SETTINGS_SaveDTMF();
		break;

	case MENU_DTMF_SELECT:
		gDTMF_Settings.Select = (gSettingCurrentValue + gSettingIndex) % gSettingMaxValues;
		SETTINGS_SaveDTMF();
		break;

	case MENU_DTMF_DISPLAY:
		gDTMF_Settings.Display = gSettingIndex;
		SETTINGS_SaveDTMF();
		break;

	case MENU_DARK_MODE:
		gExtendedSettings.Theme = gTheme;
		SETTINGS_SaveGlobals();
		break;

	case MENU_INITIALIZE:
		i = (gSettingCurrentValue + gSettingIndex) % 3;
		if (i) {
			SETTINGS_FactoryReset(i == 2);
			HARDWARE_Reboot();
		}
		break;

	case MENU_KEYS_RESET:
		if (gSettingIndex == 1) {
			SetDefaultKeyShortcuts(true);
		}
		break;
	}

	UI_DrawSettingArrow(gSettingIndex);
}

void MENU_DrawSetting(void)
{
	uint8_t i;

	gScreenMode = SCREEN_SETTING;
	bSure = false;
	THEME_Layout(LAYOUT_SETTING);
	DISPLAY_Fill(0, 159, 0, 82, COLOR_BACKGROUND);
	gInputBoxWriteIndex = 0;
	DrawSettingName(gMenuIndex);
	gSettingIndex = 0;
	gSettingMaxValues = 2;

	switch (gMenuIndex) {
	case MENU_STARTUP_LOGO:
		gSettingIndex = gSettings.DisplayLogo;
		UI_DrawToggle();
		break;

	case MENU_VOLTAGE:
		gSettingIndex = gSettings.DisplayVoltage;
		UI_DrawToggle();
		break;

	case MENU_RINGTONE:
		gSettingIndex = gSettings.StartupRingTone;
		UI_DrawToggle();
		break;
	case MENU_PROMPT_TEXT:
		gSettingIndex = gSettings.DisplayLabel;
		UI_DrawToggle();
		break;

	case MENU_VOICE_PROMPT:
		gSettingIndex = gSettings.VoicePrompt;
		UI_DrawToggle();
		break;

	case MENU_KEY_BEEP:
		gSettingIndex = gSettings.KeyBeep;
		UI_DrawToggle();
		break;

	case MENU_LOW_VHF:
	case MENU_LOW_UHF:
		gSettingCurrentValue = gExtendedSettings.LowPower[gMenuIndex - MENU_LOW_VHF] - 10;
		gSettingMaxValues = 10;
		UI_DrawLevel(gSettingCurrentValue);
		break;

	case MENU_STANDBY:
		gSettingCurrentValue = gExtendedSettings.Standby;
		gSettingMaxValues = 5;
		UI_DrawStandby(gSettingCurrentValue);
		break;

	case MENU_ROGER_BEEP:
		gSettingCurrentValue = gSettings.RogerBeep;
		gSettingMaxValues = 4;
		UI_DrawSettingRoger(gSettingCurrentValue);
		break;

	case MENU_DUAL_DISPLAY:
		gSettingIndex = gSettings.DualDisplay;
		UI_DrawToggle();
		break;

	case MENU_TX_PRIORITY:
		gSettingIndex = gSettings.TxPriority;
		UI_DrawTxPriority();
		break;

	case MENU_SAVE_MODE:
		gSettingIndex = gSettings.SaveMode;
		UI_DrawToggle();
		break;

	case MENU_FREQ_STEP:
		gSettingCurrentValue = gSettings.FrequencyStep;
		gSettingMaxValues = 15;
		UI_DrawFrequencyStep(gSettingCurrentValue);
		break;

	case MENU_SQ_LEVEL:
		gSettingCurrentValue = gSettings.Squelch;
		gSettingMaxValues = 10;
		UI_DrawLevel(gSettingCurrentValue);
		break;

	case MENU_LED_TIMER:
		gSettingCurrentValue = gSettings.DisplayTimer;
		gSettingMaxValues = 43;
		UI_DrawTimer(gSettingCurrentValue);
		break;

	case MENU_LOCK_TIMER:
		gSettingCurrentValue = gSettings.LockTimer;
		gSettingMaxValues = 43;
		UI_DrawTimer(gSettingCurrentValue);
		break;

	case MENU_TOT:
		gSettingCurrentValue = gSettings.TimeoutTimer;
		gSettingMaxValues = 43;
		UI_DrawTimer(gSettingCurrentValue);
		break;

	case MENU_VOX_LEVEL:
		gSettingCurrentValue = gSettings.VoxLevel;
		gSettingMaxValues = 10;
		UI_DrawLevel(gSettingCurrentValue);
		break;

	case MENU_VOX_DELAY:
		gSettingCurrentValue = gSettings.VoxDelay;
		gSettingMaxValues = 10;
		UI_DrawLevel(gSettingCurrentValue);
		break;
	case MENU_NOAA_MONITOR:
		gSettingIndex = gSettings.NoaaAlarm;
		UI_DrawToggle();
		break;
	case MENU_FM_STANDBY:
		gSettingIndex = gSettings.FmStandby;
		UI_DrawToggle();
		break;
	case MENU_TAIL_TONE:
		gSettingIndex = gSettings.TailTone;
		UI_DrawToggle();
		break;

	case MENU_SCAN_DIR:
		gSettingIndex = gSettings.ScanDirection;
		UI_DrawScanDirection();
		break;

	case MENU_PERSONAL_ID:
		gSettingMaxValues = 1;
		T9State = 0;
		EditSize = 16;
		UI_DrawActivateBy();
		T9WritePos = 16;
		for (i = 0; i < EditSize; i++) {
			gBigString[i] = gDeviceName[i];
		}
		UI_DrawDeviceName(gBigString);
		EnableTextEditor();
		return;

	case MENU_REPEATER_MODE:
		gSettingCurrentValue = gSettings.RepeaterMode;
		gSettingMaxValues = 3;
		UI_DrawSettingRepeaterMode(gSettingCurrentValue);
		break;

	case MENU_SCAN_DELAY:
		gSettingCurrentValue = gExtendedSettings.ScanDelay;
		gSettingMaxValues = 62;
		UI_DrawSettingNumList(gSettingCurrentValue, gSettingMaxValues);
		break;

	case MENU_SCAN_RESUME:
		gSettingCurrentValue = gExtendedSettings.ScanResume - 1;
		gSettingMaxValues = 3;
		UI_DrawSettingScanResume(gSettingCurrentValue);
		break;
	
	case MENU_SCAN_BLINK:
		gSettingIndex = gExtendedSettings.ScanBlink;
		UI_DrawToggle();
		break;

	case MENU_CTCSS_DCS:
	case MENU_RX_CTCSS_DCS:
		gSettingCode = gVfoState[gSettings.CurrentVfo].RX.Code;
		gSettingCodeType = gVfoState[gSettings.CurrentVfo].RX.CodeType;
		MENU_SetMaxCssValues();
		UI_DrawSettingArrow(0);
		UI_DrawStringSwitchType();
		DrawCss(gSettingCodeType, gSettingCode);
		return;

	case MENU_TX_CTCSS_DCS:
		gSettingCode = gVfoState[gSettings.CurrentVfo].TX.Code;
		gSettingCodeType = gVfoState[gSettings.CurrentVfo].TX.CodeType;
		MENU_SetMaxCssValues();
		UI_DrawSettingArrow(0);
		UI_DrawStringSwitchType();
		DrawCss(gSettingCodeType, gSettingCode);
		return;

	case MENU_TX_POWER:
		gSettingIndex = gVfoState[gSettings.CurrentVfo].bIsLowPower;
		UI_DrawSettingTxPower();
		break;

	case MENU_MIC_GAIN:
		gSettingCurrentValue = gExtendedSettings.MicGainLevel;
		gSettingMaxValues = 32;
		UI_DrawSettingNumList(gSettingCurrentValue, gSettingMaxValues);
		break;

	case MENU_SQUELCH_MODE:
		gSettingCurrentValue = gExtendedSettings.SqMode;
		gSettingMaxValues = 4;
		UI_DrawSettingSquelchMode(gSettingCurrentValue);
		break;
	
	case MENU_SQUELCH_RSSI:
	case MENU_SQUELCH_NOISE:
	case MENU_SQUELCH_GLITCH:
		if (gMenuIndex == MENU_SQUELCH_RSSI) {
			gSettingCurrentValue = gExtendedSettings.SqRSSIBase;
		} else if (gMenuIndex == MENU_SQUELCH_NOISE) {
			gSettingCurrentValue = gExtendedSettings.SqNoiseBase;
		} else {
			gSettingCurrentValue = gExtendedSettings.SqGlitchBase;
		}
		gSettingMaxValues = 255;
		UI_DrawSettingNumList(gSettingCurrentValue, gSettingMaxValues);
		break;

	case MENU_MODULATION:
		gSettingCurrentValue = gVfoState[gSettings.CurrentVfo].gModulationType;
		gSettingMaxValues = 4;
		UI_DrawSettingModulation(gSettingCurrentValue);
		break;

	case MENU_BAND_WIDTH:
		gSettingIndex = gVfoState[gSettings.CurrentVfo].bIsNarrow;
		UI_DrawSettingBandwidth();
		break;

	case MENU_LIST_TO_SCAN:
		gSettingCurrentValue = gExtendedSettings.ScanAll ? 8 : gExtendedSettings.CurrentScanList;
		gSettingMaxValues = 9;
		UI_DrawSettingScanlist(gSettingCurrentValue);
		break;

	case MENU_SCANLIST_1:
	case MENU_SCANLIST_2:
	case MENU_SCANLIST_3:
	case MENU_SCANLIST_4:
	case MENU_SCANLIST_5:
	case MENU_SCANLIST_6:
	case MENU_SCANLIST_7:
	case MENU_SCANLIST_8:
		gSettingIndex = ((gVfoState[gSettings.CurrentVfo].IsInscanList >> (gMenuIndex - MENU_SCANLIST_1)) & 1);	// pick the bit corresponding to the scanlist
		UI_DrawToggle();
		SETTINGS_GetListName(gMenuIndex - MENU_SCANLIST_1, gBigString);
		gColorForeground = gAccent;
		UI_DrawString(72, 48, gBigString, 10);
		gColorForeground = COLOR_FOREGROUND;
		break;

	case MENU_BUSY_LOCK:
		gSettingCurrentValue = gVfoState[gSettings.CurrentVfo].BCL;
		gSettingMaxValues = 3;
		UI_DrawSettingBusyLock(gSettingCurrentValue);
		break;

	case MENU_SCRAMBLER:
		gSettingCurrentValue = gVfoState[gSettings.CurrentVfo].Scramble;
		gSettingMaxValues = 9;
		UI_DrawScrambler(gSettingCurrentValue);
		break;

	case MENU_DCS_ENCRYPT:
		gSettingCurrentValue = gVfoState[gSettings.CurrentVfo].Encrypt;
		gSettingMaxValues = 4;
		UI_DrawEncrypt(gSettingCurrentValue);
		break;

	case MENU_MUTE_CODE:
		gSettingMaxValues = 3;
		if (gVfoState[gSettings.CurrentVfo].bMuteEnabled) {
			gSettingCurrentValue = 1 + gVfoState[gSettings.CurrentVfo].bIs24Bit;
		} else {
			gSettingCurrentValue = 0;
		}
		gSettingGolay = gVfoState[gSettings.CurrentVfo].Golay;
		UI_DrawSettingArrow(0);
		UI_DrawMute(gSettingCurrentValue, gSettingGolay, true);
		return;

	case MENU_LIST_NAME:
	case MENU_CH_NAME:
		gSettingMaxValues = 1;
		UI_DrawActivateBy();
		T9State = 0;
		EditSize = 10;
		T9WritePos = 10;
		if (gMenuIndex == MENU_LIST_NAME) {
			SETTINGS_GetListName(gExtendedSettings.CurrentScanList, gBigString);
			gColorForeground = gAccent;
			gShortString[0] = '1' + gExtendedSettings.CurrentScanList;
			UI_DrawString(140, 48, gShortString, 1);
			gColorForeground = COLOR_FOREGROUND;
		} else {
			memcpy(gBigString, gVfoState[gSettings.CurrentVfo].Name, 10);
		}
		UI_DrawString(4, 48, gBigString, 10);
		EnableTextEditor();
		return;

	case MENU_SAVE_CH:
	case MENU_DELETE_CH:
		gSettingMaxValues = 999;
		gSettingCurrentValue = gSettings.VfoChNo[gSettings.CurrentVfo];
		UI_DrawChannelName(gSettingCurrentValue);
		break;

	case MENU_K1_LONG:
	case MENU_K1_SHORT:
	case MENU_K2_LONG:
	case MENU_K2_SHORT:
	case MENU_0_LONG:
	case MENU_1_LONG:
	case MENU_2_LONG:
	case MENU_3_LONG:
	case MENU_4_LONG:
	case MENU_5_LONG:
	case MENU_6_LONG:
	case MENU_7_LONG:
	case MENU_8_LONG:
	case MENU_9_LONG:
	case MENU_STAR_LONG:
	case MENU_HASH_LONG:
	case MENU_MENU_LONG:
	case MENU_EXIT_LONG:
		gSettingMaxValues = ACTIONS_COUNT;
		if (gMenuIndex >= MENU_0_LONG) {
			gSettingCurrentValue = gExtendedSettings.KeyShortcut[gMenuIndex - MENU_0_LONG] % ACTIONS_COUNT;
		} else {
			gSettingCurrentValue = gSettings.Actions[gMenuIndex - MENU_K1_LONG] % ACTIONS_COUNT;
		}
		UI_DrawActions(gSettingCurrentValue);
		break;

	case MENU_KEYS_RESET:
		UI_DrawToggle();
		break;

	case MENU_DTMF_DELAY:
		gSettingCurrentValue = gDTMF_Settings.Delay;
		gSettingMaxValues = 21;
		UI_DrawDtmfDelay(gSettingCurrentValue);
		break;

	case MENU_DTMF_INTERVAL:
		gSettingCurrentValue = gDTMF_Settings.Interval;
		gSettingMaxValues = 18;
		UI_DrawDtmfInterval(gSettingCurrentValue);
		break;

	case MENU_DTMF_MODE:
		gSettingCurrentValue = gDTMF_Settings.Mode;
		gSettingMaxValues = 4;
		UI_DrawDtmfMode(gSettingCurrentValue);
		break;

	case MENU_DTMF_SELECT:
		gSettingCurrentValue = gDTMF_Settings.Select;
		gSettingMaxValues = 16;
		UI_DrawDtmfSelect(gSettingCurrentValue);
		break;

	case MENU_DTMF_DISPLAY:
		gSettingIndex = gDTMF_Settings.Display;
		UI_DrawToggle();
		break;

	case MENU_DARK_MODE:
		gSettingCurrentValue = gTheme;
		gSettingMaxValues = THEME_COUNT;
		UI_DrawTheme(gSettingCurrentValue);
		break;

	case MENU_INITIALIZE:
		gSettingCurrentValue = 0;
		gSettingMaxValues = 3;
		UI_DrawSettingReset(0);
		break;

	case MENU_CH_SCAN:
		gSettingIndex = gVfoState[gSettings.CurrentVfo].ScanAdd;
		UI_DrawToggle();
		break;

	case MENU_VERSION:
		gSettingMaxValues = 0;
		UI_DrawVersion();
		return;
	}

	UI_DrawSettingArrow(gSettingIndex);
}

void MENU_Redraw(bool bClear)
{
	gCursorEnabled = false;
	gScreenMode = SCREEN_MENU;
	gSettingIndex = 0;
	gInputBoxWriteIndex = 0;
	(void)bClear;	// the colors of the rows are others now
	THEME_Layout(LAYOUT_MENU);
	DISPLAY_Fill(0, 159, 0, 82, COLOR_BACKGROUND);
	gColorForeground = COLOR_FOREGROUND;
	UI_DrawSettingArrow(0);
	DrawMenu(gMenuIndex);
	MENU_PlayAudio(gMenuIndex);
}

// Back to the main screen. A change that wasn't confirmed is dropped
void MENU_Close(void)
{
	if (gScreenMode == SCREEN_MENU) {
		gMenuIndex = (gMenuIndex + gSettingIndex) % gSettingsCount;
	} else {
		T9State = 0;
		gCursorEnabled = false;
		if (gTheme != gExtendedSettings.Theme) {
			UI_SetColors();
			DrawStatusBar();
		}
	}
	gScreenMode = SCREEN_MAIN;
	gInputBoxWriteIndex = 0;
	if (gRadioMode != RADIO_MODE_RX) {
		RADIO_Tune(gSettings.CurrentVfo);
	}
	UI_DrawMain(false);
}

void MENU_KeyHandler(uint8_t Key)
{
	switch (Key) {
	case KEY_0: case KEY_1: case KEY_2: case KEY_3:
	case KEY_4: case KEY_5: case KEY_6: case KEY_7:
	case KEY_8: case KEY_9:
		MENU_Digit(Key);
		BEEP_Play(740, 2, 100);
		break;

	case KEY_MENU:
		gMenuIndex = (gMenuIndex + gSettingIndex) % gSettingsCount;
		UI_DrawString(1, 112, "  ", 2);
		MENU_DrawSetting();
		BEEP_Play(740, 3, 80);
		break;

	case KEY_UP:
	case KEY_DOWN:
		UI_DrawString(1, 112, "  ", 2);
		MENU_Next(Key);
		MENU_PlayAudio((gMenuIndex + gSettingIndex) % gSettingsCount);
		BEEP_Play(740, 2, 100);
		break;

	case KEY_EXIT:
		MENU_Close();
		BEEP_Play(440, 4, 80);
		break;

	default:
		break;
	}
}

void MENU_Next(uint8_t Key)
{
	UI_DrawSettingArrow(0);
	if (Key == KEY_UP) {
		gMenuIndex = (gMenuIndex + gSettingsCount - 1) % gSettingsCount;
	} else {
		gMenuIndex = (gMenuIndex + 1) % gSettingsCount;
	}
	DrawMenu(gMenuIndex);
}

void MENU_SettingKeyHandler(uint8_t Key)
{
	switch (Key) {
	case KEY_MENU:
	case KEY_EXIT:
		if (T9State < 2) {	// not while a letter is being picked
			T9State = 0;
			if (Key == KEY_MENU && gMenuIndex == MENU_INITIALIZE && (gSettingCurrentValue + gSettingIndex) % 3 == 2 && !bSure) {
				bSure = true;
				UI_DrawDialogText(DIALOG_ERASE, true);
				gRedrawScreen = false;
				VOX_Timer = 0;
				BEEP_Play(440, 4, 80);
				return;
			}
			if (Key == KEY_MENU) {
				MENU_AcceptSetting();
			} else if (gTheme != gExtendedSettings.Theme) {
				UI_SetColors();
				DrawStatusBar();
			}
			if (gMenuIndex == MENU_PERSONAL_ID
					|| gMenuIndex == MENU_CH_NAME
					|| gMenuIndex == MENU_LIST_NAME
					|| gMenuIndex == MENU_CTCSS_DCS
					|| gMenuIndex == MENU_RX_CTCSS_DCS
					|| gMenuIndex == MENU_TX_CTCSS_DCS
					|| gMenuIndex == MENU_SCAN_RESUME
					|| gMenuIndex == MENU_SAVE_CH
					|| gMenuIndex == MENU_DELETE_CH) {
				MENU_Redraw(true);
			} else {
				MENU_Redraw(false);
			}
			if (Key == KEY_MENU) {
				BEEP_Play(740, 3, 80);
			} else {
				BEEP_Play(440, 4, 80);
			}
		}
		break;

	case KEY_UP:
	case KEY_DOWN:
		MENU_ScrollSetting(Key);
		BEEP_Play(740, 2, 100);
		break;

	default:
		switch (gMenuIndex) {
		case MENU_PERSONAL_ID:
		case MENU_CH_NAME:
		case MENU_LIST_NAME:
			T9_Editor(Key, EditSize);
			break;

		case MENU_CTCSS_DCS:
		case MENU_RX_CTCSS_DCS:
		case MENU_TX_CTCSS_DCS:
			CSS_KeyHandler(Key);
			break;

		case MENU_MUTE_CODE:
			MUTE_KeyHandler(Key);
			break;

		case MENU_SAVE_CH:
		case MENU_DELETE_CH:
			CHANNEL_KeyHandler(Key);
			break;
		}
		BEEP_Play(740, 2, 100);
		break;
	}
}

void MENU_ScrollSetting(uint8_t Key)
{
	if (!gSettingMaxValues) {
		return;
	}
	if (bSure) {
		MENU_DrawSetting();	// not sure after all
		return;
	}

	if (gMenuIndex == MENU_DARK_MODE) {
		// Shown at once, kept with MENU
		const uint8_t Theme = (gTheme + (Key == KEY_UP ? THEME_COUNT - 1 : 1)) % THEME_COUNT;

		THEME_Set(Theme);
		DrawStatusBar();
		MENU_DrawSetting();
		return;
	}

	if (gSettingMaxValues == 2) {
		gSettingIndex = !gSettingIndex;
		UI_DrawSettingArrow(gSettingIndex);
		return;
	}

	if (gSettingMaxValues == 1) {
		T9_Editor(Key, EditSize);
		return;
	}

	if (gMenuIndex == MENU_CTCSS_DCS || gMenuIndex == MENU_RX_CTCSS_DCS || gMenuIndex == MENU_TX_CTCSS_DCS) {
		if (gSettingCodeType != CODE_TYPE_OFF) {
			if (Key == KEY_UP) {
				gSettingCurrentValue = (gSettingCurrentValue + gSettingMaxValues - 1) % gSettingMaxValues;
			} else {
				gSettingCurrentValue = (gSettingCurrentValue + 1) % gSettingMaxValues;
			}
			if (gSettingCodeType == CODE_TYPE_CTCSS) {
				gSettingCode = CTCSS_GetOption(gSettingCurrentValue);
			} else {
				gSettingCode = DCS_GetOption(gSettingCurrentValue);
			}
			DrawCss(gSettingCodeType, gSettingCode);
		}
		return;
	}

	if (Key == KEY_UP && (gSettingIndex == 0 || gMenuIndex == MENU_MUTE_CODE)) {
		gSettingCurrentValue = (gSettingCurrentValue + gSettingMaxValues - 1) % gSettingMaxValues;
	} else {
		if (Key != KEY_DOWN || ((gSettingIndex != 1 && gMenuIndex != MENU_MUTE_CODE))) {
			gSettingIndex = !gSettingIndex;
			UI_DrawSettingArrow(gSettingIndex);
			return;
		}
		gSettingCurrentValue = (gSettingCurrentValue + 1) % gSettingMaxValues;
	}

	switch (gMenuIndex) {
	case MENU_STANDBY:
		UI_DrawStandby(gSettingCurrentValue);
		break;

	case MENU_ROGER_BEEP:
		UI_DrawSettingRoger(gSettingCurrentValue);
		break;

	case MENU_FREQ_STEP:
		UI_DrawFrequencyStep(gSettingCurrentValue);
		break;

	case MENU_SQ_LEVEL:
	case MENU_VOX_LEVEL:
	case MENU_VOX_DELAY:
	case MENU_LOW_VHF:
	case MENU_LOW_UHF:
		UI_DrawLevel(gSettingCurrentValue);
		break;

	case MENU_LED_TIMER:
	case MENU_LOCK_TIMER:
	case MENU_TOT:
		UI_DrawTimer(gSettingCurrentValue);
		break;

	case MENU_REPEATER_MODE:
		UI_DrawSettingRepeaterMode(gSettingCurrentValue);
		break;

	case MENU_SCAN_DELAY:
		UI_DrawSettingNumList(gSettingCurrentValue, 62);
		break;

	case MENU_SCAN_RESUME:
		UI_DrawSettingScanResume(gSettingCurrentValue);
		break;

	case MENU_TX_POWER:
		UI_DrawSettingTxPower();
		break;

	case MENU_MIC_GAIN:
		UI_DrawSettingNumList(gSettingCurrentValue, 32);
		break;

	case MENU_SQUELCH_MODE:
		UI_DrawSettingSquelchMode(gSettingCurrentValue);
		break;

	case MENU_SQUELCH_RSSI:
	case MENU_SQUELCH_NOISE:
	case MENU_SQUELCH_GLITCH:
		UI_DrawSettingNumList(gSettingCurrentValue, 255);
		break;

	case MENU_MODULATION:
		UI_DrawSettingModulation(gSettingCurrentValue);
		break;

	case MENU_BAND_WIDTH:
		UI_DrawSettingBandwidth();
		break;

	case MENU_LIST_TO_SCAN:
		UI_DrawSettingScanlist(gSettingCurrentValue);
		break;

	case MENU_INITIALIZE:
		UI_DrawSettingReset(gSettingCurrentValue);
		break;

	case MENU_BUSY_LOCK:
		UI_DrawSettingBusyLock(gSettingCurrentValue);
		break;

	case MENU_SCRAMBLER:
		UI_DrawScrambler(gSettingCurrentValue);
		break;

	case MENU_DCS_ENCRYPT:
		UI_DrawEncrypt(gSettingCurrentValue);
		break;

	case MENU_MUTE_CODE:
		UI_DrawMute(gSettingCurrentValue, gSettingGolay, true);
		break;

	case MENU_SAVE_CH:
	case MENU_DELETE_CH:
		UI_DrawChannelName(gSettingCurrentValue);
		break;

	case MENU_K1_LONG:
	case MENU_K1_SHORT:
	case MENU_K2_LONG:
	case MENU_K2_SHORT:
	case MENU_0_LONG:
	case MENU_1_LONG:
	case MENU_2_LONG:
	case MENU_3_LONG:
	case MENU_4_LONG:
	case MENU_5_LONG:
	case MENU_6_LONG:
	case MENU_7_LONG:
	case MENU_8_LONG:
	case MENU_9_LONG:
	case MENU_STAR_LONG:
	case MENU_HASH_LONG:
	case MENU_MENU_LONG:
	case MENU_EXIT_LONG:
		UI_DrawActions(gSettingCurrentValue);
		break;

	case MENU_DTMF_DELAY:
		UI_DrawDtmfDelay(gSettingCurrentValue);
		break;

	case MENU_DTMF_INTERVAL:
		UI_DrawDtmfInterval(gSettingCurrentValue);
		break;

	case MENU_DTMF_MODE:
		UI_DrawDtmfMode(gSettingCurrentValue);
		break;

	case MENU_DTMF_SELECT:
		UI_DrawDtmfSelect(gSettingCurrentValue);
		break;
	}
}

void MENU_PlayAudio(uint8_t MenuID)
{
	static const uint8_t IDs[] = {
		[MENU_STARTUP_LOGO] = 0x09,
		[MENU_VOLTAGE] = 0x0A,
		[MENU_RINGTONE] = 0x0B,
		[MENU_PROMPT_TEXT] = 0x0C,
		[MENU_VOICE_PROMPT] = 0x0E,
		[MENU_KEY_BEEP] = 0x0F,
		[MENU_ROGER_BEEP] = 0x10,
		[MENU_DUAL_DISPLAY] = 0x1E,
		[MENU_TX_PRIORITY] = 0x13,
		[MENU_SAVE_MODE] = 0x14,
		[MENU_FREQ_STEP] = 0x15,
		[MENU_SQ_LEVEL] = 0x16,
		[MENU_LED_TIMER] = 0x17,
		[MENU_LOCK_TIMER] = 0x18,
		[MENU_TOT] = 0x19,
		[MENU_VOX_LEVEL] = 0x1A,
		[MENU_VOX_DELAY] = 0x1B,
		[MENU_NOAA_MONITOR] = 0x1C,
		[MENU_FM_STANDBY] = 0x1D,
		[MENU_TAIL_TONE] = 0x1F,
		[MENU_SCAN_DIR] = 0x20,
		[MENU_PERSONAL_ID] = 0x21,
		[MENU_REPEATER_MODE] = 0x40,
		[MENU_CTCSS_DCS] = 0x25,
		[MENU_RX_CTCSS_DCS] = 0x26,
		[MENU_TX_CTCSS_DCS] = 0x27,
		[MENU_TX_POWER] = 0x28,
		[MENU_BAND_WIDTH] = 0x29,
		[MENU_BUSY_LOCK] = 0x2A,
		[MENU_SCRAMBLER] = 0x2B,
		[MENU_DCS_ENCRYPT] = 0x2C,
		[MENU_MUTE_CODE] = 0x2D,
		[MENU_CH_NAME] = 0x2F,
		[MENU_SAVE_CH] = 0x30,
		[MENU_DELETE_CH] = 0x31,
		[MENU_K1_LONG] = 0x33,
		[MENU_K1_SHORT] = 0x34,
		[MENU_K2_LONG] = 0x35,
		[MENU_K2_SHORT] = 0x36,
		[MENU_INITIALIZE] = 0x23,
		[MENU_VERSION] = 0x3B,
	};
	const uint8_t ID = MenuID < sizeof(IDs) ? IDs[MenuID] : 0;

	if (ID) {
		AUDIO_PlaySampleOptional(ID);
	}
}

