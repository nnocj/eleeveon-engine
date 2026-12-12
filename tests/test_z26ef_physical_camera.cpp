#include "eleeveon/engine/PhysicalOrbitCamera.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){assert(physicalChaseDistance(0,6371000,1.05,62)==62);assert(physicalChaseDistance(200000,6371000,1.05,62)>70000);assert(physicalChaseDistance(200000,6371000,12,62)>19000000);assert(localRenderScale(100000)==.001);}
