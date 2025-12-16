// ############################################################
// # HAM Alert Viewer - Installation Checklist (PlatformIO)
// ############################################################

/*
BEFORE COMPILING THIS CODE, YOU MUST:

☐ 1. Install VS Code and PlatformIO
     - Download VS Code: https://code.visualstudio.com/
     - Install PlatformIO extension in VS Code
     - Restart VS Code

☐ 2. Open project in VS Code
     - File > Open Folder
     - Select the hamview folder
     - PlatformIO will auto-detect the project

☐ 3. Libraries are AUTO-INSTALLED!
     PlatformIO will automatically install:
     
     a) TFT_eSPI by Bodmer (v2.5.0+)
     b) WiFiManager by tzapu (v2.0.16-rc.2+)
     c) ArduinoJson by Benoit Blanchon (v7.0.0+)
     
     These are defined in platformio.ini under lib_deps
     First build will download them automatically!

☐ 4. Configure TFT_eSPI in platformio.ini:
     - Open platformio.ini
     - Find the commented build_flags section
     - Uncomment it
     - Set your display driver (e.g., -DILI9488_DRIVER=1)
     - Configure your ESP32-S3 pins:
       -DTFT_MISO=12
       -DTFT_MOSI=11
       -DTFT_SCLK=10
       -DTFT_CS=9
       -DTFT_DC=8
       -DTFT_RST=7
     - See TFT_Setup_Example.h for reference

☐ 5. Set your upload port in platformio.ini:
     upload_port = COM3  ; Change to your port
     
     To find your port, run: pio device list

☐ 6. Wire up your TFT display according to your pin configuration

☐ 7. Build and upload:
     - Click PlatformIO: Upload button in status bar
     - Or run: pio run --target upload
     - Or use terminal: pio run -t upload

AFTER SUCCESSFUL UPLOAD:

☐ 9. Connect to WiFi AP "HamAlert-Setup" on your phone/computer
     Password: (not required unless you set one in code)

☐ 10. Configure WiFi and HAM Alert settings in web portal

☐ 11. Device will restart and begin showing alerts

############################################################
TROUBLESHOOTING COMPILE ERRORS:
############################################################

ERROR: "cannot open source file 'XXX.h'"
FIX: Run: pio pkg install
     PlatformIO will download missing libraries

ERROR: "JsonDocument was not declared in this scope"
FIX: Check platformio.ini has: bblanchon/ArduinoJson@^7.0.0
     Delete .pio folder and rebuild: pio run --target clean

ERROR: "WiFiManager has no member named 'autoConnect'"
FIX: Check platformio.ini has: tzapu/WiFiManager@^2.0.16-rc.2
     Not version 1.x!

ERROR: "Preferences was not declared in this scope"  
FIX: Make sure platform = espressif32 is set in platformio.ini

ERROR: Build fails with library errors
FIX: Clean and rebuild:
     pio run --target clean
     pio pkg install
     pio run

############################################################
COMMON RUNTIME ISSUES:
############################################################

ISSUE: Display is blank or white
FIX: Check build_flags in platformio.ini match your wiring
     Monitor serial: pio device monitor -b 115200

ISSUE: Can't connect to "HamAlert-Setup" WiFi
FIX: Monitor serial output: pio device monitor -b 115200
     Power cycle the ESP32-S3

ISSUE: "WiFi disconnected" message
FIX: Verify WiFi credentials were entered correctly
     Check WiFi signal strength
     Temporarily uncomment wm.resetSettings() to reconfigure

ISSUE: No spots appearing
FIX: Check Serial Monitor for API errors
     Verify HAM Alert credentials (if using telnet)
     Try toggling between REST API and Telnet mode
     Check internet connectivity

############################################################
NEED MORE HELP?
############################################################

Read QUICKSTART.md for detailed PlatformIO setup instructions
Read README.md for full documentation
Run: pio device list (to find your COM port)
Run: pio device monitor -b 115200 (to see serial output)
Visit https://hamalert.org/api.php for API documentation

PlatformIO Commands:
  pio run              # Build project
  pio run -t upload    # Upload to device
  pio run -t clean     # Clean build files
  pio device list      # List available ports
  pio device monitor   # Open serial monitor
  pio pkg install      # Install dependencies

*/

// Current library versions used during development:
// - TFT_eSPI: 2.5.43 (bodmer/TFT_eSPI@^2.5.0)
// - WiFiManager: 2.0.16-rc.2 (tzapu/WiFiManager@^2.0.16-rc.2)
// - ArduinoJson: 7.0.4 (bblanchon/ArduinoJson@^7.0.0)
// - ESP32 Arduino Core: 2.0.14 (platform = espressif32)

// Hardware tested:
// - Freenove ESP32-S3 WROOM
// - Generic 480x320 ILI9488 SPI TFT Display

// Development Environment:
// - VS Code with PlatformIO IDE extension
