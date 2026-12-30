#include <gst/gst.h>

#include "frame_processor.h"
#include "pipeline.h"

int main(int argc, char* argv[]) {
  /*Definition of the struct and elements for receiving messages from the system*/
  CustomData data = {};
  GstMessage* msg;
  GstBus* bus;
  GstStateChangeReturn ret;

  /*Initialization of Gstreamer*/
  gst_init(&argc, &argv);

  VideoSource video_source = VideoSource::ESP32_CAM;

  if (argc > 1) {
    if (g_strcmp0(argv[1], "webcam") == 0) {
      video_source = VideoSource::WEBCAM;
    } else {
      g_printerr("Usage: %s [webcam]\n", argv[0]);
      return -1;
    }
  }

  /*Creation and linking of elements*/
  if (!build_pipeline(&data, video_source)) {
    g_printerr("Pipeline couldn't be built.");
    return -1;
  }

  /*Attachment to get info from samples*/
  attach_frame_processor(&data);

  /*State change of the pipeline to playing*/
  ret = gst_element_set_state(data.pipeline, GST_STATE_PLAYING);
  if (ret == GST_STATE_CHANGE_FAILURE) {
    g_printerr("Unable to set the state of the pipeline to playing.\n");
    gst_object_unref(data.pipeline);
    return -1;
  } else {
    g_print("State change of pipeline to playing succesful.\n");
  }

  /*Configuration of bus and message*/
  bus = gst_element_get_bus(data.pipeline);
  msg = gst_bus_timed_pop_filtered(bus, GST_CLOCK_TIME_NONE,
                                   (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));

  if (msg != NULL) {
    GError* err = NULL;
    gchar* debug_info = NULL;

    switch (GST_MESSAGE_TYPE(msg)) {
      case GST_MESSAGE_ERROR:
        gst_message_parse_error(msg, &err, &debug_info);
        g_printerr("Error received from element %s: %s\n", GST_OBJECT_NAME(msg->src), err->message);
        g_printerr("Debugging information: %s\n", debug_info ? debug_info : "none");
        g_clear_error(&err);
        g_free(debug_info);
        break;
      case GST_MESSAGE_EOS:
        g_print("End-Of-Stream reached.\n");
        break;
      default:
        g_printerr("Unexpected message received.\n");
        break;
    }
    gst_message_unref(msg);
  }

  /*Free resources*/
  gst_object_unref(bus);
  gst_element_set_state(data.pipeline, GST_STATE_NULL);
  gst_object_unref(data.pipeline);
  return 0;
}