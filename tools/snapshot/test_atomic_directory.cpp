#include "snapshot/AtomicDirectory.h"
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs = std::filesystem;
int main() {
    char path[] = "/tmp/dego-activation-XXXXXX";
    if (!mkdtemp(path)) return 1;
    fs::path p(path);
    auto reject = [&](const std::string& a, const std::string& b) {
        try { CryptoNote::Snapshot::activateVerifiedDirectory(path,a,b); }
        catch (const std::runtime_error&) { return; }
        throw std::runtime_error("expected rejection");
    };
    try {
        fs::create_directory(p/"stage");
        std::ofstream(p/"stage"/"proof") << "verified fixture";
        fs::create_directory(p/"existing");
        reject("stage","existing");
        if (!fs::exists(p/"stage"/"proof")) return 2;
        reject("stage","../escape"); reject("stage","stage");
        fs::create_directory_symlink(p/"stage",p/"link");
        reject("link","active");
        CryptoNote::Snapshot::activateVerifiedDirectory(path,"stage","active");
        if (fs::exists(p/"stage") || !fs::exists(p/"active"/"proof")) return 3;
        reject("missing","another");
        std::cout << "PASS atomic activation and overwrite/path/symlink rejection\n";
        fs::remove_all(p);
    } catch (...) { fs::remove_all(p); throw; }
}
