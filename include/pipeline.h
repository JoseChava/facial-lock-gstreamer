#pragma once

#include <gst/gst.h>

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
} CustomData;

bool build_pipeline(CustomData* data);
