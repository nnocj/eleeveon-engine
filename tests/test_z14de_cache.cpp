#include "eleeveon/engine/TerrainCache.hpp"
#include "eleeveon/engine/SpatialGrid.hpp"
#include <cassert>
int main(){using namespace eleeveon::engine;TerrainCache<int> c(8);for(int i=0;i<8;++i)c.get(i,[=]{return i;});c.find(0);c.setCapacity(2);assert(c.size()==2&&c.find(0)&&c.find(7)&&!c.find(1));c.setCapacity(0);assert(c.size()==1);SpatialGrid g;g.insert(-50,0,0);g.insert(50,0,1);g.insert(500,0,2);auto v=g.candidates(0,0,50);assert(v.size()==2&&v[0]==0&&v[1]==1);}
