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

#include "app/flashlight.h"
	#include "app/fm.h"
#include "app/menu.h"
#include "app/radio.h"
#include "driver/audio.h"
#include "driver/beep.h"
#include "driver/key.h"
#include "driver/pins.h"
#include "helper/dtmf.h"
#include "helper/helper.h"
#include "helper/inputbox.h"
#include "misc.h"
#include "radio/scheduler.h"
#include "radio/settings.h"
#include "task/alarm.h"
#include "task/keyaction.h"
#include "task/keys.h"
#include "task/lock.h"
	#include "task/noaa.h"
#include "task/screen.h"
#include "task/vox.h"
#include "ui/dialog.h"
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/main.h"
#include "ui/vfo.h"

bool bBeep740;

static void FM_AppendDigit(char Digit)
{
	if (gInputBoxWriteIndex == 0) {
		INPUTBOX_Pad(0, 10);
		if (Digit > 1) {
			gInputBox[gInputBoxWriteIndex] = 0;
			gInputBoxWriteIndex = 1;
		}
	}
	gInputBox[gInputBoxWriteIndex++] = Digit;
	gInputBoxWriteIndex %= 4U;
	UI_DrawDecimal(gInputBox);
	if (gInputBoxWriteIndex == 0) {
		FM_UpdateFrequency();
	}
}

static void CHANNEL_AppendDigit(char Digit)
{
	if (gInputBoxWriteIndex == 0) {
		INPUTBOX_Pad(0, '-');
	}
	gInputBox[gInputBoxWriteIndex++] = Digit;
	gInputBoxWriteIndex %= 3U;
	UI_DrawDigits(gInputBox, gSettings.CurrentVfo);
	if (gInputBoxWriteIndex == 0) {
		CHANNELS_UpdateChannel();
	}
}

static void VFO_AppendDigit(char Digit)
{
	if (gInputBoxWriteIndex == 0) {
		INPUTBOX_Pad(0, 10);
	}
	gInputBox[gInputBoxWriteIndex++] = Digit;
	gInputBoxWriteIndex %= 8U;
	UI_DrawFrequencyEx(gInputBox, gSettings.CurrentVfo, gFrequencyReverse);
	if (gInputBoxWriteIndex == 0) {
		CHANNELS_UpdateVFO();
	}
}

