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

#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/theme.h"
#include "ui/version.h"

void UI_DrawVersion(void)
{
	UI_DrawArt(100, 4, 96);
	gColorForeground = gTitle;
	UI_DrawString(8, 50, "MIKA " MIKA_VERSION, sizeof("MIKA " MIKA_VERSION) - 1);
	gColorForeground = COLOR_GREY;
	UI_DrawSmallString(8, 20, "RADTEL RT-890", 13);
	UI_DrawSmallString(8, 8, "FREE SOFTWARE", 13);
	gColorForeground = COLOR_FOREGROUND;
}

