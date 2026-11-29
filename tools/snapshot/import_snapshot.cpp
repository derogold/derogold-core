#include "cryptonotecore/SnapshotImporter.h"
#include "cryptonotecore/RocksDBWrapper.h"
#include "snapshot/AtomicDirectory.h"
#include "logging/ConsoleLogger.h"
#include <filesystem>
#include <iostream>
#include <memory>
#include <sys/stat.h>
#include <unistd.h>
using namespace CryptoNote;
int main(int argc,char**argv) { try {
 if(argc!=5) throw std::runtime_error("usage: import_snapshot PACKAGE PARENT STAGING_NAME DESTINATION_NAME");
 std::filesystem::path package=argv[1],parent=argv[2];std::string staging=argv[3],dest=argv[4];
 struct stat st{};if(lstat(parent.c_str(),&st)||!S_ISDIR(st.st_mode)||S_ISLNK(st.st_mode)||st.st_uid!=geteuid()||(st.st_mode&0022))throw std::runtime_error("parent must be owned by importer and not group/other writable");
 auto stagingPath=parent/staging;if(std::filesystem::exists(stagingPath)||std::filesystem::exists(parent/dest))throw std::runtime_error("staging or destination already exists");
 if(!std::filesystem::create_directory(stagingPath)||chmod(stagingPath.c_str(),0700))throw std::runtime_error("create private staging directory");
 auto logger=std::make_shared<Logging::ConsoleLogger>(Logging::INFO);
 DataBaseConfig config(stagingPath.string(),8,1024,256,512,256,true,false);
 RocksDBWrapper db(logger,config);db.init();
 auto imported=Snapshot::importPackageToFreshDatabase(package,db,100000);
 auto verified=Snapshot::verifyImportedPackageReadback(package,db,10000);
 if(imported.outputs!=verified.outputs||imported.keyImages!=verified.keyImages||imported.consensusRecords!=verified.consensusRecords)throw std::runtime_error("readback/import count mismatch");
 db.shutdown();
 Snapshot::activateVerifiedDirectory(parent.string(),staging,dest);
 std::cout<<"PASS activated snapshot database outputs="<<imported.outputs<<" key_images="<<imported.keyImages<<" consensus="<<imported.consensusRecords<<" write_batches="<<imported.writeBatches<<" read_batches="<<verified.writeBatches<<"\n";
 return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
