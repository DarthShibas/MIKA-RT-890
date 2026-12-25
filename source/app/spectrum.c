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
#include "app/spectrum.h"
#include "driver/beep.h"
#include "driver/bk1080.h"
#include "driver/bk4819.h"
#include "driver/delay.h"
#include "driver/key.h"
#include "driver/pins.h"
#include "driver/speaker.h"
#include "helper/helper.h"
#include "helper/inputbox.h"
#include "misc.h"
#include "radio/channels.h"
#include "radio/settings.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/main.h"
#include "ui/theme.h"

// Always one whole band. It is measured in steps of a channel, and each column shows the strongest of the steps behind it

typedef struct {
	char Name[10];
	uint8_t Modulation:4;	// 0 FM, 1 AM, 2 SSB
	uint8_t bNarrow:1;
	uint8_t bBroadcast:1;	// heard with the FM radio's chip
	uint8_t Raster;		// 2.5 kHz: what frequencies are multiples of. 0: the steps are the channels
	uint16_t Step;		// 10 Hz
	uint32_t Start;
	uint32_t End;
} Band_t;

static const Band_t Bands[] = {
	{ "10M HAM   ", 2, 1, 0, 0,   500,   2800000,   2970000 },
	{ "6M HAM    ", 2, 1, 0, 2,  1000,   5000000,   5400000 },
	{ "FM RADIO  ", 0, 0, 1, 0, 20000,   8790000,  10790000 },
	{ "AIRCRAFT  ", 1, 1, 0, 0,  2500,  11800000,  13700000 },
	{ "2M HAM    ", 0, 0, 0, 2,  2500,  14400000,  14800000 },
	{ "EMERGENCY1", 0, 1, 0, 1,  1250,  15080000,  15600000 },	// police, fire, ambulance, local services
	{ "EMERGENCY2", 0, 1, 0, 1,  1250,  15600000,  16202500 },
	{ "WEATHER   ", 0, 0, 0, 0,  2500,  16240000,  16255000 },
	{ "1.25M HAM ", 0, 0, 0, 2,  2500,  22200000,  22500000 },
	{ "70CM HAM  ", 0, 0, 0, 1,  2500,  42000000,  45000000 },
	{ "GMRS      ", 0, 0, 0, 0,  1250,  46255000,  46772500 },	// only its 30 channels: see StepFrequency
	{ "33CM HAM  ", 0, 0, 0, 1,  2500,  90200000,  92800000 },
	{ "23CM HAM  ", 0, 0, 0, 2,  2500, 124000000, 130000000 },
};

#define BANDS		(sizeof(Bands) / sizeof(Bands[0]))
#define WIDTH		160
#define BAR_Y		14
#define BAR_H		44

static const Band_t *pBand;
static uint8_t BandIndex = 4;
static uint16_t Points;
static uint8_t Bars;
static uint8_t Level[WIDTH];	// 0.5 dB
static uint16_t Point[WIDTH];	// the strongest step of the column
static uint8_t Low, High;	// bottom and top of the picture
static uint8_t Margin = 28;	// how far above the noise a signal is one. 6 and 9 change it
static uint8_t Selected;	// column
static uint32_t Freq;
static uint8_t CloseLevel;
static uint8_t Modulation;
static bool bNarrow;
static bool bHeld;		// a signal was chosen with UP or DOWN
static bool bListen;		// go there now
static bool bRestart;
static bool bExit;
static bool bBroadcastOn;

static uint32_t StepFrequency(uint16_t Index)
{
	uint32_t Frequency = pBand->Start + ((uint32_t)Index * pBand->Step);

	if (pBand->Start == 46255000 && Index >= 15) {
		Frequency += 46755000 - 46273750;	// GMRS: from 462.7250 on to 467.5500
	}

	return Frequency;
}

static uint8_t Measure(uint32_t Frequency, uint8_t Delay)
{
	uint16_t Rssi;

	BK4819_set_rf_frequency(Frequency, true);
	DELAY_WaitMS(Delay);
	Rssi = BK4819_GetRSSI();

	return Rssi < 72 ? 0 : Rssi > 327 ? 255 : Rssi - 72;
}

