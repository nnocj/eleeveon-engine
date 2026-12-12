#include "TransferSceneGeometry.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Flight f;f.reset();f.orbit=true;f.launched=true;f.fuel=1e9;Transfer t;TransferExecution e;assert(e.begin(t,7,f,0));e.step(t,f,t.duration*.999999);auto before=transferSceneGeometry(t,e);e.step(t,f,t.duration);auto after=transferSceneGeometry(t,e);assert(norm(before.destination-after.destination)<10000);assert(norm(after.home-after.destination)>3.8e8);auto initial=after;e.parking.step(1000);auto later=transferSceneGeometry(t,e);assert(norm((later.destination-later.home)-(initial.destination-initial.home))>100000);assert(e.beginReturn(t,f,0));e.step(t,f,t.duration*.5);auto mid=transferSceneGeometry(t,e);assert(norm(mid.home-mid.destination)>3.8e8);}
