#include "eleeveon/engine/TrafficAI.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){RoadSurface r;r.sections=roadSections({{0,0},{0,2000}});r.heights.resize(r.sections.size(),2);r.width=80;TrafficAgent a;a.distance=20;trafficPose(a,r);assert(a.vehicle.height==2);for(int i=0;i<100;i++)trafficAdvance(a,r,.05f,100);assert(a.distance>20);float d=a.distance;trafficAdvance(a,r,.1f,1);assert(a.distance==d);assert(trafficGreen(0,40));assert(!trafficGreen(0,10));assert(trafficTarget(3,12)==0);}
