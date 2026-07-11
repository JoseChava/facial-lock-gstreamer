# Design Decisions

This document is meant to record some key architectural decisions behind the project,
including the reasoning process and trade-offs behind each decision. Its purpose is to
explain the reader not only what was built, but also why. The decisions are organized 
by topic not time, so don't expect precise chronologicall order.

## Custom OpenCV DNN plugin instead of GstInference

Using GstInference plugin as part of the pipeline elements sounded like a reasonable solution considering the fact that it's easier to implement along with the rest of the pipeline structure. However, after doing some research, I found that it is tied to TensorFlow 1.x, which is outdated, giving dependency problems when using it with modern versions of other programs and technologies. In addition to this, active development of GstInference by RidgeRun stopped years ago, so this option was easily discarded. Instead, the project implements a custom plugin that runs modern OpenCV DNN (Deep Neural Network), a modern inference engine that runs pre-trained `.onnx` models directly. The same pipeline-integration pattern is also kept with this new approach, but with a modern and maintainable inference system.

## MJPEG over HTTP instead of RTSP

MJPEG works by sending each frame of a video stream as individual JPEG images via HTTP. RTSP (using H.264 or H.265 codecs) although it is usually the right choice in industry because it is far more bandwidth-efficient by only transmitting the changes between frames instead of sending the full frames themselves. However, for this project I considered MJPEG a better fit, since the ESP32-CAM supports MJPEG over HTTP more natively than RTSP, even the CameraWebServer in Espressif documentation uses it for their code example. RTSP would require additional libraries and more firmware complexity which doesn't add anything valuable for the purpose of this project. Since one of the main goals is learning to build real-time video processing and pipeline-based architectures integrated with embedded systems, I decided to keep the firmware simple. In addition to this, MJPEG's bandwidth cost is irrelevant in this case since it is a single camera connected to a local network.


