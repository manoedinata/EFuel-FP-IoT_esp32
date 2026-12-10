# UART command contract

How a host (laptop, web dashboard) talks to the EFuel ESP32 firmware over its serial port.
The same lines also work through an MQTT broker; see [MQTT](#mqtt) for what differs.

## Transport

| Setting | Value |
|---|---|
| Port | ESP32-C3 native USB (USB CDC), e.g. `/dev/ttyACM0` or `COM3` |
| Baud rate | 115200 (8N1) |
| Framing | One message per line. The firmware accepts `\n`, `\r` or `\r\n` as line end and sends `\n`. |
| Max request length | 128 characters; longer lines are cut off. |

Opening the port can reset the board. Wait about 2 s after opening before sending the first request.

## MQTT

Available when the firmware was built with a broker configured (`include/mqtt_config.h`) and the
board is on WiFi. `<topic>` is the prefix set there, for example `efuel/board1`.

| Topic | Direction | Content |
|---|---|---|
| `<topic>/cmd` | host to board | One request per message, without a line end. Longer than 128 bytes is cut off. |
| `<topic>/out` | board to host | One reply line per message, QoS 0, without a line end. |
| `<topic>/status` | board to host | `online` or `offline`, retained. `offline` comes from the broker about 20 s after it loses the board. |

What differs from the serial port:

- `WIFI_CONNECT`, `WIFI_DISCONNECT`, `WIFI_SCAN` and `WIFI_TXPOWER` work over the serial port only.
  Over MQTT they answer `ACTION_ACK <name> ERROR`. `ACTION_RESP WIFI_...` works over both.
- There is no `EVENT HEARTBEAT`. Watch `<topic>/status` instead.
- Retained messages on `<topic>/cmd` are ignored, so an old `PUMP ON` cannot run again.
- A reply goes to the serial port and to `<topic>/out`, whichever of them the request came from.
  Every host sees the replies to the others.
- Replies made while the broker is unreachable are not sent later. If no reply comes, ask again.

## The three prefixes

| Prefix | Direction | Meaning |
|---|---|---|
| `ACTION_RESP <name>` | host to board | Asks for the latest state of action `<name>`. |
| `ACTION_ACK <name> <OK\|ERROR>` | board to host | Whether the request that starts action `<name>` was carried out. |
| `EVENT ...` | board to host | A state the host asked for, and the heartbeat. |

A request that starts an action — `WIFI_CONNECT`, `WIFI_DISCONNECT`, `WIFI_SCAN`, `PUMP` — answers exactly one
`ACTION_ACK` line and nothing else. `OK` means the firmware acted on it, `ERROR` means it rejected
it, which for these requests only happens when an argument is missing or misspelled. The outcome of
the action itself is learned by polling `ACTION_RESP <name>` afterwards.

`<name>` in the ack is the request's own first word, so the host can tell which request it answers.
An unrecognised request answers `ACTION_ACK UNKNOWN ERROR`: the word the host sent is not echoed,
because it could hold anything.

`ACTION_RESP` is a request the firmware knows, so a name after it that it does not keep a state for
answers `ACTION_ACK ACTION_RESP ERROR`, not `UNKNOWN`. A name it does keep answers only the `EVENT`
line with that state, and no ack: the state is its own acknowledgement.

The board prints on its own only `EVENT HEARTBEAT`, because the host needs it as a watchdog.

```
> WIFI_SCAN ON
< ACTION_ACK WIFI_SCAN OK
> ACTION_RESP WIFI_SCAN
< EVENT WIFI_SCAN RESULT 2 1430 IRIS -47 WPA2_PSK My%20Home%20#2 -71 WPA_WPA2_PSK
> WIFI_CONNECT IRIS secret123
< ACTION_ACK WIFI_CONNECT OK
> ACTION_RESP WIFI_CONNECT
< EVENT WIFI_CONNECT CONNECTING
> ACTION_RESP WIFI_CONNECT
< EVENT WIFI_CONNECT CONNECTED 192.168.0.42 AA:BB:CC:DD:EE:FF
```

## Value encoding

Fields are separated by single spaces. A value that contains a space must be URL-encoded, in both
directions:

| Character | Write as |
|---|---|
| space | `%20` |
| `%` | `%25` |

In a reply the firmware encodes space, `%`, and control characters (below `0x20`, and `0x7F`),
and leaves every other character as it is. A control character would otherwise break the one
message per line framing.

Any `%XX` hex escape is decoded, so other characters may be encoded too. Characters that are not
escaped, including `#`, `+` and `'`, are taken as typed. An invalid escape such as `100%` or `%zz`
is kept literally.

Reason tokens (`<reason>`) never contain spaces. They are ESP-IDF disconnect reason names, for
example `AUTH_FAIL`, `AUTH_EXPIRE`, `NO_AP_FOUND`, `HANDSHAKE_TIMEOUT`, `BEACON_TIMEOUT`,
`NOT_ASSOCED`, or `TIMEOUT` when the driver gave no reason.

`STA_LEAVING` is never reported. The firmware disconnects the station itself in several places,
including before a scan, and the driver reports that as `STA_LEAVING`; recording it would hide the
real reason the board is not connected. An access point that deauthenticates the board with that
same reason is therefore not reported either.

## Actions

### `WIFI_CONNECT <ssid> [password]`

Starts a connection to a WiFi network in station mode. Leave out the password for an open network.

| Reply | Meaning |
|---|---|
| `ACTION_ACK WIFI_CONNECT OK` | The attempt started. Poll `ACTION_RESP WIFI_CONNECT` for the outcome. |
| `ACTION_ACK WIFI_CONNECT ERROR` | The SSID is missing. Nothing was changed. |

```
WIFI_CONNECT My%20Home%20#2 secret123
```

Behaviour:

- The attempt runs for 15 s, during which the state is `CONNECTING`.
- After those 15 s the WiFi driver keeps retrying in the background, so the state can turn from
  `DISCONNECTED` to `CONNECTED` later without a new request.
- The network is saved to flash only once the board has an IP. It replaces the previously saved
  network, and the board connects to it on every boot. A failed attempt leaves the saved network
  unchanged.
- A new `WIFI_CONNECT` cancels any attempt that is still running.

### `WIFI_DISCONNECT`

Drops the link and stops the driver's background retries. Takes no argument; anything after the
name is ignored.

| Reply | Meaning |
|---|---|
| `ACTION_ACK WIFI_DISCONNECT OK` | The station was taken off the network. The state turns to `OFF`. |

Behaviour:

- The saved network stays in flash, so the board connects to it again on the next boot. Nothing is
  forgotten and nothing is erased.
- The board stays off until the next `WIFI_CONNECT` or a reboot. A `WIFI_SCAN` does not rejoin.
- An attempt still running is cancelled, and the network it was for is not saved even if that
  attempt lands afterwards.

### `WIFI_SCAN <ON|OFF|RETRY>`

Controls the background scan. Read the list with `ACTION_RESP WIFI_SCAN`.

| Reply | Meaning |
|---|---|
| `ACTION_ACK WIFI_SCAN OK` | The argument was carried out. |
| `ACTION_ACK WIFI_SCAN ERROR` | The argument is not `ON`, `OFF` or `RETRY` (uppercase). Nothing was changed. |

| Argument | Effect |
|---|---|
| `ON` | Start background scanning: one sweep now, then another every 10 s. |
| `OFF` | Stop scanning and drop the cached list. |
| `RETRY` | Run one extra sweep now, whatever the mode. |

Behaviour:

- `RETRY` works whether the mode is on or off. With the mode off it leaves one cached result, which
  stays until `OFF` drops it.
- At most 16 networks are kept, strongest first. A name appears once, so several access points of
  one mesh collapse into the strongest of them. Hidden networks are left out, because a scan
  reveals no name to pass to `WIFI_CONNECT`.
- A sweep briefly interrupts traffic while the board is connected. With the mode on that happens
  every 10 s, so send `WIFI_SCAN OFF` once the list is no longer on screen.

### `WIFI_TXPOWER <MAX|LOW>`

Sets the radio's transmit power. The choice is saved to flash and survives a reboot.

| Reply | Meaning |
|---|---|
| `ACTION_ACK WIFI_TXPOWER OK` | The power was set and saved. |
| `ACTION_ACK WIFI_TXPOWER ERROR` | The argument is not `MAX` or `LOW` (uppercase). Nothing was changed. |

| Argument | Power | When |
|---|---|---|
| `LOW` | 8.5 dBm | The default. Full power stops some ESP32-C3 boards associating at all, because of their antenna design, so a board that fails with `NOT_ASSOCED` belongs here. |
| `MAX` | 19.5 dBm | Reaches a distant access point. On the board here it turned `NO_AP_FOUND` into `AUTH_EXPIRE` on an access point at -95 dBm, which is the radio's floor. |

It takes effect on the next association, not on the link in progress, so set it before `WIFI_CONNECT`. It does not change receive sensitivity: an access point the board can barely hear stays out of reach whatever this is set to.

### `PUMP <ON|OFF> [seconds]`

Switches the air pump through relay K1 (contact J3 COM/NO). The pump is off at boot and after
every reset.

```
PUMP ON 120
```

`ON` takes an optional limit in whole seconds, `1` to `600`, after which the board turns the pump
off by itself, even if the host is gone by then. Without it the pump stays on until `PUMP OFF` or
a reset. The board does not report the moment it turns off: poll `ACTION_RESP PUMP`. A new `PUMP`
request replaces the limit of an earlier one.

| Reply | Meaning |
|---|---|
| `ACTION_ACK PUMP OK` | The relay was switched. |
| `ACTION_ACK PUMP ERROR` | The argument is missing or not `ON`/`OFF` (uppercase), or the limit is not a whole number from 1 to 600. The relay did not move. |

The relay coil runs from the 5 V on J1. With only the ESP's USB connected, the firmware still
switches its pin but the relay does not move.

## Requests for state

### `ACTION_RESP WIFI_CONNECT`

| Reply | Meaning |
|---|---|
| `EVENT WIFI_CONNECT CONNECTED <ip> <mac> [SAVE_FAIL]` | Connected and has an IP. Example: `EVENT WIFI_CONNECT CONNECTED 192.168.1.50 AA:BB:CC:DD:EE:FF` |
| `EVENT WIFI_CONNECT CONNECTING` | An attempt is running (from boot or `WIFI_CONNECT`), not yet past its 15 s limit. |
| `EVENT WIFI_CONNECT DISCONNECTED <reason>` | Not connected. The driver keeps retrying in the background. `<reason>` is the last disconnect reason, or `TIMEOUT`. |
| `EVENT WIFI_CONNECT OFF` | `WIFI_DISCONNECT` took the station off the network. It stays off until the next `WIFI_CONNECT` or a reboot. |
| `EVENT WIFI_CONNECT NO_SAVED` | No network is saved and none was requested. |

The trailing `SAVE_FAIL` token appears when the network could not be written to flash: the board is
connected, but will not come back to this network after a reboot. It stays on the line until the
next `WIFI_CONNECT`.

### `ACTION_RESP WIFI_SCAN`

| Reply | Meaning |
|---|---|
| `EVENT WIFI_SCAN RESULT <count> <age_ms> <ssid> <rssi> <auth> ...` | The cached list, one line. |
| `EVENT WIFI_SCAN SCANNING` | The first sweep has not finished, so there is nothing cached yet. |
| `EVENT WIFI_SCAN OFF` | Nothing has been scanned since the last `WIFI_SCAN OFF`, or since boot. |
| `EVENT WIFI_SCAN FAILED` | The last sweep gave no result and no earlier one is cached. |

`RESULT` fields:

| Field | Value |
|---|---|
| `<count>` | How many networks follow, `0` to 16. |
| `<age_ms>` | Milliseconds since the sweep that produced the list finished. |
| `<ssid> <rssi> <auth>` | Repeated `<count>` times: name URL-encoded, signal in dBm (always negative, e.g. `-62`), and one of `OPEN`, `WEP`, `WPA_PSK`, `WPA2_PSK`, `WPA_WPA2_PSK`, `ENTERPRISE`, `WPA3_PSK`, `WPA2_WPA3_PSK`, `WAPI_PSK`, `UNKNOWN`. Pass no password with `WIFI_CONNECT` for `OPEN`. |

Read the list as `<count>` groups of three tokens after `<age_ms>`. Nothing follows the list, so a
later field would go before `<ssid>`, not at the end of the line.

This reply never waits for the radio. Send `WIFI_SCAN ON` or `WIFI_SCAN RETRY` first, or the reply
is `OFF`.

### `ACTION_RESP WIFI_TXPOWER`

| Reply | Meaning |
|---|---|
| `EVENT WIFI_TXPOWER <MAX\|LOW> <dBm>` | The saved choice, and the power the radio reports, in dBm with two decimals. Example: `EVENT WIFI_TXPOWER LOW 8.50` |

### `ACTION_RESP PUMP`

| Reply | Meaning |
|---|---|
| `EVENT PUMP ON` | The firmware is driving the relay closed. |
| `EVENT PUMP OFF` | The relay is open. |
| `ACTION_ACK ACTION_RESP ERROR` | Reply to any other name after `ACTION_RESP`: there is no such state. |

This is what the firmware last commanded, not a measurement: it cannot tell whether the relay has
5 V or the pump is drawing current.

## Sensor readings

### `MQ2`, `MQ3`, `MQ5`, `MQ6` and `MQ135`

Read one gas sensor now. None takes an argument; anything after the name is ignored.

| Request | Sensor | Board position | ADC input |
|---|---|---|---|
| `MQ2` | MQ-2 (combustible gas, smoke) | Sensor 1, load resistor 10 kΩ | ADS1 (0x48) AIN0 |
| `MQ3` | MQ-3 (alcohol) | Sensor 3, load resistor 20 kΩ | ADS1 (0x48) AIN2 |
| `MQ5` | MQ-5 (LPG, natural gas) | Sensor 5, load resistor 10 kΩ | ADS2 (0x49) AIN0 |
| `MQ6` | MQ-6 (LPG, butane) | Sensor 4, load resistor 10 kΩ | ADS1 (0x48) AIN3 |
| `MQ135` | MQ-135 (air quality) | Sensor 2, load resistor about 9.5 kΩ | ADS1 (0x48) AIN1 |

| Reply | Meaning |
|---|---|
| `EVENT <name> <raw> <volts>` | `<name>` is the request's own word. Examples: `EVENT MQ3 3378 0.633`, `EVENT MQ135 4160 0.780` |
| `ACTION_ACK <name> ERROR` | The ADS1115 that sensor is on did not answer. Nothing was read. |

| Field | Value |
|---|---|
| `<raw>` | ADS1115 count, a signed 16-bit integer. One count is 0.1875 mV. Near 0 V it can read `-1`. |
| `<volts>` | The sensor's output voltage, three decimals: `<raw>` × 6.144 / 32768. |

Behaviour:

- Every request does a fresh conversion, which takes about 10 ms. Nothing is cached.
- The voltage rises as the gas gets stronger. It is not converted to ppm, because the sensors are
  not calibrated.
- The ADS1115 and the sensor heaters run from the 5 V on J1. With only the ESP's USB connected,
  the reply is `ERROR`.
- Leave the heaters on for several minutes before trusting a reading. A new sensor keeps drifting
  for its first 24 to 48 hours of heating.
- Switching the pump relay lowers the 5 V rail briefly, which shifts every reading. Read the
  sensors before switching, or about 1 s after.

### `MQ`

Reads all five sensors in one request. Takes no argument; anything after the name is ignored. Over
MQTT use this instead of five requests, which cost a round trip each.

| Reply | Meaning |
|---|---|
| `EVENT MQ <name> <raw> <volts> ...` | Every sensor in one line, in the order `MQ2`, `MQ3`, `MQ5`, `MQ6`, `MQ135`. |
| `ACTION_ACK MQ ERROR` | Neither ADS1115 answered. Nothing was read. |

```
> MQ
< EVENT MQ MQ2 2101 0.394 MQ3 3378 0.633 MQ5 - - MQ6 1874 0.351 MQ135 4160 0.780
```

Read the line as groups of three tokens after `EVENT MQ`, and find a sensor by its `<name>`: a
sensor added later becomes another group at the end. `<raw>` and `<volts>` are the same as above.
Both are `-` when that sensor could not be read; here the second ADS1115, with the MQ-5, did not
answer. The sensors are read one after another, about 50 ms for all five.

## Heartbeat

| Line | When |
|---|---|
| `EVENT HEARTBEAT <uptime_ms>` | Every 500 ms, from boot on. `<uptime_ms>` is milliseconds since boot; it wraps after about 49 days. |

This is the only line the firmware sends unrequested.

## Notes for host software

- Use `EVENT HEARTBEAT` as a watchdog. If no heartbeat arrives for 1.5 s (3 missed beats), treat
  the board as disconnected or hung. If `<uptime_ms>` is smaller than in the previous heartbeat
  (and not near the 49-day wrap), the board rebooted: the pump is off again, and the WiFi state
  starts over.
- Replies carry no request ID. Send one `ACTION_RESP` and wait for its reply before the next.
- Every request is answered within milliseconds, because no reply ever waits for the radio. If
  nothing comes back, the line never arrived: the port is gone, or the board is hung.
- After `WIFI_CONNECT`, poll `ACTION_RESP WIFI_CONNECT` until it stops answering `CONNECTING`,
  which takes up to 16 s. Once a second is plenty.
- `ACTION_ACK ... OK` only says the firmware accepted the request. Whether the pump moved or the
  network came up is a separate question, answered by `ACTION_RESP <name>`.
- Match on the first three tokens (`EVENT WIFI_CONNECT CONNECTED`, `ACTION_ACK PUMP OK`) and read
  the remaining tokens as fields. New fields may be appended at the end of a line later, except on the
  `EVENT WIFI_SCAN RESULT` and `EVENT MQ` lines, which end with a list.
- Lines that start with neither `EVENT` nor `ACTION_ACK` are boot or debug output. Ignore them.
  `ACTION_RESP` is a word the host sends, so the board never starts a line with it.
