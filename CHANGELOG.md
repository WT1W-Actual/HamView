# Changelog

All notable changes to this project are documented here.

The project is currently evolving quickly; entries focus on user-visible behavior.

## Unreleased

- Web UI runs on port 8080 by default to avoid WiFiManager/port-80 bind conflicts.
- Captive portal uses `172.16.27.1` as its AP gateway.
- HamAlert REST legacy endpoint (`/api.php`) returns 404; firmware auto-falls back to Telnet.
- Added mDNS advertising for easier access (when supported): `hamview.local`.

## 2025-12 (stability + usability)

- Improved WiFiManager portal reliability on macOS.
- Prevented repeated `AsyncTCP begin(): bind error: -8` by separating web UI port.
- Added safer “headless/web-only” mode when no TFT is attached.
