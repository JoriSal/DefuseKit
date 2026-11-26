# DefuseKit - Arduino libraries
**DefuseKit** is a collection of Arduino libraries meant for programming modules for my
Arduino recreation of Keep Talking and Nobody Explodes.


## IMPORTANT

Due to how the communication and common gameplay behaviour is implemented,
follow these rules when developing your module using this dev kit.

### Pins
Avoid using pins `0-5` for gameplay, as these are used by `Module.hpp`.
All other pins are free to use.

### Serial
Serial is used by the `Module.hpp` library for communication
between modules.
Logging values and errors is still possible.
To know more about logs and errors, read
[On the Subject of Logs](docs/tutorials/code/logs-guide.md).

### Time restrictions
Avoid halting calls (like `delay()`) in your `loop()`, and in functions called from it.
Modules start their communication in `Module.update()`,
and are given only `50ms` to do so.
Make your logic fit in that timeframe to avoid `TIMEOUT` errors. 