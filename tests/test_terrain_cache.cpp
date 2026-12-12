#include "eleeveon/engine/TerrainCache.hpp"
#include <cassert>
int main(){eleeveon::engine::TerrainCache<int> c(2);int builds=0;auto f=[&]{return ++builds;};assert(c.get(1,f)==1);assert(c.get(2,f)==2);assert(c.get(1,f)==1);assert(c.get(3,f)==3);assert(c.size()==2);assert(c.get(2,f)==4);assert(c.get(3,f)==3);eleeveon::engine::TerrainCache<int> z(0);z.get(1,f);z.get(2,f);assert(z.size()==1);}
