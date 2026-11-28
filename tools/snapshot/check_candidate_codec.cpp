// Read-only cross-language check against the production reference codec.
#include "snapshot/SnapshotCodec.h"
#include <fstream>
#include <iterator>
#include <iostream>
using namespace CryptoNote::Snapshot;
int main(int argc,char**argv){try{
 if(argc!=3)throw std::runtime_error("usage: check_candidate_codec SORTED_SAMPLE CONSENSUS_RECORD");
 std::ifstream in(argv[1],std::ios::binary);if(!in)throw std::runtime_error("sample open");
 std::vector<OutputRecord> records;char raw[94];
 while(in.read(raw,94)){
  Bytes bytes(raw,raw+94);auto record=parseOutputRecord(bytes);
  if(encodeOutputRecord(record)!=bytes)throw std::runtime_error("output roundtrip");
  records.push_back(record);
  if(records.size()>100000)throw std::runtime_error("bounded sample limit");
 }
 if(!in.eof()||in.gcount()||records.empty())throw std::runtime_error("sample truncated/empty");
 validateCanonicalOutputs(records);
 std::ifstream c(argv[2],std::ios::binary);if(!c)throw std::runtime_error("consensus open");
 Bytes bytes((std::istreambuf_iterator<char>(c)),{});auto record=parseConsensusWindowRecord(bytes);
 if(encodeConsensusWindowRecord(record)!=bytes||record.anchorHeight!=2700000||record.timestamps.size()!=61||record.cumulativeDifficulties.size()!=61||record.blockSizes.size()!=100)throw std::runtime_error("consensus mismatch");
 std::cout<<"PASS reference_codec_output_roundtrips="<<records.size()<<" canonical_order=PASS consensus_roundtrip=PASS\n";
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}return 0;}
