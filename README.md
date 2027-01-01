# E-ink door sign

Sick of swapping the paper sign on your door, or of people walking in without knocking? This is an e-ink sign you can change from your phone in a few seconds. Put whatever you like on it, including a warning to anyone thinking of coming in.

<!-- PHOTO: finished sign -->
*[ photo goes here ]*

**CAD on Onshape:** https://cad.onshape.com/documents/9c0e6497c5e8b6aa0d6c9122/w/af11a6cfbd3ba121e8d0a511/e/ed712494e4c47ab6de57b604?renderMode=0&rightPanel=explodedViewPanel&uiState=6b3785564ab39319d6abb0b5

---

## Table of Contents

- [What is this?](#what-is-this)
- [Why I built it](#why-i-built-it)
- [How it works](#how-it-works)
- [Images and diagrams](#images-and-diagrams)
- [Parts list](#parts-list)
- [Assembly instructions](#assembly-instructions)
  - [1. Solder the PCB](#1-solder-the-pcb)
  - [2. Flash and test it](#2-flash-and-test-it)
  - [3. Prepare the enclosure](#3-prepare-the-enclosure)
  - [4. Final assembly](#4-final-assembly)
- [How to use it](#how-to-use-it)

---

## What is this?

It's a low-energy door sign with a big 7.5 inch black and white e-ink screen (800 x 480). The whole thing is 176 x 124 x 16 mm, so it's pretty thin, and it sticks to any flat door with Command strips. No drilling.

There are 3 buttons along the bottom. **Edit** changes the sign, and **Next** and **Back** flick through the ones you've saved. There's also a small slide switch to turn it off, and it charges over USB-C.

You can put these on it:
- A status, like "Studying" or "Do not disturb"
- Any message you type
- A photo
- Something you draw with your finger

---

## Why I built it

I kept getting interrupted. People would barge straight in, and if the door was locked they'd just knock really loudly instead. I wanted a way to show that I'm busy so they'd leave me alone, and this is what I came up with.

---

## How it works

1. The sign is asleep nearly all the time. E-ink only uses power when the picture changes, so your sign stays up even when it's turned off.
2. When you press **Edit**, the ESP32 wakes up, joins your Wi-Fi and shows a QR code.
3. Scan the code with your phone and a page opens.
4. Pick a status, type something, choose a photo or draw, then press "Put it on the door".
5. The screen blinks for a few seconds, and there's your new sign.
6. After 3 minutes it goes back to sleep.

**Next** and **Back** don't need Wi-Fi or a phone. It can save around 24 signs.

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

**What you need (no links)**

| Part | How many |
|---|---|
| PCB, 2 layers, 1.6 mm thick | 1 |
| Waveshare 7.5 inch e-paper V2 screen, black and white | 1 |
| Flat 3.7 V LiPo battery, about 2000 mAh, max size 50 x 60 x 6.5 mm, with a JST PH 2-pin plug. **It should have built-in protection** | 1 |
| M2 heat-set inserts, 3.6 mm wide x 3 mm long | 8 |
| M2 x 6 pan head screws (for the PCB) | 4 |
| M2 x 8 countersunk screws (for the back cover) | 4 |
| Command picture hanging strips | 4 pairs |
| Thin double-sided foam tape (for the battery) | a strip or two |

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

1. Start with the shortest parts and work up:
   - Resistors
   - Small chips: U2, U3, U4, Q1 and Q2
   - Capacitors, diodes, the LED and L1
   - Switches
   - J3, J1, U1 and J2 last
2. Before you solder the diodes, the LED and the chips, check they're the right way round.
3. U1 has a big pad underneath, so solder paste with a hot plate or hot air is much easier than an iron. It also helps with the tiny pins on J3 and J1.
4. Clean the board with isopropyl alcohol and let it dry.
5. Look for solder bridges, mainly on J3 and J1. Then use a multimeter to check there's no short across C1, C2 or C5.

### 2. Flash and test it

Do this before the board goes in the case, because you can't reach Boot and Reset afterwards.

1. With no battery and no screen attached, plug in USB-C and turn the slide switch on. You should get about 3.3 V across C5. If you don't, or something gets hot, unplug it.
2. Hold **Boot**, tap **Reset**, then let go of Boot.
3. Open https://espressif.github.io/esptool-js/ in Chrome or Edge on a computer and connect to the board.
4. Set the flash address to `0x0`, choose `door-sign-install.bin` and program it. Tap **Reset** when it's done.
5. Unplug the USB, then connect the screen's flat cable to J3.
6. Plug the USB back in, hold **Next** and tap **Reset**. A test picture should show up on the screen.
7. Unplug the USB and take the screen off again.

### 3. Prepare the enclosure

- Put the heat-set inserts into the 3D printed case with a soldering iron. 4 go in the far corners of the front frame, and the other 4 go in the short posts with holes on the middle plate.
- Push them in until they're flush with the top, then let them cool.
- Check that the button caps slide freely in their holes. If they stick, sand them a bit.

### 4. Final assembly

1. Put the frame face down on a desk. Lay the screen in it, picture side down, with the flat cable towards the button holes. Hold the glass by its edges, as it's thin and can crack.
2. Place the middle plate on the back of the screen and bring the flat cable through the notch at the bottom.
3. Put the 3 button caps into their holes from the inside, so the tips will press on the switches on the PCB.
4. Attach the screen cable to J3 and close the latch, then fold the PCB down onto its 4 posts. Don't crease the cable.
5. Screw the PCB down with the four M2 x 6 screws. Press each button to check that it clicks.
6. Stick the battery in its slot with the foam tape and guide the wires out through the gap at the top. Keep them away from the posts so they don't get pinched.
7. **Check the battery plug with a multimeter before you plug it in.** Red (+) has to meet pin 1 of J2, and black (-) has to meet pin 2. Not all batteries are wired the same way, and a backwards one can catch fire.
8. Turn the slide switch off, plug the battery into J2, then turn it on and check that everything works.
9. Put the back cover on and screw it shut with the four M2 x 8 screws. If it doesn't sit flat, something is trapped, so don't force it.
10. Stick it to your door with the strips, and you're done.

---

## How to use it

| Do this | What happens |
|---|---|
| Press **Next** or **Back** | Shows another saved sign |
| Press **Edit** | Shows a QR code so you can change the sign from your phone |
| Hold **Edit** for 5 seconds | Same, but on the sign's own Wi-Fi |
| Hold **Next** and **Back** for 10 seconds | Forgets the Wi-Fi and PIN, but keeps your signs |
| Slide switch | Turns it off. You need a pen tip to reach it, and the picture stays on the screen |

**First time:** the sign makes its own Wi-Fi and shows 2 QR codes. Scan the first to join it and the second to open the page. Then add your home Wi-Fi in Settings (it has to be 2.4 GHz). After that there's only one code to scan.

**Set a PIN** in Settings if you don't want other people changing your sign, because anyone can press Edit.

---

PS: I used an LLM to create the firmware.
