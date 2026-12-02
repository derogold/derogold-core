// Point-compare independently rebuilt DGOUT001 records with archived output rows.
// A bounded input proves that input only, never full-section completeness.
#include <rocksdb/db.h>
#include <fstream>
#include <memory>
#include <cstdio>
#include <stdexcept>
std::string hex(const char*s){std::string r;for(;*s;s+=2)r+=char(std::stoi(std::string(s,2),0,16));return r;}
int main(int argc,char**argv){try{
 if(argc!=3)throw std::runtime_error("usage: compare_rebuilt_outputs DB RECORDS");
 rocksdb::Options o;o.num_levels=20;o.max_open_files=128;std::unique_ptr<rocksdb::DB>d;
 auto st=rocksdb::DB::OpenForReadOnly(o,argv[1],&d);if(!st.ok())throw std::runtime_error(st.ToString());
 std::ifstream in(argv[2],std::ios::binary);if(!in)throw std::runtime_error("input open");
 auto p=hex("01110101010102010104016a");
 auto kp=p+hex("0c080566697273740a046a067365636f6e640c0805666972737405");
 rocksdb::ReadOptions ro;ro.fill_cache=false;char raw[94];uint64_t n=0;
 while(in.read(raw,94)){
  std::string r(raw,94);if(r.substr(0,8)!="DGOUT001")throw std::runtime_error("record magic");
  auto key=kp+r.substr(8,8)+hex("067365636f6e6406")+r.substr(16,4);
  auto expected=p+hex("0c100a7075626c69635f6b65790a80")+r.substr(20,32)+hex("107472616e73616374696f6e5f686173680a80")+r.substr(52,32)+hex("0b756e6c6f636b5f74696d6505")+r.substr(86,8)+hex("0c6f75747075745f696e64657807")+r.substr(84,2);
  std::string value;st=d->Get(ro,key,&value);
  if(!st.ok()||value!=expected)throw std::runtime_error("output mismatch at record "+std::to_string(n));
  ++n;
 }
 if(!in.eof()||in.gcount()!=0||!n)throw std::runtime_error("truncated/empty input");
 printf("PASS rebuilt_records=%llu exact_archive_value_matches=%llu mismatches=0\n",(unsigned long long)n,(unsigned long long)n);
}catch(const std::exception&e){fprintf(stderr,"FAIL %s\n",e.what());return 1;}return 0;}
