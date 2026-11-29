#include "cryptonotecore/FloorState.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <random>
#include <unistd.h>
uint64_t u64(const unsigned char*p){uint64_t v=0;for(int i=7;i>=0;--i)v=(v<<8)|p[i];return v;}uint32_t u32(const unsigned char*p){uint32_t v=0;for(int i=3;i>=0;--i)v=(v<<8)|p[i];return v;}
int main(){CryptoNote::FloorState s("/data-ssd1/private-floor-research-2700000/compact-v1-building",2700000);if(s.outputCount()!=678335340||s.keyImageCount()!=620750520)return 1;int o=open("/data-nvme2/private-floor-research-2700000/native-full-v1/outputs-corrected-v1.sorted.bin",O_RDONLY),k=open("/data-nvme2/private-floor-research-2700000/package-v1-work/key-images.bin",O_RDONLY);std::mt19937_64 g(1);unsigned char r[94],q[44];for(int x=0;x<1000;x++){auto n=g()%678335340ULL;if(pread(o,r,94,n*94)!=94)return 2;CryptoNote::FloorState::Output out;if(!s.getOutput(u64(r+8),u32(r+16),out)||memcmp(&out.publicKey,r+20,32))return 3;auto m=g()%620750520ULL;if(pread(k,q,44,m*44)!=44)return 4;Crypto::KeyImage image{};memcpy(&image,q+8,32);if(!s.containsSpentKeyImage(image))return 5;}CryptoNote::FloorState::Output no;if(s.getOutput(UINT64_MAX,0,no))return 6;std::cout<<"PASS compact floor state 1000 output/key-image source samples\n";}
