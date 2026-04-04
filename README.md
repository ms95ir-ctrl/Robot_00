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

---

## Servo Control App - Build Plan

This section describes how to adapt the UNO Q Pin Toggle example into a **90-degree servo control app** with an interactive web UI.

### Goal

Connect a servo motor (0-90 degrees) to a digital pin on the Arduino UNO Q and control its angle through a browser-based slider interface, modeled after the Pin Toggle example's architecture.

### Hardware Setup

**Components:**
- Arduino UNO Q (x1)
- SG90 or similar micro servo (x1) - 0 to 90 degree range
- USB-C to USB-A Cable (x1)
- Jumper wires (x3)

**Wiring (servo to UNO Q):**

| Servo Wire | Connect To | Notes |
|------------|-----------|-------|
| Brown/Black (GND) | GND pin | Ground |
| Red (VCC) | 5V pin | Power supply |
| Orange/Yellow (Signal) | **D9** | PWM-capable digital pin |

**Why D9?** The UNO Q's devicetree overlay confirms D9 (PB8) is mapped to `TIM4_CH3` with PWM enabled and normal polarity. Other good choices include D3, D5, D6, D8, D10, D11 - any pin marked with `~` on the header that has a PWM timer mapping. D9 is the conventional servo pin on Arduino boards.

### Architecture (Same 3-Layer Pattern as Pin Toggle)

```
Browser (slider UI)
    │
    │  Socket.IO: "servo_move" { angle: 0-90 }
    │  REST: GET /state → { angle: 45 }
    ▼
Python backend (main.py on Linux MPE)
    │
    │  Bridge.call("set_servo_angle", angle)
    ▼
C++ firmware (sketch.ino on STM32 MCU)
    │
    │  Servo.writeMicroseconds() or manual PWM pulse
    ▼
Servo motor moves to target angle
```

### Step-by-Step Implementation Plan

#### Step 1: Create the Project Structure

Create a new app directory following the same layout as `unoq-pin-toggle`:

```
unoq-servo-control/
├── app.yaml
├── python/
│   └── main.py
├── sketch/
│   ├── sketch.ino
│   └── sketch.yaml
└── assets/
    ├── index.html
    ├── app.js
    ├── style.css
    └── libs/
        └── socket.io.min.js
```

#### Step 2: App Manifest (`app.yaml`)

```yaml
name: UNO Q Servo Control
icon: 🎛️
description: Control a 90-degree servo motor through a visual slider UI

bricks:
  - arduino:web_ui
```

Same single Brick as Pin Toggle - `web_ui` handles all the WebSocket and REST transport.

#### Step 3: Firmware - Arduino Sketch (`sketch/sketch.ino`)

The MCU firmware needs to accept an angle value (integer 0-90) and drive the servo. There are two approaches depending on `Servo.h` availability:

**Approach A - Using the Servo library (if available):**

```cpp
#include <Arduino_RouterBridge.h>
#include <Servo.h>

static const uint8_t SERVO_PIN = D9;
Servo myServo;
int currentAngle = 0;

void set_servo_angle(int angle) {
  if (angle < 0) angle = 0;
  if (angle > 90) angle = 90;
  currentAngle = angle;
  myServo.write(angle);
}

void setup() {
  myServo.attach(SERVO_PIN);
  myServo.write(0);

  Bridge.begin();
  Bridge.provide("set_servo_angle", set_servo_angle);
}

void loop() {}
```

**Approach B - Manual PWM pulse (if Servo.h is NOT available on arduino:zephyr):**

The standard `Servo.h` library is **not bundled** with ArduinoCore-zephyr. However, `analogWrite()` is available via PWM timers. Servos expect a 50 Hz signal (20 ms period) where the pulse width maps to angle:
- 0 degrees = ~544 us pulse
- 90 degrees = ~1472 us pulse
- 180 degrees = ~2400 us pulse

For a 0-90 degree servo, the range is 544-1472 us.

```cpp
#include <Arduino_RouterBridge.h>

static const uint8_t SERVO_PIN = D9;
int currentAngle = 0;

// Map angle (0-90) to pulse width in microseconds
int angleToPulseUs(int angle) {
  return map(angle, 0, 90, 544, 1472);
}

// Generate a servo pulse using direct GPIO timing
// Called repeatedly from loop() to maintain position
volatile int targetPulseUs = 544;

void set_servo_angle(int angle) {
  if (angle < 0) angle = 0;
  if (angle > 90) angle = 90;
  currentAngle = angle;
  targetPulseUs = angleToPulseUs(angle);
}

void setup() {
  pinMode(SERVO_PIN, OUTPUT);
  Bridge.begin();
  Bridge.provide("set_servo_angle", set_servo_angle);
}

void loop() {
  // Bit-bang a 50 Hz servo signal
  digitalWrite(SERVO_PIN, HIGH);
  delayMicroseconds(targetPulseUs);
  digitalWrite(SERVO_PIN, LOW);
  delayMicroseconds(20000 - targetPulseUs);
}
```

