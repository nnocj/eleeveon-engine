#pragma once
#include "Types.hpp"
#include <vector>
namespace labadi::physics {
struct Box {Vec2 center{};float halfWidth=0,halfHeight=0;};
float pointSegmentDistance(Vec2 point,Vec2 a,Vec2 b);
bool circleBox(Vec2 point,float radius,const Box& box);
bool overlaps(const Box& a,const Box& b,float clearance=0);
Vec2 slide(Vec2 origin,Vec2 desired,float radius,const std::vector<Box>& walls);
}
