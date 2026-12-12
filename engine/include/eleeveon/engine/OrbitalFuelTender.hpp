#pragma once
#include "TransferExecution.hpp"
#include "RobotFuelIndustry.hpp"
#include <array>
namespace eleeveon::engine::space {
// A prepositioned, co-orbiting service tender. Local relative-motion abstraction,
// independent finite inventory for each body; never injects propellant in transit.
struct OrbitalFuelTender {
 enum class Phase {Idle,Approach,Connected,Departure,Complete,Aborted};
 Phase phase=Phase::Idle; int body=-1; double range=80.,rate=0.,delivered=0.;
 std::array<double,bodyCount> stock=[] {std::array<double,bodyCount> a{};a.fill(500000.);return a;}();
 RobotFuelIndustry industry{};
 void advanceIndustry(double days){industry.advance(days,stock);}
 static constexpr double contactRange=9.,dispatchRange=80.,transferRate=2000.; // paced service kg/gameplay second
 bool active()const{return phase==Phase::Approach||phase==Phase::Connected||phase==Phase::Departure;}
 static int location(const Flight& f,const Transfer& t,const TransferExecution& e){
  if(!f.launched||f.stage!=1||f.failed||f.landed||f.returning||f.rendezvous||f.throttle>.001||t.active||!std::isfinite(f.fuel)||f.fuel<0)return -1;
  if(t.arrived){return e.captured&&e.parking.valid&&!e.homeward&&e.parking.body==t.destination&&validBody(t.destination)&&norm(e.parking.p)>celestial[t.destination].radius+100000.?t.destination:-1;}
  return f.orbit&&f.altitude()>150000&&f.periapsis()>120000?2:-1;
 }
 bool request(const Flight& f,const Transfer& t,const TransferExecution& e){
  int b=location(f,t,e);if(active()||b<0||f.fuel>=f.stageSpec(1).propellant-.01||stock[b]<=0)return false;
  body=b;phase=Phase::Approach;range=dispatchRange;delivered=rate=0;return true;
 }
 void cancel(){if(active()){phase=Phase::Aborted;rate=0;}}
 void step(Flight& f,const Transfer& t,const TransferExecution& e,double dt){
  if(!active()||!std::isfinite(dt)||dt<=0)return;
  if(location(f,t,e)!=body){cancel();return;}
  dt=std::min(dt,.25);rate=0;
  if(phase==Phase::Approach){range=std::max(contactRange,range-std::clamp((range-contactRange)*.35,.25,4.)*dt);if(range<=contactRange)phase=Phase::Connected;return;}
  if(phase==Phase::Connected){double capacity=f.stageSpec(1).propellant;double amount=std::max(0.,std::min({transferRate*dt,stock[body],capacity-f.fuel}));f.fuel+=amount;stock[body]-=amount;delivered+=amount;rate=amount/dt;if(f.fuel>=capacity-.01||stock[body]<=.01){phase=Phase::Departure;rate=0;}return;}
  range=std::min(dispatchRange,range+4.*dt);if(range>=dispatchRange)phase=Phase::Complete;
 }
 const char* status()const{switch(phase){case Phase::Approach:return "Fuel tender approaching";case Phase::Connected:return "Docked fuel tender - transferring";case Phase::Departure:return "Fuel tender disconnecting";case Phase::Complete:return "Fuel tender departed - service complete";case Phase::Aborted:return "Fuel service cancelled";default:return "Orbital fuel tender available";}}
};
inline TransferPlan outboundPreview(int body,const Flight& f,double epoch){Transfer t;if(!t.begin(body,f))return {};return localBurnBudget(planTransfer(t,f,epoch),f,2,body,celestial[2].radius+std::max(200000.,f.altitude()),celestial[body].radius+200000.);}
inline double minimumTransferFuel(const TransferPlan& p,const Flight& f){return p.valid&&p.exhaust>0?f.dry*std::expm1((p.departure+p.arrival)/p.exhaust):INFINITY;}
}
