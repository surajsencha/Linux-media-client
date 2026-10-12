#pragma once

#include <string>

struct Options {
    std::string host = "127.0.0.1";
    int port = 5004;
    int width = 640;
    int height = 360;
    int fps = 30;
    int bitrate = 1000;
    std::string record_path;
};

void printHelp(const char* programName);

int parse_options(
    int argc,
    char* argv[],
    Options& options,
    std::string& command
    
);