// The noise around a column: the average of what is below the average there
static uint8_t Noise(uint8_t Bar)
{
	const uint8_t From = Bar > 24 ? Bar - 24 : 0;
	const uint8_t To = Bar + 24 < Bars ? Bar + 24 : Bars - 1;
	uint32_t Average = 255;
	uint8_t i, n;

	for (n = 0; n < 3; n++) {
		uint32_t Sum = 0;
		uint32_t Count = 0;

		for (i = From; i <= To; i++) {
			if (Level[i] <= Average) {
				Sum += Level[i];
				Count++;
			}
		}
		if (Count) {
			Average = (Sum + Count - 1) / Count;
		}
	}

	return Average;
}

static uint8_t Threshold(uint8_t Bar)
{
	const uint16_t Value = Noise(Bar) + Margin;

	return Value > 250 ? 250 : Value;
}

static uint8_t Height(uint8_t Value)
{
	if (Value <= Low) {
		return 0;
	}
	if (Value >= High) {
		return BAR_H;
	}

	return ((Value - Low) * BAR_H) / (High - Low);
}

static void DrawBar(uint8_t Bar)
{
	const uint8_t X0 = (Bar * WIDTH) / Bars;
	const uint8_t X1 = (((Bar + 1) * WIDTH) / Bars) - 1;
	const uint8_t Size = Height(Level[Bar]);
	const uint8_t Line = BAR_Y + Height(Threshold(Bar));

	// The rows have the colors: blue at the bottom to red at the top
	DISPLAY_Fill(X0, X1, BAR_Y, BAR_Y + Size, Bar == Selected ? COLOR_GREEN : COLOR_FOREGROUND);
	if (Size < BAR_H) {
		DISPLAY_Fill(X0, X1, BAR_Y + Size + 1, BAR_Y + BAR_H, COLOR_BACKGROUND);
	}
	DISPLAY_Fill(X0, X1, Line, Line, COLOR_RED);
	DISPLAY_Fill(X0, X1, BAR_Y - 4, BAR_Y - 2, Bar == Selected ? COLOR_GREEN : COLOR_BACKGROUND);
}

static void DrawBars(void)
{
	uint8_t i;

	for (i = 0; i < Bars; i++) {
		DrawBar(i);
	}
}

// " 146.9400" or "1296.1000"
static void FormatFrequency(uint32_t Frequency)
{
	uint8_t i;

	Int2Ascii(Frequency / 10, 8);
	for (i = 8; i > 4; i--) {
		gShortString[i] = gShortString[i - 1];
	}
	gShortString[4] = '.';
	for (i = 0; i < 3 && gShortString[i] == '0'; i++) {
		gShortString[i] = ' ';
	}
}

static void DrawStatus(const char *pText)
{
	gColorForeground = COLOR_GREEN;
	UI_DrawSmallString(118, 84, pText, 6);
}

static void DrawReadout(void)
{
	static const char Mode[3][2] = { "FM", "AM", "SB" };

	gColorForeground = bHeld ? COLOR_GREEN : COLOR_FOREGROUND;
	FormatFrequency(Freq);
	UI_DrawString(40, 78, gShortString, 9);
	gColorForeground = COLOR_BLUE;
	UI_DrawSmallString(6, 67, Mode[Modulation], 2);
	UI_DrawSmallCharacter(22, 67, bNarrow ? 'N' : 'W');
	ConvertRssiToDbm(Level[Selected] + 72);
	UI_DrawSmallString(130, 67, gShortString, 4);
}

static void Select(uint8_t Bar)
{
	const uint8_t Old = Selected;

	Selected = Bar;
	Freq = StepFrequency(Point[Bar]);
	DrawBar(Old);
	DrawBar(Bar);
}

static void PrepareReceiver(void)
{
	BK4819_SetAF(BK4819_AF_MUTE);
	FREQUENCY_SelectBand((pBand->Start + pBand->End) / 2);
	BK4819_EnableFilter(true);
	BK4819_WriteRegister(0x43, bNarrow ? 0x4048 : 0x3028);
}

