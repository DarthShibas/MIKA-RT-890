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
#include "misc.h"
#include "app/spectrum.h"
#include "app/radio.h"
#include "driver/beep.h"
#include "driver/bk4819.h"
#include "driver/delay.h"
#include "driver/key.h"
#include "driver/pins.h"
#include "driver/speaker.h"
#include "driver/st7735s.h"
#include "helper/helper.h"
#include "helper/inputbox.h"
#include "radio/channels.h"
#include "radio/settings.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/main.h"
#include "ui/theme.h"


#define WATERFALL_RIGHT_MARGIN 0
#define WATERFALL_LEFT_MARGIN 0
#define H_WATERFALL_WIDTH 127

#define SCROLL_LEFT_MARGIN 55
#define SCROLL_RIGHT_MARGIN 160

static uint32_t CurrentFreq;
static uint8_t CurrentFreqIndex;
static uint32_t FreqCenter;
static uint32_t FreqMin;
static uint32_t FreqMax;
static uint8_t CurrentModulation;
static uint8_t CurrentFreqStepIndex;
static uint32_t CurrentFreqStep;
static uint32_t CurrentFreqChangeStep;
static uint8_t CurrentStepCountIndex;
static uint8_t CurrentStepCount;
static uint16_t CurrentScanDelay;
static uint16_t RssiValue[160] = {0};
static uint16_t SquelchLevel;
static uint8_t bExit;
static uint8_t bRXMode;
static uint8_t bResetSquelch;
static uint8_t bRestartScan;
static uint8_t bFilterEnabled;
static uint8_t bNarrow;
static uint16_t RssiLow;
static uint16_t RssiHigh;
static uint8_t bHold;
static uint8_t CurrentBandIndex;
static uint8_t bInBand;
static bool bLocked;	// a band was chosen: the view doesn't leave it, and UP and DOWN go from signal to signal
static bool bJump;	// to another point: listen there at once
static int8_t Seek;	// the signal to go to is on the next page of the band
static uint8_t DisplayMode;

static const uint8_t BarScale = 40;
static const uint8_t BarY = 15;

void ShiftShortStringRight(uint8_t Start, uint8_t End) {
	for (uint8_t i = End; i > Start; i--){
		gShortString[i] = gShortString[i-1];
	}
}

void DrawCurrentFreq(uint16_t Color) {

	gColorForeground = Color;
	Int2Ascii(CurrentFreq, 8);
	ShiftShortStringRight(2, 7);
	gShortString[3] = '.';

	if (!DisplayMode) {
		UI_DrawString(34, 78, gShortString, 8);

		UI_DrawSmallString(101, 68, Mode[CurrentModulation], 2);
	} else {
		UI_DrawSmallString(2, 20, gShortString, 8);

		UI_DrawSmallString(2, 50, Mode[CurrentModulation], 2);
	}

	gColorForeground = Color;
	ConvertRssiToDbm(RssiValue[CurrentFreqIndex]);
	if (!DisplayMode) {
		UI_DrawSmallString(118, 72, gShortString, 4);
	} else {
		UI_DrawSmallString(2, 40, gShortString, 4);
	}
	
	gColorForeground = COLOR_RED;
	ConvertRssiToDbm(SquelchLevel);
	if (!DisplayMode) {
		UI_DrawSmallString(118, 60, gShortString, 4);
	} else {
		UI_DrawSmallString(29, 40, gShortString, 4);
	}
}

void GetCurrentBand(void) {
	uint8_t PresetCount;

	PresetCount = sizeof(FreqPresets) / sizeof(FreqPresets[0]);

	bInBand = FALSE;
	CurrentBandIndex = 0;
	for (uint8_t i = 0; i < PresetCount && FreqCenter >= FreqPresets[i].StartFreq; i++) {
		CurrentBandIndex = i;
		if (FreqCenter < FreqPresets[i].EndFreq) {
			bInBand = TRUE;
			break;
		}
	}
}

