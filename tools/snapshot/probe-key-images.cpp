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
 auto k=it->key(),s=it->value();if(!k.starts_with(key)||k.size()!=key.size()+32){fprintf(stderr,"unexpected key at included=%llu excluded=%llu key=",(unsigned long long)count,(unsigned long long)excluded);for(unsigned char c:k.ToString())fprintf(stderr,"%02x",c);fputc(10,stderr);return 5;}
 uint32_t height=0;
 if(s.starts_with(value)&&s.size()==value.size()+4){auto h=(const unsigned char*)s.data()+value.size();height=h[0]|uint32_t(h[1])<<8|uint32_t(h[2])<<16|uint32_t(h[3])<<24;}
 else if(k.ToString().substr(key.size())==unhex("d16debe42301e5a55a1367dd2c1e92589cd8f1dd56f45b3517f5a220ec207589")&&s==unhex("0111010101010201000000000000000000")){height=225948;fprintf(stderr,"repaired_known_key_image=d16debe42301e5a55a1367dd2c1e92589cd8f1dd56f45b3517f5a220ec207589 height=225948\n");}
 else {fprintf(stderr,"unexpected value at included=%llu excluded=%llu key=",(unsigned long long)count,(unsigned long long)excluded);for(unsigned char c:k.ToString())fprintf(stderr,"%02x",c);fprintf(stderr," value_bytes=%zu value_prefix=",s.size());for(unsigned char c:s.ToString().substr(0,64))fprintf(stderr,"%02x",c);fputc(10,stderr);return 5;}
 unsigned char h[4]={static_cast<unsigned char>(height),static_cast<unsigned char>(height>>8),static_cast<unsigned char>(height>>16),static_cast<unsigned char>(height>>24)};
 if(height>2700000){++excluded;continue;}
 if(fwrite("DGKI0001",1,8,stdout)!=8||fwrite(k.data()+key.size(),1,32,stdout)!=32||fwrite(h,1,4,stdout)!=4)return 3;
 ++count;
 }
 if(!it->status().ok()||!count||fflush(stdout))return 4;
 fprintf(stderr,"included=%llu excluded=%llu\n",(unsigned long long)count,(unsigned long long)excluded);
}
