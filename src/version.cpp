// Version helpers for T-Clock
#include "version.h"

/*
 * Builds the version string of the application.
 *
 * Returns:
 * - Version string in format v<MAJOR>.<MINOR>-b<BUILD>, for example v0.2-b1.
 */
std::string get_version_string()
{
    std::string version = "v";
    version += std::to_string(TCLOCK_VERSION_MAJOR);
    version += ".";
    version += std::to_string(TCLOCK_VERSION_MINOR);
    version += "-b";
    version += std::to_string(TCLOCK_BUILD_NUMBER);

    return version;
}
