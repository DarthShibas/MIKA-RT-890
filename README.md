<img src="images/icon.png" width="128" alt="MIKA">

# MIKA v3.14 for the Radtel RT-890

Free, open-source firmware for the Radtel RT-890 with a colorful screen and twelve themes. It replaces whatever firmware is on
the radio. Independent and unofficial: not made or endorsed by Radtel.

**This is a personal project.** Anyone is welcome to use it, at their own risk.

> **v3.13 runs on a real radio; the zones of v3.14 have only been tried in an emulator so far.** Tested on a real radio with v3.5
> to v3.13: power with a watt meter, audio, a repeater, tone squelch, what must not transmit, scanning, FM radio, the standby
> lamp, and reading and writing with KITSUNE CPS. The weather alert was tried in an emulator only. Use at your own risk and make
> the full backup first.
>
> For radios with circuit board (PCB) **2.0**. Boards marked 2.1Q have another screen and need different firmware.

![Start picture, main screen, spectrum, weather radio, FM radio, PC LINK, power and menu](images/screens.png)

## Highlights

- **Twelve themes**, each with its own start picture and your start-up text under it. The night themes show nothing but red or green
  on black, flashlight included
- **Spectrum** of one whole band at a time. UP and DOWN go from signal to signal, not to noise, and play what is there
- **Eight zones** with names. A and B show which one their channel is in, and UP, DOWN and the scan stay inside the one you choose
- **FM broadcast** with 40 stations with names, a signal meter and a dial. `#` goes from the frequency to the station list
- **Weather radio** for the seven US channels, and an alert that opens for the 1050 Hz tone only
- **AM, LSB and USB** receive
- The side that receives turns green, the one that transmits red, with a signal meter and a live microphone meter
- **The same buttons, settings and three powers** as every MIKA and KITSUNE radio. Every button can be changed
- **Hold PTT and switch on** to update. The lamp flashes during the update, and shows reading, writing and scanning

![Start picture and main screen of the other eleven themes](images/themes.png)

### Everything else

- Spectrum bands: 10 m, 6 m, FM radio, aircraft, 2 m, EMERGENCY1 (150.8 to 156 MHz), EMERGENCY2 (156 to 162 MHz), weather, 1.25 m,
  70 cm, GMRS, 33 cm, 23 cm
- A channel can be in no zone, one or several. The radio starts in the zone you chose last. Holding 1 while scanning goes to the next zone
- Scanning takes only channels marked Scan; EXIT stays on the station you hear
- PC LINK screen while a computer reads or writes
- A very dim white-on-black standby screen when the backlight goes off (menu 32)
- Battery in percent, averaged so that it doesn't jump. 8.2 V is full. The volts are on the start picture, and on the main screen when
  it shows one VFO only
- The green lamp flashes every 5 seconds in standby. Menu 84 switches that off, menu 19 the flashing while scanning
- Copy frequency, VOX, DTMF, reverse, CTCSS and DCS, dual watch, transmit time limit, flashlight
- If it can't transmit, the screen says why
- Damaged settings or channels, also those of other firmware, are put right or skipped
- The first start sets up fresh settings. Channels, VFO frequencies, DTMF contacts and calibration stay

## New in v3.14

- **Zones instead of scan lists.** Choose one, and UP, DOWN and the scan stay inside it, on A and on B. Before, only the scan went by the lists. All
  channels is there as before, and typing a channel number always works
- **A and B show their zone** by name, instead of the row of numbers: yellow when it is the one you chose, dimmer when it is another. "+1" means that the
  channel is in one more
- **Hold `*` to choose a zone.** If you have given held `*` something else yourself, that stays; it is menu 14 too. Showing the transmit frequency, which held `*` did before, can
  be put on any button
- Switched on, the radio starts in the zone you chose. One without channels isn't kept: the radio goes to All channels
- Your scan lists are the zones now, with their names. Channels that were never put into a list counted as in all eight; now they are in none
- Naming zones and adding a list such as SHTF 200 to one is easier with KITSUNE CPS 2.77
- Tried in an emulator, with 200 channels in a zone and with the cable, not on a real radio yet

All versions are in [CHANGELOG.md](CHANGELOG.md).

## Install

