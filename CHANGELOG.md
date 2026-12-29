# Changes: MIKA for the Radtel RT-890

Newest first. What the current version does as a whole is on the [front page](README.md).

## v3.17

- **The weather alert listens better.** Up to v3.16 the radio missed a real alert that a Radtel RT-752 with MIKA opened for. Most likely it gave the chip too
  little time to find the 1050 Hz tone, or the tone wasn't exact enough for it. Now it listens in the same way as the RT-752: longer on each weather
  station, and for a tone up to 1 % off. Half a second of the tone is enough, not 1.2
- **Repaired: with the weather alert on, the weather station could come on after a call,** without an alert, and stay on
- With the weather alert on, the radio is on a weather station for about 0.7 seconds of every one to two, so the start of a call can be missed.
  Before, it was 0.4 seconds
- Tried in an emulator with a chip that answers late and tones that are off: v3.16 missed them, v3.17 opened every time. Not confirmed with a real alert yet

## v3.16

- **The spectrum scans the whole band by itself and stops at its end:** when you open it, in another band (2 and 5), and when UP or DOWN is held.
  A signal doesn't stop it on the way. The screen says SCAN and how far it is, and then how many peaks there are
- **UP and DOWN go from peak to peak** and play what is there, from the last one on to the first. If a peak has gone silent, it says HOLD and
  waits until it comes back
- **6 and 9 go from 0 to 40 dB above the noise,** 3 dB each; held, they keep going. Before, 6 dB was the lowest. The red line moves at once,
  and the number is at the top right for a moment
- "SEARCH" is now called "SCAN". 7 makes it silent, and the picture stays
- The spectrum works the same way on every MIKA and KITSUNE radio now
- Works on a real radio

## v3.15

- **A and B have a zone each,** such as Local on A and SHTF on B. Hold `*` or go to menu 14 for the zone of the side in use: the screen says Zone A or Zone B.
  UP, DOWN and the scan stay in the zone of their side. After the update both start in the zone you had
- **When you choose All, A or B says ALL CHANNELS.** Before, it still showed the name of a zone the channel is in
- A plus behind the name means that the channel is in other zones too. The number behind it is gone
- With KITSUNE CPS 2.85 the Settings page has a zone for each side
- Works on a real radio: A and B show different zones

## v3.14

- **Zones instead of scan lists.** Choose one, and UP, DOWN and the scan stay inside it, on A and on B. Before, only the scan went by the lists. All
  channels is there as before, and typing a channel number always works
- **A and B show their zone** by name, instead of the row of numbers: yellow when it is the one you chose, dimmer when it is another. "+1" means that the
  channel is in one more
- **Hold `*` to choose a zone.** If you have given held `*` something else yourself, that stays; it is menu 14 too. Showing the transmit frequency, which held `*` did before, can
  be put on any button
- Switched on, the radio starts in the zone you chose. One without channels isn't kept: the radio goes to All channels
- Your scan lists are the zones now, with their names. Channels that were never put into a list counted as in all eight; now they are in none
- Naming zones and adding a list such as SHTF 200 to one is easier with KITSUNE CPS 2.79
- Tried in an emulator, with 200 channels in a zone and with the cable. Choosing a zone works on a real radio

## v3.13

- Tidied up: a message that was never shown is gone. Everything works and looks as in v3.12, so nobody has to update from there
- Tried in an emulator: the screens are the same as in v3.12, pixel for pixel, and so is writing from the computer
- Runs on a real radio

## v3.12

- **Medium on 70 cm is half of High,** as on all MIKA and KITSUNE radios. It was 2.8 W and is 1.88 W now, measured on a real radio.
  Low, High, 2 m and GMRS channels 8 to 14 are as before
- Runs on a real radio

## v3.11

- **The green flash every 5 seconds in standby can be switched off:** menu 84, Standby lamp, or Settings in KITSUNE CPS 2.50. It is on as standard,
  as before. No other menu got another number
- Works on a real radio: the lamp stays off, and channels are read, changed and written with KITSUNE CPS 2.51

## v3.10

