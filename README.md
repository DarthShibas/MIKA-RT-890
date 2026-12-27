<img src="images/icon.png" width="128" alt="MIKA">

# MIKA v3.4 for the Radtel RT-890

Free, open-source firmware for the Radtel RT-890 with a colorful screen and twelve themes. It replaces whatever firmware is on
the radio. Independent and unofficial: not made or endorsed by Radtel.

> **New versions are tested in an emulator before they are published.** Use at your own risk and make the full backup first.
> For radios with circuit board (PCB) **2.0**. Boards marked 2.1Q have another screen and need different firmware.

![Start picture, main screen, spectrum, weather radio, FM radio, PC LINK, power and menu](images/screens.png)

## Highlights

- **Twelve themes**, each with its own start picture and your start-up text under it. The night themes show nothing but red or green
  on black, flashlight included
- **Spectrum** of one whole band at a time. UP and DOWN go from signal to signal, not to noise, and play what is there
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
- Scan lists with names. Scanning takes only channels marked Scan; EXIT stays on the station you hear
- PC LINK screen while a computer reads or writes
- A very dim white-on-black standby screen when the backlight goes off (menu 32)
- Copy frequency, VOX, DTMF, reverse, CTCSS and DCS, dual watch, transmit time limit, flashlight
- If it can't transmit, the screen says why
- Damaged settings or channels, also those of other firmware, are put right or skipped
- The first start sets up fresh settings. Channels, VFO frequencies, DTMF contacts and calibration stay

## New in v3.4

- **The FM station list is on the FM screen now**, as on the other radios, instead of a page of its own. `#` goes from the frequency to the list and
  back. The number, like 2/6, is at the top right, and the name under the frequency
- **UP is the next station**, DOWN the one before
- **Repaired:** with all 40 stations saved, going back past the first one could land on a wrong station
- **FIRMWARE UPDATE** instead of UPDATE MODE, with the same look as PC LINK and as on the RT-752
- Tried in an emulator, not on a real radio yet

All versions are in [CHANGELOG.md](CHANGELOG.md).

## Install

1. Get [KITSUNE CPS](https://github.com/DarthShibas/KITSUNE-RT-4D) for the Mac and choose **Radtel RT-890**.
2. Open **Firmware** and make the full backup, with the radio switched on normally.
3. **Update mode:** switch off, hold **PTT**, and switch on. The screen says FIRMWARE UPDATE and the green lamp is on.
   If the radio has MIKA 3.0 or older, or another firmware, hold **both side keys** instead.
4. Choose **Install MIKA v3.4**. Menu 83 should then say **MIKA V3.3**.

**If an update broke off:** switch off, hold **both side keys**, and switch on. That is the maker's own update mode, which MIKA never
touches, so an update can always be repeated.

**In a browser instead:** https://spm81.github.io/Multi-UVTools/ (Firefox 151+, Chrome or Edge), with the file in `firmware/`.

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
| `*` | Scan | Show the transmit frequency |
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
| 70 cm | 1 W | **2.8 W** | **3.7 W** |

Bold is measured on one radio. Low on 70 cm lies between two measured levels, 0.4 and 1.36 W. GMRS channels 8 to 14 (467.5625 to
467.7125 MHz) always transmit narrow with about 0.4 W, as the FCC's rules ask.

## When it transmits

- Receive only below 136 MHz, from 174 to 240 MHz, above 560 MHz and on the weather channels. On 1.25 m only 0.07 W came out, so it is off
- Menu 14 saves channels outside the US amateur bands and GMRS as receive only. The CPS can change that
- If the program crashes or hangs, the transmitter goes off and the radio restarts

Transmit only where you are licensed to.

## What it can't do

- No RDS: the radio's FM chip has none
- No transmitting on 1.25 m
- Not for PCB 2.1Q

## Build

`source/build.sh` makes the same file as in `firmware/`, byte for byte, with clang 18. `source/toolchain/emu890.c` is the emulator
used for testing. `tools/check_page.py` checks that this page belongs to the current version.

## The other radios

| Radio | Firmware |
|---|---|
| Radtel RT-752 | [MIKA-RT-752](https://github.com/DarthShibas/MIKA-RT-752) |
| Radtel RT-890 | [MIKA-RT-890](https://github.com/DarthShibas/MIKA-RT-890) |
| Radtel RT-4D, and the Mac program for all of them | [KITSUNE-RT-4D](https://github.com/DarthShibas/KITSUNE-RT-4D) |
| KSUN UV60D (Quansheng UV-K5) | [KITSUNE-UV-60D](https://github.com/DarthShibas/KITSUNE-UV-60D) |
| MIKA ATS25X1, a receiver | [MIKA-ATS25X1](https://github.com/DarthShibas/MIKA-ATS25X1) |

## License

Apache License 2.0. See `LICENSE` and `NOTICE.txt`.
