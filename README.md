# E-ink-door-sign

*What is this project?*
It is an e-ink door sign. Do you ever get tired of changing the signs on your door, or people coming in without knocking? You can have a sign that you can change quickly from your phone to display whatever you want, perhaps even a warning for those venturing into your room.

**COMPLETE E-INK-DOOR-SIGN**

<!-- PHOTO: finished sign -->
*[ photo goes here ]*

**Onshape link:** https://cad.onshape.com/documents/9c0e6497c5e8b6aa0d6c9122/w/af11a6cfbd3ba121e8d0a511/e/ed712494e4c47ab6de57b604?renderMode=0&rightPanel=explodedViewPanel&uiState=6b3785564ab39319d6abb0b5

---

## Table of Contents

- [What is this?](#what-is-this)
- [Why I built it](#why-i-built-it)
- [How it works (in 30 secs)](#how-it-works-in-30-secs)
- [Images and diagrams](#images-and-diagrams)
- [Parts list](#parts-list)
- [Assembly instructions](#assembly-instructions)
  - [1. Solder the PCB](#1-solder-the-pcb)
  - [2. Flash and test it](#2-flash-and-test-it)
  - [3. Prepare the enclosure](#3-prepare-the-enclosure)
  - [4. Final assembly](#4-final-assembly)
- [How to use it](#how-to-use-it)
- [Charging and battery safety](#charging-and-battery-safety)
- [What is tested so far](#what-is-tested-so-far)
- [Credits](#credits)

---

## What is this?

This is a low energy e-ink door sign with a large 7.5 inch screen (800 x 480, black and white). It is thin (176 x 124 x 16 mm) and can be placed on any flat door using Command strips, so no drilling.

It has 3 buttons on the bottom: **Edit** to change the sign, and **Next** and **Back** to cycle through the signs you saved. There is also a small slide switch to turn it off. It can be charged via USB-C.

You can put these on it:
- A status, like "Studying" or "Do not disturb"
- Any message you type
- A photo
- A drawing you do with your finger

I designed the PCB and the case from scratch, it is not a kit.

---

## Why I built it

I was tired of always getting interrupted. People always barged in, and if it was locked they knocked really loudly. So I thought of building this as a way for them to realise I'm busy, or doing something etc, and leave me alone.

---

## How it works (in 30 secs)

1. The sign is asleep nearly all the time. E-ink only needs power when the picture changes, so the picture stays there even when it is turned off.
2. You press **Edit**. The ESP32 wakes up, joins your Wi-Fi and shows a QR code.
3. You scan the code with your phone and a page opens. No app needed.
4. You pick a status, type something, choose a photo or draw, then press "Put it on the door".
5. The screen blinks for a few seconds and your new sign is there.
6. After 3 quiet minutes it goes back to sleep.

**Next** and **Back** work without Wi-Fi or a phone. It can save 24 signs.

---

## Images and diagrams

**On the door**
<!-- PHOTO: sign on the door -->
*[ photo goes here ]*

**Exploded view**
<!-- PHOTO: exploded view from Onshape -->
*[ photo goes here ]*

**PCB**
<!-- PHOTO: PCB, front and back -->
*[ photo goes here ]*

**Schematic**
<!-- PHOTO: KiCad schematic -->
*[ photo goes here ]*

**The phone page**
<!-- PHOTO: screenshot of the phone page -->
*[ photo goes here ]*

---

## Parts list

**Main parts**

| Part | How many |
|---|---|
| Custom PCB, 80 x 45 mm, 2 layers, 1.6 mm thick | 1 |
| Waveshare 7.5 inch e-paper V2 screen, black and white, the bare screen (no driver board needed) | 1 |
| Flat 3.7 V LiPo battery, about 2000 mAh, no bigger than 50 x 60 x 6.5 mm, **with built-in protection** and a JST PH 2-pin plug | 1 |
| M2 heat-set inserts, 3.6 mm wide x 3 mm long | 8 |
| M2 x 6 pan head screws (PCB to the middle plate) | 4 |
| M2 x 8 countersunk screws (back cover) | 4 |
| Command picture hanging strips | 4 pairs |
| Thin double-sided foam tape, for the battery | a bit |

**3D printed parts** (PLA or PETG, no supports needed)

| Part | How many | Which way up to print it |
|---|---|---|
| Front frame | 1 | Front face down |
| Middle plate | 1 | Posts up |
| Back cover | 1 | Screw holes facing up |
| Button cap | 3 | The end you press facing down, 0.12 mm layers |

**Parts on the PCB**

| Ref | Part |
|---|---|
| U1 | ESP32-S3-WROOM-1-N8 |
| U2 | MCP73831-2 battery charger |
| U3 | XC6220B331MR, 3.3 V regulator |
| U4 | USBLC6-2SC6, protects the USB |
| Q1 | AO3401A |
| Q2 | Si1308EDL |
| D1 | US1A |
| D2, D3, D4 | MBR0530 |
| D5 | LED, 0603 (charging light) |
| L1 | 10 uH inductor, 4 x 4 mm |
| J1 | USB-C socket, HRO TYPE-C-31-M-12 |
| J2 | Battery socket, JST S2B-PH-SM4-TB |
| J3 | Screen socket, Hirose FH12-24S-0.5SH |
| SW1, SW2, SW3 | Edit, Next and Back, Panasonic EVQP7A |
| SW4, SW5 | Reset and Boot, TL3342 |
| SW6 | On/off slide switch, PCM12 |
| R1, R2 | 5.1k |
| R3 | 3.3k |
| R4 | 1k |
| R5, R8, R9, R13 | 10k |
| R6, R7 | 1M |
| R10, R11, R12 | 100k |
| R14 | 0.47 ohm, 0805 |
| C1, C2 | 4.7 uF 10 V, 0805 |
| C3, C4 | 10 uF 10 V, 0805 |
| C5 | 22 uF 10 V, 0805 |
| C6, C8, C9, C10, C11 | 100 nF, 0603 |
| C7 | 1 uF, 0603 |
| C12, C13 | 4.7 uF 50 V, 1206 |
| C14, C15, C19, C20, C21 | 10 uF 50 V, 1206 |
| C16, C17, C18, C22 | 1 uF 50 V, 0805 |

All the resistors are 0603 except R14.

---

## Assembly instructions

### 1. Solder the PCB

1. Solder the PCB in order of height, shortest first:
   - The resistors first
   - The small chips next: U2, U3, U4, Q1 and Q2
   - Then the capacitors, the diodes, the LED and L1
   - Then the switches
   - Lastly J3, J1, U1 and J2
2. Check the direction of the diodes, the LED and the chips before you solder them. They only work one way round.
3. U1 has a big pad underneath, so solder paste with a hot plate or hot air is much easier than an iron. It also helps with the tiny pins on J3 and J1.
4. Clean the board with isopropyl alcohol and let it dry.
5. Look for solder bridges, mainly on J3 and J1. Then use a multimeter to check there is no short across C1, C2 or C5.

### 2. Flash and test it

Do this **before** it goes in the case, as you can't reach the Boot and Reset buttons afterwards.

1. With no battery and no screen attached, plug in USB-C and turn the slide switch on. Check that you get about 3.3 V across C5. If you don't, or something gets hot, unplug it.
2. Hold **Boot**, tap **Reset**, then let go of Boot.
3. Open https://espressif.github.io/esptool-js/ in Chrome or Edge on a computer and connect to the board.
4. Set the flash address to `0x0`, choose `door-sign-install.bin` and program it. Tap **Reset** when it's done.
5. Unplug the USB, then connect the screen's flat cable to J3.
6. Plug the USB back in, hold **Next** and tap **Reset**. A test picture should show up on the screen.
7. Unplug the USB and take the screen off again.

### 3. Prepare the enclosure

- Get the 3D printed case and add the heat-set inserts with a soldering iron. 4 go in the far corners of the front frame, and the other 4 go in the short posts with holes on the middle plate.
- Push them in until they are flush with the top, and let them cool.
- Test that the button caps slide freely in their holes. Sand them a bit if they don't.

### 4. Final assembly

1. Place the frame face down on a desk . Put your screen in it, picture side down, with the flat cable towards the button holes. Hold the glass by its edges, as it is thin and can crack.
2. Place the middle plate on top of the screen's back, and bring the flat cable through the notch at the bottom.
3. Add the 3 button caps to the button holes at the bottom, from the inside, so that the tips will press on the switches on the PCB.
4. Attach the screen cable to J3 and close the latch. Then fold the PCB down onto its 4 posts. Don't crease the cable.
5. Screw in the PCB with the four M2 x 6 screws. Press each button to check that it clicks.
6. Stick the battery in its slot with the foam tape, and guide the wires out through the gap at the top. Keep the wires away from the posts so they don't get pinched.
7. **Check the battery plug with a multimeter before you plug it in.** Red (+) has to meet pin 1 of J2, and black (-) has to meet pin 2. Not all batteries are wired the same way, and a backwards one can catch fire.
8. Turn the slide switch off, plug the battery into J2, then turn it on and check that everything works.
9. Place the back cover on and screw it shut with the four M2 x 8 screws. If it doesn't sit flat, something is trapped, so don't force it.
10. Stick it to your door with the strips. 

---

## How to use it

| if you Do this | What happens |
|---|---|
| Press **Next** or **Back** | Shows another saved sign |
| Press **Edit** | Shows a QR code so you can change the sign from your phone |
| Hold **Edit** for 5 seconds | Same, but on the signs own Wi Fi |
| Hold **Next** and **Back** for 10 seconds | Forgets the Wi Fi and PIN, but keeps your signs |
| Slide switch | Turns it off. You need a pen tip to reach it, and the picture stays on the screen |

**First time:** the sign makes its own Wi Fi and shows 2 QR codes. Scan the first one to join it and the second one to open the page. Then add your home Wi Fi in Settings ,it has to be 2.4 GHz. After that there is only one code to scan.

**Set a PIN** in Settings if you don't want other people changing your sign, as anyone can press Edit.

---



PS: An LLM was used to create the firmware.
