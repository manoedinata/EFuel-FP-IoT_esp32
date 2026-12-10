# include/

Headers for the sources in `src/`. They mirror its layout:

| Header | Source | What it declares |
|---|---|---|
| `commands/commands.h` | `src/commands/commands.cpp` | `registerCommands()` and `ack()` |
| `commands/gas.h`, `pump.h`, `wifi.h` | `src/commands/` | Each component's UART commands |
| `gas/gas.h` | `src/gas/gas.cpp` | MQ-2, MQ-3, MQ-5, MQ-6 and MQ-135 readings |
| `gas/ads1115.h` | `src/gas/ads1115.cpp` | One ADS1115 conversion |
| `pump/pump.h` | `src/pump/pump.cpp` | The pump relay |
| `wifi/WifiManager.h` | `src/wifi/WifiManager.cpp` | WiFi station, scan and saved network |
| `board.h` | `src/main.cpp` | The global `board`: print replies to it, not to `Serial` |
| `mqtt_config.example.h` | none | Template for `mqtt_config.h`, the broker address and login, which git ignores |
| `heartbeat.h` | `src/heartbeat.cpp` | The `EVENT HEARTBEAT` line |
| `statusled.h` | `src/statusled.cpp` | The status LED |

Include them by their path under `include/`, in quotes:

```cpp
#include "gas/gas.h"
#include "commands/commands.h"
```

Library headers from `lib/` use angle brackets, for example `#include <BoardCommunication.h>`.

A new component gets its header in `include/<component>/` and its source in `src/<component>/`.
Its UART commands go in `include/commands/<component>.h` and `src/commands/<component>.cpp`.
