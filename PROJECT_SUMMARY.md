# HAM Alert Viewer Project Summary

## 📻 What This Project Does

Displays HamAlert DX spots on an ESP32-S3. Supports headless/web UI (default) and optional TFT mode.

## 🎯 Key Features

✅ **Easy WiFi Setup** - Captive portal configuration (no hard-coding!)
✅ **Web UI** - View spots in a browser (default port 8080)
✅ **Dual Mode Support** - REST API or Telnet connection to HAM Alert
✅ **Smart Filtering** - Filter by callsign or band
✅ **Persistent Storage** - Saves your settings to flash memory
✅ **Color-Coded Display** - New spots in cyan, older spots in green
✅ **Auto-Reconnect** - Handles WiFi dropouts gracefully
✅ **Status Indicators** - Visual WiFi connection status
✅ **Scrolling Display** - Shows up to 50 most recent spots

## 📁 Project Files

| File | Purpose |
|------|---------|
| `main.cpp` | Main program source code |
| `platformio.ini` | PlatformIO configuration (EDIT THIS!) |
| `README.md` | Complete documentation |
| `QUICKSTART.md` | Step-by-step setup guide |
| `WIRING.txt` | Wiring diagrams and pinouts |
| `TFT_Setup_Example.h` | Reference for display settings |
| `INSTALLATION_CHECKLIST.h` | Pre-compile checklist |
| `library.json` | Library metadata |

## 🔧 Hardware Requirements

- **Freenove ESP32-S3 Tiny** (or compatible ESP32-S3 board)
- **480x320 TFT SPI Display** (ILI9488/ILI9341/ST7796)
- **USB-C cable** for programming
- **Jumper wires** for connections

## 📚 Required Libraries

Automatically managed by PlatformIO (defined in `platformio.ini`):

1. **TFT_eSPI** (bodmer/TFT_eSPI@^2.5.0)
2. **WiFiManager** (tzapu/WiFiManager@^2.0.17) - ⚠️ Version 2.x!
3. **ArduinoJson** (bblanchon/ArduinoJson@^7.0.0) - ⚠️ Version 7.x!

Built-in libraries (no installation needed):
- SPI (ESP32 core)
- WiFiClient (ESP32 core)
- HTTPClient (ESP32 core)
- Preferences (ESP32 core)

PlatformIO will automatically download and install dependencies on first build.

## 🚀 Quick Start (5 Steps)

### Step 1: Open in VS Code with PlatformIO
```bash
cd hamview
code .
```

### Step 2: Verify platformio.ini has framework line
Ensure this line exists:
```ini
[env:freenove_esp32_s3_wroom]
platform = espressif32
board = freenove_esp32_s3_wroom
framework = arduino  # Required for ESP32 builds!
```

### Step 3: Configure Display in platformio.ini (Optional)
Uncomment and edit the `build_flags` section:
```ini
build_flags = 
    -DUSER_SETUP_LOADED=1
    -DILI9488_DRIVER=1     # Your display type
    -DTFT_MISO=13          # Your wiring
    -DTFT_MOSI=11
    -DTFT_SCLK=12
    -DTFT_CS=10
    -DTFT_DC=9
    -DTFT_RST=8
    # ... rest of flags
```

### Step 4: Build and Upload
```bash
pio run --target upload
```

### Step 5: Configure WiFi
1. Connect to WiFi: **"HamAlert-Setup"**
2. Enter your WiFi credentials and HAM Alert settings
3. Click **Save & Connect**
4. Open the web UI: `http://<device-ip>:8080/` (or `http://hamview.local:8080/`)

## 📊 Display Layout

```
┌────────────────────────────────────────────────────┐
│ Callsign | Freq    | Mode | Spotter          [●]  │ ← Navy header
├────────────────────────────────────────────────────┤
│ W1AW     | 14.074  | FT8  | K2ABC                 │ ← Cyan (new)
│ KH6/N0RE | 7.200   | SSB  | JA1XYZ                │ ← Green
│ VP8/G4XX | 21.050  | CW   | DL1ABC                │
│ ...                                                │
├────────────────────────────────────────────────────┤
│ Status: Updated: 25 spots                          │ ← Status bar
└────────────────────────────────────────────────────┘
```

## 🎛️ Configuration Options

Set during WiFi setup or by modifying code:

