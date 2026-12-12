#include "eleeveon/engine/TerrainCache.hpp"
#include <vector>
#include <cassert>
int main(){using V=std::vector<int>; eleeveon::engine::TerrainCache<V> c(10);c.setWeight([](const V& v){return v.capacity()*sizeof(int);});c.setByteBudget(80);for(int i=0;i<3;++i)c.get(i,[]{return V(10);});assert(c.size()==2&&c.bytes()==80&&!c.find(0));assert(c.find(1));c.get(3,[]{return V(10);});assert(!c.find(2));c.setByteBudget(40);assert(c.size()==1&&c.bytes()==40);c.get(4,[]{return V(100);});assert(c.size()==1&&c.bytes()==400);c.get(5,[]{return V(5);});assert(c.bytes()==20);}
