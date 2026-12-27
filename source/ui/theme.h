/* MIKA for the Radtel RT-890. Copyright 2026 The MIKA Project. Apache License 2.0, see LICENSE. */
#ifndef UI_THEME_H
#define UI_THEME_H

#include <stdbool.h>
#include <stdint.h>

// The screen is painted row by row in color: COLOR_BACKGROUND and COLOR_FOREGROUND are not colors but marks, which the
// display driver replaces with the current row's entry in these tables (see ST7735S_SendU16)
extern uint16_t gRowBack[128];
extern uint16_t gRowFore[128];

enum {
	LAYOUT_MAIN = 0,	// status bar and one card per VFO
	LAYOUT_MENU,		// the middle row is the selected one
	LAYOUT_SETTING,		// title on top, choices below
	LAYOUT_PLAIN,		// status bar and one area
	LAYOUT_FULL,		// one area, no status bar
	LAYOUT_BOOT,
};

enum {
	CARD_IDLE = 0,
	CARD_SELECTED,
	CARD_RX,
	CARD_TX,
};

enum {
	THEME_DEFAULT = 0,	// black, white and blue: the same on every radio. A new or reset radio starts with it
	THEME_SPRING, THEME_SUMMER, THEME_AUTUMN, THEME_WINTER, THEME_SUNSET, THEME_NEON, THEME_HALLOWEEN, THEME_HOLIDAYS,
	THEME_SHIBA,
	THEME_NIGHT,		// from here on for night vision: the display driver turns every color into red or green
	THEME_RED = THEME_NIGHT,
	THEME_GREEN,
	THEME_COUNT
};

extern const char ThemeNames[THEME_COUNT][12];
extern uint8_t gTheme;
extern bool gDimmed;		// the standby screen: white on black whatever the theme
extern uint16_t gAccent;	// frames, arrows, selected things
extern uint16_t gTitle;		// names

void THEME_Set(uint8_t Theme);
void THEME_Layout(uint8_t Layout);
// The card of a VFO takes the color of its state. True when that changed: its area has been cleared
bool THEME_Card(uint8_t Vfo);
uint16_t THEME_Mix(uint16_t A, uint16_t B, uint8_t Part, uint8_t Whole);
uint16_t THEME_Heat(uint8_t Level, uint8_t Full);	// blue - green - yellow - red
uint16_t THEME_Meter(uint8_t Level, uint8_t Full);	// green - yellow - red
void THEME_Chip(uint8_t X, uint8_t Vfo, const char *pString, uint8_t Size, uint16_t Color);

#endif