> **Note:** Approach B (bit-bang) works but is less precise. If the ArduinoCore-zephyr `analogWrite()` supports setting custom frequency (some implementations do), you could also configure PWM at 50 Hz and use duty cycle to set pulse width, which would be the cleanest no-Servo.h solution. Test on your board to determine the best method.

**Key differences from Pin Toggle sketch:**
- Pin Toggle used `digitalWrite()` with a boolean (ON/OFF). Servo uses `Servo.write()` with an integer angle (0-90).
- Pin Toggle mapped 28 pins. Servo uses a single pin.
- Pin Toggle's `loop()` was empty. Approach B requires `loop()` to continuously generate the PWM signal.
- The RPC function changes from `set_pin_by_name(String, bool)` to `set_servo_angle(int)`.

#### Step 4: Sketch Dependencies (`sketch/sketch.yaml`)

```yaml
profiles:
  default:
    platforms:
      - platform: arduino:zephyr
    libraries:
      - Arduino_RouterBridge (0.3.0)
      - dependency: Arduino_RPClite (0.2.1)
      - dependency: ArxContainer (0.7.0)
      - dependency: ArxTypeTraits (0.3.2)
      - dependency: DebugLog (0.8.4)
      - dependency: MsgPack (0.4.2)
default_profile: default
```

Same as Pin Toggle. Add `- Servo (x.y.z)` if using Approach A and the library is available for `arduino:zephyr`.

#### Step 5: Python Backend (`python/main.py`)

```python
import json, ast
from datetime import datetime, UTC
from arduino.app_utils import *
from arduino.app_bricks.web_ui import WebUI

ANGLE_MIN = 0
ANGLE_MAX = 90

servo_state = {"angle": 0}

ui = WebUI()

def _iso_now() -> str:
    return datetime.now(UTC).isoformat()

def _ensure_dict(payload):
    if isinstance(payload, (list, tuple)) and len(payload) == 1:
        payload = payload[0]
    if isinstance(payload, dict):
        return payload
    if isinstance(payload, (bytes, bytearray)):
        payload = payload.decode("utf-8", errors="strict")
    if isinstance(payload, str):
        s = payload.strip()
        try:
            return json.loads(s)
        except Exception:
            try:
                val = ast.literal_eval(s)
                if isinstance(val, dict):
                    return val
            except Exception:
                pass
        raise ValueError(f"Unsupported payload: {s[:80]}...")
    raise ValueError(f"Unsupported type: {type(payload).__name__}")

def on_servo_move(sid, message):
    try:
        data = _ensure_dict(message)
        angle = int(data.get("angle", 0))

        if angle < ANGLE_MIN or angle > ANGLE_MAX:
            raise ValueError(f"Angle {angle} out of range [{ANGLE_MIN}, {ANGLE_MAX}]")

        servo_state["angle"] = angle
        Bridge.call("set_servo_angle", angle)

        print(f"[{_iso_now()}] [{sid}] servo -> {angle}°")
        ui.send_message("servo_update", {
            "angle": angle,
            "timestamp": _iso_now()
        })

    except Exception as e:
        ui.send_message("error", f"Servo error: {e}")

def on_get_state():
    return {"timestamp": _iso_now(), **servo_state}

ui.on_message("servo_move", on_servo_move)
ui.expose_api("GET", "/state", on_get_state)

App.run()
```

**Key differences from Pin Toggle backend:**
- Instead of 28 pin states (dict of booleans), we track a single integer `angle`.
- WebSocket event changes from `pin_toggle` to `servo_move`, payload is `{ angle: 0-90 }` instead of `{ name, state }`.
- Bridge call changes from `Bridge.call("set_pin_by_name", name, bool)` to `Bridge.call("set_servo_angle", int)`.
- REST endpoint returns `{ angle: 45 }` instead of `{ states: {...} }`.
- No active-low logic needed.

#### Step 6: Frontend HTML (`assets/index.html`)

```html
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>UNO Q Servo Control</title>
  <link rel="stylesheet" href="style.css" />
</head>
<body>
  <header class="header">
    <h1 class="arduino-text">UNO Q Servo Control</h1>
  </header>
  <div class="main-content">
    <div class="container">
      <div class="servo-panel">
        <div class="gauge">
          <div class="gauge-arc"></div>
          <div class="gauge-needle" id="needle"></div>
          <div class="gauge-labels">
            <span>0°</span>
            <span>45°</span>
            <span>90°</span>
          </div>
        </div>
        <div class="slider-section">
          <input type="range" id="servoSlider" min="0" max="90"
                 value="0" step="1" class="servo-slider" />
          <div class="angle-display">
            <span id="angleValue">0</span>°
          </div>
        </div>
        <div class="preset-buttons">
          <button data-angle="0">0°</button>
          <button data-angle="30">30°</button>
          <button data-angle="45">45°</button>
          <button data-angle="60">60°</button>
          <button data-angle="90">90°</button>
        </div>
      </div>
    </div>
  </div>
  <script src="libs/socket.io.min.js"></script>
  <script src="app.js"></script>
</body>
</html>
```

