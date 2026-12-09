#include "Application/Application.h"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

static int ParseArguments(int argc, char** argv, ApplicationConfig& config);
static void PrintHelp(const char* programName);

int main(int argc, char** argv)
{
    ApplicationConfig config;

    const int parseStatus = ParseArguments(argc, argv, config);
    if (parseStatus <= 0) return parseStatus;

    try
    {
        Application app{ config };
        app.Run();
    }
    catch (const std::exception& ex)
    {
        std::cerr << "[ERROR] " << ex.what() << "\n";
        return -1;
    }
    catch (...)
    {
        std::cerr << "[ERROR] An unknown error occurred.\n";
        return -2;
    }

    return 0;
}

// - Helpers -

// Returns: '1' to proceed, '0' for clean early exit, '-1' on invalid args.
static int ParseArguments(int argc, char** argv, ApplicationConfig& config)
{
    for (int i = 1; i < argc; i++)
    {
        std::string arg = argv[i];

        if (arg == "-h" || arg == "--help")
        {
            PrintHelp(argv[0]);
            return 0;
        }

        if (arg == "--cpu")
        {
            config.useCuda = false;
        }
        else if (arg == "--gpu")
        {
            config.useCuda = true;
        }
        else if (arg == "-c" || arg == "--count")
        {
            if (i + 1 >= argc)
            {
                std::cerr << "Missing value for count argument.\n";
                return -1;
            }

            try
            {
                std::string valueStr = argv[++i];
                if (valueStr.empty() || valueStr.front() == '-')
                    throw std::out_of_range("Invalid fish count.");

                size_t parsedCharCount = 0;
                const unsigned long long fishCount = std::stoull(valueStr, &parsedCharCount);

                if (parsedCharCount != valueStr.size())
                    throw std::out_of_range("Invalid fish count.");

                config.fishCount = static_cast<size_t>(fishCount);
            }
            catch (...)
            {
                std::cerr << "Invalid value for count argument.\n";
                return -1;
            }
        }
        else
        {
            std::cerr << "Unknown argument: " << arg << "\n";
            PrintHelp(argv[0]);
            return -1;
        }
    }

    return 1;
}

static void PrintHelp(const char* programName)
{
    std::cout << "Usage: " << programName << " [options]\n"
        << "Options:\n"
        << "  --count, -c <num>    Specify the fish count (default: 10 000)\n"
        << "  --help,  -h          Display this message\n"
        << "  --cpu                Use the CPU simulation backend\n"
        << "  --gpu                Use the GPU (CUDA) simulation backend\n";
}