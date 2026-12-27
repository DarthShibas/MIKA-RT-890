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
	// Shiba: images/icon.png
	0x7C, 0x4C, 8, 10, 51, 14, 14, 16, 11, 18, 10, 22, 11, 36, 25, 43, 35, 43, 51,
	0x7C, 0x4C, 8, 60, 32, 51, 32, 43, 35, 10, 51, 2, 68, 0, 80, 1, 84, 60, 85,
	0xF6, 0x2A, 4, 21, 19, 34, 35, 27, 39, 19, 45,
	0xBF, 0xEF, 11, 2, 68, 11, 77, 18, 82, 27, 84, 60, 84, 60, 120, 48, 120, 31, 114, 15, 104, 4, 91, 0, 80,
	0xBF, 0xEF, 5, 32, 84, 43, 74, 48, 73, 52, 76, 55, 84,
	0xBF, 0xEF, 5, 34, 49, 39, 46, 47, 52, 42, 56, 36, 54,
	0x03, 0x21, 8, 35, 60, 39, 60, 43, 64, 43, 67, 39, 71, 35, 71, 32, 67, 32, 64,
	0x03, 0x21, 5, 60, 84, 53, 84, 50, 89, 53, 94, 60, 97,
	0x03, 0x21, 4, 44, 102, 47, 100, 53, 104, 52, 107,
	0x03, 0x21, 7, 52, 107, 53, 104, 57, 102, 58, 97, 60, 97, 60, 103, 57, 106,
	0, 0, 0,
	// Leaf
	0x7F, 0x66, 4, 57, 92, 60, 92, 60, 131, 57, 131,
	0xD9, 0x11, 5, 60, 80, 30, 80, 20, 106, 42, 98, 60, 108,
	0xDD, 0x12, 7, 60, 40, 34, 44, 10, 26, 16, 50, 2, 60, 26, 82, 60, 98,
	0x7F, 0x1C, 5, 60, 2, 54, 18, 44, 18, 48, 44, 60, 64,
	0x7F, 0x66, 4, 58, 26, 60, 26, 60, 108, 58, 108,
	0x7F, 0x66, 4, 60, 84, 60, 80, 20, 42, 18, 45,
	0, 0, 0,
	// Flower
	0x47, 0x45, 4, 57, 60, 60, 60, 60, 131, 57, 131,
	0x47, 0x45, 4, 58, 126, 48, 96, 24, 84, 30, 112,
	0xDF, 0xB3, 6, 56, 44, 38, 12, 20, 12, 9, 28, 20, 44, 56, 52,
	0xDF, 0xB3, 6, 56, 46, 22, 50, 16, 66, 30, 82, 48, 76, 60, 54,
	0x3F, 0xCD, 5, 60, 2, 47, 8, 44, 24, 54, 46, 60, 46,
	0x3F, 0xCD, 4, 60, 50, 53, 62, 52, 78, 60, 84,
	0xBF, 0x3E, 5, 60, 30, 50, 34, 45, 44, 50, 54, 60, 58,
	0, 0, 0,
	// Sun
	0x5F, 0x1D, 3, 60, 2, 53, 26, 60, 26,
	0x5F, 0x1D, 3, 60, 130, 53, 106, 60, 106,
	0x5F, 0x1D, 3, 1, 66, 24, 59, 24, 73,
	0x5F, 0x1D, 3, 16, 22, 38, 36, 29, 45,
	0x5F, 0x1D, 3, 16, 110, 29, 87, 38, 96,
	0xFF, 0x2D, 7, 60, 31, 44, 35, 32, 49, 28, 66, 32, 83, 44, 97, 60, 101,
	0x5F, 0x6F, 6, 60, 42, 47, 47, 39, 58, 39, 74, 47, 85, 60, 90,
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
	// Turkey in a Santa hat, with fireworks for a tail
	0x3B, 0x29, 4, 43, 87, 14, 87, 4, 97, 18, 101,
	0xDF, 0xE7, 4, 15, 91, 9, 96, 16, 96, 23, 92,
	0x04, 0x4D, 4, 42, 79, 17, 67, 3, 72, 14, 81,
	0xDF, 0xE7, 4, 15, 71, 8, 73, 14, 77, 23, 75,
	0x5F, 0x36, 4, 45, 72, 27, 50, 12, 49, 19, 62,
	0xDF, 0xE7, 4, 24, 54, 17, 52, 21, 58, 29, 60,
	0x3B, 0x29, 4, 51, 66, 44, 39, 31, 32, 31, 46,
	0xDF, 0xE7, 4, 39, 41, 34, 36, 35, 44, 41, 49,
	0x04, 0x4D, 4, 58, 64, 60, 36, 54, 24, 48, 38,
	0xDF, 0xE7, 4, 58, 36, 54, 29, 53, 37, 56, 44,
	0xA8, 0xFC, 4, 3, 80, 0, 84, 3, 88, 6, 84,
	0x5F, 0x36, 4, 8, 56, 5, 60, 8, 64, 11, 60,
	0xA8, 0xFC, 4, 22, 36, 19, 40, 22, 44, 25, 40,
	0x5F, 0x36, 4, 41, 24, 38, 28, 41, 32, 44, 28,
	0x1F, 0x1D, 4, 44, 118, 52, 118, 52, 131, 40, 131,
	0x51, 0x22, 7, 60, 58, 46, 64, 36, 80, 34, 98, 40, 114, 52, 123, 60, 124,
	0xF8, 0x3B, 5, 60, 74, 50, 80, 46, 92, 49, 106, 60, 114,
	0x51, 0x22, 5, 60, 38, 50, 41, 46, 50, 48, 60, 60, 66,
	0xFF, 0xFF, 4, 49, 46, 57, 46, 57, 55, 49, 55,
	0xA2, 0x18, 4, 53, 48, 57, 48, 57, 54, 53, 54,
	0x5F, 0x1D, 3, 53, 56, 60, 56, 60, 65,
	0x3B, 0x29, 4, 60, 62, 57, 65, 57, 73, 60, 75,
	0x3B, 0x29, 4, 60, 14, 54, 18, 46, 38, 60, 38,
	0xFF, 0xFF, 4, 43, 36, 60, 34, 60, 42, 43, 43,
	0xFF, 0xFF, 5, 60, 6, 55, 8, 54, 13, 56, 17, 60, 18,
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

static const uint16_t ArtOfTheme[THEME_COUNT] = { 0, 242, 334, 163, 868, 0, 788, 414, 500, 0, 0, 0 };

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
