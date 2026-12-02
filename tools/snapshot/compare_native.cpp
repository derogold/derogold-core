#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <queue>
#include <stdexcept>
#include <vector>
#include <cstring>
#include <future>
#include <deque>
using Row=std::array<unsigned char,94>;using U=uint64_t;
void need(bool b,const char*m){if(!b)throw std::runtime_error(m);}
U num(const Row&r,int p,int n){U v=0;for(int i=0;i<n;i++)v|=U(r[p+i])<<(8*i);return v;}
bool lessrow(const Row&a,const Row&b){auto x=num(a,8,8),y=num(b,8,8);return x!=y?x<y:num(a,16,4)<num(b,16,4);}
bool read(std::istream&f,Row&r){f.read((char*)r.data(),94);auto n=f.gcount();if(!n){need(f.eof(),"read error");return false;}need(n==94,"truncated record");need(!memcmp(r.data(),"DGOUT001",8),"record magic");return true;}
int main(int argc,char**argv){try{
 need(argc==4||argc==5,"usage SOURCE CANONICAL NEW_SCRATCH [WORKERS]"); unsigned workers=argc==5?std::stoul(argv[4]):1;need(workers>=1&&workers<=24,"worker bounds");namespace fs=std::filesystem;
 auto size=fs::file_size(argv[1]);need(size&&size%94==0&&size==fs::file_size(argv[2]),"size mismatch/empty/truncated");fs::path root(argv[3]);need(!fs::exists(root),"scratch exists");need(fs::space(root.parent_path()).available>size+32ULL*1024*1024*1024,"scratch reserve");need(fs::create_directory(root),"mkdir");fs::permissions(root,fs::perms::owner_all,fs::perm_options::replace);
 std::ifstream in(argv[1],std::ios::binary);need(bool(in),"source open");std::vector<fs::path> paths;U total=0;std::deque<std::future<void>> jobs;
 for(;;){std::vector<Row>b;b.reserve(1000000);Row r;while(b.size()<1000000&&read(in,r))b.push_back(r);if(b.empty())break;auto path=root/("run-"+std::to_string(paths.size()));auto count=b.size();
 jobs.push_back(std::async(std::launch::async,[path,b=std::move(b)]() mutable {std::sort(b.begin(),b.end(),lessrow);std::ofstream out(path,std::ios::binary);need(bool(out),"run open");out.write((char*)b.data(),b.size()*94);out.close();need(bool(out),"run write");}));
 if(jobs.size()>=workers){jobs.front().get();jobs.pop_front();}
 paths.push_back(path);total+=count;need(paths.size()<=800,"run limit");}
 for(auto &job:jobs)job.get();
 struct Item{Row row;size_t run;};struct Greater{bool operator()(const Item&a,const Item&b)const{return lessrow(b.row,a.row);}};
 std::priority_queue<Item,std::vector<Item>,Greater> q;std::vector<std::ifstream> streams;streams.reserve(paths.size());for(auto&p:paths){streams.emplace_back(p,std::ios::binary);need(bool(streams.back()),"run read open");Row r;need(read(streams.back(),r),"empty run");q.push({r,streams.size()-1});}
 std::ifstream ref(argv[2],std::ios::binary);need(bool(ref),"canonical open");Row previous{},expected{};U count=0;
 while(!q.empty()){auto item=q.top();q.pop();need(!count||lessrow(previous,item.row),"duplicate/noncanonical index");need(read(ref,expected)&&expected==item.row,"canonical mismatch");previous=item.row;++count;Row next;if(read(streams[item.run],next))q.push({next,item.run});}
 need(!read(ref,expected)&&count==total&&count==size/94,"count mismatch");std::cout<<"{\"status\":\"PASS\",\"records\":"<<count<<",\"bytes\":"<<size<<",\"comparison\":\"complete byte equality after numeric sorting\"}\n";
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
