#pragma once

#include <gst/gst.h>
#include <string>

// Declaration; implementation goes in receiver.cpp.
GstElement* build_receiver(
    int port,
    const std::string& record_location
);