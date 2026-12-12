#include "eleeveon/engine/EnvironmentalObjects.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){
 for(unsigned i=0;i<unsigned(StreetKind::Count);++i){auto k=StreetKind(i);const auto& a=cachedStreetGeometry(k);const auto& b=cachedStreetGeometry(k,true);assert(&a==&cachedStreetGeometry(k));assert(!b.empty()&&b.size()<=a.size());auto bounds=streetBounds(k);for(auto q:a){assert(bounds.minX<=q.x-q.w/2&&bounds.maxX>=q.x+q.w/2);assert(bounds.minY<=q.y-q.h/2&&bounds.maxY>=q.y+q.h/2);assert(bounds.minZ<=q.z-q.d/2&&bounds.maxZ>=q.z+q.d/2);}}
 assert(!streetBounds(StreetKind::Crossing).solid);assert(streetBounds(StreetKind::Pole).solid);bool rejected=false;try{cachedStreetGeometry(StreetKind::Count);}catch(const std::out_of_range&){rejected=true;}assert(rejected);
}
