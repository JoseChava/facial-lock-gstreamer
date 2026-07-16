# Development Log

## 2026-07-10 — Project setup

- Created the repository and folder structure.
- Wrote the initial README and set up `.gitignore` for C++/CMake, PlatformIO, and ML model artifacts.

**Next:** ESP32-CAM firmware PlatformIO — WiFi + MJPEG streaming server.

## 2026-07-16 — ESP32-CAM firmware: WiFi + MJPEG stream

- Installed PlatformIO Core via `pipx`
- Confirmed the physical module as AI-Thinker and created the PlatformIO project in `firmware/esp32-cam/` using the `arduino` framework.
- Added `.clang-format` (Google base style) to keep consistent formatting across the whole repo.
- WiFi credentials handled via a gitignored `include/secrets.h`, with
  `secrets.h.example` committed as a template.
- Wrote `src/main.cpp`: `esp_camera` init (QVGA, JPEG, PSRAM-aware frame buffer
  config), an MJPEG multipart stream handler on `esp_http_server` and WiFi connection in `setup()`.
- After reviewing the stream server, two issues were fixed (see below).
- `pio run` builds properly.

`ctrl_port` was set to the same value as `server_port` (81), considered in review as a potential conflict (not confirmed on hardware yet). Espressif's official example avoids this by incrementing both ports for a second server instance; since this project only runs one `httpd` instance, the fix was to just remove the `ctrl_port` override and keep the library default. The second fix: `httpd_start` failing silently now logs via `Serial.printf`.

**Limitations:** Flashing and on-device testing with the ESP32-CAM was not possible due to not having a data-capable micro-USB. These tests remain on hold until a proper cable is available.

**Next:**
- Get a data-capable micro-USB cable, add user to `dialout` group, flash the ESP32 and verify the stream at `http://<ESP32_IP>:81/stream`.
- Write the 3 pending `DECISIONS.md` entries (two ESP32 devices over MQTT,
  PlatformIO/Arduino vs native ESP-IDF, enforcing BGR caps on the appsink).