void MAIN_KeyHandler(KEY_t Key)
{
	uint8_t Vfo = 1;

	VOX_Timer = 0;
	Task_UpdateScreen();
	if (gScannerMode && Key != KEY_UP && Key != KEY_DOWN && Key != KEY_MENU && Key != KEY_EXIT) {
		SETTINGS_SaveState();
		return;
	}

	if (gScannerMode && (Key == KEY_MENU || Key == KEY_EXIT)) {
		// Stay on the station that is being heard, or else on the channel it is at
		SETTINGS_SaveState();
		if (gRadioMode == RADIO_MODE_RX) {
			gpio_bits_set(GPIOA, BOARD_GPIOA_LED_GREEN);
		}
		BEEP_Play(740, 3, 80);
		return;
	}

	if (gFM_Mode == FM_MODE_STANDBY) {
		// A channel interrupts the FM radio: EXIT goes back to that, the other keys have nothing to do
		if (Key == KEY_EXIT) {
			RADIO_CancelMode();
			if (gFM_Mode == FM_MODE_STANDBY) {
				FM_Resume();
			}
			BEEP_Play(440, 4, 80);
		}
		return;
	}

	switch (Key) {
	case KEY_0: case KEY_1: case KEY_2: case KEY_3:
	case KEY_4: case KEY_5: case KEY_6: case KEY_7:
	case KEY_8: case KEY_9:
		if (gFM_Mode < FM_MODE_SCROLL_UP) {
			if (gFM_Mode == FM_MODE_PLAY) {
				if (gFmList) {
					FM_ToggleList();
				}
				FM_AppendDigit(Key);
			} else
			if (WORKMODE(gSettings.CurrentVfo) && !gFrequencyReverse) {
				CHANNEL_AppendDigit(Key);
			} else {
				VFO_AppendDigit(Key);
			}
			AUDIO_PlayDigit(Key);
			BEEP_Play(740, 2, 100);
		}
		break;

	case KEY_MENU:
		if (gInputBoxWriteIndex == 0) {
			if (gFM_Mode == FM_MODE_PLAY) {		// save the station, or remove it
				BEEP_Play(FM_TogglePreset() ? 740 : 440, 3, 80);
			}
			if (gFM_Mode > FM_MODE_STANDBY) {
				return;
			}
			gFrequencyReverse = false;
			MENU_Redraw(true);
		} else {
			INPUTBOX_Pad(gInputBoxWriteIndex, 0);
			if (gFM_Mode == FM_MODE_PLAY) {
				FM_UpdateFrequency();
				UI_DrawFMFrequency(gSettings.FmFrequency);
			} else
			if (WORKMODE(gSettings.CurrentVfo) && !gFrequencyReverse) {
				CHANNELS_UpdateChannel();
			} else {
				CHANNELS_UpdateVFO();
			}
		}
		BEEP_Play(740, 3, 80);
		break;

	case KEY_UP:
	case KEY_DOWN:
		if (gInputBoxWriteIndex == 0) {
			if (gFM_Mode < FM_MODE_PLAY) {
				if (!gReceptionMode) {
					if (!gScannerMode) {
						RADIO_CancelMode();
						if (WORKMODE(gSettings.CurrentVfo)) {
							CHANNELS_NextChannelMr(Key, false);
							SETTINGS_SaveLater();
							AUDIO_PlayChannelNumber();
						} else {
							RADIO_Tune(gSettings.CurrentVfo);
							CHANNELS_NextChannelVfo(Key);
							CHANNELS_SaveVfoLater(gSettings.CurrentVfo);
							RADIO_Tune(gSettings.CurrentVfo);
						}
					} else {
						// TODO: Logic is correct but doesn't make sense
						// gSettings.StandbyArea = (Key + 1) & 1;
						// SETTINGS_SaveGlobals();
						gManualScanDirection = (Key == KEY_DOWN);
						gScanParked = false;
						gForceScan = true;
					}
				} else {
					CHANNELS_NextNOAA(Key);
					NOAA_NextChannelCountdown = 3000;
				}
			} else if (gFM_Mode == FM_MODE_PLAY) {
				if (gFmList) {
					FM_NextPreset(Key == KEY_UP ? FM_FORWARD : FM_BACK);
				} else {
					CHANNELS_NextFM(Key);
				}
			} else {
				FM_Play();
			}
		}
		BEEP_Play(740, 2, 100);
		break;

	case KEY_EXIT:
		if (gInputBoxWriteIndex) {
			if (gFM_Mode == FM_MODE_PLAY) {
				RADIO_DrawFmMode();
			} else
			if (WORKMODE(gSettings.CurrentVfo)) {
				RADIO_DrawWorkMode();
			} else {
				RADIO_DrawFrequencyMode();
			}
			BEEP_Play(440, 4, 80);
			break;
		}
		if (gFM_Mode < FM_MODE_PLAY) {
			if (gFrequencyReverse) {
				gFrequencyReverse = false;
				UI_DrawVfo(gSettings.CurrentVfo);
				BEEP_Play(440, 4, 80);
				break;
			}
			RADIO_CancelMode();
			gSettings.CurrentVfo ^= 1;
			AUDIO_CancelQueue();
			RADIO_Tune(gSettings.CurrentVfo);
			SETTINGS_SaveGlobals();
			gFrequencyReverse = false;
			UI_DrawMain(true);
			if (Vfo != 0) {
				BEEP_Play(740, 3, 80);
			} else {
				BEEP_Play(440, 4, 80);
			}
		} else if (gFM_Mode == FM_MODE_PLAY) {
			FM_Disable(false);
			BEEP_Play(440, 4, 80);
		} else {	// seeking: only that stops
			FM_Play();
			BEEP_Play(440, 4, 80);
		}
		break;

	case KEY_STAR:
		if (gFM_Mode == FM_MODE_PLAY) {
			FM_Seek(true);
		} else {
			KeypressAction(gExtendedSettings.KeyPress[0]);
		}
		BEEP_Play(740, 3, 80);
		break;

	case KEY_HASH:
		if (gFM_Mode == FM_MODE_OFF && gExtendedSettings.KeyPress[1] != ACTION_VFO_MR) {
			KeypressAction(gExtendedSettings.KeyPress[1]);
			break;
		}
		// fall through
	case KEY_NONE:	// ACTION_VFO_MR, whatever key has it
		if (gFM_Mode == FM_MODE_PLAY) {
			BEEP_Play(740, 2, 100);
			FM_ToggleList();
		}
		if (gFM_Mode < FM_MODE_PLAY) {
			gFrequencyReverse = false;
			RADIO_CancelMode();
			if (gFreeChannelsCount == 0) {
				UI_DrawDialogText(DIALOG_NO_CH_AVAILABLE, true);
				break;
			}
			gInputBoxWriteIndex = 0;
			AUDIO_CancelQueue();
			// Toggle and reload only the current VFO; the other VFO keeps its mode.
			WORKMODE_TOGGLE(gSettings.CurrentVfo);
			SETTINGS_SaveGlobals();
			if (WORKMODE(gSettings.CurrentVfo)) {
				CHANNELS_LoadWorkModeVfo(gSettings.CurrentVfo);
			} else {
				CHANNELS_LoadVfoModeVfo(gSettings.CurrentVfo);
			}
			CHANNELS_PlayModePrompt();
			RADIO_Tune(gSettings.CurrentVfo);
			if (gSettings.DualDisplay == 0) {
				UI_DrawVfo(gSettings.CurrentVfo);
			} else {
				UI_DrawVfo(0);
				UI_DrawVfo(1);
			}
			if (Vfo != 0) {
				BEEP_Play(740, 3, 80);
			} else {
				BEEP_Play(440, 4, 80);
			}
		}
		break;

	default:
		if (Vfo != 0) {
			BEEP_Play(740, 3, 80);
		} else {
			BEEP_Play(440, 4, 80);
		}
		break;
	}
}