static void StopBroadcast(void)
{
	if (bBroadcastOn) {
		bBroadcastOn = false;
		FM_PowerOff();
	}
}

static void StartBand(void)
{
	uint8_t i;

	StopBroadcast();
	pBand = &Bands[BandIndex];
	Modulation = pBand->Modulation;
	bNarrow = pBand->bNarrow;
	Points = ((pBand->End - pBand->Start) / pBand->Step) + 1;
	if (pBand->Start == 46255000) {
		Points = 30;
	}
	Bars = Points < WIDTH ? Points : WIDTH;
	for (i = 0; i < Bars; i++) {
		Point[i] = ((uint32_t)i * Points) / Bars;
	}
	memset(Level, 0, sizeof(Level));
	Low = 16;
	High = 116;
	Selected = 0;
	Freq = pBand->Start;
	bHeld = false;
	bListen = false;
	bRestart = false;
	PrepareReceiver();

	DISPLAY_Fill(0, 159, 0, 95, COLOR_BACKGROUND);
	gColorForeground = gTitle;
	UI_DrawSmallString(6, 84, pBand->Name, 10);
	gColorForeground = COLOR_FOREGROUND;
	FormatFrequency(pBand->Start);
	UI_DrawSmallString(0, 1, gShortString, 9);
	FormatFrequency(pBand->End);
	UI_DrawSmallString(105, 1, gShortString, 9);
	DrawReadout();
}

// Is something there, and not just a peak of the noise? It has to stay
static bool IsActive(uint8_t Bar)
{
	const uint8_t Limit = Threshold(Bar);
	const uint32_t Frequency = StepFrequency(Point[Bar]);
	uint16_t Sum = 0;
	uint8_t i;

	for (i = 0; i < 8; i++) {
		const uint8_t Value = Measure(Frequency, 5);

		Sum += Value;
		if (Value + 12 < Limit) {
			break;
		}
	}
	if (i == 8 && Sum / 8 + 4 >= Limit) {
		CloseLevel = Limit - 10;	// 5 dB less keeps it open
		return true;
	}
	Level[Bar] = Sum / (i == 8 ? 8 : i + 1);
	DrawBar(Bar);

	return false;
}

static void NextSignal(int8_t Way)
{
	uint8_t Bar = Selected;
	uint8_t n;

	BK4819_SetAF(BK4819_AF_MUTE);
	DrawStatus("SEARCH");
	for (n = 0; n < Bars; n++) {
		Bar = (Bar + Bars + Way) % Bars;
		if (Level[Bar] >= Threshold(Bar)
				&& (Bar == 0 || Level[Bar] >= Level[Bar - 1])
				&& (Bar == Bars - 1 || Level[Bar] > Level[Bar + 1])
				&& IsActive(Bar)) {
			Select(Bar);
			bHeld = true;
			bListen = true;
			return;
		}
	}
	DrawStatus("NONE  ");
}

// The steps can lie beside a signal: find its middle
static void Center(void)
{
	const int32_t Raster = pBand->Raster * 250;
	int32_t Sum = 0;
	int32_t Weight = 1;
	int32_t i;

	if (Raster) {
		for (i = -4; i <= 4; i++) {
			const int32_t Offset = i * (pBand->Step / 5);
			const int32_t Value = Measure(Freq + Offset, 5) - CloseLevel;

			if (Value > 0) {
				Weight += Value;
				Sum += Offset * Value;
			}
		}
		Freq = ((Freq + (Sum / Weight) + (Raster / 2)) / Raster) * Raster;
	}
}

