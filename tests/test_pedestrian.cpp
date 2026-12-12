#include "eleeveon/engine/PedestrianAI.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){RoadSurface r;r.sections=roadSections({{0,0},{1000,0}});r.width=60;Pedestrian p;p.distance=10;pedestrianPose(p,r);auto old=p.distance;pedestrianStep(p,r,.1f,[](auto){return true;});assert(p.distance>old&&p.motion==1);old=p.distance;pedestrianStep(p,r,.1f,[](auto){return false;});assert(p.distance==old&&p.motion==0);p.distance=pedestrianLength(r);pedestrianStep(p,r,.1f,[](auto){return true;});assert(p.direction==-1);}
