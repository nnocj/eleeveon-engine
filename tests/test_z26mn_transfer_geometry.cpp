#include "eleeveon/engine/TransferCameraGeometry.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){for(int b=0;b<bodyCount;++b){if(b==homeBody)continue;auto a=transferCameraGeometry(b,0,200000),m=transferCameraGeometry(b,.5,200000),z=transferCameraGeometry(b,1,200000);assert(a.originDistance<m.originDistance&&m.originDistance<z.originDistance);assert(a.destinationDistance>m.destinationDistance&&m.destinationDistance>z.destinationDistance);assert(z.destinationDistance>celestial[b].radius);}}
