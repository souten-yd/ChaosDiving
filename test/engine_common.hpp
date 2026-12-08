#pragma once
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include "engine/store.hpp"
// 4 バイト境界の入れ物（素材の形式は境界を要求する）
struct Blob{
 std::vector<uint32_t> store;size_t n=0;
 const uint8_t* data()const{return reinterpret_cast<const uint8_t*>(store.data());}
 uint8_t* data(){return reinterpret_cast<uint8_t*>(store.data());}
 size_t size()const{return n;}
};
inline Blob loadFile(const std::string&path){
 std::ifstream f(path,std::ios::binary);std::vector<char> v((std::istreambuf_iterator<char>(f)),std::istreambuf_iterator<char>());
 Blob b;b.n=v.size();b.store.assign((v.size()+3)/4+1,0);std::copy(v.begin(),v.end(),reinterpret_cast<char*>(b.store.data()));return b;
}
inline bool exists(const std::string&path){std::ifstream f(path,std::ios::binary);return bool(f);}
inline std::string fixture(const std::string&rel){return std::string(ENGINE_FIXTURE_DIR)+"/"+rel;}
// ディスクの pack を Reader として見せる（外の道の代わり）。failAll・corrupt・cheap などで道の故障を作れる。
struct DirReader:engine::Reader{
 std::string dir;bool failAll=false,cheap=true;std::string corrupt,shrink;unsigned reads=0;
 explicit DirReader(std::string d):dir(std::move(d)){}
 bool size(const char*p,uint32_t&n)override{if(failAll)return false;if(!exists(dir+"/"+p))return false;auto b=loadFile(dir+"/"+p);n=uint32_t(b.size())-(shrink==p?1:0);return true;}
 bool read(const char*p,uint32_t off,void*out,size_t n)override{
  if(failAll)return false;++reads;if(!exists(dir+"/"+p))return false;auto b=loadFile(dir+"/"+p);if(off+n>b.size())return false;
  std::memcpy(out,b.data()+off,n);if(corrupt==p&&off<=100&&off+n>100)static_cast<uint8_t*>(out)[100-off]^=0x55;return true;
 }
 bool cheapRandomRead()const override{return cheap;}
};
// 本体の予備（フィクスチャの bi/ を 4 バイト境界で保持）
struct BuiltinSet{
 std::vector<Blob> blobs;std::vector<std::string> names;std::vector<engine::BuiltinFile> table;
 explicit BuiltinSet(const std::vector<std::string>&files){
  for(auto&f:files){blobs.push_back(loadFile(fixture("bi/"+f)));names.push_back(f);}
  for(size_t i=0;i<files.size();i++)table.push_back({names[i].c_str(),blobs[i].data(),uint32_t(blobs[i].size())});
 }
};
