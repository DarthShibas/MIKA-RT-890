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
#include "driver/serial-flash.h"
#include "driver/st7735s.h"
#include "helper/helper.h"
#include "misc.h"
#include "radio/channels.h"
#include "radio/settings.h"
#include "task/keyaction.h"
#include "task/sidekeys.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/menu.h"
#include "ui/theme.h"

// The text number Index of a list, each ending with a 0
const char *UI_Nth(const char *pList, uint8_t Index)
{
	while (Index) {
		if (*pList++ == 0) {
			Index--;
		}
	}

	return pList;
}

// The same drawn, with spaces up to Length
void UI_DrawNth(uint8_t X, uint8_t Y, const char *pList, uint8_t Index, uint8_t Length)
{
	char Text[16];

	pList = UI_Nth(pList, Index);
	for (Index = 0; Index < Length; Index++) {
		Text[Index] = *pList ? *pList++ : ' ';
	}
	UI_DrawString(X, Y, Text, Length);
}

// The chosen one of Count and the next
static void Options(const char *pList, uint8_t Index, uint8_t Count, uint8_t Length)
{
	UI_DrawNth(24, 48, pList, Index, Length);
	UI_DrawNth(24, 24, pList, (Index + 1) % Count, Length);
}

void UI_DrawSettingOptionEx(const char *pString, uint8_t Length, uint8_t Index)
{
	UI_DrawString(24, 48 - (Index * 24), pString, Length);
}

void UI_DrawSettingOption(const char *pString, uint8_t Index)
{
	UI_DrawString(24, 48 - (Index * 24), pString, 16);
}

void UI_DrawSettingRoger(uint8_t Index)
{
	static const char Mode[] =
		"Off\0"
		"Roger 1\0"
		"Roger 2\0"
		"Send ID\0"
		"";

	Options(Mode, Index, 4, 7);
}

void UI_DrawDtmfMode(uint8_t Index)
{
	static const char Mode[] =
		"Off\0"
		"TX Start\0"
		"TX End\0"
		"TX Start - End\0"
		"";

	Options(Mode, Index, 4, 16);
}

void UI_DrawDtmfSelect(uint8_t Index)
{
	Int2Ascii(1 + Index, 2);
	UI_DrawSettingOptionEx(gShortString, 2, 0);

	Int2Ascii(1 + ((Index + 1) % 16), 2);
	UI_DrawSettingOptionEx(gShortString, 2, 1);
}

void UI_DrawStandby(uint8_t Index)
{
	Options("Black\0" "Darkest\0" "Very dim\0" "Dim\0" "Less dim\0", Index, 5, 8);
}

void UI_DrawTheme(uint8_t Index)
{
	gColorForeground = COLOR_INK;
	UI_DrawSettingOptionEx(ThemeNames[Index], 11, 0);
	gColorForeground = COLOR_GREY;
	UI_DrawSettingOptionEx(ThemeNames[(Index + 1) % THEME_COUNT], 11, 1);
	gColorForeground = COLOR_FOREGROUND;
	UI_DrawArt(106, 2, 96);
}

void UI_DrawToggle(void)
{
	static const char Toggle[2][3] = {
		"Off",
		"On ",
	};
	UI_DrawSettingOptionEx(Toggle[0], 3, 0);
	UI_DrawSettingOptionEx(Toggle[1], 3, 1);
}

void UI_DrawSettingArrow(uint8_t Selection)
{
	uint16_t Bitmap[6];
	uint8_t i;
	uint8_t j;

	Bitmap[0] = 0x1FFC;
	Bitmap[1] = 0x0FF8;
	Bitmap[2] = 0x07F0;
	Bitmap[3] = 0x03E0;
	Bitmap[4] = 0x01C0;
	Bitmap[5] = 0x0080;

	DISPLAY_Fill(8, 16,  8, 23, COLOR_BACKGROUND);
	DISPLAY_Fill(1, 16, 32, 47, COLOR_BACKGROUND);

	for (i = 0; i < 6; i++) {
		uint16_t Pixel = Bitmap[i];

		ST7735S_SetPosition(8 + i, 32 - (Selection * 24));

		for (j = 0; j < 16; j++) {
			if (Pixel & 0x8000U) {
				ST7735S_SendU16(gAccent);
			} else {
				ST7735S_SendU16(gColorBackground);
			}
			Pixel <<= 1;
		}
	}
}

void UI_DrawDtmfInterval(uint8_t Interval)
{
	gShortString[3] = 'm';
	gShortString[4] = 's';
	Int2Ascii((Interval + 3) * 10, 3);
	UI_DrawString(24, 48, gShortString, 5);

	Int2Ascii((3 + ((Interval + 1) % 18)) * 10, 3);
	UI_DrawString(24, 24, gShortString, 5);
}

