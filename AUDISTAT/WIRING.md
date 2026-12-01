# Wiring the 2.8" touch screen

This is for the 2.8" 240x320 SPI touch screens (ILI9341 screen chip, XPT2046 touch chip). They're sold as TPM408-2.8, MSP2807, "2.8 TFT SPI 240x320" and so on. The screen has no chip of its own, so it needs an ESP32 to run it. Any ESP-WROOM-32 dev board works.

You only flash the **ESP32**, over its USB port, the same way as the 1.9" board. The screen doesn't get flashed, and its SD card slot isn't used.

## Pins

| Screen pin | ESP32 pin | |
|---|---|---|
| VCC | 3V3 | if the screen stays white, try VIN (5V) instead |
| GND | GND | |
| CS | GPIO 15 | |
| RESET | GPIO 4 | |
| DC (or RS) | GPIO 2 | |
| SDI (MOSI) | GPIO 23 | |
| SCK | GPIO 18 | |
| LED | GPIO 32 | lets the settings page control brightness. 3V3 also works (always full brightness) |
| SDO (MISO) | GPIO 19 | AUDISTAT uses this to recognise the screen |
| T_CLK | GPIO 18 | same pin as SCK |
| T_CS | GPIO 21 | |
| T_DIN | GPIO 23 | same pin as SDI |
| T_DO | GPIO 19 | same pin as SDO |
| T_IRQ | not needed | |
| SD_CS, SD_MOSI, SD_MISO, SD_SCK | not needed | leave the SD slot empty |

Some boards print the pins in a different order. Go by the names, not the positions.

## First start

1. Install AUDISTAT from the web installer, or upload it from Arduino IDE. It's the same file for both screens.
2. AUDISTAT asks you to press 3 dots so it knows where your finger is. Hold each one until it turns green.
3. Set it up from your phone like normal. You get a third choice, **Just buttons**, and an **Edit your buttons** page at audistat.local.
4. On your computer, open the Bluetooth settings, choose **Add device** and pick **AUDISTAT Deck**.

To redo the touch setup, keep a finger on the screen while it starts, or press **Redo the touch setup** on the settings page.

## If something's off

- **The 1.9" layout or nothing shows:** SDO isn't reaching GPIO 19, so AUDISTAT thinks it's the 1.9" board. Check that wire, or set **Screen type** to 2.8" on the settings page.
- **Colours look like a negative, or red and blue are swapped:** go to the settings page, then **Screen**, then **Colours look wrong?**
- **Touch is way off:** redo the touch setup, and press the dots with a fingernail or stylus. These screens are pressure-based.
- **Buttons don't do anything on the computer:** the top bar of the button screen says whether it's connected. If it says "Pair", add AUDISTAT Deck in your computer's Bluetooth settings. If it was paired before, remove it there, press **Forget paired computers** on the settings page, then pair again.
