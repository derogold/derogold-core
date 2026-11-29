#pragma once
#include "CryptoTypes.h"
#include <cstdint>
#include <filesystem>
#include <memory>
namespace CryptoNote {
class FloorState final {
public:
 struct Output { Crypto::PublicKey publicKey{}; uint64_t unlockTime=0; };
 explicit FloorState(const std::filesystem::path& directory,uint32_t expectedHeight);
 ~FloorState(); FloorState(const FloorState&)=delete;FloorState&operator=(const FloorState&)=delete;
 uint32_t height()const{return m_height;} uint64_t outputCount()const{return m_outputs;} uint64_t keyImageCount()const{return m_keyImages;}
 uint32_t outputCountForAmount(uint64_t amount)const;
 bool getOutput(uint64_t amount,uint32_t globalIndex,Output& output)const;
 bool containsSpentKeyImage(const Crypto::KeyImage& image)const;
private:
 struct Impl;std::unique_ptr<Impl> m;uint32_t m_height=0;uint64_t m_outputs=0,m_keyImages=0;
};}
