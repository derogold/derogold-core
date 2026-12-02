#pragma once
// Linux private-import activation primitive. Caller must close/sync its database
// and finish full readback verification before invoking this function.
#include <cerrno>
#include <fcntl.h>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
namespace CryptoNote::Snapshot {
inline void activateVerifiedDirectory(const std::string& parent,
                                      const std::string& staging,
                                      const std::string& destination) {
    auto valid = [](const std::string& name) {
        return !name.empty() && name != "." && name != ".." &&
               name.find(char(47)) == std::string::npos && name.find(char(0)) == std::string::npos;
    };
    if (!valid(staging) || !valid(destination) || staging == destination)
        throw std::runtime_error("invalid activation names");
    int p = open(parent.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (p < 0) throw std::runtime_error("activation parent open failed");
    struct Guard { int fd; ~Guard() { close(fd); } } pg{p};
    int s = openat(p, staging.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (s < 0) throw std::runtime_error("staging directory open failed");
    Guard sg{s};
    if (fsync(s) != 0) throw std::runtime_error("staging fsync failed");
    // RENAME_NOREPLACE is mandatory: never replace an existing node database.
    if (syscall(SYS_renameat2, p, staging.c_str(), p, destination.c_str(), 1U) != 0)
        throw std::runtime_error("atomic activation refused");
    if (fsync(p) != 0)
        throw std::runtime_error("activation renamed but parent durability unconfirmed");
}
}
