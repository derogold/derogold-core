// Read-only archive selection. Output is DGOUT001 records, NOT yet canonically sorted.
#include <rocksdb/db.h>
#include <algorithm>
#include <array>
#include <memory>
#include <vector>
#include <fstream>
#include <cstdio>
#include <stdexcept>
#include <fcntl.h>
#include <unistd.h>
std::string hex(const char*s){std::string r;for(;*s;s+=2)r+=char(std::stoi(std::string(s,2),0,16));return r;}
void require(bool b,const char*s){if(!b)throw std::runtime_error(s);}
int main(int argc,char**argv){try{
 require(argc==5,"usage: exporter DB HASH_INDEX NEW_OUTPUT MAX_ROWS (0=all)");
 auto limit=std::stoull(argv[4]);
 std::ifstream input(argv[2],std::ios::binary);require(bool(input),"hash index open");
 std::vector<std::array<unsigned char,32>> hashes;std::array<unsigned char,32> hash;
 while(input.read((char*)hash.data(),32))hashes.push_back(hash);
 require(input.eof()&&input.gcount()==0&&!hashes.empty(),"hash index truncated/empty");
 require(std::is_sorted(hashes.begin(),hashes.end())&&std::adjacent_find(hashes.begin(),hashes.end())==hashes.end(),"hash index ordering");
 rocksdb::Options o;o.num_levels=20;o.max_open_files=128;std::unique_ptr<rocksdb::DB>db;
 auto status=rocksdb::DB::OpenForReadOnly(o,argv[1],&db);require(status.ok(),status.ToString().c_str());
 int fd=open(argv[3],O_WRONLY|O_CREAT|O_EXCL,0600);require(fd>=0,"output exists/open failed");FILE*out=fdopen(fd,"wb");require(out,"fdopen");
 auto prefix=hex("01110101010102010104016a");
 auto kp=prefix+hex("0c080566697273740a046a067365636f6e640c0805666972737405");
 auto km=hex("067365636f6e6406");
 std::vector<std::string> markers={prefix+hex("0c100a7075626c69635f6b65790a80"),hex("107472616e73616374696f6e5f686173680a80"),hex("0b756e6c6f636b5f74696d6505"),hex("0c6f75747075745f696e64657807")};
 size_t sizes[]={32,32,8,2};uint64_t scanned=0,kept=0;
 rocksdb::ReadOptions ro;ro.fill_cache=false;std::unique_ptr<rocksdb::Iterator>it(db->NewIterator(ro));
 for(it->Seek(prefix);it->Valid()&&it->key().starts_with(prefix)&&(!limit||scanned<limit);it->Next()){
  auto k=it->key().ToString(),v=it->value().ToString();
  require(k.size()==kp.size()+8+km.size()+4&&k.compare(0,kp.size(),kp)==0&&k.compare(kp.size()+8,km.size(),km)==0,"unexpected output key");
  size_t pos=0;std::string fields[4];
  for(int j=0;j<4;j++){require(v.compare(pos,markers[j].size(),markers[j])==0,"unexpected value marker");pos+=markers[j].size();require(pos+sizes[j]<=v.size(),"truncated value");fields[j]=v.substr(pos,sizes[j]);pos+=sizes[j];}
  require(pos==v.size(),"trailing value bytes");std::copy(fields[1].begin(),fields[1].end(),hash.begin());
  if(std::binary_search(hashes.begin(),hashes.end(),hash)){
   std::string record="DGOUT001";record+=k.substr(kp.size(),8);record+=k.substr(k.size()-4);record+=fields[0]+fields[1]+fields[3]+fields[2];
   require(record.size()==94&&fwrite(record.data(),1,record.size(),out)==record.size(),"write record");kept++;
  }
  if(++scanned%1000000==0){fprintf(stderr,"scanned=%llu kept=%llu\n",(unsigned long long)scanned,(unsigned long long)kept);fflush(stderr);}
 }
 require(it->status().ok(),"iterator error");require(scanned>0,"no output rows");require(fflush(out)==0&&fsync(fd)==0&&fclose(out)==0,"flush output");
 fprintf(stderr,"PASS scope=%s scanned=%llu kept=%llu bytes=%llu order=UNSORTED\n",limit?"bounded":"full",(unsigned long long)scanned,(unsigned long long)kept,(unsigned long long)(kept*94));
}catch(const std::exception&e){fprintf(stderr,"FAIL %s\n",e.what());return 1;}return 0;}
