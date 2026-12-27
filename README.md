<img src="images/icon.png" width="128" alt="MIKA">

# MIKA v3.1 for the Radtel RT-890

Free, open-source firmware for the Radtel RT-890 with a colorful screen and twelve themes. It replaces whatever firmware is on
the radio. Independent and unofficial: not made or endorsed by Radtel.

**New versions are tested in an emulator before they are published. Use at your own risk and make the full backup first.**
For radios with circuit board (PCB) 2.0. Boards marked 2.1Q have another screen and need different firmware.

![Every theme: start picture, receiving; the standby screen; the spectrum; FM memory](images/screens.png)

## What's in it
- Twelve themes in menu 30: Default, Spring, Summer, Autumn, Winter, Sunset, Neon, Halloween, Holidays, Shiba Inu, Night Red
  and Night Green. The night themes show nothing but red or green on black, flashlight included
- A very dim white-on-black standby screen when the backlight goes off (menu 32)
- Its own start picture for each theme, with your start-up text under it
- The VFO that is receiving turns green, the one transmitting turns red, with a signal meter and a live microphone meter
- Transmits right after installing. If it can't, the screen says why
- The seven US weather channels, FM radio, spectrum, scan lists, AM, LSB and USB receive
- Receive only below 136 MHz, from 174 to 240 MHz (with 1.25 m), above 560 MHz and on the weather channels
- The first start sets up fresh settings. Channels, VFO frequencies, DTMF contacts and calibration stay

## Changes in 3.1
- **Update mode with PTT**, as on all MIKA and KITSUNE radios: hold PTT and switch on. The screen says UPDATE MODE and the green lamp is on;
  it flashes during the update. MIKA takes this update itself, from RAM, and never writes to the maker's loader
- Both side keys still start the maker's own update mode. It is needed to install 3.1 over an older version, and if an update broke off
- **The lamp flashes** green while a computer reads the radio, red while it writes, and green while the radio scans. **Scan lamp** (menu 19, and in
  KITSUNE CPS) switches the last one off

## Changes in 3.0
- **The buttons and settings of all MIKA and KITSUNE radios are the same now.** Side key 1 power, held spectrum; side key 2 weather, held
  monitor; hold 0 for FM broadcast and 1 to scan; `#` channels or VFO; EXIT goes back, and on the main screen between A and B
- **The first start sets them once**, so buttons and settings you had changed go back to the standard: transmit limit 3 minutes, light
  30 seconds, dual watch on, scan goes on after the signal, key beep on, roger beep, VOX and weather alert off. The squelch,
  the theme, your channels and stations stay
- **The menu has the order and the names of the other radios**, so the numbers have changed
- **40 FM stations** instead of 30
- `*` pressed scans. New functions for the buttons: Switch A/B and Channels / VFO. What `*` and `#` do when pressed can be changed in KITSUNE CPS
- EXIT leaves the copy-frequency screen. A GMRS channel saved on the radio may transmit
- The key that opens FM or weather when held also closes it

## Changes in 2.9
- **Low, Medium, High, the same on every MIKA and KITSUNE radio:** low 1 W, medium about half of high but at least 2.5 W, high all the
  radio has. On this one: 1.1 W, 2.5 W and 4.5 W on 2 m, about 1 W, 2.8 W and 3.7 W on 70 cm. All of these were measured on one
  radio, except low on 70 cm: its level lies between two measured ones, 0.4 and 1.36 W
- Menus 84 and 85, the strength of low power, are gone. Holding 4 goes through the three
- GMRS channels 8 to 14 still get their half watt at most, whatever is chosen, as the law asks
- An older MIKA or OEFW takes a medium channel as low

## Changes in 2.8
- Low power starts at 5 on VHF and 7 on UHF. Measured on one radio: 1.10 W at 146.520 and 1.36 W at 446.000 MHz
- GMRS channels 8 to 14 (467.5625 to 467.7125 MHz) always transmit narrow and with about 0.4 W, as the FCC's rules ask
- Wide and Narrow work. Since v2.0 both used the same, very narrow filter, for receiving and transmitting. Now they are the maker's

## Changes in 2.7
- Low power can be set, in menu 84 for VHF and 85 for UHF: 0 is the weakest, 9 is what it was before, 4 is the start. On one radio
  low power measured 2.5 W on 2 m and 2.8 W on 70 cm, high 4.5 W and 3.7 W. High is unchanged. What each step gives has not been
  measured yet
