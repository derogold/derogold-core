#include "cryptonotecore/RocksDBWrapper.h"
#include "cryptonotecore/IBlockchainCache.h"
#include "cryptonotecore/DatabaseBlockchainCacheFactory.h"
#include "cryptonotecore/Currency.h"
#include "logging/ConsoleLogger.h"
#include "common/StringTools.h"
#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
using namespace CryptoNote;
static uint64_t u64(const unsigned char*p){uint64_t v=0;for(int i=7;i>=0;--i)v=(v<<8)|p[i];return v;}
static uint32_t u32(const unsigned char*p){uint32_t v=0;for(int i=3;i>=0;--i)v=(v<<8)|p[i];return v;}
int main(int argc,char**argv){auto logger=std::make_shared<Logging::ConsoleLogger>(Logging::FATAL);DataBaseConfig cfg(argc>1?argv[1]:"/data-ssd1/private-floor-research-2700000/compact-node-parent/node",2,128,16,32,32,true,false);RocksDBWrapper db(logger,cfg);db.init();DatabaseBlockchainCacheFactory factory(db,logger);auto cache=factory.createRootBlockchainCache(CurrencyBuilder(logger).currency());unsigned char row[94],kirow[44];int of=open("/data-nvme2/private-floor-research-2700000/native-full-v1/outputs-corrected-v1.sorted.bin",O_RDONLY),kf=open("/data-nvme2/private-floor-research-2700000/package-v1-work/key-images.bin",O_RDONLY);if(pread(of,row,94,0)!=94||pread(kf,kirow,44,0)!=44)return 2;std::vector<uint32_t> indexes{u32(row+16)};std::vector<Crypto::PublicKey> keys;if(cache->extractKeyOutputKeys(u64(row+8),{indexes.data(),indexes.size()},keys)!=ExtractOutputKeysResult::SUCCESS||keys.size()!=1||memcmp(&keys[0],row+20,32))return 3;auto randomOuts=cache->getRandomOutsByAmount(u64(row+8),1,cache->getTopBlockIndex());if(randomOuts.size()!=1)return 6;std::vector<Crypto::PublicKey> randomKeys;if(cache->extractKeyOutputKeys(u64(row+8),{randomOuts.data(),randomOuts.size()},randomKeys)!=ExtractOutputKeysResult::SUCCESS||randomKeys.size()!=1)return 7;Crypto::KeyImage image{};memcpy(&image,kirow+8,32);if(!cache->checkIfSpent(image))return 4;image.data[0]^=0x80;if(cache->checkIfSpent(image))return 5;std::cout<<cache->getTopBlockIndex()<<" "<<Common::podToHex(cache->getTopBlockHash())<<" "<<cache->getPruneFloor()<<" "<<cache->getDifficultyForNextBlock();auto sizes=cache->getLastBlocksSizes(100);std::cout<<" "<<sizes.size()<<" "<<sizes.front()<<" "<<sizes.back()<<"\n";db.shutdown();}
