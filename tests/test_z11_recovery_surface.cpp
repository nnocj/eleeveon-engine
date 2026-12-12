#include "eleeveon/engine/Aerospace.hpp"
#include <cassert>
using namespace eleeveon::engine;
using namespace eleeveon::engine::space;
int main(){Planet b; for(double t:{0.,1200.,40000.}){auto p=rotateToInertial(b,position(b,atlasToGeo(b,aerospaceRunwayX,aerospaceTouchdownZ,20)),-t);assert(std::abs(recoverySurface(b,p,t)-aerospaceRunwayElevation)<.01);auto q=surfaceFlightPosition(b,p,t);assert(std::abs(q.x-aerospaceRunwayX)<.001);assert(std::abs(q.z-aerospaceTouchdownZ)<.001);} Flight f;f.selectVehicle(1);f.launched=true;f.returning=true;f.shuttleRollout=true;f.p=position(b,atlasToGeo(b,aerospaceRunwayX,aerospaceTouchdownZ,3));auto frame0=frame(b,geographic(b,f.p));f.v=frame0.south*70+Vec{-f.p.z,0,f.p.x}*(2*pi/b.rotationPeriod);for(int i=0;i<30000&&!f.landed&&!f.failed;++i)f.step(.02);assert(f.landed&&!f.failed);assert(std::abs(f.altitude()-3)<.01);}