static void HandlerShort(KEY_t Key)
{
	if (gFlashlightMode) {
		FLASHLIGHT_Toggle();
		return;
	}

	if (gScreenMode == SCREEN_NOAA && !gSettings.Lock) {
		if (Key == KEY_UP || Key == KEY_DOWN) {
			gAlertTimer = 0;
			CHANNELS_NextNOAA(Key);
			NOAA_NextChannelCountdown = 10000;
			BEEP_Play(740, 2, 100);
		} else if (Key == KEY_EXIT) {
			RADIO_NoaaRetune();
			BEEP_Play(440, 4, 80);
		}
		return;
	}
	if (gSettings.Lock || gRadioMode == RADIO_MODE_TX || (gReceptionMode && Key != KEY_UP && Key != KEY_DOWN)) {
		return;
	}

	if (gEnableLocalAlarm) {
		ALARM_Stop();
		return;
	}
	switch (gScreenMode) {
	case SCREEN_MAIN:
		MAIN_KeyHandler(Key);
		break;
	case SCREEN_MENU:
		MENU_KeyHandler(Key);
		break;
	case SCREEN_SETTING:
		MENU_SettingKeyHandler(Key);
		break;
	default:
		break;
	}
}

static void HandlerLong(KEY_t Key)
{
	if (gSettings.bEnableDisplay && gEnableBlink) {
		SCREEN_TurnOn();
		BEEP_Play(740, 2, 100);
		return;
	}

	if (gReceptionMode && Key <= KEY_9 && gExtendedSettings.KeyShortcut[Key] == ACTION_NOAA_CHANNEL) {
		KeypressAction(ACTION_NOAA_CHANNEL);	// the key that opened the weather channels closes them
		return;
	}

	bBeep740 = true;
	if (!gReceptionMode && (gFM_Mode != FM_MODE_STANDBY || Key == KEY_0)
			&& ( gFM_Mode == FM_MODE_OFF || Key == KEY_0 || Key == KEY_STAR || Key == KEY_HASH || Key == KEY_UP || Key == KEY_DOWN)
	) {
		SCREEN_TurnOn();
		if (gScreenMode == SCREEN_MAIN) {
			switch (Key) {
			case KEY_UP:
			case KEY_DOWN:
				if (gInputBoxWriteIndex == 0) {
					if (gFM_Mode == FM_MODE_OFF) {
						RADIO_CancelMode();
						if (WORKMODE(gSettings.CurrentVfo)) {
							do {
								CHANNELS_NextChannelMr(Key, false);
							} while (KEY_GetButton() != KEY_NONE);
							SETTINGS_SaveLater();
							AUDIO_PlayChannelNumber();
						} else {
							do {
								RADIO_Tune(gSettings.CurrentVfo);
								CHANNELS_NextChannelVfo(Key);
							} while (KEY_GetButton() != KEY_NONE);
							CHANNELS_SaveVfoLater(gSettings.CurrentVfo);
						}
						RADIO_Tune(gSettings.CurrentVfo);
					} else {
						FM_Seek(Key == KEY_UP);
					}
					bBeep740 = Key - KEY_UP;
				}
				break;

			case KEY_0:
			case KEY_1:
			case KEY_2:
			case KEY_3:
			case KEY_4:
			case KEY_5:
			case KEY_6:
			case KEY_7:
			case KEY_8:
			case KEY_9:
				KeypressAction(gExtendedSettings.KeyShortcut[Key]);
				break;

			case KEY_STAR:
				if (gFM_Mode != FM_MODE_OFF) {
					bBeep740 = FM_TogglePreset();
					break;
				}
				KeypressAction(gExtendedSettings.KeyShortcut[10]);
				break;

			case KEY_HASH:
				KeypressAction(gExtendedSettings.KeyShortcut[11]);
				break;

			case KEY_MENU:
				KeypressAction(gExtendedSettings.KeyShortcut[12]);
				break;

			case KEY_EXIT:
				KeypressAction(gExtendedSettings.KeyShortcut[13]);
				break;

			default:
				break;
			}
		} else {
			if (Key != KEY_UP && Key != KEY_DOWN) {
				return;
			}
			do {
				if (gScreenMode == SCREEN_MENU) {
					MENU_Next(Key);
				} else if (gScreenMode == SCREEN_SETTING) {
					MENU_ScrollSetting(Key);
				}
			} while (KEY_GetButton() != KEY_NONE);
			if (gScreenMode == SCREEN_MENU) {
				MENU_PlayAudio((gMenuIndex + gSettingIndex) % gSettingsCount);
			}
			bBeep740 = Key - KEY_UP;
		}
		if (bBeep740) {
			BEEP_Play(740, 3, 80);
		} else {
			BEEP_Play(440, 4, 80);
		}
	}
}