static void StartAudio(void)
{
	uint16_t Afc;

	gReceivingAudio = true;
	gRadioMode = RADIO_MODE_RX;
	gpio_bits_set(GPIOA, BOARD_GPIOA_LED_GREEN);
	OpenAudio(bNarrow, Modulation);
	BK4819_EnableScramble(false);
	BK4819_EnableCompander(Modulation == 0);
	Afc = BK4819_ReadRegister(0x73);
	if (Modulation == 0) {
		BK4819_WriteRegister(0x4D, 0xA080);
		BK4819_WriteRegister(0x4E, 0x6F7C);
		BK4819_WriteRegister(0x73, Afc & ~0x10U);
		BK4819_SetAFResponseCoefficients(false, true, gCalibration.RX_3000Hz_Coefficient);
	} else {
		BK4819_WriteRegister(0x73, Afc | 0x10U);	// no automatic frequency control
		if (Modulation == 2) {
			BK4819_WriteRegister(0x43, 0b0010000001011000);
			BK4819_WriteRegister(0x37, 0b0001011000001111);
			BK4819_WriteRegister(0x3D, 0b0010101101000101);
			BK4819_WriteRegister(0x48, 0b0000001110101000);
		}
	}
	SPEAKER_TurnOn(SPEAKER_OWNER_RX);
}

static void ToVfo(void)
{
	if (WORKMODE(gSettings.CurrentVfo)) {
		WORKMODE_SET(gSettings.CurrentVfo, FALSE);
		CHANNELS_LoadVfoModeVfo(gSettings.CurrentVfo);
	}
	SETTINGS_SaveGlobals();
	gVfoState[gSettings.CurrentVfo].bIsNarrow = bNarrow;
	gVfoState[gSettings.CurrentVfo].gModulationType = Modulation;
	CHANNELS_UpdateVFOFreq(Freq);
}

static void CheckKeys(void)
{
	static KEY_t LastKey;
	const KEY_t Key = KEY_GetButton();

	if (Key == LastKey) {
		return;
	}
	LastKey = Key;
	switch (Key) {
	case KEY_MENU:		// take it along
		if (!pBand->bBroadcast) {
			ToVfo();
		} else if (bHeld) {
			gFM_Mode = FM_MODE_STANDBY;	// goes on as the FM radio
		}
		bExit = true;
		break;

	case KEY_EXIT:
		bExit = true;
		break;

	case KEY_UP:
		NextSignal(1);
		break;

	case KEY_DOWN:
		NextSignal(-1);
		break;

	case KEY_2:
		BandIndex = (BandIndex + 1) % BANDS;
		bRestart = true;
		break;

	case KEY_5:
		BandIndex = (BandIndex + BANDS - 1) % BANDS;
		bRestart = true;
		break;

	case KEY_3:
		Modulation = (Modulation + 1) % 3;
		bListen = bHeld;
		DrawReadout();
		break;

	case KEY_HASH:
		bNarrow = !bNarrow;
		PrepareReceiver();
		bListen = bHeld;
		DrawReadout();
		break;

	case KEY_6:
	case KEY_9:
		if (Key == KEY_6 && Margin < 80) {
			Margin += 4;
		} else if (Key == KEY_9 && Margin > 12) {
			Margin -= 4;
		}
		DrawBars();
		break;

	case KEY_7:		// lets go of the signal
		bHeld = false;
		StopBroadcast();
		DrawStatus("      ");
		DrawReadout();
		break;

	default:
		break;
	}
}

static bool IsInterrupted(void)
{
	CheckKeys();

	return bExit || bRestart || bListen || !bHeld;
}