void DrawLabels(void) {

	gColorForeground = COLOR_FOREGROUND;

	Int2Ascii(FreqMin / 10, 7);
	ShiftShortStringRight(2, 7);
	gShortString[3] = '.';
	UI_DrawSmallString(2, 2, gShortString, 8);

	Int2Ascii(FreqMax / 10, 7);
	ShiftShortStringRight(2, 7);
	gShortString[3] = '.';
	if (!DisplayMode) {
		UI_DrawSmallString(112, 2, gShortString, 8);
	} else {
		UI_DrawSmallString(2, 88, gShortString, 8);
	}

	gColorForeground = gTitle;
	if (!DisplayMode) {
		UI_DrawSmallString(2, 84, bInBand ? FreqPresets[CurrentBandIndex].Name : "              ", 14);
	}

	gColorForeground = COLOR_BLUE;
	if (!DisplayMode) {
		gShortString[2] = ' ';
		Int2Ascii(CurrentStepCount, (CurrentStepCount < 100) ? 2 : 3);
		UI_DrawSmallString(2, 72, gShortString, 3);

		UI_DrawSmallString(2, 60, StepStrings[CurrentFreqStepIndex], 5);
	} else {
		UI_DrawSmallString(2, 72, StepStrings[CurrentFreqStepIndex], 5);
	}

	Int2Ascii(CurrentScanDelay, (CurrentScanDelay < 10) ? 1 : 2);
	if (CurrentScanDelay < 10) {
		gShortString[1] = gShortString[0];
		gShortString[0] = ' ';
	}

	if (!DisplayMode) {
		UI_DrawSmallString(146, 84, gShortString, 2);

		UI_DrawSmallCharacter(152, 72, (bFilterEnabled) ? 'F' : 'U');

		UI_DrawSmallCharacter(152, 60, (bNarrow) ? 'N' : 'W');

		UI_DrawSmallCharacter(136, 84, (bHold) ? 'H' : ' ');
	} else {
		UI_DrawSmallString(32, 72, gShortString, 2);

		UI_DrawSmallCharacter(2, 60, (bFilterEnabled) ? 'F' : 'U');

		UI_DrawSmallCharacter(15, 60, (bNarrow) ? 'N' : 'W');

		UI_DrawSmallCharacter(30, 60, (bHold) ? 'H' : ' ');
	}

	gColorForeground = COLOR_GREY;

	Int2Ascii(CurrentFreqChangeStep / 10, 5);
	ShiftShortStringRight(0, 5);
	gShortString[1] = '.';
	if (!DisplayMode) {
		UI_DrawSmallString(64, 2, gShortString, 6);
	} else {
		UI_DrawSmallString(2, 30, gShortString, 6);
	}
}

void SetStepCount(void) {
	if (!DisplayMode) {
		CurrentStepCount = 160 >> CurrentStepCountIndex;	
	} else {
		CurrentStepCount = 128 >> CurrentStepCountIndex;
	}
}

void SetFreqMinMax(bool getCurrentBand) {
	const uint32_t Lowest = 1000000;	// what the chip can tune to
	const uint32_t Highest = 130000000;

	SetStepCount();
	if (bLocked) {
		const uint32_t Last = (FreqPresets[CurrentBandIndex].EndFreq - FreqMin) / CurrentFreqStep;

		if (CurrentStepCount > Last) {
			CurrentStepCount = Last + 1;
		}
		FreqCenter = FreqMin + (CurrentFreqStep * (CurrentStepCount >> 1));
	}
	CurrentFreqChangeStep = CurrentFreqStep * (CurrentStepCount >> 1);
	if (FreqCenter < Lowest + CurrentFreqChangeStep || FreqCenter > 0xF0000000U) {
		FreqCenter = Lowest + CurrentFreqChangeStep;
	} else if (FreqCenter > Highest - CurrentFreqChangeStep) {
		FreqCenter = Highest - CurrentFreqChangeStep;
	}
	FreqMin = FreqCenter - CurrentFreqChangeStep;
	FreqMax = FreqCenter + CurrentFreqChangeStep;
	if (CurrentFreqIndex >= CurrentStepCount) {
		CurrentFreqIndex = 0;
	}
	CurrentFreq = FreqMin + (CurrentFreqIndex * CurrentFreqStep);
	if (getCurrentBand && !bLocked) {
		GetCurrentBand();
	}
	FREQUENCY_SelectBand(FreqCenter);
	BK4819_EnableFilter(bFilterEnabled);
	RssiValue[CurrentFreqIndex] = 0; // Force a rescan
}

