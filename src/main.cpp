// Entry point of T-Clock: argument parsing and application start
#include <array>
#include <clocale>
#include <cstdio>
#include <string>
#include <unistd.h>

#include "clock_app.h"
#include "version.h"

/*
 * Prints the command line usage.
 *
 * Parameters:
 * - program_ptr: Name of the executable.
 */
static void print_usage(const char* program_ptr)
{
    std::printf("%s %s - full screen terminal clock\n\n", TCLOCK_APP_NAME, get_version_string().c_str());
    std::printf("Usage: %s [options]\n\n", program_ptr);
    std::printf("Options:\n");
    std::printf("  --t1 <text>     Label for Time 1 (default: \"Time 1\")\n");
    std::printf("  --t2 <text>     Label for Time 2 (default: \"Time 2\")\n");
    std::printf("  --t3 <text>     Label for Time 3 (default: \"Time 3\")\n");
    std::printf("  -h, --help      Show this help and exit\n");
    std::printf("  -v, --version   Show version and exit\n\n");
    std::printf("Keys: F8 About, F9 Help, F10 Exit, SPACE capture time, BACKSPACE delete time\n");
}

/*
 * Returns the capture slot addressed by a label option.
 *
 * Parameters:
 * - option: Option name, e.g. "--t1".
 *
 * Returns:
 * - Slot index 0..2, or -1 when the option is not a label option.
 */
static int label_slot(const std::string& option)
{
    if (option == "--t1")
    {
        return 0;
    }

    if (option == "--t2")
    {
        return 1;
    }

    if (option == "--t3")
    {
        return 2;
    }

    return -1;
}

/*
 * Program entry point.
 *
 * Parameters:
 * - argc: Number of command line arguments.
 * - argv_ptr_ptr: Command line arguments.
 *
 * Returns:
 * - 0 on success, 1 on error.
 */
int main(int argc, char** argv_ptr_ptr)
{
    std::setlocale(LC_ALL, "");

    std::array<std::string, TCLOCK_CAPTURE_SLOTS> labels = { "Time 1", "Time 2", "Time 3" };

    for (int index = 1; index < argc; index++)
    {
        const std::string argument = argv_ptr_ptr[index];

        if (argument == "-h" || argument == "--help")
        {
            print_usage(argv_ptr_ptr[0]);

            return 0;
        }

        if (argument == "-v" || argument == "--version")
        {
            std::printf("%s %s\nCopyright (c) %s\n", TCLOCK_APP_NAME, get_version_string().c_str(), TCLOCK_COPYRIGHT);

            return 0;
        }

        const std::size_t equals = argument.find('=');
        const std::string option = argument.substr(0, equals);
        const int slot = label_slot(option);

        if (slot < 0)
        {
            std::fprintf(stderr, "%s: unknown argument '%s'\nTry '%s --help'.\n", argv_ptr_ptr[0], argument.c_str(), argv_ptr_ptr[0]);

            return 1;
        }

        if (equals != std::string::npos)
        {
            labels[static_cast<std::size_t>(slot)] = argument.substr(equals + 1);
        }
        else
        {
            if (index + 1 >= argc)
            {
                std::fprintf(stderr, "%s: option '%s' requires a value\n", argv_ptr_ptr[0], option.c_str());

                return 1;
            }

            index++;
            labels[static_cast<std::size_t>(slot)] = argv_ptr_ptr[index];
        }
    }

    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO))
    {
        std::fprintf(stderr, "%s: must be run in an interactive terminal\n", argv_ptr_ptr[0]);

        return 1;
    }

    ClockApp app(labels);

    return app.run();
}
