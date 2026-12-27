# facial-lock-gstreamer

*An end-to-end IoT access-control system: embedded camera → GStreamer + OpenCV pipeline → MQTT-triggered lock.*

Access is granted through facial recognition running in real time on a live video stream. An ESP32-CAM captures video and streams it over WiFi. A Linux application processes each frame through a GStreamer pipeline, using OpenCV (YuNet for detection, SFace for recognition) to validate the user's identity against a set of authorized faces. A confirmed match publishes an unlock command over MQTT to an ESP8266, which drives the relay that opens the lock.

## Status

ESP32-CAM firmware complete and verified against real hardware — streaming live MJPEG over WiFi. The Linux application's GStreamer pipeline pulls frames into OpenCV via appsink, and YuNet face detection has been visually validated (against a webcam, as a stand-in for the ESP32-CAM). Next: validate against the real camera stream again, then move on to SFace recognition and the custom GStreamer plugin.

## Tech stack

C++ · GStreamer · OpenCV (DNN) · MQTT (Mosquitto + Paho) · ESP32 · CMake

## Documentation

See `docs/` for the development log and design decisions.
