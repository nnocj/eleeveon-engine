#include "TransferSceneGeometry.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Flight f;f.reset();f.orbit=true;f.launched=true;f.fuel=1e9;Transfer t;TransferExecution e;assert(e.begin(t,7,f,0));auto a=transferSceneGeometry(t,e);e.step(t,f,t.duration*.5);auto b=transferSceneGeometry(t,e);assert(norm(b.home)>norm(a.home));assert(norm(b.destination)<norm(a.destination));assert(std::abs(norm(b.forward)-1)<1e-9);e.step(t,f,t.duration);auto c=transferSceneGeometry(t,e);assert(std::abs(norm(c.destination)-celestial[7].radius-200000)<1);assert(e.beginReturn(t,f,0));auto d=transferSceneGeometry(t,e);e.step(t,f,t.duration*.5);auto g=transferSceneGeometry(t,e);assert(norm(g.home)<norm(d.home));assert(norm(g.destination)>norm(d.destination));}
