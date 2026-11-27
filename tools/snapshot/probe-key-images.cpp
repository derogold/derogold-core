// Research extractor for the legacy October archive; output is an unapproved section.
#include <rocksdb/db.h>
#include <cstdio>
#include <string>
#include <memory>
#include <stdexcept>
std::string unhex(std::string h){std::string r;for(size_t i=0;i<h.size();i+=2)r+=char(std::stoi(h.substr(i,2),nullptr,16));return r;}
int main(int n,char**v){
 if(n!=2)return 2;
 rocksdb::Options o;o.num_levels=20;o.max_open_files=256;std::unique_ptr<rocksdb::DB>d;
 auto status=rocksdb::DB::OpenForReadOnly(o,v[1],&d);if(!status.ok()){fprintf(stderr,"%s\n",status.ToString().c_str());return 2;}
 auto family=unhex("011101010101020101040137"),key=family+unhex("0c080566697273740a0437067365636f6e640a80"),value=family+unhex("06");
 rocksdb::ReadOptions ro;ro.fill_cache=false;std::unique_ptr<rocksdb::Iterator>it(d->NewIterator(ro));uint64_t count=0,excluded=0;
 for(it->Seek(family);it->Valid()&&it->key().starts_with(family);it->Next()){
 auto k=it->key(),s=it->value();if(!k.starts_with(key)||k.size()!=key.size()+32||!s.starts_with(value)||s.size()!=value.size()+4)throw std::runtime_error("unknown legacy record");
 auto h=(const unsigned char*)s.data()+value.size();uint32_t height=h[0]|uint32_t(h[1])<<8|uint32_t(h[2])<<16|uint32_t(h[3])<<24;
 if(height>2700000){++excluded;continue;}
 if(fwrite("DGKI0001",1,8,stdout)!=8||fwrite(k.data()+key.size(),1,32,stdout)!=32||fwrite(h,1,4,stdout)!=4)return 3;
 ++count;
 }
 if(!it->status().ok()||!count||fflush(stdout))return 4;
 fprintf(stderr,"included=%llu excluded=%llu\n",(unsigned long long)count,(unsigned long long)excluded);
}
