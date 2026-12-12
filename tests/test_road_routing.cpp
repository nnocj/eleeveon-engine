#include "eleeveon/engine/RoadRouting.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){std::vector<RouteRoad> r{{0,1,1,{{0,0},{10,0},{10,10}}},{0,1,0,{{10,10},{20,10}}},{2,1,1,{{5,-5},{5,5}}}};assert(roadRoute(r,{0,0},{20,10}).size()==4);assert(roadRoute(r,{20,10},{0,0}).empty());assert(roadRoute(r,{0,0},{5,5}).empty());assert(roadRoute({}, {0,0},{1,1}).empty());}
