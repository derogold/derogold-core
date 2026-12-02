/* Independent nettle-based legacy Keccak-256, with absorption in C.
 * No chain/core hashing code is linked. Little-endian hosts only.
 */
#include <nettle/sha3.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
int dego_keccak256(const unsigned char *input,size_t length,unsigned char *output){
 uint16_t endian=1;if(*(unsigned char*)&endian!=1)return 1;
 struct sha3_state state;memset(&state,0,sizeof(state));
 unsigned char *bytes=(unsigned char*)&state;
 while(length>=136){for(size_t i=0;i<136;i++)bytes[i]^=input[i];sha3_permute(&state);input+=136;length-=136;}
 for(size_t i=0;i<length;i++)bytes[i]^=input[i];
 bytes[length]^=1;bytes[135]^=128;sha3_permute(&state);memcpy(output,bytes,32);return 0;
}
