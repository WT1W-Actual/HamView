## HAM Alert Viewer - Quick Start Guide

### What You'll Need

1. **Freenove ESP32-S3 Tiny board**
2. **480x320 TFT SPI Display** 
3. **USB-C cable** for programming
4. **WiFi network** with internet access
5. **HAM Alert account** (optional, for telnet mode)
6. **VS Code with PlatformIO extension** installed

### Installation Steps

#### 1. Install PlatformIO

If you don't have it installed:

1. Install **Visual Studio Code** from https://code.visualstudio.com/
2. Open VS Code
3. Go to Extensions (Ctrl+Shift+X)
4. Search for "PlatformIO IDE"
5. Click **Install**
6. Restart VS Code

#### 2. Open the Project

1. Open VS Code
2. Go to `File > Open Folder`
3. Select the `hamview` folder
4. PlatformIO will automatically detect the project

#### 3. Verify platformio.ini Configuration

**Important**: Ensure your `platformio.ini` includes the required framework line:

```ini
[env:freenove_esp32_s3_wroom]
platform = espressif32
board = freenove_esp32_s3_wroom
framework = arduino  # Required!
```

This line is essential for ESP32 Arduino builds. Without it, you'll get build errors.

#### 4. Configure Your Display (Optional for TFT mode)

**Note**: HamView can run headless (web UI) with no screen. If a TFT is wired/configured, the firmware will attempt to initialize it at boot.

Safe headless mode: hold the **BOOT** button (GPIO0) while powering on/resetting to skip TFT init.

If you want to enable TFT mode:

1. Open `platformio.ini`
2. Review the `build_flags` section and adjust the driver/pins to match your wiring/display:

```ini
build_flags = 
   -DUSER_SETUP_LOADED=1
   -DILI9488_DRIVER=1        ; Change if your display uses a different driver
   -DTFT_MISO=13
   -DTFT_MOSI=11
   -DTFT_SCLK=12
   -DTFT_CS=10
   -DTFT_DC=9
   -DTFT_RST=8
   -DSPI_FREQUENCY=16000000
```

4. **macOS Users**: The upload port is set to auto-detect (`/dev/cu.usbserial-*`). If needed, you can specify a specific port:
```ini
upload_port = /dev/cu.usbserial-1420  ; Your specific port
```

**Windows Users**: Update the upload port:
```ini
upload_port = COM3  ; Change COM3 to your actual port
```

5. Save the file

#### 5. Build and Upload

**Option A: Using VS Code UI**
1. Connect your ESP32-S3 via USB-C
2. Click the **PlatformIO: Upload** button (→) in the bottom status bar
3. Wait for build and upload to complete

**Option B: Using Terminal**
1. Open terminal in VS Code (Ctrl+`)
2. Run:
   ```bash
   pio run --target upload
   ```

**Option C: Build First, Then Upload**
```bash
pio run            # Build only
pio run -t upload  # Upload
```

#### 6. First Time Setup

**Note**: After initial setup, the device remembers your WiFi credentials and auto-connects on subsequent boots. The setup portal only appears on first boot or if saved WiFi fails.

1. After upload, the ESP32 creates a WiFi access point: **"HamAlert-Setup"**
2. On your phone/computer:
   - Connect to WiFi network "HamAlert-Setup"
   - A configuration page should automatically open
   - If not, open browser to: http://172.16.27.1

3. Enter your information:
   - **WiFi SSID**: Your home WiFi name
   - **WiFi Password**: Your WiFi password
   - **HAM Alert Username**: (optional) Your hamalert.org username
   - **HAM Alert Password**: (optional) Your hamalert.org password
   - **Filter Callsign**: (optional) e.g., "W1AW" to only show that station
   - **Filter Band**: (optional) e.g., "20m" to only show 20 meter band
   - **Use REST API**: Legacy mode. If REST fails (404/403/401), firmware auto-falls back to Telnet.

4. Click **Save & Connect**
5. The ESP32 will restart and connect to your WiFi

#### 7. Operation

- If a TFT is initialized, the display shows alerts in real-time
- **Green circle** top-right = WiFi connected
- **Red circle** top-right = WiFi disconnected
- New spots appear in **cyan color**
- Older spots appear in **green color**
- Web UI is available at: `http://<device-ip>:8080/` (or `http://hamview.local:8080/`)
- Updates every 30 seconds in REST mode (legacy endpoint may fail)
- If REST fails (404/403/401), firmware switches to Telnet automatically

### Troubleshooting

#### Build fails with "TypeError: argument of type 'NoneType' is not iterable"
- **Solution**: Add `framework = arduino` to your platformio.ini file (see Step 3 above)
- This is required for ESP32 Arduino projects

#### Compilation errors about JSON syntax
- **Solution**: Ensure main.cpp starts with `#include` statements, not JSON
- Remove any JSON configuration that may have been accidentally pasted

#### Display is blank/white
- **Check wiring** - verify all connections
- **Check platformio.ini** - make sure pin definitions match your wiring
- Monitor serial output: `pio device monitor` (115200 baud)

#### Can't connect to "HamAlert-Setup"
- Check if the ESP32 is powered on
- Look for the WiFi network in your device's WiFi list
- Try power cycling the ESP32
- Check serial monitor: `pio device monitor -b 115200`

#### Upload fails
- Check upload_port in platformio.ini matches your port
- List available ports: `pio device list`
- Try pressing and holding BOOT button during upload
- Check USB cable (must be data cable, not charge-only)
- Try different USB port

#### No spots appearing
- Check Serial Monitor (Tools > Serial Monitor, set to 115200 baud)
- Verify internet connectivity
- HamAlert REST legacy endpoint currently returns 404 on hamalert.org; Telnet is recommended
- Try switching between REST API and Telnet mode (or let auto-fallback happen)

#### JSON parse errors
- Check Serial Monitor for actual API response
- HAM Alert API format may differ from expected
- You may need to adjust the `addSpot()` function

### Wiring Diagram

```
ESP32-S3          TFT Display
--------          -----------
GPIO 11  -------> MOSI (SDI)
GPIO 13  <------- MISO (SDO)
GPIO 12  -------> SCLK (SCK)
GPIO 10  -------> CS
GPIO 9   -------> DC
GPIO 8   -------> RST
3.3V     -------> VCC
GND      -------> GND
(optional)
GPIO 6   -------> LED (backlight)
```

**⚠️ Important**: Verify your display's pinout before connecting! Some displays have different pin arrangements.

### Next Steps

- **Add a reset button**: Connect GPIO0 to GND through a button to trigger WiFi reset
- **Mount in enclosure**: 3D print or build a case for your device
- **Adjust filters**: Reconfigure via the setup portal to change filters
- **Monitor Serial output**: Use Serial Monitor to debug and see detailed logs

### Getting Help

- Check the full README.md for detailed documentation
- Review TFT_eSPI library examples for display issues
- Visit HAM Alert documentation: https://hamalert.org/api.php
- Check ESP32-S3 pinout diagram for your specific board

### Reset WiFi Settings

If you need to reconfigure WiFi:
1. Hold the **BOOT** button (GPIO0) while powering on/resetting the ESP32.
2. Keep holding for ~1 second until you see reset messages on serial (optional).
3. Reconnect to **HamAlert-Setup** and re-enter settings.

Happy DXing! 📻
