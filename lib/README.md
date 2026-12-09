# lib/

Code that PlatformIO builds as a separate library and links into the firmware.

| Library | What it does |
|---|---|
| `SerialCommand/` | Splits serial input into lines, calls the handler registered for each command name, and URL-encodes and decodes argument values |

`SerialCommand` lives here, not in `src/`, because the unit tests in `test/` can use a library
without building `src/`. Building `src/` into a test would also bring in `main.cpp`, whose
`setup()` and `loop()` clash with the test's own.

Everything else is in `src/` and `include/`. Put code here only when a test needs it.

Each library gets its own folder, with its header and source side by side:

```
lib/
└── SerialCommand/
    ├── SerialCommand.h
    └── SerialCommand.cpp
```

Include it with angle brackets: `#include <SerialCommand.h>`. PlatformIO finds the library from
that include.
