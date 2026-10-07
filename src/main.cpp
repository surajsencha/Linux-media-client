#include <gst/gst.h>
#include <iostream>
#include <csignal>
#include <chrono>

// Ctrl+C sets this flag.
// sig_atomic_t is suitable for this simple signal-handler use.
volatile std::sig_atomic_t stop_requested = 0;

// A signal handler should do very little.
// Actual GStreamer shutdown happens in normal program code.
void handle_signal(int) {
    stop_requested = 1;
}

// Start, monitor, and stop any pipeline.
//
// Ownership rule:
// This function borrows the pipeline.
// The caller must unref the pipeline after this function returns.
int run_pipeline(GstElement* pipeline) {
    // Obtain a reference to the pipeline's message bus.
    GstBus* bus = gst_element_get_bus(pipeline);

    // Request playback.
    GstStateChangeReturn result =
        gst_element_set_state(pipeline, GST_STATE_PLAYING);

    // Only FAILURE means startup failed immediately.
    // ASYNC means the state transition is still happening.
    if (result == GST_STATE_CHANGE_FAILURE) {
        std::cerr << "Could not start pipeline\n";

        gst_element_set_state(pipeline, GST_STATE_NULL);
        gst_object_unref(bus);

        return 1;
    }

    // Track whether we have already sent an EOS request.
    bool eos_sent = false;

    // Track the final outcome.
    int exit_code = 0;

    // Store when graceful shutdown began.
    // steady_clock measures elapsed time reliably.
    std::chrono::steady_clock::time_point shutdown_started;

    std::cout << "Pipeline running. Press Ctrl+C to stop.\n";

    while (true) {
        // If Ctrl+C was pressed, request graceful shutdown once.
        if (stop_requested && !eos_sent) {
            std::cout << "Requesting end of stream...\n";

            // Send EOS through the pipeline.
            // GStreamer takes ownership of the created event.
            gboolean accepted = gst_element_send_event(
                pipeline,
                gst_event_new_eos()
            );

            if (!accepted) {
                std::cerr << "Pipeline rejected the EOS request\n";
                exit_code = 1;
                break;
            }

            eos_sent = true;
            shutdown_started = std::chrono::steady_clock::now();
        }

        // Wait up to 100 milliseconds for a relevant message.
        // If nothing arrives, return nullptr and check again.
        GstMessage* message = gst_bus_timed_pop_filtered(
            bus,
            100 * GST_MSECOND,
            static_cast<GstMessageType>(
                GST_MESSAGE_ERROR |
                GST_MESSAGE_WARNING |
                GST_MESSAGE_EOS
            )
        );

        if (message) {
            // Remember whether this message means we should finish.
            bool finished = false;

            switch (GST_MESSAGE_TYPE(message)) {
                case GST_MESSAGE_ERROR: {
                    GError* error = nullptr;
                    gchar* debug = nullptr;

                    // Extract the error details.
                    gst_message_parse_error(message, &error, &debug);

                    // Identify the element that reported the error.
                    const gchar* source =
                        GST_OBJECT_NAME(GST_MESSAGE_SRC(message));

                    std::cerr << "Error from "
                              << (source ? source : "unknown element")
                              << ": "
                              << (error ? error->message : "Unknown error")
                              << '\n';

                    if (debug) {
                        std::cerr << "Details: " << debug << '\n';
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

                    // Warnings are reported, but playback continues.
                    gst_message_parse_warning(
                        message, &warning, &debug
                    );

                    const gchar* source =
                        GST_OBJECT_NAME(GST_MESSAGE_SRC(message));

                    std::cerr << "Warning from "
                              << (source ? source : "unknown element")
                              << ": "
                              << (warning ? warning->message
                                          : "Unknown warning")
                              << '\n';

                    if (debug) {
                        std::cerr << "Details: " << debug << '\n';
                    }

                    if (warning) {
                        g_error_free(warning);
                    }

                    g_free(debug);
                    break;
                }

                case GST_MESSAGE_EOS:
                    // The pipeline has reached the end of stream.
                    // This differs from merely accepting an EOS request.
                    std::cout << "End of stream reached\n";
                    finished = true;
                    break;

                default:
                    break;
            }

            // Release every message after processing it.
            gst_message_unref(message);

            if (finished) {
                break;
            }
        }

        // After requesting EOS, allow five seconds for completion.
        if (eos_sent) {
            auto elapsed =
                std::chrono::steady_clock::now() - shutdown_started;

            if (elapsed >= std::chrono::seconds(5)) {
                std::cerr
                    << "EOS timed out; finalization is incomplete\n";

                exit_code = 1;
                break;
            }
        }
    }

    // Stop the pipeline whether it finished or encountered an error.
    gst_element_set_state(pipeline, GST_STATE_NULL);

    // Release the bus reference obtained by this function.
    gst_object_unref(bus);

    return exit_code;
}

int main(int argc, char* argv[]) {
    gst_init(&argc, &argv);

    // Arrange for Ctrl+C to set our stop flag.
    std::signal(SIGINT, handle_signal);

    // Use a continuous live source to test Ctrl+C shutdown.
    const char* description =
        "videotestsrc is-live=true "
        "! video/x-raw,framerate=30/1 "
        "! videoconvert "
        "! autovideosink";

    GError* error = nullptr;
    GstElement* pipeline = gst_parse_launch(description, &error);

    // Reject incomplete or invalid pipeline construction.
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

        return 1;
    }

    // Hand the pipeline to our reusable runner.
    int exit_code = run_pipeline(pipeline);

    // main owns the pipeline reference, so main releases it.
    gst_object_unref(pipeline);

    return exit_code;
}