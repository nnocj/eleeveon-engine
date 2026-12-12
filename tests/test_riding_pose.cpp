#include "eleeveon/engine/CharacterGeometry.hpp"
#include <cassert>
int main(){using namespace eleeveon::engine;auto d=humanDesign(0);auto p=ridingPose(d,true);assert(p.head.y>p.pelvis.y);assert(p.knee[0].z>p.hip[0].z);assert(p.hand[1].z>p.elbow[1].z);assert(p.foot[0].x<0&&p.foot[1].x>0);assert(ridingPose(d,false).foot[0].z>p.foot[0].z);}
