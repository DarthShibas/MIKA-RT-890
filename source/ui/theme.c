/* MIKA for the Radtel RT-890. Copyright 2026 The MIKA Project. Apache License 2.0, see LICENSE. */
#include <string.h>
#include "app/radio.h"
#include "misc.h"
#include "radio/settings.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/theme.h"

typedef struct {
	uint16_t Status[2];	// each pair: bottom, top
	uint16_t Card[2][2];
	uint16_t Select[2];
	uint16_t Accent;
	uint16_t Title;
	uint16_t Digits[2];
	uint16_t Ink;
} Theme_t;

#define RGB COLOR_RGB
#define HEX(r, g, b) COLOR_RGB((r) >> 3, (g) >> 2, (b) >> 3)

const char ThemeNames[THEME_COUNT][12] = {
	"Default    ", "Spring     ", "Summer     ", "Autumn     ", "Winter     ", "Sunset     ",
	"Neon       ", "Halloween  ", "Holidays   ", "Shiba Inu  ", "Night Red  ", "Night Green",
};

static const Theme_t Themes[THEME_COUNT] = {
	{	// Default
		{ HEX(56, 60, 68), HEX(16, 18, 22) },
		{ { HEX(40, 44, 52), HEX(10, 12, 16) }, { HEX(24, 26, 32), HEX(4, 6, 10) } },
		{ HEX(48, 116, 224), HEX(20, 64, 144) },
		HEX(104, 176, 255), HEX(216, 224, 236), { HEX(216, 224, 236), HEX(255, 255, 255) }, HEX(255, 255, 255),
	},
	{	// Spring
		{ HEX(206, 92, 146), HEX(92, 40, 92) },
		{ { HEX(24, 92, 48), HEX(8, 38, 24) }, { HEX(92, 50, 96), HEX(36, 18, 46) } },
		{ HEX(92, 176, 72), HEX(40, 108, 48) },
		HEX(255, 150, 196), HEX(210, 255, 150), { HEX(150, 236, 120), HEX(240, 255, 214) }, HEX(255, 255, 255),
	},
	{	// Summer
		{ HEX(0, 150, 204), HEX(0, 84, 150) },
		{ { HEX(0, 112, 172), HEX(0, 54, 110) }, { HEX(0, 116, 108), HEX(0, 54, 64) } },
		{ HEX(250, 150, 20), HEX(226, 90, 24) },
		HEX(255, 214, 40), HEX(255, 236, 120), { HEX(255, 210, 64), HEX(255, 255, 206) }, HEX(255, 255, 255),
	},
	{	// Autumn
		{ HEX(166, 66, 18), HEX(74, 26, 14) },
		{ { HEX(100, 52, 18), HEX(36, 20, 12) }, { HEX(108, 30, 22), HEX(40, 12, 12) } },
		{ HEX(210, 104, 18), HEX(146, 50, 14) },
		HEX(255, 160, 20), HEX(255, 214, 130), { HEX(255, 140, 20), HEX(255, 226, 120) }, HEX(255, 255, 255),
	},
	{	// Winter
		{ HEX(60, 130, 180), HEX(14, 34, 66) },
		{ { HEX(30, 84, 134), HEX(10, 28, 54) }, { HEX(46, 62, 126), HEX(14, 20, 46) } },
		{ HEX(90, 170, 220), HEX(40, 92, 150) },
		HEX(156, 224, 255), HEX(226, 241, 253), { HEX(130, 206, 250), HEX(255, 255, 255) }, HEX(255, 255, 255),
	},
	{	// Sunset
		{ RGB(24, 8, 14), RGB(9, 2, 15) },
		{ { RGB(0, 15, 15), RGB(2, 7, 11) }, { RGB(13, 5, 14), RGB(6, 2, 9) } },
		{ RGB(28, 14, 2), RGB(24, 7, 14) },
		RGB(31, 38, 2), RGB(31, 52, 6), { RGB(31, 44, 12), RGB(31, 63, 28) }, COLOR_WHITE,
	},
	{	// Neon
		{ HEX(120, 22, 126), HEX(14, 8, 40) },
		{ { HEX(10, 42, 100), HEX(10, 8, 36) }, { HEX(98, 16, 98), HEX(24, 8, 44) } },
		{ HEX(230, 40, 180), HEX(100, 20, 140) },
		HEX(0, 226, 250), HEX(255, 120, 222), { HEX(0, 214, 240), HEX(214, 250, 255) }, HEX(255, 255, 255),
	},
	{	// Halloween
		{ HEX(196, 78, 10), HEX(44, 22, 58) },
		{ { HEX(70, 32, 96), HEX(24, 12, 36) }, { HEX(104, 48, 14), HEX(36, 16, 20) } },
		{ HEX(230, 100, 0), HEX(130, 50, 10) },
		HEX(124, 222, 60), HEX(255, 150, 24), { HEX(255, 128, 10), HEX(255, 220, 90) }, HEX(255, 255, 255),
	},
	{	// Holidays
		{ HEX(166, 26, 34), HEX(90, 12, 20) },
		{ { HEX(20, 88, 48), HEX(8, 34, 20) }, { HEX(124, 22, 30), HEX(50, 8, 14) } },
		{ HEX(204, 40, 46), HEX(130, 20, 28) },
		HEX(255, 214, 80), HEX(255, 230, 140), { HEX(240, 200, 90), HEX(255, 255, 250) }, HEX(255, 255, 255),
	},
	{	// Shiba
		{ HEX(244, 166, 84), HEX(250, 210, 146) },
		{ { HEX(255, 251, 240), HEX(250, 234, 206) }, { HEX(250, 224, 180), HEX(246, 208, 152) } },
		{ HEX(244, 156, 68), HEX(250, 200, 126) },
		HEX(206, 92, 16), HEX(160, 66, 8), { HEX(172, 72, 12), HEX(62, 38, 22) }, HEX(62, 38, 22),
	},
	{	// Night Red
		{ RGB(6, 12, 6), 0 },
		{ { RGB(2, 4, 2), 0 }, { RGB(2, 4, 2), 0 } },
		{ RGB(10, 20, 10), RGB(6, 12, 6) },
		RGB(26, 52, 26), RGB(24, 48, 24), { RGB(27, 54, 27), COLOR_WHITE }, COLOR_WHITE,
	},
	{	// Night Green
		{ RGB(6, 12, 6), 0 },
		{ { RGB(2, 4, 2), 0 }, { RGB(2, 4, 2), 0 } },
		{ RGB(10, 20, 10), RGB(6, 12, 6) },
		RGB(26, 52, 26), RGB(24, 48, 24), { RGB(27, 54, 27), COLOR_WHITE }, COLOR_WHITE,
	},
};

