#pragma once
#include "snapshot/SnapshotCodec.h"
#include "cryptonotecore/DBUtils.h"
#include "cryptonotecore/DatabaseCacheData.h"

namespace CryptoNote::Snapshot {
// Core DB serialization, not a parallel home-grown database format.
// These rows alone are NOT a ready node: counters, consensus context, floor
// metadata and atomic validated activation belong to the importer.
inline std::pair<std::string,std::string> outputDatabaseRow(const OutputRecord& r) {
    KeyOutputInfo info{};
    info.publicKey=r.publicKey;
    info.transactionHash=r.transactionHash;
    info.unlockTime=r.unlockTime;
    info.outputIndex=r.transactionOutputIndex;
    return DB::serialize(DB::KEY_OUTPUT_KEY_PREFIX,
                         std::make_pair(r.amount,r.globalIndex),info);
}
inline std::pair<std::string,std::string> keyImageDatabaseRow(const KeyImageRecord& r) {
    return DB::serialize(DB::KEY_IMAGE_TO_BLOCK_INDEX_PREFIX,r.keyImage,r.spendingBlockHeight);
}
inline OutputRecord decodeOutputDatabaseValue(uint64_t amount, uint32_t index,
                                               const std::string& value) {
    KeyOutputInfo info{};
    DB::deserialize(value,info,DB::KEY_OUTPUT_KEY_PREFIX);
    OutputRecord r{};
    r.amount=amount;r.globalIndex=index;r.publicKey=info.publicKey;
    r.transactionHash=info.transactionHash;r.unlockTime=info.unlockTime;
    r.transactionOutputIndex=info.outputIndex;
    // Reject noncanonical DB values rather than accepting trailing/extra fields.
    if(outputDatabaseRow(r).second!=value) throw FormatError("noncanonical output DB value");
    return r;
}
inline KeyImageRecord decodeKeyImageDatabaseValue(const Crypto::KeyImage& image,
                                                  const std::string& value) {
    KeyImageRecord r{};r.keyImage=image;
    DB::deserialize(value,r.spendingBlockHeight,DB::KEY_IMAGE_TO_BLOCK_INDEX_PREFIX);
    if(keyImageDatabaseRow(r).second!=value) throw FormatError("noncanonical key-image DB value");
    return r;
}
}
