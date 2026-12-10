# EFuel ESP32 firmware

Firmware for the EFuel electronic nose: an ESP32-C3 SuperMini on a 6-sensor PCB that reads MQ gas
sensors through two ADS1115 ADCs and switches a pump through a relay. A host talks to it over USB
serial or MQTT; the web dashboard is
[EFuel-FP-IoT_webdashboard](https://github.com/manoedinata/EFuel-FP-IoT_webdashboard).

## Hardware

| Part | Connection |
|---|---|
| ADS1 ADS1115 | I2C 0x48, GPIO6 SDA, GPIO7 SCL, through level shifter Q1/Q2 |
| ADS2 ADS1115 | I2C 0x49, same bus |
| Relay K1 (pump) | GPIO10 drives Q3, active HIGH; contacts on J3 COM/NO |
| Status LED | GPIO8, active LOW: on while WiFi is connected |
| Power | 5 V into J1 feeds the sensor heaters, both ADS1115 and the relay coil |

USB alone powers only the ESP32. Without 5 V on J1 the sensors stay cold, the ADCs do not answer
and the relay does not move.

Sensors fitted so far:

| Position | Sensor | ADC input | Load resistor |
|---|---|---|---|
| Sensor 1 | MQ-2 | ADS1 AIN0 | 10 kΩ |
| Sensor 2 | MQ-135 | ADS1 AIN1 | about 9.5 kΩ: the board's 200 kΩ RL2 with 10 kΩ soldered in parallel |
| Sensor 3 | MQ-3 | ADS1 AIN2 | 20 kΩ (RL3) |
| Sensor 4 | MQ-6 | ADS1 AIN3 | 10 kΩ |
| Sensor 5 | MQ-5 | ADS2 AIN0 | 10 kΩ |

At 200 kΩ the MQ-135 sat at 4 V in clean air, too close to the 5 V ceiling, so RL2 was lowered.

Keep the pump and relay away from open fuel vapour: the relay contacts spark when they switch.

## Build and flash

The project uses [PlatformIO](https://platformio.org/).

```sh
pio run                      # build
pio run -t upload            # build and flash over USB
pio device monitor           # serial console, 115200 baud
pio test --test-port /dev/ttyACM0   # unit tests; they run on the board
```

Close the dashboard's serial connection first: only one program can hold the port.

## Talking to the board

Every request and reply is one text line over USB serial at 115200 baud. The full contract is
[`contracts/UART-Command.md`](contracts/UART-Command.md). A few examples:

```
> MQ3
< EVENT MQ3 3378 0.633
> PUMP ON
< ACTION_ACK PUMP OK
> ACTION_RESP PUMP
< EVENT PUMP ON
```

Change the contract in the same commit as any change to a command.

## MQTT

The board speaks the same lines through an MQTT broker such as EMQX. Copy
`include/mqtt_config.example.h` to `include/mqtt_config.h`, fill in the broker address and login,
then build and flash. Git ignores that file; without it the firmware builds with MQTT off.

With the topic prefix `efuel/board1`, publish requests to `efuel/board1/cmd` and read replies from
`efuel/board1/out`. Anyone who can publish to `cmd` can switch the pump, so give the broker a
login and use TLS (`mqtts://`).

## Layout

| Path | What is there |
|---|---|
| `src/main.cpp` | `setup()` and `loop()` |
| `src/commands/` | UART command handlers, one file per component |
| `src/gas/`, `src/pump/`, `src/wifi/` | Hardware drivers, with no UART code |
| `src/heartbeat.cpp`, `src/statusled.cpp` | Heartbeat line and status LED |
| `include/` | Headers, mirroring `src/`; see [`include/README.md`](include/README.md) |
| `lib/BoardCommunication/` | UART and MQTT: the line parser and replies; see [`lib/README.md`](lib/README.md) |
| `test/` | Unit tests |
| `contracts/UART-Command.md` | The UART and MQTT protocol |

## Formatting

Code follows [`.clang-format`](.clang-format): Google style at 100 columns. VS Code formats on
save with the settings in `.vscode/`. To format every file at once:

```sh
./format.sh
```

It uses `clang-format` from `PATH`, or the copy bundled with the VS Code C/C++ extension. On
Windows, run it from Git Bash.
