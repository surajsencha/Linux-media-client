#include <gst/gst.h>

#include <iostream>
#include <string>

#include "options.hpp"
#include "pipeline_runner.hpp"
// Functions implemented later in this file.
GstElement* build_sender(
    const std::string& host,
    int port,
    int bitrate
);

GstElement* build_receiver(int port);

int main(int argc, char* argv[]) {

    Options options;
    std::string command;

    // Read and validate command-line arguments.
    int parse_result =
        parse_options(argc, argv, options, command);

    if (parse_result != 0) {
        return 1;
    }

    // Your parser has already printed help.
    if (command == "--help") {
        return 0;
    }

    // Initialize GStreamer and Ctrl+C handling.
    gst_init(&argc, &argv);
    install_signal_handler();

    // Will hold the pipeline selected by the command.
    GstElement* pipeline = nullptr;

    if (command == "send") {
        // Generate video, encode it, and send RTP packets.
        pipeline = build_sender(
            options.host,
            options.port,
            options.bitrate
        );
    } else if (command == "receive") {
        // Receive RTP packets, decode video, and display it.
        pipeline = build_receiver(options.port);
    } else {
        std::cerr << "Expected send or receive\n";
        return 1;
    }

    // Pipeline construction functions print their own errors.
    if (!pipeline) {
        return 1;
    }

    // Start, monitor, and stop the selected pipeline.
    int exit_code = run_pipeline(pipeline);

    // Release the pipeline after the runner stops it.
    gst_object_unref(pipeline);

    return exit_code;
}

// Construct a pipeline and reject construction errors.
GstElement* create_pipeline(const char* description) {
    GError* error = nullptr;

    GstElement* pipeline =
        gst_parse_launch(description, &error);

    if (error || !pipeline) {
        std::cerr << "Pipeline creation failed: "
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

    return pipeline;
}

// Generate test video, encode H.264, and send RTP over UDP.
GstElement* build_sender(
    const std::string& host,
    int port,
    int bitrate
) {
    const char* description =
        "videotestsrc is-live=true "
        "! video/x-raw,width=640,height=360,framerate=30/1 "
        "! videoconvert "
        "! x264enc name=encoder "
        "tune=zerolatency speed-preset=ultrafast key-int-max=60 "
        "! h264parse "
        "! rtph264pay pt=96 config-interval=-1 mtu=1200 "
        "! udpsink name=network_sink sync=false";

    GstElement* pipeline = create_pipeline(description);

    if (!pipeline) {
        return nullptr;
    }

    // Obtain references to the named elements.
    GstElement* encoder =
        gst_bin_get_by_name(GST_BIN(pipeline), "encoder");

    GstElement* sink =
        gst_bin_get_by_name(GST_BIN(pipeline), "network_sink");

    if (!encoder || !sink) {
        std::cerr << "Required sender elements were not found\n";

        if (encoder) {
            gst_object_unref(encoder);
        }

        if (sink) {
            gst_object_unref(sink);
        }

        gst_object_unref(pipeline);
        return nullptr;
    }

    // Apply settings supplied through command-line options.
    g_object_set(
        encoder,
        "bitrate", static_cast<guint>(bitrate),
        nullptr
    );

    g_object_set(
        sink,
        "host", host.c_str(),
        "port", port,
        nullptr
    );

    // Release lookup references; the pipeline keeps its elements.
    gst_object_unref(encoder);
    gst_object_unref(sink);

    std::cout << "Sending video to "
              << host << ':' << port << '\n';

    return pipeline;
}

// Receive RTP, reconstruct H.264, decode, and display.
GstElement* build_receiver(int port) {
    const char* description =
        "udpsrc name=network_source "
        "! application/x-rtp,media=video,encoding-name=H264,"
        "payload=96,clock-rate=90000 "
        "! rtpjitterbuffer latency=100 "
        "! rtph264depay "
        "! h264parse "
        "! avdec_h264 "
        "! videoconvert "
        "! autovideosink sync=false";

    GstElement* pipeline = create_pipeline(description);

    if (!pipeline) {
        return nullptr;
    }

    GstElement* source =
        gst_bin_get_by_name(GST_BIN(pipeline), "network_source");

    if (!source) {
        std::cerr << "UDP source was not found\n";
        gst_object_unref(pipeline);
        return nullptr;
    }

    // Configure the listening port.
    g_object_set(source, "port", port, nullptr);

    gst_object_unref(source);

    std::cout << "Receiver configured for port " << port
              << ". Waiting for incoming video.\n";

    return pipeline;
}