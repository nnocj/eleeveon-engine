#include "eleeveon/engine/RegionalPlan.hpp"
#include "eleeveon/engine/WorldCoasts.hpp"
#include "eleeveon/engine/CoastTriangulation.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){const auto& c=worldCoasts();assert(c.size()==8);for(const auto& p:c){assert(triangulateCoast(p).size()==p.size()-2);for(auto v:p)assert(v.x>=0&&v.x<=region::sideAtlasUnits()&&v.z>=0&&v.z<=region::sideAtlasUnits());}Terrain t(c);assert(t.height({48000,12000})>0);assert(t.height({48000,47000})>30);assert(t.height({13000,49000})>20);assert(t.height({56000,56000})==aerospaceRunwayElevation);assert(t.height({55000,56000})==0);assert(t.height({13500,35000})>40);assert(t.height({18300,23200})>0);assert(t.height({18400,18000})==0);}
