/* MIKA for the Radtel RT-890. Copyright 2026 The MIKA Project. Apache License 2.0, see LICENSE. */
#ifndef DRIVER_BACKLIGHT_H
#define DRIVER_BACKLIGHT_H

#include <stdint.h>

enum {
	BACKLIGHT_OFF = 0,
	// 1 to 4: dimmed
	BACKLIGHT_FULL = 5,
};

void BACKLIGHT_Set(uint8_t Level);

#endif
