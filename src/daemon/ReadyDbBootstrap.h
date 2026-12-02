#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace Daemon
{
    bool prepareReadyFloorDatabase(
        const std::filesystem::path &dataDirectory,
        uint32_t syncFromHeight,
        const std::filesystem::path &executablePath,
        bool &restored,
        std::string &error);
}
