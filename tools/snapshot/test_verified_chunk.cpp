#include "snapshot/VerifiedChunk.h"
#include <iostream>
#include <unistd.h>
using namespace CryptoNote::Snapshot;
int main() {
 char temp[]="/tmp/dego-chunk-XXXXXX";
 if(!mkdtemp(temp)) return 1;
 std::filesystem::path root(temp);
 try {
  Bytes original(94,42), compressed(ZSTD_compressBound(original.size()));
  auto n=ZSTD_compress(compressed.data(),compressed.size(),original.data(),original.size(),3);
  if(ZSTD_isError(n)) return 2;
  compressed.resize(n);
  std::ofstream out(root/"chunk",std::ios::binary);
  out.write(reinterpret_cast<char*>(compressed.data()),compressed.size());out.close();
  ChunkDescriptor c; c.path="chunk"; c.compressedBytes=n;c.uncompressedBytes=original.size();
  c.compressedHash=sha256(compressed);c.logicalHash=sha256(original);
  if(readVerifiedChunk(root,c)!=original) return 3;
  auto reject=[&](ChunkDescriptor bad) {
   try { readVerifiedChunk(root,bad); } catch(const std::exception&) {return;}
   throw std::runtime_error("expected rejection");
  };
  auto bad=c;bad.path="../chunk";reject(bad);
  bad=c;bad.uncompressedBytes=1;reject(bad);
  bad=c;bad.compressedBytes++;reject(bad);
  bad=c;bad.logicalHash={};reject(bad);
  bad=c;bad.compressedHash={};reject(bad);
  bad=c;bad.uncompressedBytes=129ULL*1024*1024;reject(bad);
  std::filesystem::create_symlink(root/"chunk",root/"link");
  bad=c;bad.path="link";reject(bad);
  std::cout<<"PASS native chunk acceptance and seven rejection cases\n";
  std::filesystem::remove_all(root);
 } catch(...) {std::filesystem::remove_all(root);throw;}
}