static void Listen(void)
{
	uint8_t Quiet = 0;
	uint8_t n = 0;

	bListen = false;
	DrawStatus("LISTEN");
	if (pBand->bBroadcast) {
		DrawReadout();
		gSettings.FmFrequency = Freq / 10000;
		if (!bBroadcastOn) {
			bBroadcastOn = true;
			BK1080_Init();
		}
		FM_Tune(gSettings.FmFrequency);
		FM_SetVolume(15);
		SPEAKER_TurnOn(SPEAKER_OWNER_FM);
		BK4819_set_rf_frequency(14400000, true);	// its oscillator would be heard
		while (!IsInterrupted()) {
			DELAY_WaitMS(10);
		}
		return;
	}

	DrawReadout();
	BK4819_set_rf_frequency(Freq, true);
	StartAudio();
	while (!IsInterrupted() && Quiet < 50) {	// half a second of nothing ends it
		uint16_t Rssi;

		DELAY_WaitMS(10);
		Rssi = BK4819_GetRSSI();
		Rssi = Rssi < 72 ? 0 : Rssi > 327 ? 255 : Rssi - 72;
		if (Rssi < CloseLevel) {
			Quiet++;
		} else {
			Quiet = 0;
		}
		if (++n == 16) {
			n = 0;
			Level[Selected] = Rssi;
			DrawBar(Selected);
			DrawReadout();
		}
	}
	RADIO_EndAudio();
	PrepareReceiver();
	DrawStatus(bHeld ? "HOLD  " : "      ");
}

static void Finish(uint8_t Bar, uint8_t Value, uint16_t Index)
{
	Level[Bar] = Value;
	if (!bHeld || Bar != Selected) {
		Point[Bar] = Index;
	}
	DrawBar(Bar);
}

static void Sweep(void)
{
	uint16_t i;
	uint16_t Best = 0;
	uint8_t Bar = 0;
	uint8_t Peak = 0;
	uint8_t Strongest = 0;

	for (i = 0; i < Points; i++) {
		const uint8_t Now = ((uint32_t)i * Bars) / Points;
		uint8_t Value;

		if (Now != Bar) {
			Finish(Bar, Peak, Best);
			Bar = Now;
			Peak = 0;
			Best = i;
		}
		Value = Measure(StepFrequency(i), 3);
		if (Value > Peak) {
			Peak = Value;
			Best = i;
		}

		CheckKeys();
		if (bListen) {
			Center();
		} else if (bHeld && (i % 64) == 63 && Measure(Freq, 5) >= CloseLevel + 6 && Measure(Freq, 5) >= CloseLevel + 6) {
			bListen = true;	// there it is again
		}
		while (bListen && !bExit && !bRestart) {
			Listen();
			if (bListen && !bRestart && !bExit) {
				Center();
			}
		}
		if (bExit || bRestart) {
			return;
		}
	}
	Finish(Bar, Peak, Best);

	Peak = 0;
	for (i = 0; i < Bars; i++) {
		if (Level[i] > Peak) {
			Peak = Level[i];
			Strongest = i;
		}
	}
	Bar = Noise(Bars / 2);
	Low = Bar > 8 ? Bar - 8 : 0;
	High = Peak > 247 ? 255 : Peak + 8;
	if (High < Low + 80) {
		High = Low + 80;
	}
	if (!bHeld) {
		Selected = Strongest;
		Freq = StepFrequency(Point[Strongest]);
		DrawReadout();
	}
	DrawBars();
}

void APP_Spectrum(void)
{
	const uint32_t Now = gVfoState[gSettings.CurrentVfo].RX.Frequency;
	uint8_t i;

	BEEP_Cancel();
	FM_Disable(false);
	RADIO_EndAudio();

	// The band of the VFO. Outside of all of them the one that was seen last
	for (i = 0; i < BANDS; i++) {
		if (Now >= Bands[i].Start && Now <= Bands[i].End) {
			BandIndex = i;
		}
	}
	THEME_Layout(LAYOUT_FULL);
	for (i = 0; i <= BAR_H; i++) {
		gRowFore[BAR_Y + i] = THEME_Heat(8 + i, BAR_H + 9);
	}
	bExit = false;
	do {
		StartBand();
		while (!bExit && !bRestart) {
			Sweep();
		}
	} while (!bExit);
	StopBroadcast();

	SCREEN_TurnOn();
	for (i = 0; i < 2; i++) {	// each VFO in its own mode
		CHANNELS_LoadChannel(WORKMODE(i) ? gSettings.VfoChNo[i] : 999 + i, i);
	}
	RADIO_Tune(gSettings.CurrentVfo);
	UI_DrawMain(false);
	if (gFM_Mode == FM_MODE_STANDBY) {
		FM_Play();
	}
}
