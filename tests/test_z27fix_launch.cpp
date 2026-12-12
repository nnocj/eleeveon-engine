#include "eleeveon/engine/Aerospace.hpp"
#include <cassert>
#include <cstdio>
int main(){using namespace eleeveon::engine::space;for(int i=0;i<int(vehicles.size());++i){Flight f;assert(f.selectVehicle(i));f.launched=f.automatic=true;for(int j=0;j<150000&&!f.failed&&!f.orbit;++j)f.step(.02);assert(f.orbit&&!f.failed&&f.separated&&f.stage==1);assert(f.periapsis()>195000&&f.apoapsis()<205000);assert(f.fuel>0&&f.throttle==0&&!f.automatic);printf("%s: fuel %.0f kg, Pe %.1f km, Ap %.1f km\n",vehicles[i].name,f.fuel,f.periapsis()/1000,f.apoapsis()/1000);}Flight f;f.reset();f.launched=f.automatic=true;f.fuel=0;f.step(.02);assert(f.stage==1);f.fuel=0;f.step(.02);assert(!f.automatic&&!f.orbit&&f.throttle==0);}
