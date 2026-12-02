#include "cryptonotecore/SnapshotImporter.h"
#include "cryptonotecore/DBUtils.h"
#include <map>
#include <iostream>
using namespace CryptoNote;
struct MemDb: IDataBase {
 std::map<std::string,std::string> rows; DataBaseConfig cfg{"/tmp/no",1,10,1,1,1,false,false};
 void init()override{} void shutdown()override{} void destroy()override{} void recreate()override{} void optimize()override{} bool cancelOptimize()override{return false;}
 std::error_code write(IWriteBatch&b)override{for(auto&x:b.extractRawDataToInsert())rows[x.first]=x.second;for(auto&x:b.extractRawKeysToRemove())rows.erase(x);return{};}
 std::error_code read(IReadBatch& b)override{auto k=b.getRawKeys();std::vector<std::string>v(k.size());std::vector<bool>st;for(size_t i=0;i<k.size();++i){auto it=rows.find(k[i]);st.push_back(it!=rows.end());if(it!=rows.end())v[i]=it->second;}b.submitRawResult(v,st);return{};} std::error_code readThreadSafe(IReadBatch&)override{return std::make_error_code(std::errc::not_supported);}
 const DataBaseConfig&getConfig()const override{return cfg;}
};
int main(){
 MemDb db; auto s=Snapshot::importPackageToFreshDatabase("/tmp/floor-import-fixture",db,1000);
 if(s.outputs!=1||s.keyImages!=1||s.consensusRecords!=1) return 1;
 if(db.rows.at("db_scheme_version")!="2"||db.rows.at("sync_floor_height")!="2700000"||db.rows.at("snapshot_logical_root")!="76b6bc350d03f5297a1d6fc4b530a10cf1f6104eb811b2998cc3cb22e0a3996e")return 2;
 if(db.rows.count(DB::serializeKey(DB::KEY_OUTPUT_AMOUNT_PREFIX,uint64_t(0)))!=1)return 3; auto r=Snapshot::verifyImportedPackageReadback("/tmp/floor-import-fixture",db,1);if(r.outputs!=1||r.keyImages!=1)return 4;
 bool refused=false;try{Snapshot::importPackageToFreshDatabase("/tmp/floor-import-fixture",db,1000);}catch(const Snapshot::FormatError&e){refused=std::string(e.what())=="snapshot import requires fresh database";}if(!refused)return 5;
 auto outputKey=DB::serializeKey(DB::KEY_OUTPUT_KEY_PREFIX,std::make_pair(uint64_t(0),uint32_t(0)));auto saved=db.rows.at(outputKey);db.rows.erase(outputKey);bool missing=false;try{Snapshot::verifyImportedPackageReadback("/tmp/floor-import-fixture",db,1);}catch(const Snapshot::FormatError&e){missing=std::string(e.what())=="snapshot readback row mismatch";}if(!missing)return 6;db.rows[outputKey]=saved;
 std::cout<<"PASS staged importer synthetic package rows/metadata/root\n";
}
