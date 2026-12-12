#pragma once
#include "LocalBurnBudget.hpp"
namespace eleeveon::engine::space {
struct RoundTripBudget { double outbound=0, inbound=0, recovery=0, reserve=0, fuelRequired=0; bool valid=false, affordable=false; };
// Orbital round trip only: no surface landing/ascent allowance. Same-stage estimate.
inline RoundTripBudget roundTripBudget(const Transfer& t,const Flight& f,const TransferPlan& out,double epoch){
 RoundTripBudget b; if(!out.valid||!validBody(t.destination)||t.destination==2||f.dry<=0||f.fuel<0)return b;
 Transfer back=t; std::swap(back.startRadius,back.endRadius); back.origin=t.destination;back.destination=2;
 auto p=localBurnBudget(planTransfer(back,f,epoch),f,t.destination,2,celestial[t.destination].radius+200000.,celestial[2].radius+200000.);
 if(!p.valid)return b;
 b.outbound=out.departure+out.arrival; b.inbound=p.departure+p.arrival;
 const double r=celestial[2].radius+200000., rp=celestial[2].radius-15000., mu=6.67430e-11*celestial[2].mass;
 b.recovery=std::sqrt(mu/r)-std::sqrt(mu*(2/r-2/(r+rp)));
 b.reserve=.1*(b.outbound+b.inbound+b.recovery);
 const double chemical=f.stageSpec(f.stage).exhaust;
 const double ratio=1.1*(b.outbound/out.exhaust+b.inbound/p.exhaust+b.recovery/chemical);
 b.valid=std::isfinite(ratio)&&ratio>=0; if(!b.valid)return b;
 b.fuelRequired=(f.dry+f.fuel)*(-std::expm1(-ratio)); b.affordable=ratio<=std::log1p(f.fuel/f.dry);return b;
}
}
