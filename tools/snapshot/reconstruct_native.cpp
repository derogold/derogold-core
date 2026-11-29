// Independent raw-history reconstruction. Little-endian hosts only.
#include <algorithm>
#include <array>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <exception>
#include <fcntl.h>
#include <iostream>
#include <limits>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <unistd.h>
#include <vector>
extern "C" void nettle_sha3_permute(uint64_t*);
using S=std::string; using U=uint64_t;
void need(bool b,const char*m){if(!b)throw std::runtime_error(m);}
struct R{S d;size_t p=0;S take(size_t n){need(n<=d.size()-p,"truncated");auto s=d.substr(p,n);p+=n;return s;}U var(){U v=0;for(int i=0;i<10;i++){unsigned c=(unsigned char)take(1)[0];need(i!=9||c<=1,"var overflow");v|=U(c&127)<<(i*7);if(c<128){need(!i||c,"noncanonical var");return v;}}throw std::runtime_error("var unterminated");}U count(){U n=var();need(n<=d.size()-p,"count bound");return n;}};
S hash(const S& d){uint64_t s[25]={};auto*b=(unsigned char*)s;size_t p=0;while(d.size()-p>=136){for(int i=0;i<136;i++)b[i]^=(unsigned char)d[p+i];nettle_sha3_permute(s);p+=136;}size_t n=d.size()-p;for(size_t i=0;i<n;i++)b[i]^=(unsigned char)d[p+i];b[n]^=1;b[135]^=128;nettle_sha3_permute(s);return S((char*)b,32);}
S le(U v,int n){S s;for(int i=0;i<n;i++)s+=char(v>>(8*i));return s;}
U un(const S&s){U v=0;for(size_t i=0;i<s.size();i++)v|=U((unsigned char)s[i])<<(8*i);return v;}
struct O{U amount,index;S key;};struct Tx{U unlock=0,height=~U(0);std::vector<O> out;S extra,raw;};
void outputs(R&r,Tx&t){U n=r.count();for(U i=0;i<n;i++){U a=r.var();need(r.take(1)==S(1,2),"output tag");t.out.push_back({a,i,r.take(32)});}}
Tx base(R&r,bool parent=false){size_t start=r.p;Tx t;U ver=r.var();need(parent?ver<=2:ver==1,"base version");t.unlock=r.var();U n=r.var();if(parent&&n==0){}else{need(n==1&&r.take(1)==S(1,char(255)),"base input");t.height=r.var();}outputs(r,t);t.extra=r.take(r.count());if(parent&&ver>=2)r.var();t.raw=r.d.substr(start,r.p-start);return t;}
Tx tx(const S&d){R r{d};Tx t;need(r.var()==1,"tx version");t.unlock=r.var();U n=r.count(),sigs=0;need(n,"empty inputs");for(U i=0;i<n;i++){unsigned tag=(unsigned char)r.take(1)[0];if(tag==255){need(n==1,"mixed generation");r.var();}else{need(tag==2,"input tag");r.var();U ring=r.count();need(ring,"empty ring");for(U j=0;j<ring;j++)r.var();r.take(32);need(ring<=std::numeric_limits<U>::max()-sigs,"signature overflow");sigs+=ring;}}outputs(r,t);r.take(r.count());need(sigs<=(r.d.size()-r.p)/64,"signatures bound");r.take(64*sigs);need(r.p==d.size(),"trailing tx");return t;}
U depth(const S&e){R r{e};std::set<unsigned> seen;while(r.p<e.size()){unsigned tag=(unsigned char)r.take(1)[0];if(tag<=2&&seen.count(tag))break;seen.insert(tag);if(tag==0){auto x=r.take(e.size()-r.p);need(x.find_first_not_of(char(0))==S::npos,"padding");}else if(tag==1)r.take(32);else if(tag==2)r.take((unsigned char)r.take(1)[0]);else if(tag==3){R f{r.take(r.count())};U n=f.var();f.take(32);need(n<=256,"depth");return n;}}throw std::runtime_error("missing merge tag");}
struct Block{Tx miner;std::vector<S> ids;};
Block block(const S&d){R r{d};U major=r.var();r.var();need(major>=1&&major<=7,"block version");if(major==1){r.var();r.take(32);r.take(4);}else{r.take(32);r.var();r.var();r.var();r.take(32);r.take(4);U n=r.var();need(n&&n<=65535,"parent count");int bits=0;for(U x=n;x>1;x>>=1)bits++;r.take(32*bits);auto p=base(r,true);r.take(32*depth(p.extra));}Block b;b.miner=base(r);U n=r.count();for(U i=0;i<n;i++)b.ids.push_back(r.take(32));need(r.p==d.size(),"trailing block");return b;}
S vec(R&r){U n=r.count();S out;out.reserve(n);for(U i=0;i<n;i++){U x=r.var();need(x<=255,"envelope byte");out+=char(x);}return out;}
// Eight 8MiB queued batches plus producer/consumer buffers; bounded backpressure.
struct Writer{int fd;std::mutex m;std::condition_variable cv;std::deque<S> q;bool done=false;std::exception_ptr error;std::thread worker;S buf;
 Writer(const char*path){fd=open(path,O_WRONLY|O_CREAT|O_EXCL,0600);need(fd>=0,"output open");worker=std::thread([this]{try{for(;;){S b;{std::unique_lock<std::mutex> l(m);cv.wait(l,[&]{return done||!q.empty();});if(q.empty())break;b=std::move(q.front());q.pop_front();cv.notify_all();}size_t p=0;while(p<b.size()){ssize_t n=write(fd,b.data()+p,b.size()-p);need(n>0,"output write");p+=n;}}need(fsync(fd)==0,"fsync");}catch(...){std::lock_guard<std::mutex> l(m);error=std::current_exception();cv.notify_all();}});}
 void enqueue(){if(buf.empty())return;std::unique_lock<std::mutex> l(m);cv.wait(l,[&]{return q.size()<8||error;});if(error)std::rethrow_exception(error);q.push_back(std::move(buf));buf.clear();cv.notify_all();}
 void add(const S&s){buf+=s;if(buf.size()>=8*1024*1024)enqueue();}
 void finish(){enqueue();{std::lock_guard<std::mutex> l(m);done=true;cv.notify_all();}worker.join();close(fd);fd=-1;if(error)std::rethrow_exception(error);}
 ~Writer(){if(worker.joinable()){{std::lock_guard<std::mutex> l(m);done=true;cv.notify_all();}worker.join();}if(fd>=0)close(fd);}
};
S readn(size_t n){S s(n,0);std::cin.read(s.data(),n);need(size_t(std::cin.gcount())==n,"truncated frame");return s;}
int main(int argc,char**argv){try{need(argc==3,"usage END OUTPUT");uint16_t endian=1;need(*(char*)&endian==1,"little endian required");U end=std::stoull(argv[1]);need(end<=2700000,"end bound");Writer out(argv[2]);std::unordered_map<U,U> counts;U written=0;for(U h=0;h<=end;h++){need(un(readn(4))==h,"height sequence");U n=un(readn(8));need(n&&n<=256*1024*1024,"frame size");R r{readn(n)};S blob=vec(r);need(!blob.empty(),"empty block");Block b=block(blob);need(b.miner.height==h,"miner height");U nt=r.count();need(nt==b.ids.size(),"inclusion count");std::set<S> ids;
 auto emit=[&](const Tx&t,const S&hash){for(auto&o:t.out){U &ix=counts[o.amount];need(ix<=0xffffffffULL&&o.index<=65535,"index overflow");out.add(S("DGOUT001")+le(o.amount,8)+le(ix,4)+o.key+hash+le(o.index,2)+le(t.unlock,8));ix++;written++;}};
 emit(b.miner,hash(b.miner.raw));bool differs=false;for(U i=0;i<nt;i++){S raw=vec(r),id=hash(raw);differs|=id!=b.ids[i];if(h>=1800000)need(id==b.ids[i]&&ids.insert(id).second,"inclusion order/duplicate");emit(tx(raw),id);}need(r.p==r.d.size(),"trailing envelope");if(differs)std::cerr<<"historical_inclusion_difference="<<h<<"\n";if(h%10000==0)std::cerr<<"height="<<h<<" outputs="<<written<<"\n";}
 need(std::cin.peek()==EOF,"trailing frames");out.finish();std::cerr<<"PASS outputs="<<written<<"\n";
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;} }
