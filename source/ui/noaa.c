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

#include "helper/helper.h"
#include "misc.h"
#include "radio/channels.h"
#include "ui/font.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/noaa.h"
#include "ui/theme.h"

void UI_DrawNOAA(uint8_t Channel)
{
	char Name[3] = "WX";

	gColorForeground = COLOR_INK;
	Int2Ascii(NOAA_Frequencies[Channel] / 100, 6);
	gShortString[6] = gShortString[5];
	gShortString[5] = gShortString[4];
	gShortString[4] = gShortString[3];
	gShortString[3] = '.';
	FONT_DrawBig(8, 28, gShortString, 7);
	gColorForeground = gAccent;
	UI_DrawString(126, 46, "MHz", 3);
	Name[2] = '1' + Channel;
	gColorBackground = COLOR_RGB(2, 28, 26);
	gColorForeground = COLOR_WHITE;
	DISPLAY_Fill(122, 152, 63, 80, gColorBackground);
	UI_DrawString(125, 80, Name, 3);
	gColorBackground = COLOR_BACKGROUND;
	for (uint8_t i = 0; i < NOAA_COUNT; i++) {
		DISPLAY_Fill(8 + (i * 21), 24 + (i * 21), 8, 15, i == Channel ? THEME_Heat(4 + i, 11) : THEME_Mix(gRowBack[8], COLOR_INK, 1, 5));
	}
	gColorForeground = COLOR_FOREGROUND;
	gScreenMode = SCREEN_NOAA;
}
