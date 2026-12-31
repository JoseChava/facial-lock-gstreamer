#include "frame_processor.h"

#include <gst/app/gstappsink.h>

#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <string>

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
  cv::Mat frame_copy = frame.clone();
  cv::Mat faces;
  cv::Mat resized_frame;
  cv::resize(frame, resized_frame, cv::Size(320, 256));

  /*Scaling factors for the image size*/
  float scale_y = static_cast<float>(height) / 256;
  float scale_x = static_cast<float>(width) / 320;

  /*Face detection configuration*/
  data->face_detector->setInputSize(cv::Size(320, 256));
  data->face_detector->detect(resized_frame, faces);

  for (int i = 0; i < faces.rows; i++) {
    float x = faces.at<float>(i, 0);
    float y = faces.at<float>(i, 1);
    float w = faces.at<float>(i, 2);
    float h = faces.at<float>(i, 3);

    cv::rectangle(frame_copy,
                  cv::Rect(static_cast<int>(x * scale_x), static_cast<int>(y * scale_y),
                           static_cast<int>(w * scale_x), static_cast<int>(h * scale_y)),
                  cv::Scalar(0, 255, 0), 2);
  }

  /*Test to make sure the image is not altered in opencv*/
  cv::imshow("window", frame_copy);
  cv::waitKey(1);

  gst_buffer_unmap(buffer, &map);
  gst_sample_unref(sample);

  return GST_FLOW_OK;
}

void attach_frame_processor(CustomData* data) {
  /*Face detection configuration*/
  cv::String model = std::string(MODELS_DIR) + "/face_detection_yunet_2023mar.onnx";
  data->face_detector = cv::FaceDetectorYN::create(model, "", cv::Size(0, 0), 0.9f, 0.3f, 5000);
  /*Property configuration*/
  g_object_set(data->app_sink, "emit-signals", TRUE, "sync", FALSE, "max-buffers", 1, "drop", TRUE,
               NULL);
  g_signal_connect(data->app_sink, "new-sample", G_CALLBACK(new_sample), data);
}