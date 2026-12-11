# Linux Media Client

A C++17 command-line prototype for sending and receiving H.264 video over RTP/UDP with GStreamer. The current sender generates a synthetic test pattern; the receiver can display the stream or save it as an MP4 file.

## What It Does

Run a receiver on one machine and a sender on another (or on the same machine) to stream video over UDP. The sender encodes a GStreamer test pattern as H.264; the receiver depayloads and decodes it for playback.

## Key Features

- **H.264 over RTP/UDP** - Packetizes encoded video for network transmission.
- **Test-pattern sender** - Generates a live video pattern using GStreamer `videotestsrc`.
- **Live receiver** - Receives and displays the decoded stream.
- **Optional recording** - Save received video to an MP4 file with `--record`.
- **Command-line options** - Configure the sender host, UDP port, and bitrate.
- **Graceful shutdown** - Ctrl+C requests end-of-stream so recordings can be finalized.

## How It Works

```text
Sender: videotestsrc → H.264 encode → RTP packetize → UDP
Receiver: UDP → RTP jitter buffer → H.264 decode → display
                                                   └→ MP4 file (optional)
```

1. The sender generates a test video, encodes it with `x264enc`, and sends RTP packets.
2. The receiver listens on the selected UDP port, buffers and depayloads RTP, then decodes H.264.
3. The video is displayed; if `--record` is supplied, the receiver also writes an MP4 recording.

## Tech Stack

| Area | Technologies |
| --- | --- |
| Language | C++17 |
| Media pipelines | GStreamer |
| Video format | H.264 |
| Transport | RTP over UDP |
| Build system | CMake and pkg-config |

## Project Layout

```text
src/main.cpp             # CLI entry point and sender pipeline
src/options.*            # Command-line parsing
src/receiver.*           # Receive, decode, display, and record pipeline
src/pipeline_runner.*    # Pipeline lifecycle and signal handling
CMakeLists.txt           # Build configuration and GStreamer dependencies
docs/                    # Architecture and development notes
captures/                # Capture-related project data
recordings/              # Recording output directory
```

## Quick Start

### Requirements

- Linux, a C++17 compiler, CMake 3.16+, and pkg-config
- GStreamer development packages providing `gstreamer-1.0`, `gstreamer-app-1.0`, and `gstreamer-pbutils-1.0`
- GStreamer runtime plugins used by the pipelines, including H.264 encoding/decoding, RTP, UDP, video test source, and MP4 muxing
- A display environment for the receiver's video output

### Build

From the repository root:

```bash
cmake -S . -B build
cmake --build build
```

Check the available options:

```bash
./build/media-client --help
```

### Stream on one machine

Start the receiver in one terminal:

```bash
./build/media-client receive --port 5004
```

Start the sender in another terminal:

```bash
./build/media-client send --host 127.0.0.1 --port 5004 --bitrate 1000
```

To record the received video, start the receiver with a file path:

```bash
./build/media-client receive --port 5004 --record recordings/capture.mp4
```

Press Ctrl+C to stop the pipeline cleanly.

### Stream between machines

Run the receiver on the destination machine and allow inbound UDP traffic on the selected port. On the sender, set `--host` to the receiver's reachable IP address. Both sides must use the same UDP port.

## Limitations

- The current sender produces a synthetic test pattern, not a camera or input file.
- The current executable is video-only and uses an unencrypted UDP transport.
- Network quality, firewall rules, and the required GStreamer plugins affect whether a stream can be established.
- This is an experimental client, not a production streaming or security solution.