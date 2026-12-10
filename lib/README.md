# lib/

Code that PlatformIO builds as a separate library and links into the firmware.

| Library | What it does |
|---|---|
| `BoardCommunication/` | Takes command lines from UART and MQTT, calls the handler registered for each command name, sends replies to both, and URL-encodes and decodes argument values |

`BoardCommunication` lives here, not in `src/`, because the unit tests in `test/` can use a library
without building `src/`. Building `src/` into a test would also bring in `main.cpp`, whose
`setup()` and `loop()` clash with the test's own.

Everything else is in `src/` and `include/`. Put code here only when a test needs it.

Each library gets its own folder, with its header and source side by side:

```
lib/
└── BoardCommunication/
    ├── BoardCommunication.h
    └── BoardCommunication.cpp
```

Include it with angle brackets: `#include <BoardCommunication.h>`. PlatformIO finds the library from
that include.
