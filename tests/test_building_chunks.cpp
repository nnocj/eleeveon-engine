#include "eleeveon/engine/BuildingChunks.hpp"
#include "eleeveon/engine/BuildingServices.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){BuildingChunks c;c.insert(-260,0,100,100,0);c.insert(10000,10000,20,20,1);auto a=c.nearby(-220,0,0);assert(std::find(a.begin(),a.end(),0)!=a.end());assert(std::find(a.begin(),a.end(),1)==a.end());c.clear();assert(c.nearby(0,0,10).empty());for(auto s:{"hotel","hospital","office","mall"}){assert(publicInterior(s,10,10,8,.2f));assert(!publicInterior(s,10,10,8,1));assert(std::string(serviceMessage(s)).size()>10);}assert(!publicServiceStyle("warehouse"));}
