# Changelog

All notable changes to this project are documented here.

The project is currently evolving quickly; entries focus on user-visible behavior.

## 2025-12-18

- **Fixed**: Added missing `framework = arduino` to platformio.ini (required for ESP32 builds)
- **Fixed**: Removed accidentally pasted JSON configuration from main.cpp that prevented compilation
- **Improved**: Build now completes successfully on macOS with PlatformIO

## Unreleased

- **Added**: Automatic WiFi reconnection on startup - saves last successful WiFi credentials
  - Attempts saved WiFi connection first (10 second timeout)
  - Only shows captive portal if saved connection fails
  - Faster startup when WiFi is available
  - Hold BOOT button to force portal and reset saved WiFi
- **Changed**: Increased spot font size from 1 to 2 for better readability on TFT display
- **Changed**: Reduced max spots from 50 to 10 (keeping only most recent spots)
- **Changed**: Increased line height to accommodate larger text
- **Added**: Spot age display showing time elapsed since spot was received (e.g., "5s", "2m", "1h")
  - Age column added to both TFT screen and web interface
  - Auto-updates on web page refresh
- **Added**: Continent information now displayed for all spotted calls on both TFT screen and web interface
- **Fixed**: Telnet connection issues preventing HamAlert updates from being received
  - Added proper server response handling during login sequence
  - Implemented automatic reconnection every 10 seconds if disconnected
  - Added keepalive messages every 2 minutes to prevent server timeout
  - Enhanced logging with `[HamAlert]` prefixed messages for easier debugging
  - Added JSON mode confirmation to verify successful command execution
- Web UI runs on port 8080 by default to avoid WiFiManager/port-80 bind conflicts.
- Captive portal uses `172.16.27.1` as its AP gateway.
- HamAlert REST legacy endpoint (`/api.php`) returns 404; firmware auto-falls back to Telnet.
- Added mDNS advertising for easier access (when supported): `hamview.local`.
- TFT init is enabled again with a BOOT-button safe mode to force headless startup.
- Added PlatformIO pre-script to patch TFT_eSPI ESP32-S3 SPI port macro to prevent crashes.

## 2025-12 (stability + usability)

- Improved WiFiManager portal reliability on macOS.
- Prevented repeated `AsyncTCP begin(): bind error: -8` by separating web UI port.
- Added safer “headless/web-only” mode when no TFT is attached.
