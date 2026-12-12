#include "eleeveon/engine/CharacterGeometry.hpp"
#include <cassert>
#include <cmath>
using namespace eleeveon::engine;
int main(){for(unsigned i=0;i<1000;++i){auto d=humanDesign(i);assert(d.height>=1.5f&&d.height<=1.91f);assert(d.skin<5);auto p=humanPose(d,0,0);assert(p.head.y>p.neck.y&&p.neck.y>p.pelvis.y);assert(p.foot[0].y>=0);auto w=humanPose(d,1.57f,1);assert(w.knee[0].z*w.knee[1].z<0);assert(std::abs(w.hand[0].z-w.hand[1].z)>.01f);}}
