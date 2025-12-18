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

#### 3. Configure Your Display

**CRITICAL STEP - Don't skip this!**

1. Open `platformio.ini`
2. Find the commented `build_flags` section
3. Uncomment it and adjust the pin numbers to match your wiring:

```ini
build_flags = 
    ${env.build_flags}
    -DUSER_SETUP_LOADED=1
    -DILI9488_DRIVER=1        ; Change if your display uses different driver
    -DTFT_WIDTH=480
    -DTFT_HEIGHT=320
    -DTFT_MISO=12             ; Change to your actual pin numbers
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

4. **macOS Users**: The upload port is set to auto-detect (`/dev/cu.usbserial-*`). If needed, you can specify a specific port:
```ini
upload_port = /dev/cu.usbserial-1420  ; Your specific port
```

**Windows Users**: Update the upload port:
```ini
upload_port = COM3  ; Change COM3 to your actual port
```

5. Save the file

#### 4. Build and Upload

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

1. After upload, the display should show "Initializing..."
2. The ESP32 creates a WiFi access point: **"HamAlert-Setup"**
3. On your phone/computer:
   - Connect to WiFi network "HamAlert-Setup"
   - A configuration page should automatically open
   - If not, open browser to: http://172.16.27.1

4. Enter your information:
   - **WiFi SSID**: Your home WiFi name
   - **WiFi Password**: Your WiFi password
   - **HAM Alert Username**: (optional) Your hamalert.org username
   - **HAM Alert Password**: (optional) Your hamalert.org password
   - **Filter Callsign**: (optional) e.g., "W1AW" to only show that station
   - **Filter Band**: (optional) e.g., "20m" to only show 20 meter band
   - **Use REST API**: Keep checked (recommended)

5. Click **Save & Connect**
6. The ESP32 will restart and connect to your WiFi

#### 7. Operation

- The display shows HAM alerts in real-time
- **Green circle** top-right = WiFi connected
- **Red circle** top-right = WiFi disconnected
- New spots appear in **cyan color**
- Older spots appear in **green color**
- Web UI is available at: `http://<device-ip>:8080/` (or `http://hamview.local:8080/`)
- Updates every 30 seconds in REST mode (legacy endpoint may fail)
- If REST fails (404/403/401), firmware switches to Telnet automatically

### Troubleshooting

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
GPIO 12  <------- MISO (SDO)
GPIO 10  -------> SCLK (SCK)
GPIO 9   -------> CS
GPIO 8   -------> DC
GPIO 7   -------> RST (or connect to EN)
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
1. In `main.cpp`, temporarily uncomment this line in `setup()`:
   ```cpp
   wm.resetSettings();
   ```
2. Upload: `pio run -t upload`
3. The device will start in AP mode again
4. After configuring, comment the line back out and re-upload

Happy DXing! 📻
