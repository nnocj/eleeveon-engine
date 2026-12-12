#include "eleeveon/engine/DiskTerrainCache.hpp"
#include <cassert>
int main(){auto p=std::filesystem::temp_directory_path()/"labadi-test-disk-cache-10h";std::filesystem::remove_all(p);eleeveon::engine::DiskTerrainCache<int> c(p);std::vector<int> a(64,42),b;assert(!c.load(1,b));c.store(1,a);assert(c.load(1,b)&&a==b);std::ofstream(p/"1.bin",std::ios::trunc)<<"bad";assert(!c.load(1,b));std::filesystem::remove_all(p);}