- **Repaired: writing from the computer could break off** with "The radio didn't confirm a block". It happened on a real radio with v3.9. If more
  than a second went by between reading and writing, the radio lost bytes while it drew the PC LINK screen again. Nothing holds up the cable now
- A byte lost on the way no longer spoils the write: the radio takes the same block again
- If the cable comes off while writing, the radio starts again after about a minute
- 443.1 MHz on low measured 0.81 W on one radio
- Tried in an emulator that loses bytes the same way: v3.9 failed there with the same message, v3.10 wrote every time. On a real radio, writing works since v3.11

## v3.9

- **FM radio:** the name of a station is whole again. The dial covered the bottom of letters like g and y, and its needle touched them
- **Main screen:** the line under side A goes all the way across. The FM, L/M/H and W/N marks stood on it
- Tried on a real radio with v3.8: no transmitting on 162.55 MHz, tone squelch, and channels written by KITSUNE CPS stay
- The two changes were tried in an emulator only

## v3.8

- **Low on 70 cm is even all over the band.** The step to a stronger level lies at 444.5 MHz now instead of 443. Measured on one radio with v3.7:
  1.41 W on 430, 1.11 W on 440, 0.82 W on 442.9, but 1.75 W on 443.1 MHz. Between 443 and 444.5 MHz it is about 0.7 to 0.8 W now by calculation
- Tried on a real radio with v3.7: a repeater opens, 223.5 MHz doesn't transmit, and the battery percentage looks right
- The change itself was tried in an emulator only

## v3.7

- **Battery in percent** at the top of the screen instead of volts, averaged over about 16 seconds so it doesn't jump. The volts are still on the
  start picture, and on the main screen when it shows one VFO only
- **Low on 70 cm is weaker below 443 MHz.** Measured on one radio with v3.6: 1.10 W on 446 and 1.01 W on 449, but 2.03 W on 440. Below 443 MHz it
  is about 0.8 W now by calculation, not measured yet
- Clear audio with v3.6, reported from one real radio. The two changes above were tried in an emulator only

## v3.6

- **Low on 70 cm is weaker**, to come closer to 1 W. On one radio it gave 1.68 W. The new level lies between 0.4 and 1.4 W and
  isn't measured yet
- GMRS channels 8 to 14 are measured now: 0.45 W on 467.5625 MHz, under the half watt the FCC allows. Nothing changed there, nor on 2 m,
  nor on medium and high

## v3.5

- **FM screen repaired:** the big frequency covered the bottom of the words "FM Radio" and of the station's number. Everything has its own place now
- **No flicker while scanning:** the line with the scan list, like SCAN: ALL, was wiped and written again at every channel. It stands still now, and
  so do the small FM, L/M/H and W/N marks beside it
- Tried in an emulator, not on a real radio yet

## v3.4

- **The FM station list is on the FM screen now**, as on the other radios, instead of a page of its own. `#` goes from the frequency to the list and
  back. The number, like 2/6, is at the top right, and the name under the frequency
- **UP is the next station**, DOWN the one before
- **Repaired:** with all 40 stations saved, going back past the first one could land on a wrong station
- **FIRMWARE UPDATE** instead of UPDATE MODE, with the same look as PC LINK and as on the RT-752
- Tried in an emulator, not on a real radio yet

## v3.3

- **The start picture is the Shiba Inu** of the new icon, in place of the fox: in the themes Default, Sunset, Shiba Inu, Night Red and Night
  Green. The other themes keep their own pictures

## v3.2

- **PC LINK screen:** while a computer reads or writes the radio, the screen says so, as on the RT-752. Afterwards the radio goes back
  to where it was: the main screen, FM radio or weather radio. After writing it restarts, as before
- A menu or the spectrum closes when the computer starts

## v3.1

- **Update mode with PTT**, as on all MIKA and KITSUNE radios: hold PTT and switch on. The screen says UPDATE MODE and the green lamp is on;
  it flashes during the update. MIKA takes this update itself, from RAM, and never writes to the maker's loader
