#include "eleeveon/engine/CameraClearance.hpp"
#include "eleeveon/engine/CharacterGeometry.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){assert(cameraClearance(10,[](float){return false;})==1);float f=cameraClearance(10,[](float t){return t>=.5f;});assert(f<.5f&&f>.4f);assert(cameraRecovery(1,f,.016f)==f);assert(cameraRecovery(f,1,.016f)>f);AirPose a;a.step(false,.1f);assert(a.airborne>0);a.step(true,.1f);assert(a.landing==1);a.step(true,.1f);assert(a.landing<1);auto d=humanDesign(1);auto p=humanPose(d,0,0,0,0,1);auto q=humanPose(d,0,0);assert(p.knee[0].z>q.knee[0].z);}
