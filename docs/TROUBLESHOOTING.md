# Troubleshooting
## Build Errors

### "TypeError: argument of type 'NoneType' is not iterable" during build

**Cause**: Missing `framework = arduino` line in platformio.ini

**Solution**: 
1. Open `platformio.ini`
2. Add `framework = arduino` under the `[env:...]` section:
   ```ini
   [env:freenove_esp32_s3_wroom]
   platform = espressif32
   board = freenove_esp32_s3_wroom
   framework = arduino
   ```
3. Save and rebuild: `pio run`

### Compilation fails with JSON syntax errors

**Cause**: JSON configuration accidentally pasted into C++ source file

**Solution**: Check that main.cpp starts with `#include` statements, not JSON. Remove any JSON configuration blocks.
## Web page doesn’t load

1. Use the correct URL/port:
   - `http://<device-ip>:8080/`
2. Verify the device is reachable:
   - `ping <device-ip>`
3. Verify the server responds:
   - `curl http://<device-ip>:8080/test`
4. Verify the port is open:
   - `nmap <device-ip> -p 8080`

If `curl` works but your browser doesn’t, try another browser or disable VPN/proxy.

## Port 80 is closed

Expected: HamView runs the web UI on **8080** to avoid WiFiManager conflicts.

## “begin(): bind error: -8”

This indicates the server failed to bind to the requested port.

- If you see it on port 80, use port 8080 (default).
- If you see it on port 8080, confirm nothing else in your firmware binds that port and reboot the device.

## HamAlert shows connected but no spots

- REST mode may fail due to endpoint changes; Telnet is recommended.
- Check serial logs at 115200:
  - `pio device monitor -b 115200`
- Confirm you see the telnet banner and `Operation successful` after `set/json`.

## Need to re-run the setup portal

- Hold the BOOT button (GPIO0) during boot to clear WiFiManager settings.
- BOOT-at-boot also skips TFT initialization (safe headless mode).

If you’re troubleshooting the display itself, start with [docs/TFT.md](TFT.md).

## Serial logs

- Monitor: `pio device monitor -b 115200`
- If uploads fail because the monitor holds the port, stop the monitor first.
