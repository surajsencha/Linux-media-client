# Require CMake version 3.16 or newer.
cmake_minimum_required(VERSION 3.16)

# Name the project and specify that it uses C++.
project(linux_media_client LANGUAGES CXX)

# Compile using the C++17 standard.
set(CMAKE_CXX_STANDARD 17)

# Require C++17 instead of falling back to an older standard.
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find pkg-config, which locates installed libraries.
find_package(PkgConfig REQUIRED)

# Find GStreamer libraries and their compiler/linker settings.
# Core: pipelines, elements, bus, etc.
# App: appsink/appsrc for later application-buffer access.
# Pbutils: media discovery for the later inspector.
pkg_check_modules(GST REQUIRED IMPORTED_TARGET
    gstreamer-1.0
    gstreamer-app-1.0
    gstreamer-pbutils-1.0
)

# Build an executable named media-client from main.cpp.
add_executable(media-client
    src/main.cpp
    src/options.cpp
    src/pipeline_runner.cpp
    src/receiver.cpp
)

# Link the executable with the GStreamer libraries found above.
target_link_libraries(media-client PRIVATE PkgConfig::GST)

# Enable compiler warnings to help catch mistakes.
target_compile_options(media-client PRIVATE -Wall -Wextra -Wpedantic)