void IncrementStepIndex(void) {
	CurrentStepCountIndex = (CurrentStepCountIndex + 1) % STEPS_COUNT;
	bRestartScan = TRUE;
	SetFreqMinMax(true);
	DrawLabels();
}

void IncrementFreqStepIndex(void) {
	CurrentFreqStepIndex = (CurrentFreqStepIndex + 1) % 10;
	CurrentFreqStep = FREQUENCY_GetStep(CurrentFreqStepIndex);
	bRestartScan = TRUE;
	SetFreqMinMax(true);
	DrawLabels();
}

void IncrementScanDelay(void) {
	CurrentScanDelay = (CurrentScanDelay + 2) % 12;
	DrawLabels();
}

void ChangeCenterFreq(uint8_t Up) {
	if (Up) {
		FreqCenter += CurrentFreqChangeStep;
	} else {
		FreqCenter -= CurrentFreqChangeStep;
	}
	bRestartScan = TRUE;
	SetFreqMinMax(true);
	DrawLabels();
}

static void GoTo(uint8_t Index)
{
	CurrentFreqIndex = Index;
	CurrentFreq = FreqMin + (Index * CurrentFreqStep);
	bJump = true;
}

void ChangeHoldFreq(uint8_t Up) {
	if (Up) {
		CurrentFreqIndex = (CurrentFreqIndex + 1) % CurrentStepCount;
	} else {
		CurrentFreqIndex = (CurrentFreqIndex + CurrentStepCount -1) % CurrentStepCount;
	}
	GoTo(CurrentFreqIndex);
}

// The view on another part of the band, for bands with more channels than the screen has points
static void ChangePage(int8_t Way)
{
	const FreqPreset *pBand = &FreqPresets[CurrentBandIndex];
	uint32_t Span;

	CurrentFreqIndex = 0;
	SetStepCount();
	Span = CurrentFreqStep * CurrentStepCount;
	if (Way > 0) {
		FreqMin += Span;
		if (FreqMin >= pBand->EndFreq) {
			FreqMin = pBand->StartFreq;
		}
	} else if (Way < 0) {
		if (FreqMin < pBand->StartFreq + Span) {
			FreqMin = pBand->StartFreq + ((pBand->EndFreq - 1 - pBand->StartFreq) / Span) * Span;
		} else {
			FreqMin -= Span;
		}
	} else {
		FreqMin = pBand->StartFreq;
	}
	memset(RssiValue, 0, sizeof(RssiValue));
	SetFreqMinMax(false);
	bRestartScan = TRUE;
	DrawLabels();
}

// To the next point that stands out, up or down the band
static void NextSignal(int8_t Way)
{
	uint32_t Sum = 0;
	uint16_t Level;
	uint8_t i, n;

	Seek = 0;
	for (i = 0; i < CurrentStepCount; i++) {
		Sum += RssiValue[i];
	}
	Level = Sum / CurrentStepCount;
	i = CurrentFreqIndex;
	for (n = 0; n <= CurrentStepCount; n++) {
		uint16_t Rssi;

		i += Way;
		if (i >= CurrentStepCount) {	// also below 0
			if (CurrentStepCount * CurrentFreqStep < FreqPresets[CurrentBandIndex].EndFreq - FreqPresets[CurrentBandIndex].StartFreq) {
				ChangePage(Way);
				Seek = Way;
				return;
			}
			i = Way > 0 ? 0 : CurrentStepCount - 1;
		}
		Rssi = RssiValue[i];
		if (Rssi > Level + 14 && (i == 0 || Rssi >= RssiValue[i - 1]) && (i + 1 == CurrentStepCount || Rssi > RssiValue[i + 1])) {
			Level = (Level + Rssi) / 2;
			if (SquelchLevel > Level) {
				SquelchLevel = Level;
			}
			bResetSquelch = FALSE;
			bHold = TRUE;
			GoTo(i);
			DrawLabels();
			return;
		}
	}
	if (CurrentFreqIndex >= CurrentStepCount) {
		CurrentFreqIndex = 0;
	}
}