1. Get [KITSUNE CPS](https://github.com/DarthShibas/KITSUNE-Amateur-Radio-CPS) for the Mac and choose **Radtel RT-890**.
2. Open **Firmware** and make the full backup, with the radio switched on normally.
3. **Update mode:** switch off, hold **PTT**, and switch on. The screen says FIRMWARE UPDATE and the green lamp is on.
   If the radio has MIKA 3.0 or older, or another firmware, hold **both side keys** instead.
4. Choose **Install MIKA v3.14**. Menu 83 should then say **MIKA V3.14**.

**If an update broke off:** switch off, hold **both side keys**, and switch on. That is the maker's own update mode, which MIKA never
touches, so an update can always be repeated.

**In a browser instead:** https://spm81.github.io/Multi-UVTools/ (Firefox 151+, Chrome or Edge), with the file in `firmware/`.

**If channels are gone:** Backups… in KITSUNE CPS has a copy from before every write. Open one and choose Write radio.

**Going back:** install the other firmware's .bin the same way.

## Buttons and settings

These are the standard ones. Menus 63 to 80 and the Buttons page of KITSUNE CPS change them.

| Key | Press | Hold |
|---|---|---|
| Side key 1, upper | Power | Spectrum |
| Side key 2, lower | Weather | Monitor |
| MENU | Menu | One or two VFOs on the screen |
| EXIT | Back; switch between A and B | DTMF code heard |
| 0-9 | Digit | 0 FM broadcast, 1 scan, 2 switch A/B, 3 channels or VFO, 4 copy frequency, 5 weather, 6 power, 7 VOX, 8 reverse (repeater mode), 9 Night Red |
| `*` | Scan | Zones |
| `#` | Channels or VFO | Lock the keys |

**In the spectrum:** UP and DOWN next signal, 2 and 5 band, 6 and 9 the level a signal must have, 3 mode, `#` filter width, 7 lets go
of a signal, MENU takes it along, EXIT leaves.

**In the FM radio:** UP and DOWN tune by 0.1 MHz, or go through the list; held, they look for a station. `*` the next one up, `#` list
or frequency (in the list, its number is at the top right), MENU saves or removes, digits type a frequency, EXIT or hold 0 leaves.

All settings are in the radio's menu and in KITSUNE CPS, with the same names.

## Transmit power

| | Low | Medium | High |
|---|---|---|---|
| 2 m | **1.1 W** | **2.5 W** | **4.5 W** |
| 70 cm | **1.1 W** | **1.88 W** | **3.7 W** |

All measured on one radio, on 146.52 and 446 MHz; for Medium on 70 cm the frequency wasn't noted. Low on 70 cm also gave 1.41 W on
430, 1.11 W on 440, 0.81 W on 443.1 and 1.01 W on 449 MHz. GMRS channels 8 to 14 (467.5625 to 467.7125 MHz) always transmit
narrow, with **0.45 W** measured, because the FCC's rules allow half a watt there.

## When it transmits

- Receive only below 136 MHz, from 174 to 240 MHz, above 560 MHz and on the weather channels. On 1.25 m only 0.07 W came out, so it is off
- 240 to 400 MHz and 480 to 560 MHz only with their switches under "Transmit allowed" on the Settings page of KITSUNE CPS
- Menu 10 saves channels outside the US amateur bands and GMRS as receive only. The CPS can change that
- If the program crashes or hangs, the transmitter goes off and the radio restarts

Transmit only where you are licensed to.

## What it can't do

- No RDS: the radio's FM chip has none
- No transmitting on 1.25 m
- Not for PCB 2.1Q

## Build

`source/build.sh` makes the same file as in `firmware/`, byte for byte, with clang 18. `source/toolchain/emu890.c` is the emulator
used for testing; it loses bytes from the cable when the firmware is too slow for them, as the radio does. `tools/check_page.py` checks
that this page belongs to the current version.

## The other radios

| Radio | Firmware |
|---|---|
| The Mac program for all of them | [KITSUNE-Amateur-Radio-CPS](https://github.com/DarthShibas/KITSUNE-Amateur-Radio-CPS) |
| Radtel RT-752 | [MIKA-RT-752](https://github.com/DarthShibas/MIKA-RT-752) |
| Radtel RT-890 | [MIKA-RT-890](https://github.com/DarthShibas/MIKA-RT-890) |
| Radtel RT-4D | [KITSUNE-RT-4D](https://github.com/DarthShibas/KITSUNE-RT-4D) |
| KSUN UV60D (Quansheng UV-K5) | [KITSUNE-UV-60D](https://github.com/DarthShibas/KITSUNE-UV-60D) |
| MIKA ATS25X1, a receiver | [MIKA-ATS25X1](https://github.com/DarthShibas/MIKA-ATS25X1) |

## License

Apache License 2.0. See `LICENSE` and `NOTICE.txt`.
