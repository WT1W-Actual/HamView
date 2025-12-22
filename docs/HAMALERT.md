# HamAlert Integration

HamView supports two ingestion modes:

## Telnet (Recommended)

- Host: `hamalert.org`
- Port: `7300`
- Connection: persistent TCP client with automatic reconnection

HamView logs in using your HamAlert username/password, then issues:

- `set/json`

This switches the feed into JSON messages that are easier to parse.

### Connection Features

- **Automatic reconnection**: Reconnects every 10 seconds if connection is lost
- **Keepalive messages**: Sends keepalive every 2 minutes to prevent server timeout
- **Detailed logging**: All telnet traffic is prefixed with `[HamAlert]` for easy debugging
- **Response verification**: Reads and logs server responses during login sequence
- **JSON mode confirmation**: Verifies that JSON mode was successfully enabled

### Debugging

Monitor the serial output for telnet status:
- `[HamAlert] Attempting connection...` - Connection attempt started
- `[HamAlert] TCP connected` - TCP socket established
- `[HamAlert] Login complete - waiting for spots` - Authentication successful
- `[HamAlert RX]:` - Data received from server
- `[HamAlert] New spot:` - Spot successfully parsed and displayed

The 30-second status update shows telnet connection state.

### Notes

- Telnet is the most reliable option when HamAlert’s REST endpoints change.
- If you use filters (callsign/band), those are currently applied to the REST request; Telnet filtering depends on HamAlert’s telnet-side capabilities and your account settings.

## REST (Legacy)

HamView includes REST support, but the historical endpoint:

- `https://hamalert.org/api.php`

has been observed returning **HTTP 404**.

Note: the configuration portal includes a "Use REST API (legacy)" checkbox (unchecked by default). Telnet is the reliable path.

### Auto fallback

If HamView receives HTTP 404/403/401 from REST, it automatically:

- switches to Telnet mode, and
- persists `useREST=false` in preferences.

## Credential logging

Firmware avoids printing the HamAlert password in URLs/logs.
