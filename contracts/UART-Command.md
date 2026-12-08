# UART command contract

How a host (laptop, web dashboard) talks to the EFuel ESP32 firmware over its serial port.

## Transport

| Setting | Value |
|---|---|
| Port | ESP32-C3 native USB (USB CDC), e.g. `/dev/ttyACM0` or `COM3` |
| Baud rate | 115200 (8N1) |
| Framing | One message per line. The firmware accepts `\n`, `\r` or `\r\n` as line end and sends `\n`. |
| Max request length | 128 characters; longer lines are cut off. |

Opening the port can reset the board. Wait about 2 s after opening before sending the first request.

## Value encoding

Fields are separated by single spaces. A value that contains a space must be URL-encoded:

| Character | Write as |
|---|---|
| space | `%20` |
| `%` | `%25` |

Any `%XX` hex escape is decoded, so other characters may be encoded too. Characters that are not escaped, including `#`, `+` and `'`, are taken as typed. An invalid escape such as `100%` or `%zz` is kept literally.

## Messages from the firmware

Every line the firmware sends starts with one of two prefixes:

- `ACTION_RESP`: a reply to a request the host sent.
- `EVENT`: something that happened without a request, such as auto-connect at boot or a dropped connection.

Reason tokens (`<reason>`) never contain spaces. They are ESP-IDF disconnect reason names, for example `AUTH_FAIL`, `AUTH_EXPIRE`, `NO_AP_FOUND`, `HANDSHAKE_TIMEOUT`, `BEACON_TIMEOUT`, `NOT_ASSOCED`, or `TIMEOUT` when the driver gave no reason.

## Requests

### `WIFI_CONNECT <ssid> [password]`

Connects to a WiFi network in station mode. Leave out the password for an open network.

```
WIFI_CONNECT My%20Home%20#2 secret123
```

Replies:

| Reply | Meaning |
|---|---|
| `ACTION_RESP WIFI CONNECTING` | The attempt started. Sent once; the result line follows within 15 s. |
| `ACTION_RESP WIFI CONNECTED <ip> <mac>` | Connected and got an IP. Example: `ACTION_RESP WIFI CONNECTED 192.168.1.50 AA:BB:CC:DD:EE:FF` |
| `ACTION_RESP WIFI FAIL_CONNECT <reason>` | No IP within 15 s. |
| `ACTION_RESP WIFI SAVE_FAIL` | Connected, but the network could not be saved to flash. Follows `CONNECTED`. |
| `ACTION_RESP WIFI ERROR USAGE` | The SSID is missing. |

Behaviour:

- The network is saved to flash only after `CONNECTED`. It replaces the previously saved network, and the board connects to it on every boot. A failed attempt leaves the saved network unchanged.
- After `FAIL_CONNECT` the WiFi driver keeps retrying in the background. If it connects later, the firmware sends `EVENT WIFI CONNECTED <ip> <mac>` and saves the network.
- A new `WIFI_CONNECT` cancels any attempt that is still running.

### `STATUS WIFI`

Reports the current WiFi state in one line. Use it to resync after opening the port, after a reboot, or after a timeout.

| Reply | Meaning |
|---|---|
| `ACTION_RESP WIFI CONNECTED <ip> <mac>` | Connected and has an IP. |
| `ACTION_RESP WIFI CONNECTING` | A connect attempt is running (from boot or `WIFI_CONNECT`), not yet past its 15 s limit. |
| `ACTION_RESP WIFI DISCONNECTED <reason>` | Not connected. The driver keeps retrying in the background. `<reason>` is the last disconnect reason, or `TIMEOUT`. |
| `ACTION_RESP WIFI NO_SAVED` | No network is saved and none was requested. |
| `ACTION_RESP STATUS ERROR USAGE` | The argument is missing or not `WIFI`. |

Do not send `STATUS WIFI` while waiting for a `WIFI_CONNECT` result: its `CONNECTING` reply looks the same as the request's.

### Unknown request

| Reply | Meaning |
|---|---|
| `ACTION_RESP ERROR UNKNOWN_COMMAND <name>` | The first word of the line is not a known request. |

Empty lines are ignored.

## Events

| Event | When |
|---|---|
| `EVENT HEARTBEAT <uptime_ms>` | Every 500 ms, from boot on. `<uptime_ms>` is milliseconds since boot; it wraps after about 49 days. |
| `EVENT WIFI NO_SAVED` | At boot, no network is saved. |
| `EVENT WIFI CONNECTING` | At boot, auto-connect to the saved network started. Sent once. |
| `EVENT WIFI CONNECTED <ip> <mac>` | A connection that no request is waiting for came up: boot auto-connect, reconnect after a drop, or late success after `FAIL_CONNECT`. |
| `EVENT WIFI FAIL_CONNECT <reason>` | Boot auto-connect got no IP within 15 s. The driver keeps retrying. |
| `EVENT WIFI LOST <reason>` | An established connection dropped. The driver reconnects on its own. |

## Notes for host software

- Use `EVENT HEARTBEAT` as a watchdog. If no heartbeat arrives for 1.5 s (3 missed beats), treat the board as disconnected or hung. If `<uptime_ms>` is smaller than in the previous heartbeat (and not near the 49-day wrap), the board rebooted: any request in flight is lost.
- Replies carry no request ID. Send one request and wait for its result line before sending the next.
- After `ACTION_RESP WIFI CONNECTING`, wait about 16 s for the result line. If none comes, send `STATUS WIFI`. Liveness comes from `EVENT HEARTBEAT`, not from repeated replies.
- Match on the first three tokens (`ACTION_RESP WIFI CONNECTED`) and read the remaining tokens as fields. New fields may be appended at the end of a line later.
- Lines that start with neither `ACTION_RESP` nor `EVENT` are boot or debug output. Ignore them.
