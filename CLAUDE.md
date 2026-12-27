# facial-lock-gstreamer

## What this project is

An IoT smart lock with facial recognition. An ESP32-CAM captures video and serves
an MJPEG stream over HTTP. A Linux C++ application ingests it through a GStreamer
pipeline, pulls frames via appsink into OpenCV (YuNet for detection, SFace for
recognition), and on an authorized match publishes an unlock command over MQTT.
An ESP8266 subscribed to the broker drives a relay that opens the lock.

This is a portfolio project. The goal is depth of understanding, not speed of
delivery. See `docs/DECISIONS.md` for architectural decisions and their trade-offs.

## Architecture

souphttpsrc → multipartdemux → jpegdec → videoconvert → tee ─┬─→ queue → [caps: BGR] → appsink → OpenCV
                                                             └─→ queue → autovideosink (debug window)

Match → Paho MQTT C++ publish → Mosquitto broker → ESP8266 → relay

## Stack

- Main application: C++ / CMake
- GStreamer plugin: C (GObject/GLib) — deliberate, not legacy
- Firmware: PlatformIO + Arduino framework (ESP32-CAM, ESP8266)
- Vision: OpenCV DNN (YuNet + SFace, `.onnx` models)
- Messaging: Mosquitto broker + Paho MQTT C++ client
- Dev environment: Ubuntu 24.04

## Repository layout

- `src/`, `include/` — C++ application
- `plugin/` — custom GStreamer plugin (C)
- `firmware/esp32-cam/`, `firmware/esp32-relay/` — PlatformIO projects
- `tools/` — Python face enrollment scripts
- `models/` — `.onnx` models (gitignored, downloaded separately)
- `docs/` — `DECISIONS.md` (design rationale), `devlog.md` (progress log)

## How to work with me

- **I write the application/firmware logic myself. Do not write source files with
  logic for me** (`.cpp`, `.c`, `.ino`, anything in `src/`, `plugin/`, or firmware
  `src/` directories) — not even a first draft "as reference." I need to type it
  myself for it to stick, and to be able to defend every line in a technical
  interview. Explain the concept, name the relevant API/function and why it's the
  right one, then let me write it. Review what I write after, don't author it before.
- **Scaffolding/config is fine.** Build files, `.gitignore`, project structure,
  templates (e.g. `secrets.h.example`), and non-logic headers (e.g. pin/constant
  definitions with no behavior) can be created directly — just explain what they
  are and why they look that way.
- **Point out bugs, don't fix them silently.** I prefer to fix them myself — that's
  how I learn. Tell me what's wrong and where, don't patch it.
- **Give me the trade-off, not just the answer.** If there's a design decision,
  I want to know what I'm giving up.
- **Push back when I'm wrong.** Don't agree with me to be agreeable.
- Explanations in conversation can be in Costa Rican Spanish; all code, comments,
  documentation and commit messages in English.

## Conventions

- Code, comments, docs, and commit messages: English.
- Conventional commits: `feat:`, `fix:`, `chore:`, `docs:`, `refactor:`, `test:`.
- C++ for the application, C for the GStreamer plugin.
- Formatting is automatic via `.clang-format` (Google base style, 2-space indent) —
  don't hand-format, let the tool do it.
- Naming: `snake_case` for functions and variables (matches the ESP-IDF/Arduino-ESP32
  APIs this project builds on), `UPPER_SNAKE_CASE` for macros/constants.
- Memory discipline matters: transfer full vs transfer none, `unmap` before `unref`.
- Never add Claude as a co-author or contributor on commits — no `Co-Authored-By`
  trailer, even on commits Claude authors on my behalf. Author is Jose only.

## Build commands

- Firmware: `pio run` (build), `pio run -t upload` (flash), `pio device monitor`
- Application: TBD (CMake, week 2)