#include "snapshot/DatabaseRecords.h"
#include <iostream>
using namespace CryptoNote::Snapshot;
int main() {
 OutputRecord o{};o.amount=123456789;o.globalIndex=39057;
 o.transactionOutputIndex=7;o.unlockTime=162058;
 reinterpret_cast<unsigned char*>(&o.publicKey)[0]=17;
 reinterpret_cast<unsigned char*>(&o.transactionHash)[31]=92;
 auto row=outputDatabaseRow(o);
 if(encodeOutputRecord(decodeOutputDatabaseValue(o.amount,o.globalIndex,row.second))!=encodeOutputRecord(o))
  return 1;
 KeyImageRecord k{};k.spendingBlockHeight=2700000;
 reinterpret_cast<unsigned char*>(&k.keyImage)[1]=19;
 auto ki=keyImageDatabaseRow(k);
 if(encodeKeyImageRecord(decodeKeyImageDatabaseValue(k.keyImage,ki.second))!=encodeKeyImageRecord(k))
  return 2;
 std::cout<<"PASS core database serializer output/key-image round trips\n";
}
