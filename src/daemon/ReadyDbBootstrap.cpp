#include "ReadyDbBootstrap.h"

#include <cerrno>
#include <cstring>
#include <system_error>
#include <vector>

#if !defined(_WIN32)
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace
{
    constexpr uint32_t READY_DB_FLOOR_HEIGHT = 2700000;
    constexpr const char *READY_DB_HELPER = "derogold-ready-db-restore";

#if !defined(_WIN32)
    bool executable(const fs::path &path)
    {
        return !path.empty() && ::access(path.c_str(), X_OK) == 0;
    }

    int runHelper(const fs::path &helper, const fs::path &dataDirectory, std::string &error)
    {
        const pid_t child = ::fork();
        if (child < 0)
        {
            error = "could not fork the ready-DB restore helper: " + std::string(std::strerror(errno));
            return -1;
        }

        if (child == 0)
        {
            ::execl(helper.c_str(), helper.c_str(), dataDirectory.c_str(), static_cast<char *>(nullptr));
            _exit(127);
        }

        int status = 0;
        while (::waitpid(child, &status, 0) < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            error = "could not wait for the ready-DB restore helper: " + std::string(std::strerror(errno));
            return -1;
        }

        if (!WIFEXITED(status))
        {
            error = "ready-DB restore helper was terminated before activation";
            return -1;
        }

        return WEXITSTATUS(status);
    }
#endif
}

namespace Daemon
{
    bool prepareReadyFloorDatabase(
        const fs::path &requestedDataDirectory,
        const uint32_t syncFromHeight,
        const fs::path &executablePath,
        bool &restored,
        std::string &error)
    {
        restored = false;
        error.clear();

        if (syncFromHeight != READY_DB_FLOOR_HEIGHT)
        {
            return true;
        }

        std::error_code ec;
        const fs::path dataDirectory = fs::absolute(requestedDataDirectory, ec);
        if (ec)
        {
            error = "could not resolve data directory " + requestedDataDirectory.string() + ": " + ec.message();
            return false;
        }

        const fs::path databaseDirectory = dataDirectory / "DB";
        const fs::path floorStateDirectory = dataDirectory / "floor-state";

        if (fs::is_directory(databaseDirectory, ec) && !ec)
        {
            return true;
        }
        ec.clear();

        if (fs::exists(dataDirectory, ec))
        {
            if (ec)
            {
                error = "could not inspect data directory " + dataDirectory.string() + ": " + ec.message();
                return false;
            }
            if (!fs::is_directory(dataDirectory, ec) || ec)
            {
                error = "data directory path is not a directory: " + dataDirectory.string();
                return false;
            }
            if (!fs::is_empty(dataDirectory, ec) || ec)
            {
                error = "refusing ready-DB restore because the data directory exists and is not empty: "
                    + dataDirectory.string();
                return false;
            }
            if (!fs::remove(dataDirectory, ec) || ec)
            {
                error = "the empty data directory could not be removed for atomic activation: "
                    + dataDirectory.string()
                    + ". Mount its parent and use a child data directory instead.";
                return false;
            }
        }
        else if (ec)
        {
            error = "could not inspect data directory " + dataDirectory.string() + ": " + ec.message();
            return false;
        }

#if defined(_WIN32)
        error = "automatic ready-DB restore is not packaged for Windows in this build";
        return false;
#else
        std::vector<fs::path> candidates;
        if (!executablePath.empty())
        {
            candidates.emplace_back(fs::absolute(executablePath, ec).parent_path() / READY_DB_HELPER);
            ec.clear();
        }
        candidates.emplace_back(fs::path("/usr/local/bin") / READY_DB_HELPER);
        candidates.emplace_back(fs::path("/usr/bin") / READY_DB_HELPER);

        fs::path helper;
        for (const auto &candidate : candidates)
        {
            if (executable(candidate))
            {
                helper = candidate;
                break;
            }
        }
        if (helper.empty())
        {
            error = "this build does not include the automatic ready-DB restore helper";
            return false;
        }

        const int exitCode = runHelper(helper, dataDirectory, error);
        if (exitCode != 0)
        {
            if (error.empty())
            {
                error = "ready-DB restore helper failed with exit code " + std::to_string(exitCode);
            }
            return false;
        }

        if (!fs::is_directory(databaseDirectory, ec) || ec)
        {
            error = "ready-DB restore reported success but did not create " + databaseDirectory.string();
            return false;
        }
        ec.clear();
        if (!fs::is_directory(floorStateDirectory, ec) || ec)
        {
            error = "ready-DB restore reported success but did not create " + floorStateDirectory.string();
            return false;
        }

        restored = true;
        return true;
#endif
    }
}