void ChangeSquelchLevel(uint8_t Up) {
	if (Up) {
		if (SquelchLevel < 330) {
			SquelchLevel += 2;
		}
	} else if (SquelchLevel > 1) {
		SquelchLevel -= 2;
	}
}

void ChangeBandPreset(uint8_t Up) {
	uint8_t PresetCount;

	PresetCount = sizeof(FreqPresets) / sizeof(FreqPresets[0]);

	if (!bLocked && bInBand) {
		// The first press: the band that is on the screen
	} else if (Up) {
		CurrentBandIndex = (CurrentBandIndex + 1) % PresetCount;
	} else {
		CurrentBandIndex = (CurrentBandIndex + PresetCount - 1) % PresetCount;
	}

	bInBand = TRUE;
	bLocked = true;
	bHold = FALSE;
	Seek = 0;

	CurrentStepCountIndex = 0;

	CurrentFreqStepIndex = FreqPresets[CurrentBandIndex].StepSizeIndex;
	CurrentFreqStep = FREQUENCY_GetStep(CurrentFreqStepIndex);
	CurrentModulation = FreqPresets[CurrentBandIndex].ModulationType;

	bNarrow = FreqPresets[CurrentBandIndex].bNarrow;
	BK4819_WriteRegister(0x43, (bNarrow) ? 0x4048 : 0x3028);

	bResetSquelch = TRUE;
	ChangePage(0);
}

void ChangeDisplayMode(void) {
	DisplayMode ^= 1;
	bRestartScan = TRUE;

	ST7735S_Init();

	CurrentStepCountIndex = 0;
	SetFreqMinMax(true);
	if (DisplayMode) {
		ST7735S_defineScrollArea(SCROLL_LEFT_MARGIN, SCROLL_RIGHT_MARGIN);
	}
	
	DrawLabels();
}

void ToggleFilter(void) {
	bFilterEnabled ^= 1;
	BK4819_EnableFilter(bFilterEnabled);
	bResetSquelch = TRUE;
	bRestartScan = TRUE;
	DrawLabels();
}

void ToggleNarrowWide(void) {
	bNarrow ^= 1;
	BK4819_WriteRegister(0x43, (bNarrow) ? 0x4048 : 0x3028);
	DrawLabels();
}

void IncrementModulation(void) {
	CurrentModulation = (CurrentModulation + 1) % 3;
	DrawCurrentFreq((bRXMode) ? COLOR_GREEN : COLOR_BLUE);
}

uint16_t GetAdjustedLevel(uint16_t Level, uint16_t Low, uint16_t High, uint16_t Scale) {
	uint16_t Value = 0;

	//		Valid range 72-330, converted to 0-100, scaled to % based on Scale to fit on screen.
	if (Level < Low) {
		Level = Low;
	}

	Value = ((((((Level - Low) * 100) / (High - Low)) * 100) * Scale) / 10000);

	if (Value > Scale) {
		Value = Scale;
	} 

	return Value; 
}

void JumpToVFO(void) {
	if (WORKMODE(gSettings.CurrentVfo)) {
		WORKMODE_SET(gSettings.CurrentVfo, FALSE);
		CHANNELS_LoadVfoModeVfo(gSettings.CurrentVfo);
	}


	SETTINGS_SaveGlobals();
	gVfoState[gSettings.CurrentVfo].bIsNarrow = bNarrow;
	gVfoState[gSettings.CurrentVfo].gModulationType = CurrentModulation;
	CHANNELS_UpdateVFOFreq(CurrentFreq);

	bExit = TRUE;
}

