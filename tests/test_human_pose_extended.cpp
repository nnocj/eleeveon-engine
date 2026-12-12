#include "eleeveon/engine/CharacterGeometry.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){auto d=humanDesign(42);auto idle=humanPose(d,0,0);auto crouch=humanPose(d,0,0,0,1);assert(crouch.head.y<idle.head.y-.2f);auto walk=humanPose(d,1.57f,1);auto run=humanPose(d,1.57f,1,1);assert(std::abs(run.knee[0].z)>std::abs(walk.knee[0].z));for(int i=0;i<100;++i){auto p=humanPose(d,i*.1f,1,1,1);for(auto f:p.foot)assert(std::isfinite(f.y)&&f.y>=0);}}