void UI_DrawDtmfDelay(uint8_t Delay)
{
	gShortString[4] = 'm';
	gShortString[5] = 's';
	Int2Ascii(Delay * 100, 4);
	UI_DrawString(24, 48, gShortString, 6);

	Int2Ascii(((Delay + 1) % 21) * 100, 4);
	UI_DrawString(24, 24, gShortString, 6);
}

void UI_DrawActions(uint8_t Index)
{
	static const char Actions[] =
		"Nothing\0"
		"Monitor\0"
		"Copy freq\0"
		"Repeater\0"
		"FM Stations\0"
		"Local Alarm\0"
		"Remote Alarm\0"
		"Weather\0"
		"Send Tone\0"
		"Roger Beep\0"
		"FM radio\0"
		"Scan\0"
		"Flashlight\0"
		"AM Fix\0"
		"VOX\0"
		"Power\0"
		"Squelch\0"
		"Dual watch\0"
		"Backlight\0"
		"Freq Step\0"
		"Key Beep\0"
		"Toggle SList\0"
		"DTMF code\0"
		"Dual Display\0"
		"TX frequency\0"
		"Lock keys\0"
		"Spectrum\0"
		"Next theme\0"
		"AGC Mode\0"
		"Night Mode\0"
		"Mic Gain\0"
		"Modulation\0"
		"Bandwidth\0"
		"Switch A/B\0"
		"Channels/VFO\0"
		"";

	Options(Actions, Index, ACTIONS_COUNT, 12);
}

void UI_DrawChannelName(uint16_t Channel)
{
	char String[12];
	ChannelInfo_t Info;

	String[0] = 'C';
	String[1] = 'H';
	String[2] = '-';
	String[3] = '0';
	String[4] = '0';
	String[5] = '1';
	String[6] = ' ';
	String[7] = ' ';
	String[8] = 'N';
	String[9] = 0;
	String[10] = 0;
	String[11] = 0;

	Int2Ascii(Channel + 1, 3);
	String[3] = gShortString[0];
	String[4] = gShortString[1];
	String[5] = gShortString[2];
	SFLASH_Read(&Info, 0x3C2000 + (Channel * sizeof(Info)), sizeof(Info));
	if (Info.Available) {
		String[8] = 'N';
	} else {
		String[8] = 'Y';
	}
	UI_DrawString(24, 48, String, 9);

	Int2Ascii(1 + (Channel + 1U) % 999U, 3);
	String[3] = gShortString[0];
	String[4] = gShortString[1];
	String[5] = gShortString[2];
	SFLASH_Read(&Info, 0x3C2000 + ((Channel + 1U) % 999U) * sizeof(Info), sizeof(Info));
	if (Info.Available) {
		String[8] = 'N';
	} else {
		String[8] = 'Y';
	}
	UI_DrawString(24, 24, String, 9);
}

void UI_DrawMute(uint8_t Index, uint32_t Golay, bool bEnabled)
{
	static const char Mode[] =
		"Off\0"
		"23bits\0"
		"24bits\0"
		"";

	UI_DrawNth(24, 48, Mode, Index, 6);

	if (bEnabled) {
		Int2Ascii(Golay, 8);
		UI_DrawString(24, 24, gShortString, 8);
	}
}

void UI_DrawEncrypt(uint8_t Index)
{
	static const char Mode[] =
		"Off\0"
		"Encrypt 1\0"
		"Encrypt 2\0"
		"Encrypt 3\0"
		"";

	Options(Mode, Index, 4, 9);
}

void UI_DrawScrambler(uint8_t Index)
{
	char String[2];

	String[0] = ' ';
	String[1] = '0' + Index;
	UI_DrawSettingOptionEx(String, 2, 0);
	String[1] = '0' + (Index + 1) % 9;
	UI_DrawSettingOptionEx(String, 2, 1);
}

void UI_DrawActivateBy(void)
{
	DISPLAY_Fill(1, 158, 1, 19, gColorBackground);
	DISPLAY_DrawRectangle0(1, 20, 159, 1, gAccent);
	gColorForeground = COLOR_YELLOW;
	UI_DrawString(20, 18, "Activate by [#]", 15);
	gColorForeground = COLOR_FOREGROUND;
}


void UI_DrawCursor(uint8_t X, bool bVisible)
{
	uint16_t Color;

	if (bVisible) {
		Color = COLOR_YELLOW;
	} else {
		Color = gColorBackground;
	}
	DISPLAY_DrawRectangle1(4 + (X * 8), 32, 20, 1, Color);
}

void UI_DrawTxPriority(void)
{
	UI_DrawSettingOptionEx("Edit", 4, 0);
	UI_DrawSettingOptionEx("Busy", 4, 1);
}

