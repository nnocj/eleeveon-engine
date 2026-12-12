#include "eleeveon/engine/PlanetaryFrame.hpp"
#include <cassert>
#include <cmath>
int main(){using namespace eleeveon::engine::planet;Planet p;auto v=position(p,atlasToGeo(p,3100,1600,5));auto q=geoToAtlas(p,geographic(p,v));assert(std::abs(q.x-3100)<.001&&std::abs(q.z-1600)<.001);auto moving=rotateToInertial(p,v,-60);q=geoToAtlas(p,geographic(p,rotateToInertial(p,moving,60)));assert(std::abs(q.x-3100)<.001&&std::abs(q.z-1600)<.001);}
