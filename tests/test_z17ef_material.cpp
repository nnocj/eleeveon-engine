#include "eleeveon/engine/PlanetMaterial.hpp"
#include <cassert>
int main(){using namespace eleeveon::engine::space;for(int b=0;b<8;++b)for(int i=-15;i<=15;++i){auto a=planetMaterial(b,i*.1,2,1),d=planetMaterial(b,i*.1,2,0);assert(a.r>=d.r&&a.g>=d.g&&a.b>=d.b);assert(a.r<=255&&a.g<=255&&a.b<=255&&d.r>=0);} }