void UI_DrawFrequencyStep(uint8_t Index)
{
	static const char Mode[] =
		"0.25K\0"
		"1.25K\0"
		"2.5K\0"
		"5K\0"
		"6.25K\0"
		"10K\0"
		"12.5K\0"
		"20K\0"
		"25K\0"
		"50K\0"
		"100K\0"
		"500K\0"
		"1M\0"
		"5M\0"
		"0.01K\0"
		"";

	Options(Mode, Index, 15, 5);
}

// Off, 5, 10, 15, 30 and so on up to 600 seconds
void UI_DrawTimer(uint8_t Index)
{
	uint8_t i;

	for (i = 0; i < 2; i++) {
		const uint8_t Now = (Index + i) % 43;
		const uint16_t Seconds = TIMER_Calculate(Now);

		memcpy(gShortString, Now ? "     " : "Off  ", 5);
		if (Now) {
			const uint8_t Digits = 1 + (Seconds > 9) + (Seconds > 99);

			Int2Ascii(Seconds, Digits);
			gShortString[Digits + 1] = 's';
		}
		UI_DrawSettingOptionEx(gShortString, 5, i);
	}
}

void UI_DrawLevel(uint8_t Index)
{
	char Digit;

	gColorForeground = COLOR_FOREGROUND;
	Digit = '0' + Index;
	UI_DrawSettingOptionEx(&Digit, 1, 0);
	Digit = '0' + (Index + 1) % 10;
	UI_DrawSettingOptionEx(&Digit, 1, 1);
}

void UI_DrawScanDirection(void)
{
	UI_DrawSettingOptionEx("Up  ", 4, 0);
	UI_DrawSettingOptionEx("Down", 4, 1);
}

void UI_DrawDeviceName(const char *pName)
{
	UI_DrawString(4, 48, pName, 16);
}

void UI_DrawSettingRepeaterMode(uint8_t Index)
{
	static const char Mode[] =
		"Off\0"
		"Talkaround\0"
		"Reverse\0"
		"";

	Options(Mode, Index, 3, 13);
}

void UI_DrawSettingTxPower(uint8_t Index)
{
	Options("High\0" "Medium\0" "Low\0", Index, 3, 6);
}

void UI_DrawSettingSquelchMode(uint8_t Index)
{
	static const char Mode[] =
		"R\0"
		"R + N\0"
		"R + G\0"
		"R + N + G\0"
		"";

	Options(Mode, Index, 4, 9);
}

void UI_DrawSettingModulation(uint8_t Index)
{
	static const char Mode[] =
		"FM\0"
		"AM\0"
		"LSB\0"
		"USB\0"
		"";

	Options(Mode, Index, 4, 3);
}

void UI_DrawSettingBandwidth(void)
{
	UI_DrawSettingOptionEx("Wide  ", 6, 0);
	UI_DrawSettingOptionEx("Narrow", 6, 1);
}

void UI_DrawSettingBusyLock(uint8_t Index)
{
	static const char Mode[] =
		"Off\0"
		"Carrier\0"
		"CTC/DCS\0"
		"";

	Options(Mode, Index, 3, 7);
}

void UI_DrawSettingScanResume(uint8_t Index)
{
	static const char Mode[] =
		"After the signal\0"
		"After 5 s\0"
		"Stays on it\0"
		"";
	// Values start at 1 instead of 0 for this setting
	Options(Mode, Index, 3, 16);
}

void UI_DrawSettingScanlist(uint8_t Index)
{
	uint8_t i;

	for (i = 0; i < 2; i++) {
		const uint8_t List = (Index + i) % 9;

		SETTINGS_GetListName(List, gBigString);
		UI_DrawSettingOptionEx(gBigString, 10, i);
		gShortString[0] = List < 8 ? '1' + List : ' ';
		UI_DrawString(140, 48 - (i * 24), gShortString, 1);
	}
}

void UI_DrawSettingReset(uint8_t Index)
{
	static const char Mode[] =
		"No\0"
		"Settings\0"
		"Entire Radio\0"
		"";

	Options(Mode, Index, 3, 12);
}

void UI_DrawSettingNumList(uint8_t Index, uint8_t Max)
{
	uint8_t Len;

	if (Index < 9) {
		Len = 1;
	} else if (Index < 99) {
		Len = 2;
	} else {
		Len = 3;
	}

	gShortString[1] = ' ';
	gShortString[2] = ' ';

	gColorForeground = COLOR_FOREGROUND;
	Int2Ascii(Index, Len);
	UI_DrawString(24, 48, gShortString, 3);
	Int2Ascii((Index + 1) % Max, Len);
	UI_DrawString(24, 24, gShortString, 3);
}
