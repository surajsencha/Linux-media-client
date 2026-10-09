#pragma once

#include <gst/gst.h>

void install_signal_handler();

int run_pipeline(GstElement* pipeline);