# LightMonitor

A console program that watches a lights hub (the Josh.ai Lights Simulator).
At startup it prints every light as a JSON array. After that it prints each
change as it happens (on/off, brightness, light added, light removed) until
you stop it with Ctrl+C.

C++14, about 300 lines of code, using only header-only libraries.

## Quick start (Windows, prebuilt)

1. Start the simulator from its own folder, so it can find its web page:
   ```
   cd LightSimulator
   LightSimulator_windows_amd64.exe
   ```
2. In a second terminal, run the prebuilt monitor:
   ```
   LightMonitor\bin\LightMonitor.exe
   ```
3. Change lights in the simulator's web page at <http://localhost:8080> and
   watch the monitor print each change.

`bin\LightMonitor.exe` is a 64-bit Release build with the C++ runtime linked
in statically, so it runs on Windows 10/11 without installing anything.

The monitor always connects to `localhost:8080`, the simulator's default.
To use another address, change `kHost` / `kPort` at the top of
`LightMonitor/LightMonitor.cpp` and rebuild.

## Example output

```
[
    {
        "name": "Red Lamp",
        "id": "1",
        "room": "Living Room",
        "on": true,
        "brightness": 45
    }
]
{
    "id": "1",
    "on": false
}
{
    "name": "Blue Lamp",
    "id": "3",
    "room": "Living Room",
    "on": true,
    "brightness": 57
}
Blue Lamp (3) has been removed
```

Light events go to stdout. Connection problems go to stderr, so stdout stays
clean if you redirect it.

## Building from source

### Windows (Visual Studio 2022)

Open `LightMonitor.sln`, choose **Release | x64**, and build. The program is
written to `bin\LightMonitor.exe`. Debug builds go to `x64\Debug\`.

### Linux and macOS (g++ or clang++, make)

From this folder:

```
make             # builds build/LightMonitor
./build/LightMonitor
```

Requires a C++14 compiler and `make`; nothing else needs installing.

## Tests

**Unit tests** cover brightness conversion, JSON parsing and change detection,
using [doctest](https://github.com/doctest/doctest):

```
make test
```

On Windows, from a *Developer Command Prompt for VS 2022* in this folder:

```
mkdir build
cl /nologo /std:c++14 /EHsc /W3 tests\light_tests.cpp LightMonitor\light.cpp /Fe:build\light_tests.exe
build\light_tests.exe
```

**End-to-end scenario** starts the real simulator with fixed test data
(`tests/scenario_lights.json`), makes six changes through its API with
`curl`, and compares the monitor's output line by line with
`tests/scenario_expected.txt`. Port 8080 must be free.

```
make scenario                                                     # Linux, macOS
bash tests/scenario.sh bin/LightMonitor.exe ../LightSimulator     # Windows, Git Bash
```

**Manual checks** for network failures, which are hard to automate reliably:

| Check | Expected |
| --- | --- |
| Start the monitor first, then the simulator within ~15 s | Prints a stderr line per failed attempt, then the initial state |
| Run the monitor with no simulator | Gives up after 5 attempts (~15 s) with an error and exit code 1 |
| Stop the simulator while the monitor runs | One stderr line; no light events |
| Start the simulator again | One "Polling recovered" line, then only real differences (a restarted simulator reloads its data file, so earlier edits show up as changes) |

## How it works

Every second the monitor reads a full snapshot (`GET /lights`, then
`GET /lights/{id}` for each light), compares it with the previous snapshot,
and prints the differences.

| File | Role |
| --- | --- |
| `LightMonitor/light.h`, `light.cpp` | `Light` struct, 0-255 to 0-100 conversion, JSON parsing, and `diff()`, which decides what to print. Pure code with no I/O, so it is fully unit-tested. |
| `LightMonitor/hub_client.h`, `hub_client.cpp` | `fetchSnapshot()`: the only code that does HTTP. |
| `LightMonitor/LightMonitor.cpp` | Startup retry and the polling loop. |

Design choices:

- **A snapshot is all or nothing.** A failed request, a timeout, an unexpected
  HTTP status or bad JSON throws the whole cycle away and keeps the last known
  state. A network problem can never be reported as a light being removed.
  The one exception is a 404 for a single light, which means it was deleted
  between the two requests.
- **2 second timeouts** on every request, so a hung hub can't freeze the
  monitor (the HTTP library's default is 5 minutes).
- **Startup retries** 5 times, waiting 1, 2, 4 and 8 s, so the monitor can be
  started just before the hub. After startup it retries forever, as the
  challenge asks it to keep running.
- **Brightness** is converted with rounding (242 is 95%, not 94%), and a
  change is only printed when the percentage changes.
- **Output order is stable.** Lights are kept in a map sorted by id, because
  the simulator returns them in random order.
- **Only `on` and `brightness` changes are reported**, as in the challenge's
  examples. Renaming a light or moving it to another room prints nothing.

## Known limits

These come from polling once a second; the API has no way to push changes.

- A light switched off and back on within one second is never seen.
- A light deleted and re-added with the same id within one second shows up
  as changes, not as a removal and an addition.
- Each poll makes one request per light, so load on the hub grows with the
  number of lights.

## Libraries

All header-only, included in the repository with their licences:

| Library | Version | Used for | Licence |
| --- | --- | --- | --- |
| [cpp-httplib](https://github.com/yhirose/cpp-httplib) | 0.18.7 | HTTP client | MIT |
| [nlohmann/json](https://github.com/nlohmann/json) | 3.12.0 | JSON parsing and output | MIT |
| [doctest](https://github.com/doctest/doctest) | 2.5.3 | Unit tests only | MIT |
