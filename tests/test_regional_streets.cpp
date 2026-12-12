#include "eleeveon/engine/RegionalStreets.hpp"
#include <cassert>
#include <iostream>
#include <set>
using namespace eleeveon::engine;
int main(){Terrain t(worldCoasts());for(auto s:developmentSites){auto roads=regionalStreets(t,s);assert(!roads.empty());std::set<std::string> ids;for(auto r:roads){assert(ids.insert(r.id).second);assert(std::abs(std::hypot(r.a.x-r.b.x,r.a.z-r.b.z)-1000)<1);assert(t.naturalHeight(r.a)>2&&t.naturalHeight(r.b)>2);}std::cout<<s.id<<": "<<roads.size()<<" streets\n";}}
