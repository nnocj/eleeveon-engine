#include "eleeveon/engine/CoastTriangulation.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){Coast p={{0,0},{10,0},{10,10},{7,10},{7,3},{3,3},{3,10},{0,10}};for(int i=0;i<2;++i){auto ts=triangulateCoast(p);assert(ts.size()==6);double area=0;for(auto t:ts){auto a=p[t[0]],b=p[t[1]],c=p[t[2]];area+=std::abs(coastCross(a,b,c))/2;assert(inside({(a.x+b.x+c.x)/3,(a.z+b.z+c.z)/3},p));}assert(std::abs(area-72)<1e-6);std::reverse(p.begin(),p.end());}assert(triangulateCoast({{0,0},{10,10},{0,10},{10,0}}).empty());assert(triangulateCoast({{0,0},{10,0},{10,0},{0,10}}).empty());}