void Task_CheckKeyPad(void)
{
	if (SCHEDULER_CheckTask(TASK_CHECK_KEY_PAD)) {
		KEY_t Key;

		SCHEDULER_ClearTask(TASK_CHECK_KEY_PAD);

		Key = KEY_GetButton();
		if (Key == KEY_NONE) {
			if (gDTMF_Playing) {
				gDTMF_Playing = false;
				DTMF_Disable();
				BEEP_Disable();
			}
			KEY_LongPressed = false;
			if (KEY_KeyCounter > 10) {
				KEY_KeyCounter = 0;
				if (gSettings.bEnableDisplay && gEnableBlink) {
					SCREEN_TurnOn();
					BEEP_Play(700, 2, 100);
				} else if (!gDTMF_InputMode) {
					HandlerShort(KEY_CurrentKey);
				} else {
					if (gDTMF_Input.Length < 14) {
						gDTMF_Input.String[gDTMF_Input.Length++] = DTMF_GetCharacterFromKey(KEY_CurrentKey);
						UI_DrawDTMF();
					}
					BEEP_Play(700, 2, 100);
				}
				SCREEN_TurnOn();
				gLockTimer = 0;
			}
			KEY_KeyCounter = 0;
			KEY_CurrentKey = KEY_NONE;
		} else {
			KEY_CurrentKey = Key;
			if (KEY_KeyCounter > 10) {
				VOX_Stop(3000);		// any key takes the radio back from VOX
			}
			if (KEY_KeyCounter > 10 && gRadioMode == RADIO_MODE_TX && !gEnableLocalAlarm && !gDTMF_Playing) {
				gDTMF_Playing = true;
				DTMF_PlayTone(Key);
			} else if (KEY_KeyCounter > 1000) {
				KEY_LongPressed = true;
				gLockTimer = 0;
				HandlerLong(Key);
				KEY_KeyCounter = 0;
				gLockTimer = 0;
			}
		}
	}
}

