#pragma once
#include "Types.hpp"
#include <string>
#include <vector>
namespace labadi::roads {
struct Road {std::string id,kind;int level=0;std::vector<Vec2> path;};
struct Diagnostics {int roads=0,isolatedEnds=0,connectedEnds=0,intersections=0;};
float widthFor(const std::string& kind);
std::vector<Vec2> roundedPath(const std::vector<Vec2>& path,int subdivisions=5);
float distanceToRoad(Vec2 p,const Road&r);
bool pathNearBox(const Road&r,Vec2 center,float halfWidth,float halfHeight,float clearance);
Diagnostics diagnose(const std::vector<Road>& roads,float connectionTolerance=85.f);
}
