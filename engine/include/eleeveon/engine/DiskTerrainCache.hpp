#pragma once
#include <filesystem>
#include <fstream>
#include <vector>
#include <cstdint>
#include <type_traits>
namespace eleeveon::engine {
// Derived data only. Invalid or unavailable files are ordinary cache misses.
template<class T> class DiskTerrainCache {
 static_assert(std::is_trivially_copyable_v<T>);
 std::filesystem::path dir;
 static uint64_t hash(const char* p,size_t n){uint64_t h=14695981039346656037ull;while(n--){h^=static_cast<unsigned char>(*p++);h*=1099511628211ull;}return h;}
public:
 explicit DiskTerrainCache(std::filesystem::path p):dir(std::move(p)){}
 bool load(size_t id,std::vector<T>& out) const {try{
 std::ifstream f(dir/(std::to_string(id)+".bin"),std::ios::binary);uint64_t count=0,checksum=0;
 if(!f.read(reinterpret_cast<char*>(&count),8)||count!=64||!f.read(reinterpret_cast<char*>(&checksum),8))return false;
 std::vector<T> v(count);auto bytes=v.size()*sizeof(T);auto p=reinterpret_cast<char*>(v.data());
 if(!f.read(p,bytes)||f.peek()!=EOF||hash(p,bytes)!=checksum)return false;out=std::move(v);return true;
 }catch(...){return false;}}
 void store(size_t id,const std::vector<T>& v) const {try{if(v.size()!=64||id>=16384)return;std::filesystem::create_directories(dir);auto path=dir/(std::to_string(id)+".bin"),tmp=path;tmp+=".tmp";uint64_t count=v.size();auto p=reinterpret_cast<const char*>(v.data());auto bytes=v.size()*sizeof(T);uint64_t checksum=hash(p,bytes);
 std::ofstream f(tmp,std::ios::binary|std::ios::trunc);f.write(reinterpret_cast<const char*>(&count),8);f.write(reinterpret_cast<const char*>(&checksum),8);f.write(p,bytes);f.close();if(!f){std::filesystem::remove(tmp);return;}std::error_code ec;std::filesystem::rename(tmp,path,ec);if(ec)std::filesystem::remove(tmp);
 }catch(...){}}
};
}
