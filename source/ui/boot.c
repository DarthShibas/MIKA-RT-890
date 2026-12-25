/* MIKA for the Radtel RT-890. Copyright 2026 The MIKA Project. Apache License 2.0, see LICENSE. */
#include "driver/battery.h"
#include "driver/beep.h"
#include "driver/delay.h"
#include "driver/speaker.h"
#include "helper/helper.h"
#include "misc.h"
#include "radio/settings.h"
#include "ui/boot.h"
#include "ui/font.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/theme.h"
#include "ui/version.h"

// The picture of each theme. Every shape is its color, its number of points and its points, from the top left:
// the left half, X = 60 is the middle
static const uint8_t Art[] = {
	// Shiba
	0x7C, 0x44, 3, 0, 0, 45, 36, 2, 79,
	0x7C, 0x44, 5, 45, 36, 60, 36, 60, 119, 52, 119, 2, 79,
	0xD6, 0x2A, 3, 9, 16, 36, 37, 10, 50,
	0xBF, 0xE7, 4, 26, 59, 40, 50, 46, 54, 42, 60,
	0xBF, 0xE7, 3, 2, 79, 52, 117, 56, 131,
	0x03, 0x21, 4, 19, 64, 45, 75, 45, 88, 19, 81,
	0x03, 0x21, 4, 52, 118, 60, 118, 60, 131, 57, 131,
	0, 0, 0,
	// Tube
	0xFD, 0xB6, 5, 60, 2, 40, 6, 26, 26, 26, 98, 60, 98,
	0xE7, 0x08, 5, 60, 7, 43, 11, 31, 29, 31, 92, 60, 92,
	0x92, 0x02, 5, 60, 20, 46, 24, 38, 40, 38, 84, 60, 84,
	0x5F, 0x2E, 4, 46, 34, 52, 34, 52, 88, 46, 88,
	0x7F, 0x87, 4, 46, 34, 60, 34, 60, 40, 46, 40,
	0x36, 0x3C, 4, 20, 98, 60, 98, 60, 116, 20, 116,
	0x9A, 0xCE, 4, 30, 116, 35, 116, 35, 131, 30, 131,
	0x9A, 0xCE, 4, 49, 116, 54, 116, 54, 131, 49, 131,
	0, 0, 0,
	// Scope
	0xAB, 0x54, 4, 0, 18, 60, 18, 60, 114, 0, 114,
	0xC0, 0x08, 4, 6, 24, 60, 24, 60, 108, 6, 108,
	0xC3, 0x2A, 4, 6, 65, 60, 65, 60, 67, 6, 67,
	0xC3, 0x2A, 4, 32, 24, 34, 24, 34, 108, 32, 108,
	0xED, 0x87, 4, 8, 68, 20, 34, 26, 34, 14, 68,
	0xED, 0x87, 4, 21, 34, 26, 34, 43, 98, 38, 98,
	0xED, 0x87, 4, 38, 98, 43, 98, 60, 38, 57, 34,
	0x27, 0x3B, 4, 20, 114, 28, 114, 24, 131, 14, 131,
	0, 0, 0,
	// Pumpkin
	0xEB, 0x3D, 4, 52, 8, 60, 6, 60, 32, 55, 32,
	0x1F, 0x14, 7, 60, 28, 30, 26, 8, 42, 1, 72, 9, 102, 32, 119, 60, 119,
	0xD9, 0x0A, 6, 30, 28, 34, 28, 25, 74, 33, 117, 28, 116, 20, 74,
	0x1F, 0x57, 3, 18, 72, 33, 46, 46, 72,
	0x1F, 0x57, 3, 54, 82, 60, 70, 60, 82,
	0x1F, 0x57, 4, 14, 86, 60, 94, 60, 107, 28, 101,
	0x1F, 0x14, 4, 40, 88, 49, 88, 49, 97, 40, 97,
	0, 0, 0,
	// Tree
	0x2F, 0x1A, 4, 53, 112, 60, 112, 60, 131, 53, 131,
	0x03, 0x3C, 3, 60, 58, 4, 114, 60, 114,
	0xE4, 0x44, 3, 60, 34, 14, 84, 60, 84,
	0xC7, 0x55, 3, 60, 12, 25, 54, 60, 54,
	0x1F, 0x47, 6, 60, 0, 53, 10, 47, 11, 53, 17, 51, 25, 60, 20,
	0xFF, 0x39, 4, 39, 68, 45, 68, 45, 75, 39, 75,
	0x1F, 0x47, 4, 24, 100, 30, 100, 30, 107, 24, 107,
	0x4B, 0xFD, 4, 46, 94, 52, 94, 52, 101, 46, 101,
	0x4B, 0xFD, 4, 48, 44, 53, 44, 53, 50, 48, 50,
	0, 0, 0,
	// Bars
	0xA0, 0xF6, 4, 5, 62, 19, 62, 19, 131, 5, 131,
	0x1F, 0xCA, 4, 25, 22, 39, 22, 39, 131, 25, 131,
	0xA0, 0xF6, 4, 45, 78, 55, 78, 55, 131, 45, 131,
	0x1F, 0xCA, 4, 57, 6, 60, 6, 60, 131, 57, 131,
	0xFF, 0xFF, 4, 25, 14, 39, 14, 39, 17, 25, 17,
	0xFF, 0xFF, 4, 5, 54, 19, 54, 19, 57, 5, 57,
	0xFF, 0xFF, 4, 45, 70, 55, 70, 55, 73, 45, 73,
	0, 0, 0,
	// Flake
	0x13, 0xFF, 4, 57, 0, 60, 0, 60, 131, 57, 131,
	0x13, 0xFF, 4, 3, 35, 6, 30, 60, 62, 60, 69,
	0x13, 0xFF, 4, 3, 96, 6, 101, 60, 69, 60, 62,
	0x13, 0xFF, 4, 43, 8, 47, 5, 60, 22, 60, 29,
	0x13, 0xFF, 4, 43, 123, 47, 126, 60, 109, 60, 102,
	0x13, 0xFF, 4, 21, 20, 26, 20, 29, 45, 24, 42,
	0x13, 0xFF, 4, 21, 111, 26, 111, 29, 86, 24, 89,
	0x13, 0xFF, 4, 2, 55, 2, 50, 26, 43, 29, 48,
	0x13, 0xFF, 4, 2, 76, 2, 81, 26, 88, 29, 83,
	0xFF, 0xFF, 4, 60, 56, 52, 60, 52, 71, 60, 75,
	0, 0, 0,
};

