#pragma once
#include "AirlineOperations.hpp"
namespace eleeveon::engine::planet::aviation_global {
// Operations preview: separate aircraft state, shared per-airport movement
// clearance. A destination is reserved before departure, avoiding a fictitious
// stationary airborne hold. The origin is released only after initial climb.
// Parked tails are inventory, NOT physical parking stands in the live scene.
struct ConcurrentAirlineOperations {
 using Status=AirlineOperations::Status;using Tail=AirlineOperations::Tail;using Row=AirlineOperations::Row;
 struct Movement {int row=-1,tail=-1;Flight flight{};RunwayDeparture departure{};RunwayArrival arrival{};double turnaroundUntil=0;bool fault=false;
  bool active()const{return row>=0;}
  const char* label()const{if(fault)return "Fault - clearance retained";if(arrival.phase==RunwayArrival::Phase::Parked)return "Parked / turnaround";if(departure.active())return departure.label();if(arrival.active())return arrival.label();return aviation_global::label(flight.state);}
 };
 static constexpr int limit=3;static constexpr double tickSeconds=30,daySeconds=86400,turnaround=900;
 std::array<Tail,12> fleet{};std::array<Row,services.size()> rows{};std::array<Movement,limit> movements{};std::array<int,3> clearance{{-1,-1,-1}};
 ConnectedDispatch supply=scheduledDispatch();double now=0,carry=0;bool initialized=false,blocked=false;unsigned completed=0,cancelled=0,peak=0;const char* notice="Awaiting timetable";
 void start(double epoch=0){*this={};now=std::isfinite(epoch)&&epoch>=0?epoch:0;initialized=true;for(size_t i=0;i<rows.size();++i)rows[i].next=nextDeparture(services[i],now);for(int i=0;i<int(fleet.size());++i)fleet[i]={i/4,(i%4<2)?Class::Passenger:Class::Cargo,0,now,false};}
 unsigned activeCount()const{unsigned n=0;for(const auto& m:movements)n+=m.active();return n;}
 bool rowActive(int row)const{for(const auto& m:movements)if(m.row==row)return true;return false;}
 bool reserved(int a)const{return a>=0&&a<3&&clearance[a]>=0;}
 static const char* statusLabel(Status s){return AirlineOperations::statusLabel(s);}
 void miss(Row& r){++r.cancelled;++cancelled;r.due=-1;if(r.status!=Status::Active&&r.status!=Status::Blocked)r.status=Status::Cancelled;}
 void enqueue(){for(int i=0;i<int(rows.size());++i){auto& r=rows[i];if(r.due>=0&&now-r.due>=daySeconds)miss(r);if(now+1e-7>=r.next){if(r.due>=0)miss(r);r.due=r.next;r.next+=daySeconds;if(!rowActive(i))r.status=Status::Queued;}}}
 void fail(int slot,const char* why){auto& m=movements[slot];m.fault=true;blocked=true;notice=why;rows[m.row].status=Status::Blocked;fleet[m.tail].unavailable=true;}
 void launch(){for(int slot=0;slot<limit;++slot){if(movements[slot].active())continue;int chosen=-1,tail=-1;double earliest=std::numeric_limits<double>::infinity();
  for(int i=0;i<int(rows.size());++i){auto& r=rows[i];if(r.due<0||rowActive(i))continue;auto s=services[i];if(reserved(s.from)||reserved(s.to))continue;auto p=plan(s.from,s.to,s.type);if(!p.valid||RunwayDeparture::dispatchFuel(p)>profile(s.type).capacity){miss(r);continue;}int candidate=-1;for(int j=0;j<int(fleet.size());++j){auto& t=fleet[j];if(!t.unavailable&&t.airport==s.from&&t.type==s.type&&t.ready<=now&&std::max(0.,RunwayDeparture::dispatchFuel(p)-t.fuel)<=supply.depot[s.from]){candidate=j;break;}}if(candidate>=0&&r.due<earliest){chosen=i;tail=candidate;earliest=r.due;}}
  if(chosen<0)break;auto s=services[chosen];auto p=plan(s.from,s.to,s.type);auto next=gateAircraft(s.from,s.type);next.fuel=fleet[tail].fuel;RunwayDeparture d;
  if(!supply.begin(next,d,p,true)){miss(rows[chosen]);notice="Dispatch validation rejected";continue;}
  auto& m=movements[slot];m={};m.row=chosen;m.tail=tail;m.flight=next;m.departure=d;clearance[s.from]=clearance[s.to]=slot;fleet[tail].airport=-1;fleet[tail].fuel=0;auto& r=rows[chosen];r.lastDelay=now-r.due;r.due=-1;++r.launched;r.status=Status::Active;notice="Origin and destination cleared";peak=std::max(peak,activeCount());
 }}
 void advanceMovement(int slot){auto& m=movements[slot];if(!m.active())return;auto s=services[m.row];auto& f=m.flight;auto& d=m.departure;auto& a=m.arrival;
  if(a.phase==RunwayArrival::Phase::Parked){if(now>=m.turnaroundUntil){auto& t=fleet[m.tail];t.airport=s.to;t.fuel=f.fuel;t.ready=now;auto& r=rows[m.row];r.status=r.due>=0?Status::Queued:Status::Arrived;++r.arrived;++completed;for(auto& c:clearance)if(c==slot)c=-1;m={};notice="Destination released after turnaround";}return;}
  if(d.active()){d.step(f,tickSeconds);if(d.phase==RunwayDeparture::Phase::Complete&&clearance[s.from]==slot)clearance[s.from]=-1;}
  else if(f.state==State::Cruise)f.step(tickSeconds);
  else if(f.state==State::ArrivalHold){if(clearance[s.to]!=slot){fail(slot,"Destination clearance lost");return;}if(a.phase==RunwayArrival::Phase::Idle&&!a.begin(f)){fail(slot,"Approach rejected - clearance retained");return;}if(a.active())a.step(f,tickSeconds);}
  if(d.phase==RunwayDeparture::Phase::Rejected||a.phase==RunwayArrival::Phase::Rejected||f.state==State::TerrainConflict||f.state==State::FuelExhausted||f.state==State::ForcedContact){fail(slot,"Flight fault - clearance retained");return;}
  if(a.phase==RunwayArrival::Phase::Parked){if(!RampService::parked(f,a)||f.fuel<f.reserveFuel()){fail(slot,"Parking or reserve check failed");return;}m.turnaroundUntil=now+turnaround;}
 }
 // Sampled conflict stop, not a continuous-time collision-avoidance autopilot.
 bool checkSeparation(){for(int i=0;i<limit;++i)if(movements[i].active())for(int j=i+1;j<limit;++j)if(movements[j].active()){const auto& a=movements[i].flight.location;const auto& b=movements[j].flight.location;if(global::distance(a,b)<5000&&std::abs(a.alt-b.alt)<300){fail(i,"Sampled aircraft separation conflict - operations paused");fail(j,notice);return false;}}return true;}
 void step(double seconds){if(!initialized||!std::isfinite(seconds)||seconds<=0||blocked)return;carry+=std::min(seconds,240.);while(carry+1e-8>=tickSeconds&&!blocked){carry=std::max(0.,carry-tickSeconds);now+=tickSeconds;for(int i=0;i<limit&&!blocked;++i)advanceMovement(i);if(!blocked&&checkSeparation()){enqueue();launch();checkSeparation();}}}
 double totalFuel()const{double total=0;for(const auto& m:movements)if(m.active())total+=m.flight.fuel;for(const auto& t:fleet)total+=t.fuel;for(double d:supply.depot)total+=d;return total;}
};
}
