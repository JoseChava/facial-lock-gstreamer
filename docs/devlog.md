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

## 2026-07-22 — CMake setup, GStreamer pipeline, and first live run

- Flashed the ESP32-CAM firmware successfully after working through three separate issues: missing `dialout` group membership, the serial monitor holding the chip in a reset loop (fixed with `--rts 0 --dtr 0`), and a stale SSID in `secrets.h` left over from the router's factory default.
- Verified the MJPEG stream live at `http://<ESP32-CAM_IP>:81/stream`.
- Completed the three remaining `DECISIONS.md` entries.
- Set up the CMake build for the C++ application, linking GStreamer (via pkg-config) and OpenCV (via its native CMake config).
- Built and linked the full GStreamer pipeline in `main.cpp`, handling both the elements that link right away and the ones that only show up once the stream starts flowing (the demuxer and the tee's two branches).
- Got the pipeline running end to end against the live stream, after chasing down two issues: the tee's two branches wanted different video formats, which needed a second `videoconvert` on the debug branch to sort out and `souphttpsrc` was trying to check if the stream could be seeked, which doesn't apply to a live camera feed (fixed with `is-live=TRUE`).

**Next:** pull frames from the appsink into OpenCV (`cv::Mat`), then start the custom GStreamer plugin for face detection/recognition.

## 2026-08-04 — Split main.cpp, appsink frames into cv::Mat

- Refactored `main.cpp`, moving the GStreamer pipeline construction (`build_pipeline`, `on_pad_added`) into `pipeline.cpp` and leaving `main.cpp` as pure orchestration: init, build the pipeline, attach the frame processor, run the bus loop, clean up. 
- Implemented `attach_frame_processor` and the appsink `new-sample` callback in `frame_processor.cpp`. `emit-signals`, `sync=FALSE`, `max-buffers=1`, and `drop=TRUE` are set on the appsink so it always hands over the freshest frame instead of queuing behind a slower consumer. Each callback pulls the sample, maps the buffer, and wraps the raw BGR bytes into a `cv::Mat` (`CV_8UC3`) for OpenCV.
- Documented in `DECISIONS.md` that this appsink-based integration and the custom GstElement plugin (already the long-term inference approach) aren't competing designs: appsink lets the OpenCV DNN logic get validated in isolation now, and gets carried into the plugin once that exists.
- Full build (`main` + `pipeline` + `frame_processor`) compiles clean via CMake.

**Next:** verify the frame visually via (`cv::imshow`). Continue with the implementation of YuNet + SFace for face detection and recognition.

## 2026-08-06 — YuNet detection, a fixed-shape model bug, and a hardware brownout

- Changed ISPs/routers, which meant updating `firmware/esp32-cam/include/secrets.h` with the new WiFi credentials and `src/pipeline.cpp`'s `souphttpsrc` `location` with the new IP. Hit a real gotcha along the way: the new router's main SSID was the 5GHz band (`_5G` suffix); the ESP32's radio is 2.4GHz-only (802.11 b/g/n), so it silently hung forever trying to connect until switching to the router's 2.4GHz SSID.
- Verified the appsink → OpenCV bridge visually with `cv::imshow` — compared side by side against the existing `autovideosink` debug branch to confirm no stride/caps-negotiation corruption. Both looked correct.
- Implemented face detection in `frame_processor.cpp`: `cv::FaceDetectorYN` (YuNet) loaded once in `attach_frame_processor` and stored in `CustomData`, `detect()` called per frame in `new_sample`, bounding boxes drawn with `cv::rectangle`.
- Hit an OpenCV DNN bug on the first real run: `face_detection_yunet_2023mar.onnx` has a **fixed-shape** architecture whose feature-pyramid merge layers require input dimensions divisible by 32. QVGA's height (240) isn't (`240/32 = 7.5`), which produced mismatched feature-map shapes (`15` vs `14`) and an `Eltwise`/`Add` assertion failure. Worked around it by resizing the frame to `320x256` for detection input only, then rescaling the returned box coordinates back to the original frame's scale (separate `scale_x`/`scale_y` factors) before drawing on the real frame.
- Tried switching the camera to VGA (`640x480`, both dimensions divisible by 32) as a cleaner alternative to the resize workaround. Reflashing for this is what surfaced the session's real problem (below), so this was reverted back to `FRAMESIZE_QVGA`.

The rest of the session went into diagnosing severe, intermittent connection failures (`Server does not support seeking`, `Internal data stream error`, `No route to host`) that had nothing to do with any code written today. Evidence: `ping -D` against the ESP32-CAM showed ~70-80% packet loss in bursts with multi-hundred-millisecond-to-multi-second latencies on spikes that did respond, timestamp-correlated with `rst:0x1 (POWERON_RESET)` boot loops visible in the serial monitor — even a single ICMP ping was enough to trigger a reset. To rule out the day's application changes as the cause, `frame_processor.cpp` and `pipeline.h` were `git stash`'d back to the last commit (keeping only the IP fix in `pipeline.cpp`) and re-tested: identical failures reproduced with the old, previously-proven-stable code, confirming this is a hardware brownout on the ESP32-CAM-MB programmer base's power regulation, not a software regression. Tried both the laptop's USB port and a wall charger as power sources; neither fully stabilized it, and it got worse over the session (likely a mix of heat build-up from extended runtime and mechanical wear on the USB connector from repeated reflashing/power-cycling today). Stashed changes were restored (`git stash pop`) once the comparison was done.

Today's `frame_processor.cpp`/`pipeline.h` changes are intentionally **not committed yet** — the code compiles and was reviewed line by line, but was never visually validated end-to-end against a stable camera feed, so there's no confirmation the detection boxes actually land correctly on a real face. Only the `pipeline.cpp` IP fix is a good standalone commit candidate.

**Next:** try `WiFi.setTxPower()` to cut the WiFi transmit current spike before resuming detection work — no new hardware planned, so this is the main lever left to reduce the brownout. Once the stream is stable, visually verify the YuNet + resize-rescale logic against a real face and commit it.

## 2026-12-26 — YuNet finally validated, via webcam instead of the ESP32-CAM

- Reviewed the repo state: the previous session's `pipeline.cpp` (IP fix), `frame_processor.cpp`/`pipeline.h` (YuNet), and firmware diagnostic logging had all been left uncommitted.
- Split and committed the two pieces that were already validated independently: the `souphttpsrc` IP fix (`f4805d3`) and the ESP32 reset-reason/RSSI diagnostic logging (`1fc8570`). Left YuNet uncommitted, since it was never visually confirmed.
- With the ESP32-CAM unavailable, validated the YuNet detection logic against the laptop's own webcam instead of the real camera stream: swapped `build_pipeline()`'s source from `souphttpsrc`/`multipartdemux`/`jpegdec` to `v4l2src` (an always-pad source, so `on_pad_added` isn't needed for this path) feeding straight into the existing `videoconvert → tee` chain. Confirmed first with a standalone `gst-launch-1.0 v4l2src ! videoconvert ! autovideosink` before touching any code.
- First real run surfaced two bugs that had been dormant since they were written, simply because the app had never run far enough to hit them before (the ESP32 brownout always stopped things earlier):
  - `frame_processor.cpp`'s model path (`"../models/..."`) was relative to the process's working directory, not the repo — broke depending on where the binary was launched from. Fixed by adding a `MODELS_DIR` compile definition in `CMakeLists.txt` (`${CMAKE_SOURCE_DIR}/models`) and building the path from that instead.
  - `cv::FaceDetectorYN::create` crashed with `OpenCV(4.6.0) ... Layer with requested id=-1 not found in function 'getLayerData'` once it got past loading the model. Confirmed via a throwaway Python venv with a newer `opencv-python-headless` (5.1.0) that the same `.onnx` ran `detect()` fine there — this was a genuine OpenCV-DNN-ONNX-importer bug in the system's `apt` OpenCV (4.6.0), not a code or model-file problem. (Downloading the older `face_detection_yunet_2022mar.onnx` as a first guess didn't help — same crash — which is what ruled out "wrong model version" and pointed at OpenCV itself.)
- Built OpenCV 4.14.0 from source into `~/.local/opencv-4.14.0` (user-local prefix, `apt`'s 4.6.0 left untouched) with `BUILD_LIST` trimmed to the modules the app actually uses. Missed `objdetect` on the first pass (`cv::FaceDetectorYN` lives there, not in `dnn`) — added it and rebuilt. Then hit a second, unrelated issue: `highgui`'s `cv::imshow` failed at runtime because `libgtk-3-dev` wasn't installed, so OpenCV silently built with no GUI backend at all; installed it and rebuilt `highgui`.
- With both fixed, the app finally ran end to end against the webcam: YuNet loaded, detected, and drew a correct bounding box on a live face in the `cv::imshow` debug window — the first real visual confirmation of this code since it was written.

**Not yet decided:** `pipeline.cpp` is still pointed at the webcam (`v4l2src`) rather than the ESP32-CAM's `souphttpsrc`; it needs to be reverted (or made switchable) once the camera is back. Also undecided: whether to move back to `face_detection_yunet_2023mar.onnx` (dynamic input) now that OpenCV 4.14.0 supports it, instead of staying on `2022mar`.

**Next:** get the ESP32-CAM's data cable, revert/adapt `pipeline.cpp` back to the real stream, and commit the now-validated YuNet code. Also add a `docs/DECISIONS.md` entry for building OpenCV from source into a user-local prefix instead of relying on `apt`'s version.
