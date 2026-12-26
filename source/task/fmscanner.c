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

	#include "app/fm.h"
#include "driver/speaker.h"
#include "misc.h"
#include "radio/scheduler.h"
#include "radio/settings.h"
#include "task/fmscanner.h"
#include "ui/helper.h"

void Task_CheckScannerFM(void)
{
	static uint8_t n;

	if (gFM_Mode < FM_MODE_PLAY || !SCHEDULER_CheckTask(TASK_FM_SCANNER)) {
		return;
	}

	SCHEDULER_ClearTask(TASK_FM_SCANNER);

	if (gFM_Mode == FM_MODE_PLAY) {
		if (!(++n & 7) && gScreenMode == SCREEN_MAIN && !gFmList) {
			FM_DrawSignal();
		}
		return;
	}
	if (FM_CheckSignal()) {
		FM_Play();
		return;
	}
	FM_SeekStep();
}
