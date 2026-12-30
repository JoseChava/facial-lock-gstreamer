#include "pipeline.h"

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

bool build_pipeline(CustomData* data, VideoSource video_source) {
  GstCaps* caps;
  GstPad *tee_app_pad, *tee_video_pad;
  GstPad *queue_app_pad, *queue_video_pad;

  /*Creation of elements*/
  data->pipeline = gst_pipeline_new("facial-lock-gstreamer");

  if (video_source == VideoSource::WEBCAM) {
    data->source = gst_element_factory_make("v4l2src", "source");
  } else {
    data->source = gst_element_factory_make("souphttpsrc", "source");
    data->demuxer = gst_element_factory_make("multipartdemux", "demuxer");
    data->decoder = gst_element_factory_make("jpegdec", "decoder");
    if (!data->demuxer || !data->decoder) {
      g_printerr("Not all elements could be created.\n");
      return false;
    }
  }

  data->converter = gst_element_factory_make("videoconvert", "converter");
  data->video_converter = gst_element_factory_make("videoconvert", "video_converter");

  data->tee = gst_element_factory_make("tee", "tee");
  data->video_queue = gst_element_factory_make("queue", "video_queue");
  data->app_queue = gst_element_factory_make("queue", "app_queue");
  data->filter = gst_element_factory_make("capsfilter", "filter");
  data->app_sink = gst_element_factory_make("appsink", "appsink");
  data->video_sink = gst_element_factory_make("autovideosink", "video_sink");

  if (!data->pipeline || !data->source || !data->converter || !data->video_converter ||
      !data->tee || !data->video_queue || !data->app_queue || !data->filter || !data->app_sink ||
      !data->video_sink) {
    g_printerr("Not all elements could be created.\n");
    return false;
  }

  if (video_source == VideoSource::WEBCAM) {
    /*Property 'device' of v4l2src*/
    g_object_set(data->source, "device", "/dev/video0", NULL);
  } else {
    g_object_set(data->source, "location", "http://192.168.18.77:81/stream", "is-live", TRUE, NULL);
  }

  /*Setting filter caps*/
  caps = gst_caps_from_string("video/x-raw, format=BGR");
  g_object_set(data->filter, "caps", caps, NULL);
  gst_caps_unref(caps);

  /*Pipeline build*/
  gst_bin_add_many(GST_BIN(data->pipeline), data->source, data->converter, data->video_converter,
                   data->tee, data->video_queue, data->app_queue, data->filter, data->app_sink,
                   data->video_sink, NULL);
  if (gst_element_link_many(data->converter, data->tee, NULL) != TRUE ||
      gst_element_link_many(data->app_queue, data->filter, data->app_sink, NULL) != TRUE ||
      gst_element_link_many(data->video_queue, data->video_converter, data->video_sink, NULL) !=
          TRUE) {
    g_printerr("Not all elements could be linked. \n");
    gst_object_unref(data->pipeline);
    return false;
  }

  if (video_source == VideoSource::WEBCAM) {
    if (gst_element_link_many(data->source, data->converter, NULL) != TRUE) {
      g_printerr("Not all elements could be linked. \n");
      gst_object_unref(data->pipeline);
      return false;
    }
  } else {
    gst_bin_add_many(GST_BIN(data->pipeline), data->demuxer, data->decoder, NULL);
    if (gst_element_link_many(data->source, data->demuxer, NULL) != TRUE ||
        gst_element_link_many(data->decoder, data->converter, NULL) != TRUE) {
      g_printerr("Not all elements could be linked. \n");
      gst_object_unref(data->pipeline);
      return false;
    }
    g_signal_connect(data->demuxer, "pad-added", G_CALLBACK(on_pad_added), data);
  }

  /*Manually link the Tee (request pads) to the queues*/
  tee_app_pad = gst_element_request_pad_simple(data->tee, "src_%u");
  queue_app_pad = gst_element_get_static_pad(data->app_queue, "sink");

  tee_video_pad = gst_element_request_pad_simple(data->tee, "src_%u");
  queue_video_pad = gst_element_get_static_pad(data->video_queue, "sink");

  if (gst_pad_link(tee_app_pad, queue_app_pad) != GST_PAD_LINK_OK ||
      gst_pad_link(tee_video_pad, queue_video_pad) != GST_PAD_LINK_OK) {
    g_printerr("Tee pad link Failed.\n");
    gst_object_unref(tee_app_pad);
    gst_object_unref(tee_video_pad);
    gst_object_unref(queue_app_pad);
    gst_object_unref(queue_video_pad);
    gst_object_unref(data->pipeline);
    return false;
  } else {
    g_print("Tee pad link succesful.\n");
  }

  /*Unreference of pads*/
  gst_object_unref(tee_app_pad);
  gst_object_unref(tee_video_pad);
  gst_object_unref(queue_app_pad);
  gst_object_unref(queue_video_pad);

  return true;
}