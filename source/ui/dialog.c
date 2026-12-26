/* MIKA for the Radtel RT-890. Copyright 2026 The MIKA Project. Apache License 2.0, see LICENSE. */
#include <string.h>
#include "misc.h"
#include "app/radio.h"
#include "radio/settings.h"
#include "radio/scheduler.h"
#include "ui/dialog.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/menu.h"

void UI_DrawDialogText(UI_DialogText_t Text, bool bSet)
{
	// Title, what it is when set, what it is when not
	static const char Texts[] =	// in the order of UI_DialogText_t
		"TX priority\0" "Busy\0" "Edit\0"
		"VOX\0" "On\0" "Off\0"
		"AM Fix\0" "On\0" "Off\0"
		"Power\0" "\0" "\0"	// low, medium or high
		"Dual watch\0" "On\0" "Off\0"
		"Scan List\0" "CH Added\0" "CH Removed\0"
		"Key beep\0" "On\0" "Off\0"
		"Battery Low\0" "Please Charge!\0" "\0"
		"Memory\0" "No Channels\0" "\0"
		"Can't Transmit\0" "Receive Only\0" "Band Is Off\0"
		"Can't Transmit\0" "Channel Busy\0" "Battery Low\0"
		"Time Limit\0" "TX Stopped\0" "\0"
		"Scan\0" "No Channels\0" "\0"
		"Erase All?\0" "MENU = Yes\0" "\0"
		"FM Preset\0" "Added\0" "Removed\0"
		"";
	const char *pTitle = UI_Nth(Texts, Text * 3);
	const char *pText = Text == DIALOG_TX_POWER ? UI_PowerNames[CHANNELS_GetPower(&gVfoState[gSettings.CurrentVfo])] : UI_Nth(Texts, (Text * 3) + (bSet ? 1 : 2));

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
