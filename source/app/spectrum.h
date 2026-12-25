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

#ifndef RADIO_SPECTRUM_H
#define RADIO_SPECTRUM_H

enum {
	STEPS_128,
	STEPS_64,
	STEPS_32,
	STEPS_16,
	STEPS_COUNT,
};

static const char StepStrings[][5] = {
		"0.25K",
		"1.25K",
		"2.5K ",
		"5K   ",
		"6.25K",
		"10K  ",
		"12.5K",
		"20K  ",
		"25K  ",
		"50K  ",
		"100K ",
		"500K ",
		"1M   ",
		"5M   "
};

static const char Mode[3][2] = {
		"FM",
		"AM",
		"SB",
};

typedef struct FreqPreset {
	char Name[14];
	uint8_t StepSizeIndex;
	uint8_t ModulationType:4;	// 0=FM, 1=AM, 2=SSB
	uint8_t bNarrow:4;
	uint32_t StartFreq;
	uint32_t EndFreq;
} FreqPreset;

static const FreqPreset FreqPresets[] = {
	{"16M BROADCAST", 3, 1, 1, 1748000, 1790000},
	{"17M HAM BAND", 1, 2, 1, 1806800, 1816800},
	{"15M BROADCAST", 3, 1, 1, 1890000, 1902000},
	{"15M HAM BAND", 1, 2, 1, 2100000, 2144990},
	{"13M BROADCAST", 3, 1, 1, 2145000, 2185000},
	{"12M HAM BAND", 1, 2, 1, 2489000, 2499000},
	{"11M BROADCAST", 3, 1, 1, 2567000, 2610000},
	{"CB", 3, 0, 1, 2697500, 2799990},
	{"10M HAM BAND", 1, 2, 1, 2800000, 2970000},
	{"6M HAM BAND", 3, 2, 1, 5000000, 5400000},
	{"AIR BAND VOICE", 8, 1, 1, 11800000, 13700000},
	{"2M HAM BAND", 8, 0, 0, 14400000, 14800000},
	{"RAILWAY", 8, 0, 0, 15175000, 15599990},
	{"MARINE", 8, 0, 0, 15600000, 16202500},
	{"NOAA WEATHER", 8, 0, 0, 16240000, 16257500},
	{"1.25M HAM BAND", 8, 0, 0, 22200000, 22500000},
	{"SATCOM", 8, 0, 0, 24300000, 27000000},
	{"70CM HAM 1", 8, 0, 0, 42000000, 43500000},
	{"70CM HAM 2", 8, 0, 0, 43500000, 45000000},
	{"FRS-GMRS 462", 6, 0, 1, 46256250, 46272500},
	{"FRS-GMRS 467", 6, 0, 1, 46756250, 46771250},
	{"33CM HAM BAND", 8, 0, 0, 90200000, 92800000},
	{"23CM HAM BAND", 8, 0, 0, 124000000, 130000000},
};

void APP_Spectrum(void);

#endif
