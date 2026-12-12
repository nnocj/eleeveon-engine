#include "eleeveon/engine/TransferSceneGeometry.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Transfer t{};t.startRadius=celestial[7].orbit;t.endRadius=celestial[2].radius+200000.;t.mu=6.67430e-11*celestial[2].mass;double a=(t.startRadius+t.endRadius)/2;t.duration=pi*std::sqrt(a*a*a/t.mu);t.destination=2;TransferExecution e{};e.homeward=true;e.origin=7;double previous=1e30;for(int i=0;i<=100;++i){assert(e.trajectory.sample(t,t.duration*i/100.));auto g=transferSceneGeometry(t,e);double r=norm(g.home);assert(r<=previous+1e-4);assert(std::abs(r-norm(e.trajectory.position))<1e-3);previous=r;}assert(std::abs(previous-t.endRadius)<1e-3);}
