#pragma once
#include "IDataBase.h"
#include "snapshot/SnapshotCodec.h"
#include <cstddef>
#include <cstdint>
#include <filesystem>
namespace CryptoNote::Snapshot {
struct ImportStats { uint64_t outputs=0,keyImages=0,consensusRecords=0,writeBatches=0; };
// Imports into an already-open, fresh staging database. It never activates a
// directory. Metadata making the DB bootable is written only after every chunk,
// record, count and logical-state root has been verified.
ImportStats importPackageToFreshDatabase(const std::filesystem::path& packageRoot,
                                         IDataBase& database,
                                         size_t maxRowsPerBatch=100000);
// Full exact readback of every imported output/key-image row and binding metadata.
ImportStats verifyImportedPackageReadback(const std::filesystem::path& packageRoot,
                                          IDataBase& database,
                                          size_t maxRowsPerBatch=10000);
}
