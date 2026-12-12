#include "eleeveon/engine/VegetationGeometry.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){for(unsigned s=0;s<1000;++s)for(int k=0;k<5;++k){auto a=makePlant(PlantKind(k),s),b=makePlant(PlantKind(k),s);assert(a.height>0&&a.height==b.height&&!a.branches.empty());for(auto v:a.branches)assert(v.radius>0&&std::isfinite(v.b.y));}assert(plantKind(100,0,0)==PlantKind::Grass);}
