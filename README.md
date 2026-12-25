<img src="images/icon.png" width="128" alt="MIKA">

# MIKA v2.1 for the Radtel RT-890

Free, open-source firmware for the Radtel RT-890 with a colorful screen and nine themes. It replaces whatever firmware is on
the radio. Independent and unofficial: not made or endorsed by Radtel.

**Tested in an emulator only, not yet on a real radio. Use at your own risk and make the full backup first.**
For radios with circuit board (PCB) 2.0. Boards marked 2.1Q have another screen and need different firmware.

![Every theme: start picture, receiving, transmitting, theme menu](images/screens.png)

## What's in it
- Nine themes in menu 42: Sunset, Amber, Green, Halloween, Shiba Inu, Christmas, Neon, Arctic and Night Red.
  Night Red shows nothing but red and black, flashlight included
- Its own start picture for each theme, with your start-up text under it
- The VFO that is receiving turns green, the one transmitting turns red, with a signal meter and a live microphone meter
- Transmits right after installing. If it can't, the screen says why
- The seven US weather channels, FM radio, spectrum and waterfall, scan lists, AM, LSB and USB receive
- Receive only below 136 MHz, above 560 MHz and on the weather channels
- The first start sets up fresh settings. Channels, VFO frequencies, DTMF contacts and calibration stay

## Changes in 2.1
- The key beep no longer talks to the radio chip from a timer, where it could cut into another command
- The transmit time limit also counts for VOX, and says so on the screen
- If the program ever got stuck or crashed while transmitting, the transmitter goes off and the radio restarts
- The microphone gain setting is applied when switching on
- 24-bit mute codes work, and changing back from 24 to 23 bits does
- AM fix follows the VFO that is receiving; squelch levels can't run over; the spectrum stops at the ends of the range
- Damaged settings or channels, also those of other firmware, are put right or skipped
- Stepping through channels and frequencies is saved once, when it stops: faster, and it spares the memory
- Menu 70 resets the settings only and keeps the channels
- New key action: Night Red on and off
- Removed: remote disabling over DTMF, the factory's test modes at switch-on, and all code that wasn't used

## Install
**On a Mac:** [KITSUNE CPS](https://github.com/DarthShibas/KITSUNE-RT-4D) 1.6 has MIKA built in. Choose **Radtel RT-890**, open
its **Firmware** tab, make the full backup, then choose **Install MIKA v2.1**. The update mode is: hold both side keys while
switching on.

**In a browser:** https://spm81.github.io/Multi-UVTools/ (Firefox 151+, Chrome or Edge), with the file in `firmware/`.

Menu 71 should then say **MIKA V2.0**. Transmit only where you are licensed to.

## Keys, held down
| Key | | Key | |
|---|---|---|---|
| 0 | FM radio | 7 | Screen on or off |
| 1 | Scan | 8 | Frequency step |
| 2 | AM fix | 9 | Preset channel |
| 3 | VOX | * | Show transmit frequency |
| 4 | Power | # | Lock |
| 5 | Squelch | MENU | DTMF |
| 6 | Dual standby | EXIT | One or two VFOs |

Menus 51 to 68 change them, for example to the spectrum, weather channels or the next theme.

## Build
`source/build.sh` makes the same file as in `firmware/`, byte for byte, with clang 18.
`source/toolchain/emu890.c` is the emulator used for testing.

## License
Apache License 2.0. See `LICENSE` and `NOTICE.txt`.
