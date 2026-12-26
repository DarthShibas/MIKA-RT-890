/* MIKA for the Radtel RT-890. Copyright 2026 The MIKA Project. Apache License 2.0, see LICENSE. */
#include <string.h>
#include "misc.h"
#include "app/radio.h"
#include "radio/settings.h"
#include "radio/scheduler.h"
#include "ui/dialog.h"
#include "ui/gfx.h"
#include "ui/helper.h"

void UI_DrawDialogText(UI_DialogText_t Text, bool bSet)
{
	// Title, what it is when set, what it is when not
	static const char Texts[][3][15] = {
		[DIALOG_AM_FIX]          = { "AM Fix",        "On",         "Off" },
		[DIALOG_TX_PRIORITY]     = { "TX Priority",   "Busy",       "Edit" },
		[DIALOG_VOX]             = { "VOX",           "On",         "Off" },
		[DIALOG_TX_POWER]        = { "TX Power" },
		[DIALOG_DUAL_STANDBY]    = { "Dual Standby",  "On",         "Off" },
		[DIALOG_KEY_BEEP]        = { "Key Beep",      "On",         "Off" },
		[DIALOG_TOGGLE_SCANLIST] = { "Scan List",     "CH Added",   "CH Removed" },
		[DIALOG_PLEASE_CHARGE]   = { "Battery Low",   "Please Charge!" },
		[DIALOG_NO_CH_AVAILABLE] = { "Memory",        "No Channels" },
		[DIALOG_NO_TX]           = { "Can't Transmit", "Receive Only", "Band Is Off" },
		[DIALOG_TIME_LIMIT]      = { "Time Limit",    "TX Stopped" },
		[DIALOG_SCAN_EMPTY]      = { "Scan",          "No Channels" },
		[DIALOG_ERASE]           = { "Erase All?",    "MENU = Yes" },
		[DIALOG_FM_PRESET]       = { "FM Preset",     "Added",      "Removed" },
		[DIALOG_TX_WAIT]         = { "Can't Transmit", "Channel Busy", "Battery Low" },
	};
	const char *pTitle = Texts[Text][0];
	const char *pText = Text == DIALOG_TX_POWER ? UI_PowerNames[CHANNELS_GetPower(&gVfoState[gSettings.CurrentVfo])] : Texts[Text][bSet ? 1 : 2];

	UI_DrawDialog();
	gColorBackground = COLOR_PANEL;
	gColorForeground = COLOR_YELLOW;
	UI_DrawString(80 - (strlen(pTitle) * 4), 57, pTitle, strlen(pTitle));
	gColorForeground = Text >= DIALOG_PLEASE_CHARGE && Text != DIALOG_FM_PRESET ? COLOR_RED : bSet ? COLOR_GREEN : COLOR_BLUE;
	UI_DrawString(80 - (strlen(pText) * 4), 38, pText, strlen(pText));
	gColorBackground = COLOR_BACKGROUND;
	gColorForeground = COLOR_FOREGROUND;

	gRedrawScreen = true;
	VOX_Timer = 1200;
}