**Key differences from Pin Toggle frontend:**
- Replaces the SVG board illustration + 28 toggle switches with a single slider, angle gauge visualization, and preset buttons.
- Much simpler layout - one control widget instead of a pin map.

#### Step 7: Frontend JavaScript (`assets/app.js`)

```javascript
const socket = io(`http://${window.location.host}`);

const slider   = document.getElementById("servoSlider");
const angleVal = document.getElementById("angleValue");
const needle   = document.getElementById("needle");

function updateUI(angle) {
  slider.value = angle;
  angleVal.textContent = angle;
  // Rotate needle: 0° = -90deg CSS, 90° = 0deg CSS (quarter arc)
  needle.style.transform = `rotate(${angle - 90}deg)`;
}

// Slider drag -> emit to backend
slider.addEventListener("input", () => {
  const angle = parseInt(slider.value, 10);
  updateUI(angle);
  socket.emit("servo_move", { angle });
});

// Preset buttons
document.querySelectorAll("[data-angle]").forEach(btn => {
  btn.addEventListener("click", () => {
    const angle = parseInt(btn.dataset.angle, 10);
    updateUI(angle);
    socket.emit("servo_move", { angle });
  });
});

// Bootstrap from backend
fetch(`http://${window.location.host}/state`, { cache: "no-store" })
  .then(r => r.ok ? r.json() : Promise.reject(r.status))
  .then(data => updateUI(data.angle ?? 0))
  .catch(() => {});

// Keep in sync with other clients
socket.on("servo_update", msg => {
  if (msg?.angle !== undefined) updateUI(msg.angle);
});

socket.on("error", m => console.error("Server error:", m));
```

**Key differences from Pin Toggle frontend JS:**
- Replaces `PIN_LAYOUT` array and `makeSwitch()` with a single range slider input.
- Emits `servo_move` with `{ angle }` instead of `pin_toggle` with `{ name, state }`.
- Updates a gauge needle rotation + numeric display instead of checkbox states.
- No board image scaling logic needed.

#### Step 8: Stylesheet (`assets/style.css`)

Style the slider with the Arduino teal color (`#008184`), add the gauge arc (a CSS semicircle with a rotating needle), and keep the same responsive approach as Pin Toggle. The iOS toggle CSS is replaced with range slider styling.

### Summary of Changes from Pin Toggle

| Component | Pin Toggle | Servo Control |
|-----------|-----------|---------------|
| `app.yaml` | 28-pin toggle | Single servo control |
| **MCU RPC** | `set_pin_by_name(String, bool)` | `set_servo_angle(int)` |
| **MCU action** | `digitalWrite(pin, HIGH/LOW)` | `Servo.write(angle)` or manual PWM pulse |
| **MCU loop()** | Empty | Empty (Servo.h) or bit-bang pulse (manual) |
| **Python state** | `pin_states = {D0: False, ...}` (28 bools) | `servo_state = {angle: 0}` (1 int) |
| **WS event** | `pin_toggle` / `pin_state_update` | `servo_move` / `servo_update` |
| **REST** | `GET /states` → 28 booleans | `GET /state` → 1 integer |
| **UI control** | 28 toggle switches on board SVG | 1 range slider + gauge + preset buttons |
| **Active-low** | Yes (RGB LEDs) | Not needed |
| **Sketch deps** | RouterBridge only | RouterBridge + possibly Servo lib |

### Implementation Order

1. **Start with the sketch** - Get servo movement working via Serial or standalone first. Confirm whether `Servo.h` works on your UNO Q or if you need the manual PWM approach.
2. **Add the Bridge RPC** - Wire up `Bridge.provide("set_servo_angle", ...)` and test with a simple Python script calling `Bridge.call()`.
3. **Build the backend** - Copy `main.py` from pin-toggle, simplify to the servo version above.
4. **Build the frontend** - Create the slider UI and Socket.IO wiring.
5. **Test end-to-end** - Open browser, drag slider, watch servo move.

### Potential Gotchas

- **Servo.h availability**: The standard Arduino `Servo.h` library is **not bundled** with ArduinoCore-zephyr. You may need to install it separately via Arduino App Lab's library manager, or fall back to manual PWM/bit-bang.
- **PWM frequency**: `analogWrite()` on the UNO Q defaults to 500 Hz (per the devicetree overlay). Servos need 50 Hz. If using `analogWrite()`, you'll need to reconfigure the timer prescaler, which is why `Servo.h` or bit-bang is preferred.
- **Power**: For a single SG90 micro servo, the UNO Q's 5V pin should supply enough current. Larger servos may need an external power supply with a shared ground.
- **Pin D9 timer conflict**: D9 uses TIM4_CH3. If you use other D-pins on the same timer (D10 is TIM4_CH4), changing the PWM frequency for servo on one channel affects all channels on that timer. Keep the servo on its own timer if possible.
- **Bridge RPC argument types**: The Pin Toggle uses `Bridge.call("set_pin_by_name", String, bool)`. For the servo, ensure the Bridge correctly handles `Bridge.call("set_servo_angle", int)`. The RouterBridge library uses MsgPack serialization, which handles integers natively.
