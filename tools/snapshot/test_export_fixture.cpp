// Synthetic DB fixture; never opens the chain archive.
#define main exporter_entry
#include "export_floor_outputs.cpp"
#undef main
int main(int argc,char**argv){try{
 require(argc==2,"fixture output directory required");std::string root=argv[1];
 rocksdb::Options o;o.create_if_missing=true;o.error_if_exists=true;std::unique_ptr<rocksdb::DB>db;
 auto st=rocksdb::DB::Open(o,root+"/db",&db);require(st.ok(),st.ToString().c_str());
 auto p=hex("01110101010102010104016a");
 auto kp=p+hex("0c080566697273740a046a067365636f6e640c0805666972737405");
 for(unsigned char n=1;n<=3;n++){
  std::string k=kp+std::string(8,0)+hex("067365636f6e6406")+std::string(1,char(n-1))+std::string(3,0);
  std::string v=p+hex("0c100a7075626c69635f6b65790a80")+std::string(32,char(10+n))+hex("107472616e73616374696f6e5f686173680a80")+std::string(32,char(n))+hex("0b756e6c6f636b5f74696d6505")+std::string(8,0)+hex("0c6f75747075745f696e64657807")+std::string(2,0);
  require(db->Put({},k,v).ok(),"fixture put");
 }
 std::ofstream f(root+"/heights",std::ios::binary);
 for(unsigned char n=1;n<=3;n++) {uint32_t height=2699999+n-1;f.write(std::string(32,char(n)).data(),32);for(int i=0;i<4;i++)f.put(char(height>>(8*i)));}
 // Approved cutoff hash index deliberately excludes the third transaction (H+1).
 std::ofstream h(root+"/hashes",std::ios::binary);h<<std::string(32,1)<<std::string(32,2);
 require(bool(f)&&bool(h),"fixture write");
}catch(const std::exception&e){fprintf(stderr,"%s\n",e.what());return 1;}return 0;}
