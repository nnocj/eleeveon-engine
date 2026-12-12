#include "eleeveon/engine/UrbanDistricts.hpp"
#include <cassert>
#include <set>
int main(){using namespace eleeveon::engine;std::set<std::string> ids;for(auto name:{"Old Site CBD","New Site City"}){auto lots=urbanDistrict(name,1000,1000);assert(lots.size()==100);int towers=0;for(auto& b:lots){assert(ids.insert(b.id).second);assert(b.width>0&&b.depth>0&&b.floors<=60);if(b.visual=="office_tower")++towers;for(auto& a:lots)if(a.id!=b.id)assert(std::abs(a.x-b.x)>=(a.width+b.width)/2+22||std::abs(a.y-b.y)>=(a.depth+b.depth)/2+22);}assert(towers==16);}assert(urbanDistrict("other",0,0).empty());}
