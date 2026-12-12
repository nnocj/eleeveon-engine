#include "eleeveon/engine/CapsuleGuidance.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
using namespace eleeveon::engine::planet;
int main(){Planet b;auto p=position(b,atlasToGeo(b,capsuleSiteX-5000,capsuleSiteZ,30000));auto f=frame(b,geographic(b,p));auto air=f.south*1000-f.up*200;auto a=capsuleEntrySteering(b,p,air,0,2000,10);assert(dot(a,f.east)>0);assert(norm(a)<=3.000001);assert(std::abs(dot(a,air))<1e-7);assert(norm(capsuleEntrySteering(b,p,{},0,2000,10))==0);}
