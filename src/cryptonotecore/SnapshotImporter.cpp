#include "cryptonotecore/SnapshotImporter.h"
#include "snapshot/DatabaseRecords.h"
#include "snapshot/VerifiedChunk.h"
#include "cryptonotecore/BlockchainWriteBatch.h"
#include "cryptonotecore/DBUtils.h"
#include <cryptopp/sha.h>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <limits>
#include <memory>
#include <set>

namespace CryptoNote::Snapshot {
namespace {
constexpr size_t OUTPUT_BYTES=94, KEY_IMAGE_BYTES=44;
const std::string DB_VERSION_KEY="db_scheme_version";
const std::string SYNC_FLOOR_KEY="sync_floor_height";
const std::string SNAPSHOT_ROOT_KEY="snapshot_logical_root";

struct RawBatch final : IWriteBatch {
 std::vector<std::pair<std::string,std::string>> rows;
 std::vector<std::pair<std::string,std::string>> extractRawDataToInsert() override { return std::move(rows); }
 std::vector<std::string> extractRawKeysToRemove() override { return {}; }
};
struct RawReadBatch final : IReadBatch {
 std::vector<std::string> keys,values; std::vector<bool> states;
 std::vector<std::string> getRawKeys() const override { return keys; }
 void submitRawResult(const std::vector<std::string>& v,const std::vector<bool>& s) override { values=v;states=s; }
};
void write(IDataBase& db, RawBatch& b, ImportStats& stats) {
 if(b.rows.empty()) return;
 if(auto ec=db.write(b)) throw FormatError("snapshot database write: "+ec.message());
 ++stats.writeBatches;
}
Bytes readFile(const std::filesystem::path& p,uint64_t limit) {
 if(std::filesystem::is_symlink(std::filesystem::symlink_status(p)) ||
    !std::filesystem::is_regular_file(p)) throw FormatError("manifest path/type");
 auto n=std::filesystem::file_size(p); if(n>limit) throw FormatError("manifest size");
 Bytes b(n); std::ifstream f(p,std::ios::binary);
 if(n && !f.read(reinterpret_cast<char*>(b.data()),n)) throw FormatError("manifest read");
 if(f.peek()!=std::char_traits<char>::eof()) throw FormatError("manifest trailing read");
 return b;
}
void appendBatch(RawBatch& out, BlockchainWriteBatch& in) {
 auto rows=in.extractRawDataToInsert();
 out.rows.insert(out.rows.end(),std::make_move_iterator(rows.begin()),std::make_move_iterator(rows.end()));
}
Crypto::Hash syntheticHash(uint32_t height) {
 Crypto::Hash h{}; h.data[28]=uint8_t(height>>24); h.data[29]=uint8_t(height>>16);
 h.data[30]=uint8_t(height>>8); h.data[31]=uint8_t(height); return h;
}
}

ImportStats importPackageToFreshDatabase(const std::filesystem::path& root,IDataBase& db,size_t maxRows) {
 if(maxRows<1000 || maxRows>1000000) throw FormatError("import batch row bound");
 if(std::filesystem::is_symlink(std::filesystem::symlink_status(root)) ||
    !std::filesystem::is_directory(root)) throw FormatError("package directory/type");
 auto manifestBytes=readFile(root/"manifest.bin",Limits{}.maxManifestBytes);
 auto manifest=parseManifest(manifestBytes);
 if(manifest.formatVersion!=1 || manifest.minReaderVersion>1) throw FormatError("snapshot reader version");
 if(manifest.network!="mainnet" || manifest.anchorHeight==0) throw FormatError("snapshot network/anchor");
 // The importer is never an in-place repair tool. Refuse any database that
 // already carries core or snapshot identity metadata.
 { RawReadBatch fresh; fresh.keys={DB_VERSION_KEY,SYNC_FLOOR_KEY,SNAPSHOT_ROOT_KEY};
   if(auto ec=db.read(fresh)) throw FormatError("fresh database probe: "+ec.message());
   if(fresh.states.size()!=fresh.keys.size()) throw FormatError("fresh database probe size");
   if(std::any_of(fresh.states.begin(),fresh.states.end(),[](bool present){return present;}))
    throw FormatError("snapshot import requires fresh database"); }

 ImportStats stats; RawBatch batch; batch.rows.reserve(maxRows+16);
 auto flush=[&]{ write(db,batch,stats); batch=RawBatch{}; batch.rows.reserve(maxRows+16); };
 CryptoPP::SHA256 logical; auto prefix=logicalStatePrefix(manifest); logical.Update(prefix.data(),prefix.size());
 std::set<uint64_t> amounts; bool haveOutput=false; uint64_t lastAmount=0; uint32_t lastIndex=0;
 bool haveImage=false; Crypto::KeyImage lastImage{}; ConsensusWindowRecord consensus; bool haveConsensus=false;

 for(const auto& chunk:manifest.chunks) {
  auto bytes=readVerifiedChunk(root,chunk); logical.Update(bytes.data(),bytes.size());
  if(chunk.type==ChunkType::OutputRecords) {
   if(bytes.size()%OUTPUT_BYTES) throw FormatError("output chunk framing");
   for(size_t off=0;off<bytes.size();off+=OUTPUT_BYTES) {
    Bytes one(bytes.begin()+off,bytes.begin()+off+OUTPUT_BYTES); auto r=parseOutputRecord(one);
    if(haveOutput) {
     if(r.amount<lastAmount || (r.amount==lastAmount && r.globalIndex<=lastIndex)) throw FormatError("output global order");
     if(r.amount==lastAmount && r.globalIndex!=lastIndex+1) throw FormatError("output index gap");
     if(r.amount!=lastAmount) {
      if(lastIndex==std::numeric_limits<uint32_t>::max()) throw FormatError("output count overflow");
      batch.rows.push_back(DB::serialize(DB::KEY_OUTPUT_AMOUNT_PREFIX,lastAmount,lastIndex+1));
      amounts.insert(lastAmount);
      if(batch.rows.size()>=maxRows) flush();
      if(r.globalIndex!=0) throw FormatError("first output index for amount");
     }
    } else if(r.globalIndex!=0) throw FormatError("first output index");
    batch.rows.push_back(outputDatabaseRow(r)); ++stats.outputs;
    haveOutput=true; lastAmount=r.amount; lastIndex=r.globalIndex;
    if(batch.rows.size()>=maxRows) flush();
   }
  } else if(chunk.type==ChunkType::KeyImageRecords) {
   if(bytes.size()%KEY_IMAGE_BYTES) throw FormatError("key-image chunk framing");
   for(size_t off=0;off<bytes.size();off+=KEY_IMAGE_BYTES) {
    Bytes one(bytes.begin()+off,bytes.begin()+off+KEY_IMAGE_BYTES); auto r=parseKeyImageRecord(one);
    if(r.spendingBlockHeight>manifest.anchorHeight) throw FormatError("key image above anchor");
    if(haveImage && std::memcmp(&lastImage,&r.keyImage,sizeof(r.keyImage))>=0) throw FormatError("key-image global order");
    batch.rows.push_back(keyImageDatabaseRow(r)); ++stats.keyImages; haveImage=true; lastImage=r.keyImage;
    if(batch.rows.size()>=maxRows) flush();
   }
  } else {
   if(haveConsensus) throw FormatError("multiple consensus records");
   consensus=parseConsensusWindowRecord(bytes); haveConsensus=true; ++stats.consensusRecords;
  }
 }
 if(haveOutput) {
  if(lastIndex==std::numeric_limits<uint32_t>::max()) throw FormatError("output count overflow");
  batch.rows.push_back(DB::serialize(DB::KEY_OUTPUT_AMOUNT_PREFIX,lastAmount,lastIndex+1)); amounts.insert(lastAmount);
 }
 flush();
 if(stats.outputs!=manifest.outputCount || stats.keyImages!=manifest.keyImageCount ||
    stats.consensusRecords!=manifest.consensusRecordCount || !haveConsensus)
  throw FormatError("snapshot record counts");
 Crypto::Hash rootHash{}; logical.Final(reinterpret_cast<unsigned char*>(&rootHash));
 if(hashToHex(rootHash)!=hashToHex(manifest.logicalStateRoot)) throw FormatError("snapshot logical root");
 if(consensus.anchorHeight!=manifest.anchorHeight || consensus.timestamps.size()!=61 ||
    consensus.cumulativeDifficulties.size()!=61 || consensus.blockSizes.size()<61 ||
    consensus.timestamps.back()!=manifest.anchorTimestamp ||
    consensus.cumulativeDifficulties.back()!=manifest.cumulativeDifficulty)
  throw FormatError("consensus/manifest mismatch");

 // Write amount enumeration and exact counters only after all output rows passed.
 BlockchainWriteBatch amountBatch; amountBatch.insertKeyOutputAmounts(amounts,static_cast<uint32_t>(amounts.size()));
 appendBatch(batch,amountBatch); flush();

 // Seed 100 rows for the reward median and make the final 61 rows the exact
 // retarget window. The package intentionally carries no pre-window work data;
 // those first 39 timestamps/work values are deterministic placeholders and are
 // never part of the H+1 difficulty calculation.
 if(consensus.blockSizes.size()!=100) throw FormatError("reward window size");
 const size_t difficultyOffset=100-61;
 const uint64_t earlyStep=consensus.cumulativeDifficulties[1]-consensus.cumulativeDifficulties[0];
 if(manifest.anchorHeight<99 || consensus.timestamps[0]<difficultyOffset*120 ||
    consensus.cumulativeDifficulties[0]<difficultyOffset*earlyStep) throw FormatError("consensus window underflow");
 for(size_t i=0;i<100;++i) {
  uint32_t height=manifest.anchorHeight-99+static_cast<uint32_t>(i);
  CachedBlockInfo info{}; info.blockHash=(i==99)?manifest.anchorHash:((i==98)?manifest.anchorPreviousHash:syntheticHash(height));
  if(i<difficultyOffset) {
   const uint64_t steps=difficultyOffset-i;
   info.timestamp=consensus.timestamps[0]-steps*120;
   info.cumulativeDifficulty=consensus.cumulativeDifficulties[0]-steps*earlyStep;
  } else {
   const size_t j=i-difficultyOffset;
   info.timestamp=consensus.timestamps[j]; info.cumulativeDifficulty=consensus.cumulativeDifficulties[j];
  }
  info.alreadyGeneratedCoins=manifest.alreadyGeneratedCoins;
  info.alreadyGeneratedTransactions=manifest.alreadyGeneratedTransactions;
  info.blockSize=static_cast<uint32_t>(consensus.blockSizes[i]);
  BlockchainWriteBatch b; b.insertCachedBlock(info,height,{}); appendBatch(batch,b);
 }
 { BlockchainWriteBatch b; b.insertRawBlock(manifest.anchorHeight,RawBlock{});
   b.insertTransactionCount(manifest.alreadyGeneratedTransactions); b.setPruneFloor(manifest.anchorHeight);
   appendBatch(batch,b); }
 batch.rows.emplace_back(DB_VERSION_KEY,"2");
 batch.rows.emplace_back(SYNC_FLOOR_KEY,std::to_string(manifest.anchorHeight));
 batch.rows.emplace_back(SNAPSHOT_ROOT_KEY,hashToHex(rootHash));
 flush();
 return stats;
}
ImportStats verifyImportedPackageReadback(const std::filesystem::path& root,IDataBase& db,size_t maxRows) {
 if(maxRows<1 || maxRows>100000) throw FormatError("readback batch row bound");
 auto manifestBytes=readFile(root/"manifest.bin",Limits{}.maxManifestBytes); auto manifest=parseManifest(manifestBytes);
 ImportStats stats; std::vector<std::pair<std::string,std::string>> expected; expected.reserve(maxRows);
 auto verify=[&]{
  if(expected.empty()) return;
  RawReadBatch read; read.keys.reserve(expected.size());
  for(const auto& row:expected) read.keys.push_back(row.first);
  if(auto ec=db.read(read)) throw FormatError("snapshot database readback: "+ec.message());
  if(read.states.size()!=expected.size() || read.values.size()!=expected.size()) throw FormatError("snapshot readback result size");
  for(size_t i=0;i<expected.size();++i) if(!read.states[i] || read.values[i]!=expected[i].second) throw FormatError("snapshot readback row mismatch");
  expected.clear(); ++stats.writeBatches;
 };
 for(const auto& chunk:manifest.chunks) {
  auto bytes=readVerifiedChunk(root,chunk);
  if(chunk.type==ChunkType::OutputRecords) {
   if(bytes.size()%OUTPUT_BYTES) throw FormatError("output readback framing");
   for(size_t off=0;off<bytes.size();off+=OUTPUT_BYTES) { Bytes one(bytes.begin()+off,bytes.begin()+off+OUTPUT_BYTES); expected.push_back(outputDatabaseRow(parseOutputRecord(one))); ++stats.outputs; if(expected.size()>=maxRows)verify(); }
  } else if(chunk.type==ChunkType::KeyImageRecords) {
   if(bytes.size()%KEY_IMAGE_BYTES) throw FormatError("key-image readback framing");
   for(size_t off=0;off<bytes.size();off+=KEY_IMAGE_BYTES) { Bytes one(bytes.begin()+off,bytes.begin()+off+KEY_IMAGE_BYTES); expected.push_back(keyImageDatabaseRow(parseKeyImageRecord(one))); ++stats.keyImages; if(expected.size()>=maxRows)verify(); }
  } else { ++stats.consensusRecords; }
 }
 verify();
 if(stats.outputs!=manifest.outputCount || stats.keyImages!=manifest.keyImageCount || stats.consensusRecords!=manifest.consensusRecordCount) throw FormatError("snapshot readback counts");
 expected={{DB_VERSION_KEY,"2"},{SYNC_FLOOR_KEY,std::to_string(manifest.anchorHeight)},{SNAPSHOT_ROOT_KEY,hashToHex(manifest.logicalStateRoot)}}; verify();
 return stats;
}

}