- 174 to 240 MHz, with the 1.25 m band, is receive only: only 0.07 W came out there, on high and on low

## Changes in 2.6
- Scan: EXIT or MENU stops on the station you hear. With nothing on the air it stops on the channel the scan is at. UP and DOWN
  go on from there in that direction. With "No resume" the scan stays on a station until you press UP or DOWN
- The spectrum measures the way the RT-752 does: it holds the receiver's gain still and waits for the signal meter to settle, so
  bars and red line stay put. Its keys are the same on both radios: UP and DOWN next signal, `2` and `5` band, `6` and `9` level,
  `3` mode, `7` let go, MENU take the frequency along, EXIT leave. `#` for the filter width is only on this radio
- FM radio, the keys all MIKA and KITSUNE radios are getting: UP and DOWN tune by 0.1 MHz, held they look for the next station,
  `*` looks for the next one up, `#` shows the station list, MENU saves or removes the station, digits type a frequency, EXIT
  leaves. Signal bars show how strong it is. Holding `*` still saves too
- FM radio range is 87.5 to 108 MHz, and the search now measures each frequency after tuning to it, not before

## Changes in 2.5
- Spectrum: the 70 cm band is 420 to 480 MHz. Where the radio transmits is unchanged

## Changes in 2.4
- Menu 80 is now called Scan List
- The menu closes by itself after 20 seconds without a key. A change that was not confirmed is dropped

## Changes in 2.3
- FM radio: `#` switches between tuning by frequency and a memory list with names, UP and DOWN change the station there. The CPS
  fills the list, and holding `*` adds or removes the station you hear. It replaces "Preset CH"; holding 9 now starts FM with the list
- EXIT or MENU during a scan always stays on the last channel that was heard, also right after its signal has ended
- The spectrum is new: always one whole band on the screen, `2` and `5` change it. 10 m, 6 m, 2 m, 1.25 m, 70 cm, 33 cm and 23 cm
  amateur bands at their full US limits, FM radio, aircraft, EMERGENCY1 (150.8 to 156 MHz), EMERGENCY2 (156 to 162 MHz), weather and
  the GMRS channels. No waterfall
- UP and DOWN only stop on real signals: well above the noise around them (`6` and `9` set how far), and still there when checked
  again. In the FM band they play the station. `7` lets go, MENU takes the frequency along, `3` and `#` change mode and width
- EXIT while a channel interrupts the FM radio goes back to the music

## Changes in 2.2
- VOX can't lock you out any more: a key ends it, it isn't set off by the radio's own speaker, and it adapts to steady noise
- Scanning takes only channels marked Scan. EXIT or MENU on a signal stays on that station
- FM radio: tunes reliably (it could end up on another frequency with static). 30 stations with names: `*` and `#` go through
  them, holding `*` adds or removes one, EXIT leaves FM. The name is at the top right; the radio's FM chip has no RDS
- The weather watch (menu 41) opens for a real alert tone only, at least 1.2 seconds of 1050 Hz, and stays on that station
- Spectrum: `2` and `5` choose a band and the view stays in it; UP and DOWN go to the next signal, tune to its middle and play it.
  Wide bands are searched page by page
- Scan lists have names (menu 81); menu 82 marks a channel for scanning
- Menu 70 resets the settings or, after a second question, the entire radio
- Menu 14 saves channels outside the US amateur bands as receive only. The CPS can change that
- Settings are now in the part a computer reads and writes, so the CPS has all of them. Those of 2.1 are taken over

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
**On a Mac:** [KITSUNE CPS](https://github.com/DarthShibas/KITSUNE-RT-4D) 2.1 has MIKA built in. Choose **Radtel RT-890**, open
its **Firmware** tab, make the full backup, then choose **Install MIKA v3.1**. Update mode: hold PTT while
switching on, or both side keys if the radio has MIKA 3.0 or older, another firmware, or an update that broke off.

**In a browser:** https://spm81.github.io/Multi-UVTools/ (Firefox 151+, Chrome or Edge), with the file in `firmware/`.

Menu 83 should then say **MIKA V3.1**. Transmit only where you are licensed to.

## Keys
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

## Build
`source/build.sh` makes the same file as in `firmware/`, byte for byte, with clang 18.
`source/toolchain/emu890.c` is the emulator used for testing.

## License
Apache License 2.0. See `LICENSE` and `NOTICE.txt`.
