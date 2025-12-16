# HamView - HAM Alert Viewer for ESP32-S3

Monitor Ham Alert notifications with ESP32 and TFT Screen. Display real-time HAM radio alerts from hamalert.org on a 480x320 TFT display.

## Hardware Requirements

- **Freenove ESP32-S3 Tiny**
- **480x320 TFT SPI Display** (compatible with TFT_eSPI library)

## Required Libraries

Libraries are automatically managed by PlatformIO via `platformio.ini`:

1. **TFT_eSPI** (bodmer/TFT_eSPI@^2.5.0) - Display driver
2. **WiFiManager** (tzapu/WiFiManager@^2.0.17) - Easy WiFi configuration
3. **ArduinoJson** (bblanchon/ArduinoJson@^7.0.0) - JSON parsing
4. **HTTPClient** - Built-in with ESP32
5. **Preferences** - Built-in with ESP32

## TFT_eSPI Configuration

Configure your display directly in `platformio.ini` using build flags. This is much easier than editing library files!

Uncomment and adjust the `build_flags` section in `platformio.ini`:

```ini
build_flags = 
    ${env.build_flags}
    -DUSER_SETUP_LOADED=1
    -DILI9488_DRIVER=1        ; or ILI9341, ST7796, etc.
    -DTFT_WIDTH=480
    -DTFT_HEIGHT=320
    -DTFT_MISO=12             ; Adjust to your wiring
    -DTFT_MOSI=11
    -DTFT_SCLK=10
    -DTFT_CS=9
    -DTFT_DC=8
    -DTFT_RST=7
    -DLOAD_GLCD=1
    -DLOAD_FONT2=1
    -DLOAD_FONT4=1
    -DLOAD_FONT6=1
    -DLOAD_FONT7=1
    -DLOAD_FONT8=1
    -DSMOOTH_FONT=1
    -DSPI_FREQUENCY=27000000
```

## Setup Instructions

### 1. First Time Setup

**macOS Users**: The upload port is set to auto-detect. If you have multiple USB devices, you may need to specify the port manually in `platformio.ini`.

1. Build and upload: `pio run --target upload`
2. The device will create a WiFi access point named **"HamAlert-Setup"**
3. Connect to this AP from your phone/computer
4. A captive portal should automatically open (if not, navigate to 192.168.4.1)

### 2. Configuration

In the configuration portal, enter:

- **WiFi SSID**: Your home WiFi network name
- **WiFi Password**: Your WiFi password
- **HAM Alert Username**: Your hamalert.org username (if using telnet)
- **HAM Alert Password**: Your hamalert.org password (if using telnet)
- **Filter Callsign** (optional): Filter for specific callsign
- **Filter Band** (optional): Filter by band (e.g., "20m", "40m")
- **Use REST API**: Keep checked (recommended) for easier setup

### 3. HAM Alert API

Two modes are supported:

#### REST API Mode (Recommended)
- Fetches alerts every 30 seconds via HTTPS
- Simpler setup, no persistent connection
- May require API key from hamalert.org

#### Telnet Mode
- Real-time streaming via persistent telnet connection
- Requires valid hamalert.org credentials
- Port 7300

**Note**: Check https://hamalert.org/api.php for current API documentation and requirements.

## Features

- **Auto WiFi Configuration**: Easy setup via captive portal
- **Persistent Storage**: Credentials saved to ESP32 flash memory
- **Dual Mode Support**: REST API or Telnet connection
- **Filtering**: Filter by callsign or band
- **Color-Coded Display**: 
  - Cyan = New spots
  - Green = Displayed spots
  - Alternating row backgrounds for readability
- **Status Indicators**:
  - Green circle = WiFi connected
  - Red circle = WiFi disconnected
- **Automatic Reconnection**: Restarts on WiFi failure

## Display Layout

```
┌─────────────────────────────────────────────┐
│ Callsign | Freq    | Mode | Spotter     [●] │ ← Header (Navy)
├─────────────────────────────────────────────┤
│ W1AW     | 14.074  | FT8  | K2ABC           │
│ KH6/N0RE | 7.200   | SSB  | JA1XYZ          │
│ VP8/G4...| 21.050  | CW   | DL1ABC          │
│ ...                                         │
├─────────────────────────────────────────────┤
│ Status: Updated: 25 spots                   │ ← Status bar
└─────────────────────────────────────────────┘
```

## Troubleshooting

### Display Not Working
- Check TFT_eSPI build flags in `platformio.ini`
- Verify SPI pin connections match your configuration
- Test with a simple display test first

### WiFi Connection Issues
- Hold down for 10 seconds to reset WiFi settings (add button in hardware)
- Or uncomment `wm.resetSettings();` in code temporarily

### No Spots Showing
- Verify internet connectivity
- Check HAM Alert credentials are correct
- Try REST API mode if telnet isn't working
- Monitor Serial output (115200 baud) for error messages

### JSON Parse Errors
- HAM Alert API format may have changed
- Check Serial monitor for actual JSON response
- Adjust parsing in `addSpot()` function to match API

## Customization

### Change Fetch Interval
```cpp
const unsigned long FETCH_INTERVAL = 30000; // milliseconds
```

### Change Display Colors
```cpp
// In displaySpotLine()
uint16_t textColor = spot.isNew ? TFT_CYAN : TFT_GREEN;
```

### Increase Spot History
```cpp
#define MAX_SPOTS 50  // Increase to store more spots
```

## Pin Connections (Example)

| ESP32-S3 | TFT Display |
|----------|-------------|
| GPIO 11  | MOSI        |
| GPIO 12  | MISO        |
| GPIO 10  | SCLK        |
| GPIO 9   | CS          |
| GPIO 8   | DC          |
| GPIO 7   | RST         |
| 3.3V     | VCC         |
| GND      | GND         |
| GPIO ?   | LED (PWM)   |

**Note**: Adjust pins based on your specific ESP32-S3 board and display module.

## Future Enhancements

- Touch screen support for scrolling
- Multiple pages/views
- Sound alerts for specific callsigns
- MQTT integration
- Web dashboard
- SD card logging

## License

This project is open source. Use and modify as needed.

## Credits

- WiFiManager by tzapu
- TFT_eSPI by Bodmer
- ArduinoJson by Benoit Blanchon
- HAM Alert by VE3NEA

## Support

For issues with:
- **HAM Alert API**: Visit https://hamalert.org
- **Display issues**: Check TFT_eSPI GitHub
- **WiFi issues**: Check WiFiManager documentation
