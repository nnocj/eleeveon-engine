#include "eleeveon/engine/VehicleContact.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){VehicleFootprint a{0,0,0,1.8f,4.5f},b{2,0,0,1.8f,4.5f};assert(vehicleContactDepth(a,b)<0);b.x=1.7f;assert(vehicleContactDepth(a,b)>0);b={0,4.6f,0,1.8f,4.5f};assert(vehicleContactDepth(a,b)<0);b.z=4.4f;assert(vehicleContactDepth(a,b)>0);b={3,0,0,2.55f,11};assert(vehicleContactDepth(a,b)<0);b={0,0,1.5707963f,1.8f,4.5f};assert(vehicleContactDepth(a,b)>0);b={1.7f,0,0,1.8f,4.5f};auto next=a;next.x=-.2f;assert(!vehicleMoveBlocked(a,next,b));next.x=.05f;assert(vehicleMoveBlocked(a,next,b));}
