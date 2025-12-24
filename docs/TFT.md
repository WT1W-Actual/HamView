# TFT Display (Optional)

HamView can use a TFT display via TFT_eSPI.

At boot the firmware will attempt to initialize the display if it’s wired/configured correctly. If TFT init is skipped or fails, HamView still runs in **headless/web UI** mode.

## Safe mode (force headless)

Hold the **BOOT** button (GPIO0) while powering on/resetting to skip TFT initialization.

Note: BOOT-at-boot is also used to reset WiFiManager credentials.

## Enabling TFT mode

1. Wire the display (see [WIRING.txt](../WIRING.txt)).
   - If the screen is totally dark, it’s usually the **backlight (LED/BL) pin** not being powered.   - Quick test: connect LED/BL to 3.3V (works if module has onboard resistor)
   - For GPIO control, add to platformio.ini build flags:
     ```ini
     -DTFT_BL=6              ; GPIO pin for backlight
     -DTFT_BACKLIGHT_ON=HIGH ; or LOW depending on module
     ```2. Configure TFT_eSPI via build flags in [platformio.ini](../platformio.ini).
   - Set the correct driver (`ILI9488`, `ILI9341`, `ST7796`, etc.)
   - Set pins (MOSI/MISO/SCLK/CS/DC/RST)
3. Build + upload, and watch the serial logs (`pio device monitor -b 115200`) for TFT init messages.

## PlatformIO TFT_eSPI patch (ESP32-S3)

This project runs a PlatformIO pre-script to patch a known ESP32-S3 TFT_eSPI SPI-port macro issue that can cause crashes on some core/library combinations:

- [tools/patch_tft_espi.py](../tools/patch_tft_espi.py)

Tip: start by running TFT_eSPI example sketches (e.g., `Read_User_Setup`) to validate wiring and pin mapping.