| Setting | Description | Example |
|---------|-------------|---------|
| WiFi SSID | Your network name | "MyHomeWiFi" |
| WiFi Password | Network password | "MyPassword123" |
| HAM Alert User | Username (telnet only) | "W1ABC" |
| HAM Alert Pass | Password (telnet only) | "mypass" |
| Filter Callsign | Show only this call | "W1AW" |
| Filter Band | Show only this band | "20m" |
| Use REST API | Legacy mode (auto-falls back) | ☐ Unchecked (Telnet recommended) |


## 🔌 Wiring Example

```
ESP32-S3          TFT Display
────────          ───────────
GPIO 11  ────────> MOSI
GPIO 13  <──────── MISO
GPIO 12  ────────> SCLK
GPIO 10  ────────> CS
GPIO 9   ────────> DC
GPIO 8   ────────> RST
3.3V     ────────> VCC
GND      ────────> GND
```

**⚠️ Verify your display's pinout first!**

## 🐛 Common Issues & Solutions

| Problem | Solution |
|---------|----------|
| Build error: NoneType | Add `framework = arduino` to platformio.ini |
| JSON syntax errors | Remove JSON from main.cpp, ensure it starts with #include |
| Display blank | Check platformio.ini build flags match wiring |
| Can't upload | Check upload_port, try BOOT button, use `pio device list` |
| No WiFi AP | Power cycle ESP32, use `pio device monitor` |
| No spots | Check internet, verify HAM Alert credentials |
| Compile errors | Run `pio pkg install`, check library versions |

## 📖 Documentation Files

- **Start Here**: `QUICKSTART.md` - Detailed setup instructions
- **Reference**: `README.md` - Complete documentation
- **Hardware**: `WIRING.txt` - Wiring diagrams and pinouts
- **Config**: `TFT_Setup_Example.h` - Display configuration help
- **Checklist**: `INSTALLATION_CHECKLIST.h` - Pre-compile checklist

## 🔄 Operation Modes

### REST API Mode (Legacy)
- Included for compatibility, but the legacy endpoint has been observed returning HTTP 404.
- Firmware will auto-fallback to Telnet on 404/403/401.

### Telnet Mode (Recommended)
- Real-time spot streaming
- Requires HAM Alert account credentials
- Persistent connection to port 7300
- Instant updates

Switch modes in the configuration portal (REST checkbox is unchecked by default) or set `useRestAPI` in code.

## 🎨 Customization

Change fetch interval:
```cpp
const unsigned long FETCH_INTERVAL = 30000; // 30 seconds
```

Change display colors:
```cpp
uint16_t textColor = spot.isNew ? TFT_CYAN : TFT_GREEN;
```

Increase spot storage:
```cpp
#define MAX_SPOTS 5  // Default: Store up to 5 spots
                     // Increase if you want more history
```

## 📝 API Information

HamAlert endpoints and requirements may change; firmware is designed to keep working by falling back to Telnet when REST is unavailable.

## 🔐 Security Notes

- WiFi credentials stored in ESP32 flash (encrypted by ESP32)
- HAM Alert credentials stored in preferences
- Configuration portal is open (no password required)
- Consider adding authentication for production use

## 🎓 Learning Resources

- **ESP32 Arduino Core**: https://docs.espressif.com/projects/arduino-esp32/
- **TFT_eSPI Library**: https://github.com/Bodmer/TFT_eSPI
- **WiFiManager**: https://github.com/tzapu/WiFiManager
- **HAM Alert**: https://hamalert.org

## 🛠️ Future Enhancements

Potential improvements:
- [ ] Touch screen support for scrolling
- [ ] Sound alerts for rare DX
- [ ] Multiple display pages/views
- [ ] Web dashboard access
- [ ] SD card logging
- [ ] MQTT integration
- [ ] Brightness control
- [ ] Time zone configuration

## 📄 License

Open source - use and modify freely!

## 🙏 Credits

- **TFT_eSPI** by Bodmer
- **WiFiManager** by tzapu
- **ArduinoJson** by Benoit Blanchon
- **HAM Alert** by VE3NEA

## 📬 Support

For help:
1. Check `QUICKSTART.md` for setup issues
2. Review `README.md` for detailed info
3. Check Serial Monitor (115200 baud) for debug output
4. Test TFT display with TFT_eSPI examples
5. Verify HAM Alert API is accessible

---

**Ready to get started?** Open `QUICKSTART.md` for step-by-step instructions!

**Need wiring help?** Check `WIRING.txt` for diagrams!

**Having issues?** See `INSTALLATION_CHECKLIST.h` for troubleshooting!

Happy DXing! 📻✨
