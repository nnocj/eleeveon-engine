#include "eleeveon/engine/HighwayAlignment.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){Terrain t(worldCoasts());RegionalConnection bridge{"bridge",{100,100},{5000,5000},true};assert(highwayAlignment(t,bridge).size()==2);RegionalConnection shortRoad{"short",{100,100},{200,200},false};assert(highwayAlignment(t,shortRoad).size()==2);for(auto site:developmentSites){auto roads=regionalStreets(t,site);for(auto r:roads){RegionalConnection c{"test",r.a,r.b,false};auto p=highwayAlignment(t,c);assert(p.front().x==r.a.x&&p.front().z==r.a.z&&p.back().x==r.b.x&&p.back().z==r.b.z);}}}
