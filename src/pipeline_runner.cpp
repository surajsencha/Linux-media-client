#include "pipeline_runner.hpp"
#include <iostream>
#include <csignal>
#include <chrono>

volatile std::sig_atomic_t stop_requested = 0;

void handle_signal(int) {
    stop_requested = 1;
}

void install_signal_handler() {
    std::signal(SIGINT, handle_signal);
}
int run_pipeline(GstElement* pipeline) {

    GstBus* bus = gst_element_get_bus(pipeline);

    GstStateChangeReturn result =
        gst_element_set_state(
            pipeline,
            GST_STATE_PLAYING
        );

    if (result == GST_STATE_CHANGE_FAILURE) {

        std::cerr << "Could not start pipeline\n";

        gst_element_set_state(
            pipeline,
            GST_STATE_NULL
        );

        gst_object_unref(bus);

        return 1;
    }

    bool eos_sent = false;

    int exit_code = 0;

    std::chrono::steady_clock::time_point shutdown_started;

    std::cout
        << "Pipeline running. Press Ctrl+C to stop.\n";

    while (true) {

        if (stop_requested && !eos_sent) {

            std::cout
                << "Requesting end of stream...\n";

            gboolean accepted =
                gst_element_send_event(
                    pipeline,
                    gst_event_new_eos()
                );

            if (!accepted) {
                std::cerr
                    << "Pipeline rejected the EOS request\n";

                exit_code = 1;
                break;
            }

            eos_sent = true;

            shutdown_started =
                std::chrono::steady_clock::now();
        }

        GstMessage* message =
            gst_bus_timed_pop_filtered(
                bus,
                100 * GST_MSECOND,
                static_cast<GstMessageType>(
                    GST_MESSAGE_ERROR |
                    GST_MESSAGE_WARNING |
                    GST_MESSAGE_EOS
                )
            );

        if (message) {

            bool finished = false;

            switch (GST_MESSAGE_TYPE(message)) {

                case GST_MESSAGE_ERROR: {

                    GError* error = nullptr;
                    gchar* debug = nullptr;

                    gst_message_parse_error(
                        message,
                        &error,
                        &debug
                    );

                    const gchar* source =
                        GST_OBJECT_NAME(
                            GST_MESSAGE_SRC(message)
                        );

                    std::cerr
                        << "Error from "
                        << (source
                                ? source
                                : "unknown element")
                        << ": "
                        << (error
                                ? error->message
                                : "Unknown error")
                        << '\n';

                    if (debug) {
                        std::cerr
                            << "Details: "
                            << debug
                            << '\n';
                    }

                    if (error) {
                        g_error_free(error);
                    }

                    g_free(debug);

                    exit_code = 1;
                    finished = true;

                    break;
                }

                case GST_MESSAGE_WARNING: {

                    GError* warning = nullptr;
                    gchar* debug = nullptr;

                    gst_message_parse_warning(
                        message,
                        &warning,
                        &debug
                    );

                    const gchar* source =
                        GST_OBJECT_NAME(
                            GST_MESSAGE_SRC(message)
                        );

                    std::cerr
                        << "Warning from "
                        << (source
                                ? source
                                : "unknown element")
                        << ": "
                        << (warning
                                ? warning->message
                                : "Unknown warning")
                        << '\n';

                    if (debug) {
                        std::cerr
                            << "Details: "
                            << debug
                            << '\n';
                    }

                    if (warning) {
                        g_error_free(warning);
                    }

                    g_free(debug);

                    break;
                }

                case GST_MESSAGE_EOS:

                    std::cout
                        << "End of stream reached\n";

                    finished = true;

                    break;

                default:
                    break;
            }

            gst_message_unref(message);

            if (finished) {
                break;
            }
        }

        if (eos_sent) {

            auto elapsed =
                std::chrono::steady_clock::now()
                - shutdown_started;

            if (elapsed >= std::chrono::seconds(5)) {

                std::cerr
                    << "EOS timed out; "
                    << "finalization is incomplete\n";

                exit_code = 1;
                break;
            }
        }
    }

    gst_element_set_state(
        pipeline,
        GST_STATE_NULL
    );

    gst_object_unref(bus);

    return exit_code;
}