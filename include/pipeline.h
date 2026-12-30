#pragma once

#include <gst/gst.h>

#include <opencv2/objdetect.hpp>

/*Definition of the elements of the pipeline in a struct*/
typedef struct CustomData {
  GstElement* pipeline;
  GstElement* source;
  GstElement* demuxer;
  GstElement* decoder;
  GstElement* converter;
  GstElement* video_converter;
  GstElement* tee;
  GstElement *video_queue, *app_queue;
  GstElement* filter;
  GstElement *app_sink, *video_sink;
  cv::Ptr<cv::FaceDetectorYN> face_detector;
} CustomData;

enum class VideoSource { WEBCAM, ESP32_CAM };

bool build_pipeline(CustomData* data, VideoSource video_source);