void DrawSpectrum(uint16_t ActiveBarColor) {
	const uint8_t BarWidth = 160 / CurrentStepCount;
	const uint16_t BarLow = RssiLow > 2 ? RssiLow - 2 : 0;
	const uint16_t BarHigh = RssiHigh < RssiLow + 40 ? RssiLow + 40 : RssiHigh + 5;
	const uint8_t Squelch = GetAdjustedLevel(SquelchLevel, BarLow, BarHigh, BarScale);

	for (uint8_t i = 0; i < CurrentStepCount; i++) {
		const uint8_t X0 = i * BarWidth;
		const uint8_t X1 = X0 + BarWidth - 1;
		const uint8_t Power = GetAdjustedLevel(RssiValue[i], BarLow, BarHigh, BarScale);

		// The rows have the colors: blue at the bottom to red at the top
		DISPLAY_Fill(X0, X1, BarY, BarY + Power, i == CurrentFreqIndex ? ActiveBarColor : COLOR_FOREGROUND);
		if (Power < BarScale) {
			DISPLAY_Fill(X0, X1, BarY + Power + 1, BarY + BarScale, COLOR_BACKGROUND);
		}
	}
	if (CurrentStepCount * BarWidth < 160) {
		DISPLAY_Fill(CurrentStepCount * BarWidth, 159, BarY, BarY + BarScale, COLOR_BACKGROUND);
	}
	DISPLAY_Fill(0, 159, BarY + Squelch, BarY + Squelch, COLOR_RED);
}


void DrawWaterfall()
{
	static uint8_t scroll;
	uint16_t High;

	if ((RssiHigh - RssiLow) < 60) {
		High = RssiLow + 60;
	} else {
		High = RssiHigh;
	}

	scroll++;
	scroll %= (SCROLL_RIGHT_MARGIN - SCROLL_LEFT_MARGIN);

	ST7735S_scroll(scroll);

	ST7735S_SetAddrWindow((SCROLL_RIGHT_MARGIN)-scroll, 0, (SCROLL_RIGHT_MARGIN)-scroll, 127);

	for (uint8_t i = 0; i < 127; i++)
	{		
		uint16_t wf = GetAdjustedLevel(RssiValue[(i * CurrentStepCount) / 128], RssiLow, High, 100);
		wf = THEME_Heat(wf, 101);

		ST7735S_SendU16(wf); // write to screen using waterfall color from palette
	}

	DISPLAY_DrawRectangle1(52, 0, 128, 3, COLOR_BACKGROUND);
	DISPLAY_DrawRectangle1(52, (CurrentFreqIndex * 128) / CurrentStepCount, 1, 3, COLOR_FOREGROUND);
}

void StopSpectrum(void) {

	SCREEN_TurnOn();
	ST7735S_Init();

	// Restore each VFO in its own mode.
	if (WORKMODE(!gSettings.CurrentVfo)) {
		CHANNELS_LoadChannel(gSettings.VfoChNo[!gSettings.CurrentVfo], !gSettings.CurrentVfo);
	} else {
		CHANNELS_LoadChannel((!gSettings.CurrentVfo) ? 1000 : 999, !gSettings.CurrentVfo);
	}
	if (WORKMODE(gSettings.CurrentVfo)) {
		CHANNELS_LoadChannel(gSettings.VfoChNo[gSettings.CurrentVfo], gSettings.CurrentVfo);
	} else {
		CHANNELS_LoadChannel(gSettings.CurrentVfo ? 1000 : 999, gSettings.CurrentVfo);
	}

	RADIO_Tune(gSettings.CurrentVfo);
	UI_DrawMain(false);
}

