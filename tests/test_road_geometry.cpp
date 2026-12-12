#include "eleeveon/engine/RoadGeometry.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){auto s=roadSections({{0,0},{100,0},{100,100}},30);assert(s.size()==9);assert(s.back().distance==200);auto p=roadEdge(s[4],10);assert(std::abs(p.x-90)<.01&&std::abs(p.z-10)<.01);assert(roadSections({{0,0},{0,0}}).empty());}
