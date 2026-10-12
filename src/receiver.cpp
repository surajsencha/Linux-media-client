#include "receiver.hpp"

#include <iostream>

GstElement* build_receiver(
    int port,
    const std::string& record_location
) {
    // A nonempty path enables recording.
    bool recording = !record_location.empty();

    // Common receiving stages.
    std::string description =
        "udpsrc name=network_source "
        "! application/x-rtp,media=video,encoding-name=H264,"
        "payload=96,clock-rate=90000 "
        "! rtpjitterbuffer latency=100 "
        "! rtph264depay "
        "! h264parse ";

    if (recording) {
        // Split encoded video into display and recording branches.
        description +=
            "! video/x-h264,stream-format=avc,alignment=au "
            "! tee name=t "
            "t. ! queue ! avdec_h264 ! videoconvert "
            "! autovideosink sync=false "
            "t. ! queue ! mp4mux "
            "! filesink name=record_sink";
    } else {
        // Display-only mode.
        description +=
            "! avdec_h264 "
            "! videoconvert "
            "! autovideosink sync=false";
    }

    // Construct the pipeline directly in this file.
    GError* error = nullptr;

    GstElement* pipeline =
        gst_parse_launch(description.c_str(), &error);

    if (error || !pipeline) {
        std::cerr << "Receiver creation failed: "
                  << (error ? error->message : "Unknown error")
                  << '\n';

        if (error) {
            g_error_free(error);
        }

        if (pipeline) {
            gst_object_unref(pipeline);
        }

        return nullptr;
    }

    // Find and configure the UDP source.
    GstElement* source =
        gst_bin_get_by_name(GST_BIN(pipeline), "network_source");

    if (!source) {
        std::cerr << "UDP source was not found\n";
        gst_object_unref(pipeline);
        return nullptr;
    }

    g_object_set(source, "port", port, nullptr);
    gst_object_unref(source);

    if (recording) {
        // Find the file-writing element.
        GstElement* sink =
            gst_bin_get_by_name(GST_BIN(pipeline), "record_sink");

        if (!sink) {
            std::cerr << "Recording sink was not found\n";
            gst_object_unref(pipeline);
            return nullptr;
        }

        // main() supplies the temporary .mp4.part path.
        g_object_set(
            sink,
            "location", record_location.c_str(),
            nullptr
        );

        gst_object_unref(sink);

        std::cout << "Recording to: "
                  << record_location << '\n';
    }

    std::cout << "Listening on UDP port " << port
              << ". Waiting for incoming video.\n";

    return pipeline;
}