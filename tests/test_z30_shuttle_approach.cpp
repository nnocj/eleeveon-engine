#include "eleeveon/engine/Aerospace.hpp"
#include <cassert>
using namespace eleeveon::engine; using namespace eleeveon::engine::space;
int main(){Planet b;auto g=atlasToGeo(b,aerospaceRunwayX,aerospaceTouchdownZ,20);auto f=frame(b,g);auto a=shuttleApproach(b,f.origin,f.south*80,0);assert(a.aligned&&a.onRunway&&a.remainingRunway>a.stoppingDistance);g=atlasToGeo(b,aerospaceRunwayX+100,aerospaceRunwayNorth-500,200);f=frame(b,g);a=shuttleApproach(b,f.origin,f.south*80,0);assert(!a.aligned&&!a.onRunway&&dot(a.steering,f.east)<0);g=atlasToGeo(b,aerospaceRunwayX,aerospaceRunwaySouth-500,20);f=frame(b,g);a=shuttleApproach(b,f.origin,f.south*(-80),0,-1);assert(a.aligned&&a.onRunway&&a.remainingRunway>a.stoppingDistance);assert(!safeShuttleTouchdown(a,70));}