static const Theme_t Standby = {
	{ 0, 0 }, { { 0, 0 }, { 0, 0 } }, { 0, 0 }, RGB(20, 40, 20), COLOR_WHITE, { COLOR_WHITE, COLOR_WHITE }, COLOR_WHITE,
};

// [on a light screen]
static const uint16_t CardRX[2][2] = { { RGB(2, 36, 8), RGB(0, 15, 6) }, { HEX(130, 226, 130), HEX(214, 250, 206) } };
static const uint16_t CardTX[2][2] = { { RGB(29, 14, 2), RGB(18, 2, 4) }, { HEX(255, 132, 100), HEX(255, 204, 184) } };

static const uint16_t Palettes[2][7] = {
	{ RGB(31, 24, 13), RGB(8, 60, 10), RGB(8, 54, 31), RGB(19, 38, 21), RGB(31, 56, 6), RGB(26, 40, 31), RGB(5, 8, 10) },
	{ HEX(196, 30, 24), HEX(20, 112, 44), HEX(0, 92, 140), HEX(140, 108, 80), HEX(140, 54, 4), HEX(110, 50, 150), HEX(255, 252, 244) },
};

uint16_t gPalette[8];
uint8_t gTheme;
bool gDimmed;
uint16_t gRowBack[128];
uint16_t gRowFore[128];
uint16_t gAccent;
uint16_t gTitle;

