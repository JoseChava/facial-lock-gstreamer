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

/*Function to handle linking elements with non-always pads*/
static void on_pad_added(GstElement* src, GstPad* pad, CustomData* data) {
  GstPad* sink_pad = NULL;
  GstPadLinkReturn ret;

  /*Getting the pad from jpegdec (decoder)*/
  sink_pad = gst_element_get_static_pad(data->decoder, "sink");
  if (gst_pad_is_linked(sink_pad)) {
    g_print("Elements already linked. Ignoring. \n");
    gst_object_unref(sink_pad);
    return;
  }

  /*Link attempt*/
  ret = gst_pad_link(pad, sink_pad);
  if (GST_PAD_LINK_FAILED(ret)) {
    g_printerr("Multipartdemux pad link failed. \n");
  } else {
    g_print("Multipartdemux pad link succesful. \n");
  }

  if (sink_pad != NULL) {
    gst_object_unref(sink_pad);
  }
}

int main(int argc, char* argv[]) {
  /*Definition of the struct and elements for receiving messages from the system*/
  CustomData data;
  GstMessage* msg;
  GstBus* bus;
  GstStateChangeReturn ret;
  GstCaps* caps;
  GstPad *tee_app_pad, *tee_video_pad;
  GstPad *queue_app_pad, *queue_video_pad;

  /*Initialization of Gstreamer*/
  gst_init(&argc, &argv);

  /*Creation of elements*/
  data.pipeline = gst_pipeline_new("facial-lock-gstreamer");

  data.source = gst_element_factory_make("souphttpsrc", "source");
  data.demuxer = gst_element_factory_make("multipartdemux", "demuxer");
  data.decoder = gst_element_factory_make("jpegdec", "decoder");
  data.converter = gst_element_factory_make("videoconvert", "converter");
  data.video_converter = gst_element_factory_make("videoconvert", "video_converter");

  data.tee = gst_element_factory_make("tee", "tee");
  data.video_queue = gst_element_factory_make("queue", "video_queue");
  data.app_queue = gst_element_factory_make("queue", "app_queue");
  data.filter = gst_element_factory_make("capsfilter", "filter");
  data.app_sink = gst_element_factory_make("appsink", "appsink");
  data.video_sink = gst_element_factory_make("autovideosink", "video_sink");

  if (!data.pipeline || !data.source || !data.demuxer || !data.decoder || !data.converter ||
      !data.video_converter || !data.tee || !data.video_queue || !data.app_queue || !data.filter ||
      !data.app_sink || !data.video_sink) {
    g_printerr("Not all elements could be created.\n");
    return -1;
  }

  /*Property 'location' of souphttpsrc*/
  g_object_set(data.source, "location", "http://192.168.1.127:81/stream", "is-live", TRUE, NULL);

  /*Setting filter caps*/
  caps = gst_caps_from_string("video/x-raw, format=BGR");
  g_object_set(data.filter, "caps", caps, NULL);
  gst_caps_unref(caps);

  /*Pipeline build*/
  gst_bin_add_many(GST_BIN(data.pipeline), data.source, data.demuxer, data.decoder, data.converter,
                   data.video_converter, data.tee, data.video_queue, data.app_queue, data.filter,
                   data.app_sink, data.video_sink, NULL);
  if (gst_element_link_many(data.source, data.demuxer, NULL) != TRUE ||
      gst_element_link_many(data.decoder, data.converter, data.tee, NULL) != TRUE ||
      gst_element_link_many(data.app_queue, data.filter, data.app_sink, NULL) != TRUE ||
      gst_element_link_many(data.video_queue, data.video_converter, data.video_sink, NULL) !=
          TRUE) {
    g_printerr("Not all elements could be linked. \n");
    gst_object_unref(data.pipeline);
    return -1;
  }

  /*Signal to manually link the multipartdemux*/
  g_signal_connect(data.demuxer, "pad_added", G_CALLBACK(on_pad_added), &data);

  /*Manually link the Tee (request pads) to the queues*/
  tee_app_pad = gst_element_request_pad_simple(data.tee, "src_%u");
  queue_app_pad = gst_element_get_static_pad(data.app_queue, "sink");

  tee_video_pad = gst_element_request_pad_simple(data.tee, "src_%u");
  queue_video_pad = gst_element_get_static_pad(data.video_queue, "sink");

  if (gst_pad_link(tee_app_pad, queue_app_pad) != GST_PAD_LINK_OK ||
      gst_pad_link(tee_video_pad, queue_video_pad) != GST_PAD_LINK_OK) {
    g_printerr("Tee pad link Failed.\n");
    gst_object_unref(tee_app_pad);
    gst_object_unref(tee_video_pad);
    gst_object_unref(queue_app_pad);
    gst_object_unref(queue_video_pad);
    gst_object_unref(data.pipeline);
    return -1;
  } else {
    g_print("Tee pad link succesful.\n");
  }

  /*Unreference of pads*/
  gst_object_unref(tee_app_pad);
  gst_object_unref(tee_video_pad);
  gst_object_unref(queue_app_pad);
  gst_object_unref(queue_video_pad);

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