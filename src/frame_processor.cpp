#include "frame_processor.h"

#include <gst/app/gstappsink.h>

#include <opencv2/core.hpp>

/*Extraction of sample to get information necessary for the opencv frame*/
static GstFlowReturn new_sample(GstElement* sink, CustomData* data) {
  GstSample* sample;
  GstCaps* caps;
  GstStructure* structure;
  GstBuffer* buffer;
  GstMapInfo map;

  gint width;
  gint height;

  sample = gst_app_sink_pull_sample(GST_APP_SINK(sink));
  if (!sample) return GST_FLOW_ERROR;

  buffer = gst_sample_get_buffer(sample);
  if (!gst_buffer_map(buffer, &map, GST_MAP_READ)) {
    gst_sample_unref(sample);
    return GST_FLOW_ERROR;
  };

  caps = gst_sample_get_caps(sample);
  structure = gst_caps_get_structure(caps, 0);
  gst_structure_get_int(structure, "width", &width);
  gst_structure_get_int(structure, "height", &height);

  /*Declaration of the opencv frame*/
  cv::Mat frame(height, width, CV_8UC3, map.data);

  gst_buffer_unmap(buffer, &map);
  gst_sample_unref(sample);

  return GST_FLOW_OK;
}

void attach_frame_processor(CustomData* data) {
  /*Property configuration*/
  g_object_set(data->app_sink, "emit-signals", TRUE, "sync", FALSE, "max-buffers", 1, "drop", TRUE,
               NULL);
  g_signal_connect(data->app_sink, "new-sample", G_CALLBACK(new_sample), data);
}