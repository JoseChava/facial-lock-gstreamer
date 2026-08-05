# Design Decisions

This document is meant to record some key architectural decisions behind the project,
including the reasoning process and trade-offs behind each decision. Its purpose is to
explain the reader not only what was built, but also why. The decisions are organized 
by topic not time, so don't expect precise chronologicall order.

## Custom OpenCV DNN plugin instead of GstInference

Using GstInference plugin as part of the pipeline elements sounded like a reasonable solution considering the fact that it's easier to implement along with the rest of the pipeline structure. However, after doing some research, I found that it is tied to TensorFlow 1.x, which is outdated, giving dependency problems when using it with modern versions of other programs and technologies. In addition to this, active development of GstInference by RidgeRun stopped years ago, so this option was easily discarded. Instead, the project implements a custom plugin that runs modern OpenCV DNN (Deep Neural Network), a modern inference engine that runs pre-trained `.onnx` models directly. The same pipeline-integration pattern is also kept with this new approach, but with a modern and maintainable inference system.

## MJPEG over HTTP instead of RTSP

MJPEG works by sending each frame of a video stream as individual JPEG images via HTTP. RTSP (using H.264 or H.265 codecs) although it is usually the right choice in industry because it is far more bandwidth-efficient by only transmitting the changes between frames instead of sending the full frames themselves. However, for this project I considered MJPEG a better fit, since the ESP32-CAM supports MJPEG over HTTP more natively than RTSP, even the CameraWebServer in Espressif documentation uses it for their code example. RTSP would require additional libraries and more firmware complexity which doesn't add anything valuable for the purpose of this project. Since one of the main goals is learning to build real-time video processing and pipeline-based architectures integrated with embedded systems, I decided to keep the firmware simple. In addition to this, MJPEG's bandwidth cost is irrelevant in this case since it is a single camera connected to a local network.

## Two separate ESP32 devices (camera + relay) communicating via MQTT

At first, it may seem easier to avoid using two separate devices to perform the image capturing and relay operations. On the other hand, the ESP32-CAM module already uses most of its GPIO pins to exchange information with the camera module. Technically, a few GPIOs are still available, but they tend to be strapping pins or already tied to onboard peripherals, so they aren't reliable enough to trust with a relay. In addition to this, for this system to work in a realistic setup, the camera needs to be in a position where it can capture the user's face comfortably on a daily basis. Using the same microcontroller device for both operations would also require having a jumper or cable connected from the microcontroller all the way to the lock, which in many cases isn't practical if the face detector and the lock are far away. Also, separating these two tasks in different microcontrollers makes debugging easier and the system stronger, since a bug related only to the lock system won't affect as easily the camera system.

## PlatformIO with Arduino framework instead of native ESP-IDF

Arduino framework, while offering less freedom with the use of FreeRTOS, it contains a higher level API like WiFi.h or Serial, a large library ecosystem and a faster developing environment. Nevertheless, the firmware already uses many of the ESP-IDF API symbols, for example, esp_camera_init or ledc_channel. Since the main objective of the project was to build an app using pipelines (GStreamer + OpenCV DNN) in a Linux environment, adding complexity to the microcontroller firmware wasn't justified, especially in the internet connection with the microcontroller where the Arduino API was the most useful.

## Enforcing BGR caps on the appsink

The jpegdec element in GStreamer usually decodes the MJPEG data that the camera sends into a raw color format, not to BGR. However, OpenCV's functions and the pretrained models (YuNet, SFace) expect the data in a BGR format. Therefore, a BGR cap for the appsink is necessary because when a cap is not specified, GStreamer usually negotiates the least heavy format, which is not guaranteed to be BGR. In this case appsink would use `video/x-raw,format=BGR` to force the videoconvert element upstream to actually perform that conversion. Without it, the buffer could contain data in another format that would corrupt the image when wrapped directly into a cv::Mat (part of OpenCV API).

## appsink-based inference now, custom GstElement plugin later

The `appsink → cv::Mat` integration in `frame_processor.cpp` and the custom OpenCV DNN plugin mentioned above (see "Custom OpenCV DNN plugin instead of GstInference") are not two competing designs — they are two stages of the same feature. Running YuNet/SFace directly in the application, right after pulling a frame out of the pipeline with appsink, is the first stage: it isolates the OpenCV DNN logic from the mechanics of writing a GStreamer element, so each part can be debugged on its own instead of two unfamiliar systems failing at once. It also produces a working end-to-end system (stream in, face recognized, lock opens) sooner, which matters both for momentum and for having something demonstrable early.

The second stage is moving that same inference logic inside a custom `GstElement` in `plugin/`, processing buffers in-pipeline (e.g. in a transform function) instead of pulling them out through appsink, and attaching results as buffer metadata — the integration pattern the GstInference decision above already committed to. The appsink stage is not throwaway work: the OpenCV DNN logic written against `cv::Mat` here is what gets carried into the plugin once it exists. The `autovideosink` debug branch is unaffected by either stage, since it's for visualization, not inference.