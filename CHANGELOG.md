# Changelog

All notable changes to this project are documented here.

The project is currently evolving quickly; entries focus on user-visible behavior.

## 2025-12-18

- **Fixed**: Added missing `framework = arduino` to platformio.ini (required for ESP32 builds)
- **Fixed**: Removed accidentally pasted JSON configuration from main.cpp that prevented compilation
- **Improved**: Build now completes successfully on macOS with PlatformIO

## Unreleased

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
