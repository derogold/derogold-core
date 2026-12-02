#include "snapshot/SnapshotCodec.h"
#include "snapshot/VerifiedChunk.h"
#include <cryptopp/sha.h>
#include <fstream>
#include <iostream>
#include <array>
using namespace CryptoNote::Snapshot;
int main(int argc, char**argv) { try {
 if(argc!=5 && argc!=2) throw std::runtime_error("usage: manifest outputs key-images consensus");
 std::ifstream m(argv[1],std::ios::binary);
 if(!m) throw std::runtime_error("manifest open");
 Bytes b; char c;
 while(m.get(c)) { b.push_back(c); if(b.size()>1024*1024) throw std::runtime_error("manifest size"); }
 if(!m.eof()) throw std::runtime_error("manifest read");
 auto manifest=parseManifest(b); auto prefix=logicalStatePrefix(manifest);
 CryptoPP::SHA256 hash; hash.Update(prefix.data(),prefix.size());
 std::array<unsigned char,1024*1024> buffer;
 if(argc==2) {
  for(const auto& chunk:manifest.chunks) {
   auto data=readVerifiedChunk(std::filesystem::path(argv[1]).parent_path(),chunk);
   hash.Update(data.data(),data.size());
  }
 }
 for(int i=2;i<argc;i++) {
  std::ifstream f(argv[i],std::ios::binary);
  if(!f) throw std::runtime_error("section open");
  uint64_t size=0;
  while(f) { f.read(reinterpret_cast<char*>(buffer.data()),buffer.size()); auto n=f.gcount(); hash.Update(buffer.data(),n); size+=n; }
  if(!f.eof()) throw std::runtime_error("section read");
  if((i==2 && size!=manifest.outputCount*94) || (i==3 && size!=manifest.keyImageCount*44))
   throw std::runtime_error("section size");
 }
 Crypto::Hash root{}; hash.Final(reinterpret_cast<unsigned char*>(&root));
 if(hashToHex(root)!=hashToHex(manifest.logicalStateRoot)) throw std::runtime_error("root mismatch");
 std::cout<<"PASS native streamed logical root "<<hashToHex(root)<<" (identity only; not record validation)\n";
} catch(const std::exception&e) {std::cerr<<e.what()<<"\n";return 1;} }
