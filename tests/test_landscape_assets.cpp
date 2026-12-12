#include "eleeveon/engine/VegetationGeometry.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){for(int k=0;k<=int(PlantKind::Cocoa);++k)for(unsigned s=0;s<100;++s){auto a=makePlant(PlantKind(k),s),b=makePlant(PlantKind(k),s,{2,1,1,0,1});assert(a.kind==PlantKind(k));assert(a.height>0&&b.height==2*a.height);assert(!a.branches.empty());for(auto v:a.branches)assert(v.radius>0&&std::isfinite(v.b.y));}assert(makePlant(PlantKind::Mangrove,1).branches.size()>makePlant(PlantKind::Forest,1).branches.size());assert(!makePlant(PlantKind::Flower,1).crowns.empty());bool rejected=false;try{makePlant(PlantKind::Palm,1,{0});}catch(const std::invalid_argument&){rejected=true;}assert(rejected);}
