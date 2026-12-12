#pragma once
#include "Interplanetary.hpp"
namespace eleeveon::engine::space {
struct TransferPlan {
 double departure=0, arrival=0, wait=0, fuelRequired=0, availableDeltaV=0, exhaust=0;
 bool valid=false, affordable=false;
};
// Circular coplanar patched-conic estimate; burns are not executed here.
inline TransferPlan planTransfer(const Transfer& t,const Flight& f,double epoch){
 TransferPlan p; if(t.duration<=0||t.startRadius<=0||t.endRadius<=0||t.mu<=0||!std::isfinite(epoch)||f.dry<=0||f.fuel<0)return p;
 const double a=(t.startRadius+t.endRadius)/2;
 p.departure=std::abs(std::sqrt(t.mu*(2/t.startRadius-1/a))-std::sqrt(t.mu/t.startRadius));
 p.arrival=std::abs(std::sqrt(t.mu/t.endRadius)-std::sqrt(t.mu*(2/t.endRadius-1/a)));
 const double n1=std::sqrt(t.mu/std::pow(t.startRadius,3)),n2=std::sqrt(t.mu/std::pow(t.endRadius,3));
 if(t.destination!=7&&t.origin!=7){if(!isPlanet(t.origin)||!isPlanet(t.destination)||std::abs(n2-n1)<1e-20)return p;double phase=pi-n2*t.duration-(n2-n1)*epoch-(configuredLongitude[t.destination]-configuredLongitude[t.origin]); double direction=n2>n1?1:-1; double angle=std::fmod(direction*phase,2*pi);if(angle<0)angle+=2*pi;p.wait=angle/std::abs(n2-n1);}
 const double exhaust=f.stageSpec(f.stage).exhaust;
 p.exhaust=exhaust;p.availableDeltaV=exhaust*std::log1p(f.fuel/f.dry);
 p.fuelRequired=(f.dry+f.fuel)*(-std::expm1(-(p.departure+p.arrival)/exhaust));
 p.valid=true;p.affordable=p.departure+p.arrival<=p.availableDeltaV;return p;
}
}