static const Theme_t *pTheme = Themes;
static uint8_t bLight;
static uint8_t CurrentLayout;
static uint8_t CardState[2];

uint16_t THEME_Mix(uint16_t A, uint16_t B, uint8_t Part, uint8_t Whole)
{
	uint16_t Color = 0;
	uint8_t Shift;

	for (Shift = 0; Shift < 16; Shift += Shift ? 6 : 5) {
		const int Mask = Shift == 5 ? 63 : 31;
		const int a = (A >> Shift) & Mask;
		const int b = (B >> Shift) & Mask;

		Color |= (uint16_t)((a + (b - a) * Part / Whole) << Shift);
	}

	// The two marks aren't for use as colors
	return Color == COLOR_BACKGROUND || Color == COLOR_FOREGROUND ? 0 : Color;
}

static void Ramp(uint16_t *pRow, uint8_t Y0, uint8_t Y1, const uint16_t *pPair)
{
	uint8_t i;

	for (i = Y0; i <= Y1; i++) {
		pRow[i] = THEME_Mix(pPair[0], pPair[1], i - Y0, Y1 - Y0 + 1);
	}
}

static uint8_t StateOf(uint8_t Vfo)
{
	if (Vfo == gCurrentVfo) {
		if (gRadioMode == RADIO_MODE_TX) {
			return CARD_TX;
		}
		if (gRadioMode == RADIO_MODE_RX) {
			return CARD_RX;
		}
	}
	return Vfo == gSettings.CurrentVfo ? CARD_SELECTED : CARD_IDLE;
}

static void PaintCard(uint8_t Vfo)
{
	static const uint16_t Bright[2] = { RGB(31, 63, 24), RGB(31, 63, 31) };
	const uint8_t Y0 = Vfo ? 0 : 42;
	const uint8_t State = StateOf(Vfo);
	uint16_t Digits[2];
	uint8_t i;

	CardState[Vfo] = State;
	Ramp(gRowBack, Y0, Y0 + 41, gDimmed ? Standby.Status : State == CARD_TX ? CardTX[bLight] : State == CARD_RX ? CardRX[bLight] : pTheme->Card[Vfo]);
	for (i = 0; i < 2; i++) {
		Digits[i] = State >= CARD_RX && !bLight ? Bright[i] : pTheme->Digits[i];
		if (State == CARD_IDLE) {	// the VFO that PTT doesn't use steps back
			Digits[i] = THEME_Mix(Digits[i], pTheme->Card[Vfo][0], 2, 5);
		}
	}
	Ramp(gRowFore, Y0, Y0 + 41, Digits);
	gRowBack[Y0] = State ? gAccent : pTheme->Card[Vfo][0];
}

void THEME_Layout(uint8_t Layout)
{
	static const uint16_t Dawn[3][2] = {
		{ RGB(31, 40, 4), RGB(30, 18, 8) },
		{ RGB(30, 18, 8), RGB(17, 4, 17) },
		{ RGB(17, 4, 17), RGB(2, 2, 10) },
	};
	const uint16_t *pPlain = pTheme->Card[1];
	uint8_t i;

	CurrentLayout = Layout;
	for (i = 0; i < 128; i++) {
		gRowFore[i] = COLOR_INK;
	}
	Ramp(gRowBack, 0, 127, pPlain);
	if (Layout == LAYOUT_BOOT) {
		if (gTheme == THEME_SUNSET && !gDimmed) {
			for (i = 0; i < 3; i++) {
				Ramp(gRowBack, i * 32, i * 32 + 32, Dawn[i]);
			}
		} else {
			const uint16_t Sky[2] = { pTheme->Status[0], pTheme->Card[0][1] };

			Ramp(gRowBack, 0, 96, Sky);
		}
		return;
	}
	if (Layout == LAYOUT_FULL) {	// the spectrum: its title stands on the status bar's colors
		Ramp(gRowBack, 87, 96, pTheme->Status);
		return;
	}
	Ramp(gRowBack, 0, 82, pPlain);
	Ramp(gRowBack, 84, 96, pTheme->Status);
	gRowBack[83] = gAccent;
	switch (Layout) {
	case LAYOUT_MAIN:
		PaintCard(0);
		PaintCard(1);
		break;
	case LAYOUT_MENU:
		Ramp(gRowBack, 29, 50, pTheme->Select);
		for (i = 0; i < 82; i++) {
			if (i < 29 || i > 50) {
				gRowFore[i] = THEME_Mix(COLOR_INK, pPlain[0], 1, 3);
			}
		}
		break;
	case LAYOUT_SETTING:
		Ramp(gRowBack, 56, 75, pTheme->Select);
		break;
	}
}