void CheckKeys(void) {
	static uint8_t KeyHoldTimer;
	static KEY_t Key;
	static KEY_t LastKey;

	Key = KEY_GetButton();
	if (Key == LastKey && Key != KEY_NONE) {
		if (bRXMode) {
			KeyHoldTimer += 10;
		} else {
			KeyHoldTimer++;
		}
	}
	if (Key != LastKey || (KeyHoldTimer >= 50 && !(bLocked && (Key == KEY_UP || Key == KEY_DOWN)))) {
		KeyHoldTimer = 0;
		switch (Key) {
			case KEY_NONE:
				break;
			case KEY_EXIT:
				bExit = TRUE;
				return;
			case KEY_MENU:
				JumpToVFO();
				return;
			case KEY_UP:
			case KEY_DOWN:
				if (bLocked) {
					NextSignal(Key == KEY_UP ? 1 : -1);
				} else if (bHold) {
					ChangeHoldFreq(Key == KEY_UP);
				} else {
					ChangeCenterFreq(Key == KEY_UP);
				}
				break;
			case KEY_1:
				IncrementStepIndex();
				break;
			case KEY_2:
				ChangeBandPreset(TRUE);
				break;
			case KEY_3:
				IncrementModulation();
				break;
			case KEY_4:
				IncrementFreqStepIndex();
				break;
			case KEY_5:
				ChangeBandPreset(FALSE);
				break;
			case KEY_6:
				ChangeSquelchLevel(TRUE);
				break;
			case KEY_7:
				bHold ^= 1;
				DrawLabels();
				break;
			case KEY_8:
				ChangeDisplayMode();
				break;
			case KEY_9:
				ChangeSquelchLevel(FALSE);
				break;
			case KEY_0:
				ToggleFilter();
				break;
			case KEY_HASH:
				ToggleNarrowWide();
				break;
			case KEY_STAR:
				IncrementScanDelay();
				break;
			default:
				break;
		}
		LastKey = Key;
	}
}

void Spectrum_StartAudio(void) {
	gReceivingAudio = true;

	gpio_bits_set(GPIOA, BOARD_GPIOA_LED_GREEN);
	gRadioMode = RADIO_MODE_RX;
	OpenAudio(bNarrow, CurrentModulation);
	if (CurrentModulation == 0) {
		BK4819_WriteRegister(0x4D, 0xA080);
		BK4819_WriteRegister(0x4E, 0x6F7C);
	}

	if (CurrentModulation > 0) {
		// AM, SSB
		BK4819_EnableScramble(false);
		BK4819_EnableCompander(false);
		// Set bit 4 of register 73 (Auto Frequency Control Disable)
		uint16_t reg_73 = BK4819_ReadRegister(0x73);
		BK4819_WriteRegister(0x73, reg_73 | 0x10U);
		if (CurrentModulation > 1) { // if SSB
			BK4819_WriteRegister(0x43, 0b0010000001011000); // Filter 6.25KHz
			BK4819_WriteRegister(0x37, 0b0001011000001111);
			BK4819_WriteRegister(0x3D, 0b0010101101000101);
			BK4819_WriteRegister(0x48, 0b0000001110101000);
		}
	} else {
		// FM
		BK4819_EnableScramble(false);
		BK4819_EnableCompander(true);
		uint16_t reg_73 = BK4819_ReadRegister(0x73);
		BK4819_WriteRegister(0x73, reg_73 & ~0x10U);
		BK4819_SetAFResponseCoefficients(false, true, gCalibration.RX_3000Hz_Coefficient);
	}
	SPEAKER_TurnOn(SPEAKER_OWNER_RX);
}

// Tunes to the signal. The points of the view are 25 kHz apart, so it can be up to 12 kHz beside one: find its middle
static void Center(void)
{
	int32_t Sum = 0;
	int32_t Weight = 1;
	int32_t i;

	if (CurrentFreqStep == 2500) {
		for (i = -4; i <= 4; i++) {
			int32_t Rssi;

			BK4819_set_rf_frequency(CurrentFreq + (i * 500), TRUE);
			DELAY_WaitMS(6);
			Rssi = BK4819_GetRSSI() - SquelchLevel;
			if (Rssi > 0) {
				Weight += Rssi;
				Sum += i * Rssi;
			}
		}
		CurrentFreq = ((CurrentFreq + ((Sum * 500) / Weight) + 250) / 500) * 500;
	}
	BK4819_set_rf_frequency(CurrentFreq, TRUE);
	DELAY_WaitMS(6);
}

