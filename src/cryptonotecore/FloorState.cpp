#include "cryptonotecore/FloorState.h"
#include <array>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <stdexcept>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
namespace CryptoNote {namespace {
uint32_t u32(const unsigned char*p){uint32_t v=0;for(int i=3;i>=0;--i)v=(v<<8)|p[i];return v;}uint64_t u64(const unsigned char*p){uint64_t v=0;for(int i=7;i>=0;--i)v=(v<<8)|p[i];return v;}
struct Map{int fd=-1;size_t size=0;const unsigned char*data=nullptr;Map(const std::filesystem::path&p){fd=open(p.c_str(),O_RDONLY|O_NOFOLLOW|O_CLOEXEC);if(fd<0)throw std::runtime_error("floor state open: "+p.string());struct stat st{};if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_uid!=geteuid()){close(fd);fd=-1;throw std::runtime_error("floor state file type/owner");}size=st.st_size;data=(const unsigned char*)mmap(nullptr,size,PROT_READ,MAP_SHARED,fd,0);if(data==MAP_FAILED){close(fd);fd=-1;data=nullptr;throw std::runtime_error("floor state mmap");}}~Map(){if(data)munmap((void*)data,size);if(fd>=0)close(fd);}};
struct Header{uint32_t height;uint64_t count;};Header check(const Map&m,const char*magic,size_t row){if(m.size<20||memcmp(m.data,magic,8))throw std::runtime_error("floor state header");Header h{u32(m.data+8),u64(m.data+12)};if(h.count>(SIZE_MAX-20)/row||m.size!=20+h.count*row)throw std::runtime_error("floor state size");return h;}
}
struct FloorState::Impl{Map amounts,pubs,locks,keyImages;Impl(const std::filesystem::path&d):amounts(d/"amount-index.bin"),pubs(d/"public-keys.bin"),locks(d/"unlock-exceptions.bin"),keyImages(d/"spent-key-images.bin"){}const unsigned char* amount(uint64_t value)const{uint64_t n=u64(amounts.data+12),lo=0,hi=n;while(lo<hi){auto mid=lo+(hi-lo)/2;auto*p=amounts.data+20+mid*20;auto a=u64(p);if(a<value)lo=mid+1;else hi=mid;}if(lo==n)return nullptr;auto*p=amounts.data+20+lo*20;return u64(p)==value?p:nullptr;}uint64_t unlock(uint64_t amount,uint32_t index)const{uint64_t n=u64(locks.data+12),lo=0,hi=n;while(lo<hi){auto mid=lo+(hi-lo)/2;auto*p=locks.data+20+mid*20;auto a=u64(p);auto i=u32(p+8);if(a<amount||(a==amount&&i<index))lo=mid+1;else hi=mid;}if(lo==n)return 0;auto*p=locks.data+20+lo*20;return u64(p)==amount&&u32(p+8)==index?u64(p+12):0;}};
FloorState::FloorState(const std::filesystem::path&d,uint32_t expected):m(std::make_unique<Impl>(d)){auto a=check(m->amounts,"DGFAMT01",20),p=check(m->pubs,"DGFPUB01",32),l=check(m->locks,"DGFULK01",20),k=check(m->keyImages,"DGFKIM01",32);if(a.height!=expected||p.height!=expected||l.height!=expected||k.height!=expected)throw std::runtime_error("floor state height");m_height=expected;m_outputs=p.count;m_keyImages=k.count;if(a.count==0||m->amounts.size<40)throw std::runtime_error("floor state empty amount index");auto last=m->amounts.data+20+(a.count-1)*20;if(u64(last+8)+u32(last+16)!=m_outputs)throw std::runtime_error("floor state amount coverage");}
FloorState::~FloorState()=default;
uint32_t FloorState::outputCountForAmount(uint64_t amount)const{auto*p=m->amount(amount);return p?u32(p+16):0;}
bool FloorState::getOutput(uint64_t amount,uint32_t index,Output&o)const{auto*a=m->amount(amount);if(!a||index>=u32(a+16))return false;uint64_t row=u64(a+8)+index;if(row>=m_outputs)return false;memcpy(&o.publicKey,m->pubs.data+20+row*32,32);o.unlockTime=m->unlock(amount,index);return true;}
bool FloorState::containsSpentKeyImage(const Crypto::KeyImage&image)const{auto key=(const unsigned char*)&image;uint64_t n=m_keyImages,lo=0,hi=n;while(lo<hi){auto mid=lo+(hi-lo)/2;auto*p=m->keyImages.data+20+mid*32;int c=memcmp(p,key,32);if(c<0)lo=mid+1;else hi=mid;}return lo<n&&!memcmp(m->keyImages.data+20+lo*32,key,32);}
}
