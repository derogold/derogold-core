// Private exporter helper: canonical sorted transaction hashes through H.
// Input consists of 32-byte transaction hash + uint32 little-endian height.
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
int main(int argc,char**argv){
 try {
  if(argc!=3)throw std::runtime_error("usage: build_cutoff_index INPUT OUTPUT (exclusive create)");
  FILE* in=fopen(argv[1],"rb"); if(!in)throw std::runtime_error("open input");
  std::vector<std::array<unsigned char,32>> hashes;
  unsigned char row[36]; size_t n;
  while((n=fread(row,1,36,in))){
   if(n!=36)throw std::runtime_error("truncated height record");
   uint32_t h=uint32_t(row[32])|(uint32_t(row[33])<<8)|(uint32_t(row[34])<<16)|(uint32_t(row[35])<<24);
   if(h>2700000)throw std::runtime_error("post-floor transaction in cutoff input");
   std::array<unsigned char,32> hash;std::copy(row,row+32,hash.begin());hashes.push_back(hash);
  }
  if(ferror(in)||hashes.empty())throw std::runtime_error("empty or unreadable input");
  fclose(in);
  std::sort(hashes.begin(),hashes.end());
  if(std::adjacent_find(hashes.begin(),hashes.end())!=hashes.end())throw std::runtime_error("duplicate transaction hash");
  int fd=open(argv[2],O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)throw std::runtime_error("output exists or cannot create");
  FILE*out=fdopen(fd,"wb");if(!out)throw std::runtime_error("output stream");
  if(fwrite(hashes.data(),32,hashes.size(),out)!=hashes.size()||fflush(out)||fsync(fd))throw std::runtime_error("output write");
  if(fclose(out))throw std::runtime_error("output close");
  fprintf(stderr,"PASS cutoff=2700000 hashes=%zu bytes=%zu order=unsigned-byte-lexicographic\n",hashes.size(),hashes.size()*32);
 }catch(const std::exception&e){fprintf(stderr,"FAIL %s\n",e.what());return 1;}
}