static const uint16_t ArtOfTheme[THEME_COUNT] = { 0, 76, 173, 264, 0, 350, 450, 530, 0 };

// 120 wide and 131 high at scale 256. Y is the bottom row
void UI_DrawArt(uint8_t X, uint8_t Y, uint8_t Scale)
{
	const uint8_t Height = (131 * Scale) >> 8;
	const uint8_t Width = (120 * Scale) >> 8;
	const uint8_t *p = &Art[ArtOfTheme[gTheme]];
	uint8_t i, y;

	for (; p[2]; p += 3 + (p[2] * 2)) {
		const uint16_t Color = p[0] | (p[1] << 8);
		const uint8_t Count = p[2];

		for (y = 0; y <= Height; y++) {
			const int Line = (y * 256) / Scale;
			int Min = 255;
			int Max = -1;

			for (i = 0; i < Count; i++) {
				const uint8_t *a = p + 3 + (i * 2);
				const uint8_t *b = p + 3 + (((i + 1) % Count) * 2);

				if (a[1] > b[1]) {
					const uint8_t *t = a;

					a = b;
					b = t;
				}
				if (Line >= a[1] && Line <= b[1] && a[1] != b[1]) {
					const int x = a[0] + ((b[0] - a[0]) * (Line - a[1])) / (b[1] - a[1]);

					if (x < Min) {
						Min = x;
					}
					if (x > Max) {
						Max = x;
					}
				}
			}
			if (Max >= 0) {
				const uint8_t Row = Y + Height - y;

				Min = (Min * Scale) >> 8;
				Max = (Max * Scale) >> 8;
				DISPLAY_Fill(X + Min, X + Max, Row, Row, Color);
				DISPLAY_Fill(X + Width - Max, X + Width - Min, Row, Row, Color);
			}
		}
	}
}

static void PlayStartupTone(void)
{
	static const uint16_t Tones[4] = { 660, 880, 1100, 1320 };
	uint8_t i;

	BEEP_Enable();
	SPEAKER_TurnOn(SPEAKER_OWNER_SYSTEM);
	for (i = 0; i < 4; i++) {
		BEEP_SetFrequency(Tones[i]);
		DELAY_WaitMS(90);
	}
	BEEP_Disable();
	SPEAKER_TurnOff(SPEAKER_OWNER_SYSTEM);
}

static void UI_DrawSmallCaps(uint8_t X, uint8_t Y, const char *pText)
{
	for (; *pText; pText++, X += 6) {
		UI_DrawSmallCharacter(X, Y, *pText >= 'a' ? *pText - 32 : *pText);
	}
}

void UI_DrawBoot(void)
{
	uint8_t i;

	THEME_Layout(LAYOUT_BOOT);
	DISPLAY_FillColor(COLOR_BACKGROUND);
	SCREEN_TurnOn();
	if (gSettings.DisplayLogo) {
		// Stars, snow, sparks
		for (i = 0; i < 24; i++) {
			const uint8_t X = 3 + ((i * 97U) % 153);
			const uint8_t Y = 20 + ((i * 61U) % 74);

			DISPLAY_Fill(X - 1, X + 1, Y, Y, gAccent);
			DISPLAY_Fill(X, X, Y - 1, Y + 1, gTitle);
		}
		UI_DrawArt(4, 21, 140);
		gColorForeground = COLOR_INK;
		FONT_DrawBig(82, 54, "MIKA", 4);
		gColorForeground = COLOR_YELLOW;
		UI_DrawSmallString(82, 42, "RT-890 " MIKA_VERSION, sizeof("RT-890 " MIKA_VERSION) - 1);
		for (i = 0; i < 64; i++) {
			DISPLAY_Fill(82 + i, 82 + i, 36, 38, THEME_Heat(12 + i, 80));
		}
	}
	gColorForeground = COLOR_INK;
	if (gSettings.DisplayLogo) {
		UI_DrawSmallCaps(82, 26, ThemeNames[gTheme]);
	}
	if (gSettings.DisplayVoltage) {
		Int2Ascii(gBatteryVoltage, 2);
		gShortString[2] = gShortString[1];
		gShortString[1] = '.';
		gShortString[3] = 'V';
		UI_DrawSmallString(134, 88, gShortString, 4);
	}
	if (gSettings.DisplayLabel) {
		// In the middle, whatever its length
		uint8_t Length = 16;

		while (Length && (WelcomeString[Length - 1] == ' ' || WelcomeString[Length - 1] < '!' || WelcomeString[Length - 1] > '~')) {
			Length--;
		}
		gColorForeground = COLOR_INK;
		UI_DrawString(80 - (Length * 4), 17, WelcomeString, Length);
	}
	if (gSettings.StartupRingTone) {
		PlayStartupTone();
	}
	if (gSettings.DisplayLogo || gSettings.DisplayLabel || gSettings.DisplayVoltage) {
		DELAY_WaitMS(1500);
	}
	gColorForeground = COLOR_FOREGROUND;
}