void RunRX(void) {
	bRXMode = TRUE;
	Spectrum_StartAudio();

	while(RssiValue[CurrentFreqIndex] > SquelchLevel) {
		RssiValue[CurrentFreqIndex] = BK4819_GetRSSI();
		CheckKeys();
		if (bExit){
			break;
		}
		if (bRestartScan) {
			break;
		}
		if (bJump) {
			bJump = false;
			Center();
			RssiValue[CurrentFreqIndex] = BK4819_GetRSSI();
		}
		DrawCurrentFreq(COLOR_GREEN);
		if (!DisplayMode){
			DrawSpectrum(COLOR_GREEN);
		}
		DELAY_WaitMS(5);
	}

	RADIO_EndAudio();
	bRXMode = FALSE;
}

void Spectrum_Loop(void) {
	uint32_t FreqToCheck;
	CurrentFreqIndex = 0;
	CurrentFreq = FreqMin;
	bResetSquelch = TRUE;
	bRestartScan = FALSE;

	//UI_DrawStatusIcon(139, ICON_BATTERY, true, COLOR_FOREGROUND);
	//UI_DrawBattery(false);

	DrawLabels();

	while (1) {
		FreqToCheck = FreqMin;
		bRestartScan = TRUE;

		for (uint8_t i = 0; i < CurrentStepCount; i++) {

			if (bRestartScan) {
				bRestartScan = FALSE;
				RssiLow = 330;
				RssiHigh = 72;
				i = 0;
				FreqToCheck = FreqMin;
			}

			BK4819_set_rf_frequency(FreqToCheck, TRUE);

			DELAY_WaitMS(CurrentScanDelay);

			RssiValue[i] = BK4819_GetRSSI();

			if (RssiValue[i] < RssiLow) {
				RssiLow = RssiValue[i];
			} else if (RssiValue[i] > RssiHigh) {
				RssiHigh = RssiValue[i];
			}

			if (RssiValue[i] > RssiValue[CurrentFreqIndex] && !bHold) {
				CurrentFreqIndex = i;
				CurrentFreq = FreqToCheck;
			}

			FreqToCheck += CurrentFreqStep;

			CheckKeys();
			if (bExit){
				return;
			}
			if (bJump) {
				break;
			}
		}
		if (bRestartScan) {
			continue;
		}

		if (bResetSquelch) {
			bResetSquelch = FALSE;
			SquelchLevel = RssiHigh + 5;
		}

		if (Seek) {
			CurrentFreqIndex = Seek > 0 ? 255 : CurrentStepCount;	// just outside: from the page's first or last point
			NextSignal(Seek);
			continue;
		}

		bJump = false;
		if (RssiValue[CurrentFreqIndex] > SquelchLevel) {
			Center();
			RunRX();
		}

		DrawCurrentFreq(COLOR_BLUE);

		if (!DisplayMode) {
			DrawSpectrum(COLOR_BLUE);
		} else {
			DrawWaterfall();
		}
	}
}

void APP_Spectrum(void) {
	BEEP_Cancel();
	RADIO_EndAudio();  // Just in case audio is open when spectrum starts

	bExit = FALSE;
	bRXMode = FALSE;

	FreqCenter = gVfoState[gSettings.CurrentVfo].RX.Frequency;
	bNarrow = gVfoState[gSettings.CurrentVfo].bIsNarrow;
	CurrentModulation = gVfoState[gSettings.CurrentVfo].gModulationType;
	CurrentFreqStepIndex = gSettings.FrequencyStep;
	CurrentFreqStep = FREQUENCY_GetStep(CurrentFreqStepIndex);
	//Defaults
	CurrentStepCountIndex = STEPS_64;
	CurrentScanDelay = 4;
	bFilterEnabled = TRUE;
	SquelchLevel = 0;
	bHold = 0;
	DisplayMode = 0;
	bLocked = false;
	bJump = false;
	Seek = 0;

	SetFreqMinMax(true);

	for (int i = 0; i < 8; i++) {
		gShortString[i] = ' ';
	}
	
	THEME_Layout(LAYOUT_FULL);
	for (uint8_t i = 0; i <= BarScale; i++) {
		gRowFore[BarY + i] = THEME_Heat(8 + i, BarScale + 9);
	}
	DISPLAY_FillColor(COLOR_BACKGROUND);
	Spectrum_Loop();

	StopSpectrum();
}
