# Networking

## Provisioning (Captive Portal)

- SSID: **HamAlert-Setup**
- Portal IP: **http://172.16.27.1/**

If the captive portal doesn’t auto-open, manually browse to `172.16.27.1`.

## Web UI

- Default app port: **8080**
- URL: `http://<device-ip>:8080/`
- Test endpoint: `http://<device-ip>:8080/test`

### Why not port 80?

WiFiManager’s config portal runs an internal web server on port 80. On ESP32, after the portal exits, port 80 can remain busy long enough that AsyncTCP can’t bind and prints:

- `begin(): bind error: -8`

To avoid this conflict, HamView’s app server uses port 8080.

### Changing the app port

Edit `APP_HTTP_PORT` in [src/main.cpp](../src/main.cpp).

## Discovery (mDNS)

HamView attempts to advertise:

- `http://hamview.local:8080/`

mDNS works on many home networks (Bonjour/Avahi). Some enterprise networks/VLANs block it.

## Verifying connectivity

From a computer on the same network:

- Check the port is open: `nmap <ip> -p 8080`
- Check the test endpoint: `curl http://<ip>:8080/test`

If you can ping but 8080 times out, double-check you have the correct IP/MAC for the ESP32.
