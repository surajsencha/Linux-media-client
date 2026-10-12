#include "options.hpp"

#include <iostream>
#include <string>

void printHelp(const char *programName)
{
    std::cout << "Usage:\n";
    std::cout << "  " << programName << " send [options]\n";
    std::cout << "  " << programName << " receive [options]\n";

    std::cout << "\nOptions:\n";
    std::cout << "  --host <host>          Set host (default: 127.0.0.1)\n";
    std::cout << "  --port <port>          Set port (default: 5004)\n";
    std::cout << "  --bitrate <kbit/s>     Set bitrate (default: 1000)\n";
    std::cout << "  --record <path>        Save received video to MP4\n";
    std::cout << "  --help                 Show this help\n";
}

int parse_options(
    int argc,
    char *argv[],
    Options &options,
    std::string &command)
{
    if (argc < 2)
    {
        std::cerr << "Error: missing command\n";
        printHelp(argv[0]);
        return 1;
    }

    command = argv[1];

    if (command == "--help")
    {
        printHelp(argv[0]);
        return 0;
    }

    if (command != "send" && command != "receive")
    {
        std::cerr << "Error: unknown command: "
                  << command << '\n';
        printHelp(argv[0]);
        return 1;
    }

    for (int i = 2; i < argc; i++)
    {

        std::string arg = argv[i];

        if (arg == "--help")
        {
            printHelp(argv[0]);

            // Tell main() to exit after displaying help.
            command = "--help";

            return 0;
        }

        else if (arg == "--host")
        {

            if (i + 1 >= argc)
            {
                std::cerr << "Error: --host requires a value\n";
                return 1;
            }

            options.host = argv[++i];

            if (options.host.empty())
            {
                std::cerr << "Error: host cannot be empty\n";
                return 1;
            }
        }

        else if (arg == "--port")
        {

            if (i + 1 >= argc)
            {
                std::cerr << "Error: --port requires a value\n";
                return 1;
            }

            try
            {
                std::string value = argv[++i];
                std::size_t consumed = 0;

                options.port = std::stoi(value, &consumed);

                if (consumed != value.size())
                {
                    std::cerr << "Error: invalid port\n";
                    return 1;
                }
            }
            catch (...)
            {
                std::cerr << "Error: invalid port\n";
                return 1;
            }

            if (options.port < 1 || options.port > 65535)
            {
                std::cerr
                    << "Error: port must be between 1 and 65535\n";
                return 1;
            }
        }

        else if (arg == "--bitrate")
        {

            if (i + 1 >= argc)
            {
                std::cerr << "Error: --bitrate requires a value\n";
                return 1;
            }
            try
            {
                std::string value = argv[++i];
                std::size_t consumed = 0;

                options.bitrate = std::stoi(value, &consumed);

                if (consumed != value.size())
                {
                    std::cerr << "Error: invalid bitrate\n";
                    return 1;
                }
            }
            catch (...)
            {
                std::cerr << "Error: invalid bitrate\n";
                return 1;
            }

            if (options.bitrate <= 0)
            {
                std::cerr << "Error: bitrate must be positive\n";
                return 1;
            }
        }
        else if (arg == "--record")
        {
            // Recording is supported only by the receiver.
            if (command != "receive")
            {
                std::cerr << "Error: --record requires receive mode\n";
                return 1;
            }

            if (i + 1 >= argc)
            {
                std::cerr << "Error: --record requires a path\n";
                return 1;
            }

            options.record_path = argv[++i];

            // Reject an empty path or another option used as its value.
            if (options.record_path.empty() ||
                options.record_path.rfind("--", 0) == 0)
            {
                std::cerr << "Error: invalid recording path\n";
                return 1;
            }
        }

        else
        {
            std::cerr << "Error: unknown option: "
                      << arg << '\n';
            return 1;
        }
    }

    return 0;
}