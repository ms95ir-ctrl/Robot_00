# Labiba (لبيبة)

Handheld AI terminal firmware for **Freenove ESP32-S3 Display FNK0104B**.
Mind = [Hermes Agent](https://hermes-agent.nousresearch.com/) on a Linux PC (same iPhone hotspot LAN).

## Status labels (inventory)

| Item | Status |
|------|--------|
| Display / touch / I2S / SD / BAT pins | **VERIFIED** — Freenove `FNK0104AB` vendor sources (`board_pins.h`) |
| Hermes API shape (`:8642`, `/v1/chat/completions`, Bearer, `/health`) | **VERIFIED** — official Hermes API Server docs |
| Wi‑Fi SSID, Hermes LAN IP, API key | **YOU FILL** — `include/secrets.h` from `secrets.example.h` |
| Talk STT / audio→text backend | **UNKNOWN** — not invented; Talk UI works, Chat does Hermes text |
| Haptic GPIO (default 2) | **ASSUMPTION** — confirm against your J50+MOSFET wiring; `LABIBA_HAPTIC_ENABLE=0` by default |
| Animations | **Deferred** |

## Sacred path

Do not redesign Hermes endpoints. Client posts OpenAI-compatible chat completions only.
Hermes PC must use `API_SERVER_HOST=0.0.0.0` so the ESP32 can reach it on the hotspot LAN.

## Setup (your PC)

1. Copy `include/secrets.example.h` → `include/secrets.h` and set hotspot SSID/pass, Hermes PC IP, API key.
2. On Hermes PC: `API_SERVER_ENABLED=true`, `API_SERVER_HOST=0.0.0.0`, matching `API_SERVER_KEY`.
3. Build: `cd labiba && pio run`
4. **Flash only when you say FLASH** (no unsupervised flash loops): `pio run -t upload`

## UI rules

- Chrome (status/hints/settings): **Arabic** glyph bitmaps
- Menu labels: **English** `TALK · CHAT · HISTORY · SETTINGS`
- Chat transcript: conversation language as returned by Hermes (no firmware translate)

## Layout

```
labiba/
  platformio.ini
  include/   board_pins, config, secrets.example, ui, haptic, hermes, ar_glyphs…
  src/       main, ui, hermes_client, haptic
  NOTES.md   this inventory
```
