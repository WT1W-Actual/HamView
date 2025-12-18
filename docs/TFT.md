# TFT Display (Optional)

HamView can use a TFT display via TFT_eSPI, but the current firmware defaults to **web-only** mode.

Why: TFT_eSPI initialization can crash if the screen/wiring/config aren’t correct. For stability, `detectScreen()` in [src/main.cpp](../src/main.cpp) currently returns `false`.

## Enabling TFT mode

1. Wire the display (see [WIRING.txt](../WIRING.txt)).
2. Configure TFT_eSPI via build flags in [platformio.ini](../platformio.ini).
   - Set the correct driver (`ILI9488`, `ILI9341`, `ST7796`, etc.)
   - Set pins (MOSI/MISO/SCLK/CS/DC/RST)
3. Update `detectScreen()` to initialize the TFT and return `true` when it succeeds.

Tip: start by running TFT_eSPI example sketches (e.g., `Read_User_Setup`) to validate wiring and pin mapping.
