#include "eleeveon/engine/CapsuleGuidance.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
using namespace eleeveon::engine::planet;
int main(){Planet b; auto p=position(b,atlasToGeo(b,capsuleSiteX-100,capsuleSiteZ,1000)); auto f=frame(b,geographic(b,p)); auto g=capsuleGuidance(b,p,{},0,1); assert(g.range>99&&g.range<101); assert(dot(g.acceleration,f.east)>0); assert(norm(g.acceleration)<=1.500001); assert(norm(capsuleGuidance(b,p,{},0,0).acceleration)==0); auto rotated=rotateToInertial(b,p,-1234); assert(std::abs(capsuleGuidance(b,rotated,{},1234,1).range-g.range)<.001);}
