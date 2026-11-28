#include <rocksdb/db.h>
#include <memory>
#include <cstdio>
#include <stdexcept>
std::string unhex(const char*s){std::string r;for(;*s;s+=2)r+=char(std::stoi(std::string(s,2),0,16));return r;}
void writele(uint64_t v,int n){for(int i=0;i<n;i++)if(putchar((v>>(8*i))&255)==EOF)throw std::runtime_error("write");}
int main(int argc,char**argv){try{
 if(argc!=4)throw std::runtime_error("usage: stream_raw_blocks DB START END_INCLUSIVE");
 auto start=std::stoull(argv[2]),end=std::stoull(argv[3]);if(start>end||end>2700000)throw std::runtime_error("height bounds");
 rocksdb::Options o;o.num_levels=20;o.max_open_files=128;std::unique_ptr<rocksdb::DB>d;
 auto st=rocksdb::DB::OpenForReadOnly(o,argv[1],&d);if(!st.ok())throw std::runtime_error(st.ToString());
 auto prefix=unhex("0111010101010201010401340c080566697273740a0434067365636f6e6406");
 rocksdb::ReadOptions ro;ro.fill_cache=false;
 for(uint64_t h=start;h<=end;h++){
  auto key=prefix;for(int i=0;i<4;i++)key+=char(h>>(8*i));std::string value;
  st=d->Get(ro,key,&value);if(!st.ok())throw std::runtime_error("height "+std::to_string(h)+": "+st.ToString());
  if(value.empty()||value.size()>256*1024*1024)throw std::runtime_error("raw envelope bounds");
  writele(h,4);writele(value.size(),8);if(fwrite(value.data(),1,value.size(),stdout)!=value.size())throw std::runtime_error("write envelope");
 }
 if(fflush(stdout))throw std::runtime_error("flush");
 fprintf(stderr,"PASS raw block stream start=%llu end=%llu\n",start,end);
}catch(const std::exception&e){fprintf(stderr,"FAIL %s\n",e.what());return 1;}return 0;}
