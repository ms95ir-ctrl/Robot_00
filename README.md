# Robot_00 — ESP32 Peltier cooler (firmware)

Arduino-ESP32 firmware (PlatformIO) for a **TEC1-12706** Peltier module, **two 12 V PWM fans** (CPU + GPU style), and **cold-side temperature** regulation with an **NTC** on a GPIO ADC pin.

## Power architecture (read before wiring)

- **12 V rail:** Powers the TEC (through a **MOSFET driver**), both fans (**Plus/Minus**), and any **buck converters** for 5 V / 3.3 V as needed.
- **ESP32:** Typically **USB 5 V** or a **dedicated buck** from 12 V. Do **not** power the ESP32 from fan or TEC wiring alone without a proper regulator.
- **Common ground:** The **12 V return (GND)**, buck grounds, and **ESP32 GND** must share a **single reference** (star ground at the supply is good practice).
- **TEC current:** TEC1-12706 can draw **substantial current**. Size the **12 V source**, wiring, and **MOSFET** for **continuous** load plus **fans** and **conversion losses**, with margin.
- **Never** connect the TEC directly to an ESP32 GPIO. Use an **N-channel MOSFET** (or module) on the **low side** or your validated high-side design, with **gate drive** suited to switching frequency and **layout** that handles freewheeling current (many designs add a **Schottky** or rely on MOSFET body diode; follow your chosen reference design).

## Pin map (defaults in `src/config.h`)

Each fan has its own **Plus**, **Minus**, **S**, and **P**. The ESP32 uses **one GPIO per fan** for speed control: the **P** from the CPU fan goes to one pin, the **P** from the GPU fan goes to another (not the same GPIO twice).

| ESP32 GPIO | Connection | Notes |
|------------|------------|--------|
| **25** | TEC → MOSFET gate (PWM) | Not the fan **P** lines |
| **26** | **CPU fan** connector, wire **P** only | That fan’s **Plus/Minus** still go to 12 V / GND |
| **27** | **GPU fan** connector, wire **P** only | Same: **Plus/Minus** are separate from this GPIO |
| **34** | NTC divider (cold side) | ADC1, input-only |

**Power for fans:** **Plus** → 12 V, **Minus** → GND (common with ESP32 GND). **S** = tach (optional; not used in this firmware yet).

**NTC:** Example divider: **3V3 — 10 kΩ series — node to GPIO34 — 10 kΩ NTC — GND** (match `NTC_R0_OHMS` / `NTC_SERIES_OHMS` / `NTC_BETA` in `config.h` to your thermistor).

## Closed-loop behavior

- **Period:** `CONTROL_PERIOD_MS` (default 200 ms).
- **PID output:** **TEC duty 0–100%** (error = measured temp − setpoint: heat when too cold is **not** implemented; this loop **increases** TEC duty when the cold side is **warmer** than setpoint).
- **Fans:** In normal operation, both fans track TEC load (min … 100%). In **failsafe** (invalid sensor or hot cutout), **TEC off**, **fans 100%**.

Adjust limits in `config.h`: `TEMP_HOT_CUTOUT_C`, `TEMP_COLD_FLOOR_C`, `FAN_MIN_PERCENT`, etc.

## Serial interface (115200 baud)

| Command | Meaning |
|---------|---------|
| `help` | Command list |
| `s 20` | Set setpoint to 20 °C |
| `p 8 0.15 2` | Set `Kp Ki Kd` |
| `r` | Reset PID integral |
| `status` | Print setpoint and one temperature sample |

Once per second the firmware prints a line: temperature, setpoint, TEC %, fan %, OK/FAILSAFE.

## Build and flash

```bash
export PATH="$HOME/.local/bin:$PATH"   # if `pio` is not on PATH
cd /workspace
pio run -t upload
pio device monitor -b 115200
```

Use your actual serial port if prompted (e.g. `/dev/ttyUSB0`).

## Safety

This firmware **does not** replace proper **heatsinking**, **hot-side ventilation**, **fuse/protection**, or **hardware** review. Validate **PWM voltage** on fan **P** lines (3.3 V vs 5 V expectations) with your fan datasheet.
