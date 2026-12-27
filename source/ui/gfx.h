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

#ifndef BOARD_DISPLAY_H
#define BOARD_DISPLAY_H

#include <stdint.h>

// RGB565
#define COLOR_RGB(r, g, b) ((r & 0x1F) | (((g) & 0x3F) << 5) | (((b) & 0x1F) << 11))

// Marks, not colors: the display driver puts the color of the current row there (see ui/theme.h)
#define COLOR_BACKGROUND	0x0001
#define COLOR_FOREGROUND	0x0002

// These follow the theme: dark ones on a light screen
#define COLOR_RED	gPalette[0]
#define COLOR_GREEN	gPalette[1]
#define COLOR_BLUE	gPalette[2]
#define COLOR_GREY	gPalette[3]
#define COLOR_YELLOW	gPalette[4]
#define COLOR_VIOLET	gPalette[5]
#define COLOR_PANEL	gPalette[6]	// dialogs
#define COLOR_INK	gPalette[7]	// plain text

#define COLOR_WHITE	COLOR_RGB(31, 63, 31)

extern uint16_t gPalette[8];
extern uint16_t gColorForeground;
extern uint16_t gColorBackground;

void DISPLAY_FillColor(uint16_t Color);
void DISPLAY_Fill(uint8_t X0, uint8_t X1, uint8_t Y0, uint8_t Y1, uint16_t Color);
void DISPLAY_Clear(uint8_t X0, uint8_t X1, uint8_t Y0, uint8_t Y1);
void DISPLAY_DrawRectangle0(uint8_t X, uint8_t Y, uint8_t W, uint8_t H, uint16_t Color);
void DISPLAY_DrawRectangle1(uint8_t X, uint8_t Y, uint8_t H, uint8_t W, uint16_t Color);
void UI_SetColors(void);

#endif

