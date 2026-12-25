// Entry point of T-Clock: argument parsing and application start
#include <clocale>
#include <cstdio>
#include <string>
#include <unistd.h>
#include <vector>

#include "clock_app.h"
#include "version.h"

// Name of the option that sets the labels of the captured times
static const char* const LABELS_OPTION_PTR = "--labels";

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
    std::printf("  --labels <LABEL1>,<LABEL2>,...,<LABELn>\n");
    std::printf("                  Comma separated labels for the captured times.\n");
    std::printf("                  Times beyond the last label are named \"Time n\",\n");
    std::printf("                  where n is the number of the captured time.\n");
    std::printf("                  An empty label also uses the default name.\n");
    std::printf("  -h, --help      Show this help and exit\n");
    std::printf("  -v, --version   Show version and exit\n\n");
    std::printf("Keys: F8 About, F9 Help, F10 Exit, SPACE capture time,\n");
    std::printf("      BACKSPACE delete last time, DEL reset all times\n");
}

/*
 * Splits a comma separated list of labels.
 *
 * Parameters:
 * - text: Comma separated labels.
 *
 * Returns:
 * - Labels in the given order; empty entries are kept as empty strings.
 */
static std::vector<std::string> split_labels(const std::string& text)
{
    std::vector<std::string> result;
    std::size_t start = 0;

    while (true)
    {
        const std::size_t comma = text.find(',', start);

        if (comma == std::string::npos)
        {
            result.push_back(text.substr(start));
            break;
        }

        result.push_back(text.substr(start, comma - start));
        start = comma + 1;
    }

    return result;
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

    std::vector<std::string> labels;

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

        if (option != LABELS_OPTION_PTR)
        {
            std::fprintf(stderr, "%s: unknown argument '%s'\nTry '%s --help'.\n", argv_ptr_ptr[0], argument.c_str(), argv_ptr_ptr[0]);

            return 1;
        }

        if (equals != std::string::npos)
        {
            labels = split_labels(argument.substr(equals + 1));
        }
        else
        {
            if (index + 1 >= argc)
            {
                std::fprintf(stderr, "%s: option '%s' requires a value\n", argv_ptr_ptr[0], option.c_str());

                return 1;
            }

            index++;
            labels = split_labels(argv_ptr_ptr[index]);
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