- Both side keys still start the maker's own update mode. It is needed to install 3.1 over an older version, and if an update broke off
- **The lamp flashes** green while a computer reads the radio, red while it writes, and green while the radio scans. **Scan lamp** (menu 19, and in
  KITSUNE CPS) switches the last one off

## v3.0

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

## v2.9

- **Low, Medium, High, the same on every MIKA and KITSUNE radio:** low 1 W, medium about half of high but at least 2.5 W, high all the
  radio has. On this one: 1.1 W, 2.5 W and 4.5 W on 2 m, about 1 W, 2.8 W and 3.7 W on 70 cm. All of these were measured on one
  radio, except low on 70 cm: its level lies between two measured ones, 0.4 and 1.36 W
- Menus 84 and 85, the strength of low power, are gone. Holding 4 goes through the three
- GMRS channels 8 to 14 still get their half watt at most, whatever is chosen, as the law asks
- An older MIKA or OEFW takes a medium channel as low

## v2.8

- Low power starts at 5 on VHF and 7 on UHF. Measured on one radio: 1.10 W at 146.520 and 1.36 W at 446.000 MHz
- GMRS channels 8 to 14 (467.5625 to 467.7125 MHz) always transmit narrow and with about 0.4 W, as the FCC's rules ask
- Wide and Narrow work. Since v2.0 both used the same, very narrow filter, for receiving and transmitting. Now they are the maker's

## v2.7

- Low power can be set, in menu 84 for VHF and 85 for UHF: 0 is the weakest, 9 is what it was before, 4 is the start. On one radio
  low power measured 2.5 W on 2 m and 2.8 W on 70 cm, high 4.5 W and 3.7 W. High is unchanged. What each step gives has not been
  measured yet
- 174 to 240 MHz, with the 1.25 m band, is receive only: only 0.07 W came out there, on high and on low

## v2.6

- Scan: EXIT or MENU stops on the station you hear. With nothing on the air it stops on the channel the scan is at. UP and DOWN
  go on from there in that direction. With "No resume" the scan stays on a station until you press UP or DOWN
- The spectrum measures the way the RT-752 does: it holds the receiver's gain still and waits for the signal meter to settle, so
  bars and red line stay put. Its keys are the same on both radios: UP and DOWN next signal, `2` and `5` band, `6` and `9` level,
  `3` mode, `7` let go, MENU take the frequency along, EXIT leave. `#` for the filter width is only on this radio
- FM radio, the keys all MIKA and KITSUNE radios are getting: UP and DOWN tune by 0.1 MHz, held they look for the next station,
  `*` looks for the next one up, `#` shows the station list, MENU saves or removes the station, digits type a frequency, EXIT
  leaves. Signal bars show how strong it is. Holding `*` still saves too
- FM radio range is 87.5 to 108 MHz, and the search now measures each frequency after tuning to it, not before

## v2.5

- Spectrum: the 70 cm band is 420 to 480 MHz. Where the radio transmits is unchanged

## v2.4

- Menu 80 is now called Scan List
- The menu closes by itself after 20 seconds without a key. A change that was not confirmed is dropped

## v2.3

- FM radio: `#` switches between tuning by frequency and a memory list with names, UP and DOWN change the station there. The CPS
  fills the list, and holding `*` adds or removes the station you hear. It replaces "Preset CH"; holding 9 now starts FM with the list
- EXIT or MENU during a scan always stays on the last channel that was heard, also right after its signal has ended
- The spectrum is new: always one whole band on the screen, `2` and `5` change it. 10 m, 6 m, 2 m, 1.25 m, 70 cm, 33 cm and 23 cm
  amateur bands at their full US limits, FM radio, aircraft, EMERGENCY1 (150.8 to 156 MHz), EMERGENCY2 (156 to 162 MHz), weather and
  the GMRS channels. No waterfall
- UP and DOWN only stop on real signals: well above the noise around them (`6` and `9` set how far), and still there when checked
  again. In the FM band they play the station. `7` lets go, MENU takes the frequency along, `3` and `#` change mode and width
- EXIT while a channel interrupts the FM radio goes back to the music

## v2.2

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

## v2.1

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