bool THEME_Card(uint8_t Vfo)
{
	if (CurrentLayout != LAYOUT_MAIN || CardState[Vfo] == StateOf(Vfo)) {
		return false;
	}
	PaintCard(Vfo);
	DISPLAY_Clear(0, 159, Vfo ? 0 : 42, Vfo ? 41 : 82);

	return true;
}

void THEME_Set(uint8_t Theme)
{
	gTheme = Theme % THEME_COUNT;
	pTheme = gDimmed ? &Standby : &Themes[gTheme];
	gAccent = pTheme->Accent;
	gTitle = pTheme->Title;
	bLight = pTheme->Ink != COLOR_WHITE;
	memcpy(gPalette, Palettes[bLight], sizeof(Palettes[0]));
	COLOR_INK = pTheme->Ink;
	if (gDimmed) {
		COLOR_RED = COLOR_GREEN = COLOR_BLUE = COLOR_YELLOW = COLOR_VIOLET = COLOR_WHITE;
	} else if (gTheme >= THEME_NIGHT) {
		COLOR_RED = COLOR_GREEN = COLOR_BLUE = COLOR_YELLOW = COLOR_VIOLET = RGB(27, 54, 27);
	}
	THEME_Layout(CurrentLayout);
}

uint16_t THEME_Meter(uint8_t Level, uint8_t Full)
{
	const uint8_t Half = Full / 2;

	if (gTheme >= THEME_NIGHT || gDimmed) {
		return THEME_Mix(RGB(12, 24, 12), COLOR_WHITE, Level, Full);
	}

	if (Level < Half) {
		return THEME_Mix(RGB(2, 58, 6), RGB(31, 60, 0), Level, Half);
	}
	return THEME_Mix(RGB(31, 60, 0), RGB(31, 4, 2), Level - Half, Full - Half);
}

uint16_t THEME_Heat(uint8_t Level, uint8_t Full)
{
	static const uint16_t Stops[6] = {
		RGB(0, 0, 8), RGB(3, 8, 28), RGB(0, 48, 26), RGB(10, 60, 4), RGB(31, 50, 0), RGB(31, 6, 2),
	};
	uint16_t Position;

	if (gTheme >= THEME_NIGHT || gDimmed) {
		return THEME_Mix(RGB(2, 4, 2), COLOR_WHITE, Level < Full ? Level : Full, Full);
	}
	Position = (Level < Full ? Level : Full - 1) * 5;

	return THEME_Mix(Stops[Position / Full], Stops[Position / Full + 1], Position % Full, Full);
}

void THEME_Chip(uint8_t X, uint8_t Vfo, const char *pString, uint8_t Size, uint16_t Color)
{
	const uint8_t Y = 44 - (Vfo * 42);	// just above the line at the bottom of the card

	if (gDimmed) {
		Color = 0;
	}
	// Around the text only, so that it doesn't flicker
	DISPLAY_Fill(X - 2, X - 1, Y - 1, Y + 7, Color);
	DISPLAY_Fill(X, X + (Size * 6), Y - 1, Y - 1, Color);
	DISPLAY_Fill(X + (Size * 6), X + (Size * 6), Y, Y + 7, Color);
	gColorBackground = Color;
	gColorForeground = COLOR_WHITE;
	UI_DrawSmallString(X, Y, pString, Size);
	gColorBackground = COLOR_BACKGROUND;
}
