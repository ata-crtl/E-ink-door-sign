# Door sign firmware 1.0

For your own board: ESP32-S3-WROOM-1-N8 and the Waveshare 7.5 inch V2 screen (black and white, 800 x 480).

| File | Use it for |
|---|---|
| `door-sign-install.bin` | The first install, over USB |
| `door-sign-update.bin` | Later updates, from the phone page |
| `door-sign/` | The source code |
| `test/` | The tests |

## First power-on: do this on the table

Do these in order, before anything goes in the case. Boot and Reset can't be reached afterwards.

**1. Check the bare board.** No battery, no screen, no USB.
- With a multimeter, check there's no short across C1 (USB 5 V), C2 (battery) or C5 (3.3 V).

**2. Plug in USB only.** Turn the slide switch on.
- C5 should read about **3.3 V**. If it doesn't, or anything gets hot, unplug it and stop.
- The charging light may flicker with no battery. That's normal.

**3. Install the firmware.** Use Chrome or Edge on a computer.
1. Hold **Boot** (SW5), tap **Reset** (SW4), then let go of Boot.
2. Open https://espressif.github.io/esptool-js/ and connect. Choose the port called something like "USB JTAG/serial debug unit".
3. Set the flash address to **0x0**, choose `door-sign-install.bin`, and program it.
4. Tap **Reset**.

**4. Test the screen.** Unplug USB first, then connect the screen's flat cable to J3.
1. Plug USB back in.
2. Hold **Next** and tap **Reset**. Keep holding Next for a second.
3. A test picture should appear. The black square belongs in the **top left corner**, with the cable at the bottom.
4. Press each button. Its name shows in a serial monitor at 115200 baud (the web tool above has a Console).

If the picture is upside down, turn on "Turn the picture upside down" in the phone page's settings.

**5. Connect the battery.** Unplug USB first.
- **Check the plug with a multimeter: red (+) must meet pin 1 of J2, and black (-) pin 2.** A backward battery can overheat and catch fire. The slide switch doesn't protect against it, and the firmware can't either.
- Compare the self-test's battery reading with your multimeter.
- Stay with it the first times it charges.

## Using it

| Do this | To |
|---|---|
| Press **Next** or **Back** | Show another saved sign. Quick presses skip ahead. |
| Press **Edit** | Turn on Wi-Fi and show a code to scan. Press it again to stop. |
| Hold **Edit** for 5 seconds | The same, on the sign's own Wi-Fi |
| Hold **Next and Back** for 10 seconds | Forget the Wi-Fi and PIN. Saved signs stay. |
| Hold **Next** while switching on | Run the self-test |

**First time:** the sign shows two codes. Scan the first to join its own Wi-Fi, and the second to open its page. In Settings, add your home Wi-Fi. From then on there's one code to scan, and your phone stays on your home Wi-Fi.

- After Edit, allow about 10 seconds for the code to appear.
- It needs 2.4 GHz Wi-Fi.
- It holds 24 signs, and comes with four.
- It goes to sleep after 3 quiet minutes. You can change that.
- Anyone who presses Edit can scan the code. Set a **PIN** in Settings if that matters.
- The page isn't encrypted, so someone already on the same Wi-Fi could, with effort, see what you send.

**Battery:** a small battery appears in the corner at about 10%. When it's empty, the sign says so and stops. To charge it, take it off the door, put it on a hard surface away from anything that burns, stay awake and nearby, and unplug it when it's full.

**Once a day** the sign redraws itself. The screen's maker recommends this, as it helps prevent faint leftover marks. They also suggest 3 minutes between changes, so the odd quick flip is fine, but don't flip it all day.

## Updating

In Settings, press "Choose an update file" and pick the new `door-sign-update.bin`. If the new version crashes before it gets going, the old one comes back.

Over USB instead: press **Edit** so that the chip is awake, then install as in step 3. There should be no need for Boot and Reset. Your signs and settings stay, as long as you don't use "Erase all".

## If something's wrong

| You see | Try |
|---|---|
| "Screen: no answer" in the serial monitor | Switch off. Check that the cable is fully in J3, the latch is closed and the contacts face the right way. |
| A computer doesn't see the board | Press Edit first, as it's invisible while asleep. Check that the USB cable carries data. |
| "I couldn't reach your home Wi-Fi" | It shows its own Wi-Fi instead. Check the password in Settings. |
| The phone can't open the page | The phone must be on the Wi-Fi named on the sign. Guest networks often block this. |
| Photos won't choose | Open the page in Safari or Chrome, not the pop-up that appears when you join the sign's Wi-Fi. |

## Changing the code

It's a PlatformIO project (VS Code with the PlatformIO extension). Open `door-sign` and press Build.

- `src/main.cpp`: what each button does, and sleep
- `src/pins.h`: the wiring
- `src/screen.cpp`: the e-ink screen
- `src/net.cpp`: Wi-Fi and the web server
- `src/api.cpp`, `src/store.cpp`: what the phone can ask for, and saved signs
- `src/screens.cpp`: pictures that the sign draws itself
- `web/page.html`: the phone page. After changing it, run `python3 tools/make_page.py`.

## What's been tested, and what hasn't

Tested on a computer: saved signs and requests, the phone page in a browser, and the QR codes. The firmware also ran in Espressif's chip simulator: starting up, storing signs, buttons, low battery, the web server, a good update and a broken one.

**Not tested, as there's no built board here:** the real screen, Wi-Fi radio, battery reading, sleep current and charging.

## Other people's work in here

- Inter font: SIL Open Font License 1.1
- Poppins font, used to draw the starter signs: SIL Open Font License 1.1
- QR code library by Richard Moore, based on Nayuki's: MIT License (see `src/qr_code.c`)
- The screen's start-up commands follow Waveshare's EPD_7in5_V2 driver
