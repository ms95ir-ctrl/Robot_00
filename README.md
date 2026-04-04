# Robot_00

## UNO Q Pin Toggle - Example App Details

The **UNO Q Pin Toggle** is an official example application from the [Arduino App Lab](https://docs.arduino.cc/software/app-lab/) platform for the **Arduino UNO Q** board. It lives in the [`arduino/app-bricks-examples`](https://github.com/arduino/app-bricks-examples) repository under `examples/unoq-pin-toggle/`.

### What It Does

Control the state of **every pin** on the Arduino UNO Q through an interactive web interface served directly from the board. Toggle switches in your browser to turn pins on or off, with changes reflected instantly via WebSocket communication.

### Architecture Overview

The app is a **full-stack application** with three layers:

| Layer | File(s) | Technology |
|-------|---------|------------|
| Frontend | `assets/index.html`, `assets/app.js`, `assets/style.css` | HTML/CSS/JS + Socket.IO |
| Backend | `python/main.py` | Python (Arduino App Bricks) |
| Firmware | `sketch/sketch.ino` | C++ (Arduino, Zephyr platform) |

### Brick Used

- **`arduino:web_ui`** (`WebUI`) - Hosts the web interface and provides both WebSocket (Socket.IO) and REST API transports between the browser and the Python backend.

### App Manifest (`app.yaml`)

```yaml
name: UNO Q Pin Toggle
icon: 📌
description: Control each Arduino UNO Q pin through a visual UI

bricks:
  - arduino:web_ui
```

### Hardware & Software Requirements

**Hardware:**
- Arduino UNO Q (x1)
- USB-C to USB-A Cable (x1)
- Optionally, a [USB-C hub](https://store.arduino.cc/products/usb-c-to-hdmi-multiport-adapter-with-ethernet-and-usb-hub) with mouse, keyboard, and monitor to run the UNO Q as a Single Board Computer (SBC)

**Software:**
- Arduino App Lab

### Supported Pins

The app supports toggling **28 pins** total:

| Group | Pins | Active Low? |
|-------|------|-------------|
| Digital (JDIGITAL) | D0-D13, D20, D21 | No |
| Analog (JANALOG) | A0-A5 | No |
| STM LED3 (RGB) | LED3_R, LED3_G, LED3_B | **Yes** |
| STM LED4 (RGB) | LED4_R, LED4_G, LED4_B | **Yes** |

The RGB LEDs are **active-low**, meaning the hardware pin is driven LOW to turn the LED ON. The backend transparently inverts the signal so the UI always shows logical ON/OFF.

### How It Works (Detailed)

#### 1. Backend (`python/main.py`)

The Python backend runs on the UNO Q's Linux MPE (microprocessor) side:

- **Pin configuration**: A `PIN_CONFIG` dictionary defines all 28 pins and whether each is active-low.
- **State tracking**: A `pin_states` dictionary stores the logical (UI-facing) ON/OFF state for every pin.
- **WebSocket handler** (`pin_toggle` event): When a browser toggle fires, the backend:
  1. Validates the payload (supports dict, JSON string, or bytes).
  2. Normalizes the state value (`"on"`/`"off"`, `true`/`false`, `1`/`0` all accepted).
  3. Updates the logical state.
  4. Applies active-low inversion if needed for the hardware call.
  5. Calls the MCU firmware via `Bridge.call("set_pin_by_name", name, hw_state)`.
  6. Broadcasts the new logical state to all connected browser clients.
- **REST endpoint** (`GET /states`): Returns the current logical state of all pins (used to bootstrap the UI on page load).

Key code pattern:

```python
from arduino.app_bricks.web_ui import WebUI

ui = WebUI()
ui.on_message("pin_toggle", on_pin_toggle)
ui.expose_api("GET", "/states", on_get_states)
App.run()
```

#### 2. Firmware (`sketch/sketch.ino`)

The Arduino sketch runs on the UNO Q's MCU (microcontroller) side:

- Uses the **`Arduino_RouterBridge`** library (v0.3.0) for RPC communication between the Linux side and the MCU.
- Defines a `PinEntry` struct mapping pin names (strings) to Arduino pin numbers (macros like `D13`, `A0`, `LED_BUILTIN`).
- All pins set to `OUTPUT` mode in `setup()`.
- RGB LED pins default to `HIGH` at boot (keeping active-low LEDs OFF).
- Exposes `set_pin_by_name(String name, bool s)` as an RPC function via `Bridge.provide()`.

Key code pattern:

```cpp
#include <Arduino_RouterBridge.h>

void set_pin_by_name(String name, bool s) {
  int idx = findIndex(name.c_str());
  if (idx < 0) return;
  digitalWrite(kPins[idx].pin, s ? HIGH : LOW);
}

void setup() {
    for (auto &e : kPins) pinMode(e.pin, OUTPUT);
    Bridge.begin();
    Bridge.provide("set_pin_by_name", set_pin_by_name);
}

void loop() {}
```

#### 3. Frontend (`assets/index.html` + `assets/app.js`)

The web UI runs in the browser at `<UNO-Q-IP-ADDRESS>:7000`:

- Renders an SVG illustration of the UNO Q board with toggle switches positioned at each pin location.
- **Dynamic scaling**: Uses a `ResizeObserver` and CSS custom property (`--img-scale`) to keep switch sizes proportional to the board image at any viewport size.
- **Pin layout**: Each switch is absolutely positioned using percentage-based coordinates matching the physical board pin locations.
- **Socket.IO communication**:
  - On toggle change: emits `pin_toggle` with `{ name, state: "on"/"off" }`.
  - Listens for `pin_state_update` to sync state from other clients or backend confirmations.
- **Bootstrap**: On load, fetches `GET /states` to initialize all switches to their current state.
- Styled with an iOS/Android-inspired toggle switch design using pure CSS (no framework dependencies).

### Sketch Dependencies (`sketch/sketch.yaml`)

| Library | Version |
|---------|---------|
| Arduino_RouterBridge | 0.3.0 |
| Arduino_RPClite (dependency) | 0.2.1 |
| ArxContainer (dependency) | 0.7.0 |
| ArxTypeTraits (dependency) | 0.3.2 |
| DebugLog (dependency) | 0.8.4 |
| MsgPack (dependency) | 0.4.2 |

Platform: `arduino:zephyr`

### File Structure

```
examples/unoq-pin-toggle/
├── app.yaml                          # App manifest
├── README.md                         # Documentation
├── python/
│   └── main.py                       # Backend logic (runs on Linux MPE)
├── sketch/
│   ├── sketch.ino                    # MCU firmware (runs on STM32)
│   └── sketch.yaml                   # Build profile & library deps
└── assets/
    ├── index.html                    # Web UI entry point
    ├── app.js                        # Frontend logic (Socket.IO + DOM)
    ├── style.css                     # Styling (responsive, toggle switches)
    ├── img/
    │   ├── toggle.svg                # Favicon
    │   ├── arduino-toggle.svg        # Board illustration
    │   └── logo.svg                  # Arduino logo
    ├── docs_assets/
    │   └── pin-toggle.png            # Documentation screenshot
    ├── libs/
    │   └── socket.io.min.js          # Socket.IO client library
    └── fonts/
        ├── Roboto/                   # Roboto Mono font
        ├── Open Sans/                # Open Sans font
        └── fonts.css                 # Font-face declarations
```

### How to Use

1. Open the app in **Arduino App Lab**.
2. Launch the app on your UNO Q board.
3. Open a browser and navigate to `<UNO-Q-IP-ADDRESS>:7000`.
4. Toggle any pin switch to control the corresponding hardware pin in real-time.

### License

Mozilla Public License 2.0 (MPL-2.0)

### Source Repository

[github.com/arduino/app-bricks-examples](https://github.com/arduino/app-bricks-examples) - `examples/unoq-pin-toggle/`
