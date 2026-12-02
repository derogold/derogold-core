#pragma once
#include "snapshot/SnapshotCodec.h"
#include <zstd.h>
#include <filesystem>
#include <fstream>
namespace CryptoNote::Snapshot {
// Private immutable package reader. The package directory must not be writable
// by another process during verification/import. Bounds apply before allocation.
inline Bytes readVerifiedChunk(const std::filesystem::path& root,
                               const ChunkDescriptor& chunk,
                               uint64_t limit = 128ULL * 1024 * 1024) {
    auto fail = [](const char* s) { throw FormatError(s); };
    if (!chunk.compressedBytes || !chunk.uncompressedBytes ||
        chunk.compressedBytes > limit || chunk.uncompressedBytes > limit)
        fail("chunk allocation bounds");
    std::filesystem::path relative(chunk.path);
    if (relative.empty() || relative.is_absolute()) fail("chunk path");
    auto path = root;
    if (std::filesystem::is_symlink(std::filesystem::symlink_status(root)))
        fail("package symlink");
    for (const auto& component : relative) {
        if (component == ".." || component == "." || component.empty())
            fail("chunk path component");
        path /= component;
        if (std::filesystem::is_symlink(std::filesystem::symlink_status(path)))
            fail("chunk symlink");
    }
    if (!std::filesystem::is_regular_file(path) ||
        std::filesystem::file_size(path) != chunk.compressedBytes)
        fail("compressed chunk size/type");
    Bytes compressed(chunk.compressedBytes);
    std::ifstream input(path, std::ios::binary);
    if (!input.read(reinterpret_cast<char*>(compressed.data()), compressed.size()))
        fail("compressed chunk read");
    if (input.peek() != std::char_traits<char>::eof()) fail("compressed trailing bytes");
    if (hashToHex(sha256(compressed)) != hashToHex(chunk.compressedHash))
        fail("compressed chunk hash");
    Bytes logical(chunk.uncompressedBytes);
    auto size = ZSTD_decompress(logical.data(),logical.size(),compressed.data(),compressed.size());
    if (ZSTD_isError(size) || size != logical.size()) fail("decompressed chunk size");
    if (hashToHex(sha256(logical)) != hashToHex(chunk.logicalHash))
        fail("logical chunk hash");
    return logical;
}
}
