#pragma once
#include "ConnectedAirportJourney.hpp"
namespace eleeveon::engine::planet::aviation_global {
// Scheduled operations have their own finite fuel inventory. Only airports
// in the scheduled timetable receive an initial allocation; passenger booking
// retains the separate full-network ConnectedDispatch defaults.
inline ConnectedDispatch scheduledDispatch(){
 ConnectedDispatch supply;const auto initial=supply.depot;supply.depot.fill(0.);
 for(const auto& route:services){supply.depot[route.from]=initial[route.from];supply.depot[route.to]=initial[route.to];}
 return supply;
}
// Isolated operations simulation. A single active movement reservation is
// deliberately conservative until the three airports have multiple physical
// stands, a holding controller and a shared main-world traffic authority.
struct AirlineOperations {
 enum class Status {Scheduled,Queued,Active,Arrived,Cancelled,Blocked};
 struct Tail {int airport=0;Class type=Class::Passenger;double fuel=0,ready=0;bool unavailable=false;};
 struct Row {double next=0,due=-1,lastDelay=0;unsigned launched=0,arrived=0,cancelled=0;Status status=Status::Scheduled;};
 std::array<Tail,12> fleet{};std::array<Row,services.size()> rows{};
 ConnectedDispatch supply=scheduledDispatch();Flight flight;RunwayDeparture departure;RunwayArrival arrival;
 double now=0,carry=0,turnaroundUntil=0;int activeRow=-1,activeTail=-1;bool initialized=false,blocked=false;
 unsigned completed=0,cancelled=0;const char* notice="No movement clearance issued";
 static constexpr double tickSeconds=30.,daySeconds=86400.,turnaround=900.;
 void start(double epoch=0){*this={};now=std::isfinite(epoch)&&epoch>=0?epoch:0.;initialized=true;for(size_t i=0;i<rows.size();++i)rows[i].next=nextDeparture(services[i],now);for(int i=0;i<int(fleet.size());++i)fleet[i]={i/4,(i%4<2)?Class::Passenger:Class::Cargo,0,now,false};}
 bool reserved(int airport)const{return activeRow>=0&&(services[activeRow].from==airport||services[activeRow].to==airport);}
 const char* movement()const{if(blocked)return notice;if(activeRow<0)return "No active movement";if(arrival.phase==RunwayArrival::Phase::Parked)return "Parked - turnaround clearance";if(departure.active())return departure.label();if(arrival.active())return arrival.label();return label(flight.state);}
 static const char* statusLabel(Status s){switch(s){case Status::Queued:return "Queued";case Status::Active:return "Active";case Status::Arrived:return "Arrived";case Status::Cancelled:return "Cancelled";case Status::Blocked:return "Blocked";default:return "Scheduled";}}
 void miss(Row& row){++row.cancelled;++cancelled;row.due=-1;if(row.status!=Status::Active&&row.status!=Status::Blocked)row.status=Status::Cancelled;}
 void fail(const char* why){blocked=true;notice=why;rows[activeRow].status=Status::Blocked;fleet[activeTail].unavailable=true;}
 void enqueue(){for(size_t i=0;i<rows.size();++i){auto& r=rows[i];if(r.due>=0&&now-r.due>=daySeconds)miss(r);if(now+1e-7>=r.next){if(r.due>=0)miss(r);r.due=r.next;r.next+=daySeconds;if(int(i)!=activeRow)r.status=Status::Queued;}}}
 void launch(){if(activeRow>=0||blocked)return;int chosen=-1,tail=-1;double earliest=std::numeric_limits<double>::infinity();
  for(int i=0;i<int(rows.size());++i){auto& r=rows[i];if(r.due<0)continue;auto s=services[i];auto p=plan(s.from,s.to,s.type);if(!p.valid||RunwayDeparture::dispatchFuel(p)>profile(s.type).capacity){miss(r);continue;}int candidate=-1;for(int j=0;j<int(fleet.size());++j){auto& t=fleet[j];if(!t.unavailable&&t.airport==s.from&&t.type==s.type&&t.ready<=now&&std::max(0.,RunwayDeparture::dispatchFuel(p)-t.fuel)<=supply.depot[s.from]){candidate=j;break;}}if(candidate>=0&&r.due<earliest){chosen=i;tail=candidate;earliest=r.due;}}
  if(chosen<0)return;auto s=services[chosen];auto p=plan(s.from,s.to,s.type);auto next=gateAircraft(s.from,s.type);next.fuel=fleet[tail].fuel;RunwayDeparture d;
  if(!supply.begin(next,d,p,true)){miss(rows[chosen]);notice="Departure clearance denied";return;}
  flight=next;departure=d;arrival={};activeRow=chosen;activeTail=tail;fleet[tail].airport=-1;fleet[tail].fuel=0;auto& r=rows[chosen];r.lastDelay=now-r.due;r.due=-1;++r.launched;r.status=Status::Active;notice="Exclusive origin and destination movement clearance";turnaroundUntil=0;
 }
 void advanceMovement(){if(activeRow<0||blocked)return;
  if(arrival.phase==RunwayArrival::Phase::Parked){if(now>=turnaroundUntil){auto& t=fleet[activeTail];t.airport=flight.route.to;t.fuel=flight.fuel;t.ready=now;auto& r=rows[activeRow];r.status=r.due>=0?Status::Queued:Status::Arrived;++r.arrived;++completed;activeRow=activeTail=-1;flight={};departure={};arrival={};notice="Movement clearance released after turnaround";}return;}
  if(departure.active())departure.step(flight,tickSeconds);
  else if(flight.state==State::Cruise)flight.step(tickSeconds);
  else if(flight.state==State::ArrivalHold){if(arrival.phase==RunwayArrival::Phase::Idle){if(!arrival.begin(flight)){fail("Approach rejected - clearance retained");return;}}if(arrival.active())arrival.step(flight,tickSeconds);}
  if(departure.phase==RunwayDeparture::Phase::Rejected||arrival.phase==RunwayArrival::Phase::Rejected||flight.state==State::TerrainConflict||flight.state==State::FuelExhausted||flight.state==State::ForcedContact){fail("Flight fault - movement clearance retained");return;}
  if(arrival.phase==RunwayArrival::Phase::Parked){if(!RampService::parked(flight,arrival)||flight.fuel<flight.reserveFuel()){fail("Parking or reserve check failed");return;}turnaroundUntil=now+turnaround;}
 }
 void step(double seconds){if(!initialized||!std::isfinite(seconds)||seconds<=0||blocked)return;carry+=std::min(seconds,240.);while(carry+1e-8>=tickSeconds&&!blocked){carry=std::max(0.,carry-tickSeconds);now+=tickSeconds;advanceMovement();enqueue();launch();}}
 double totalFuel()const{double total=activeTail>=0?flight.fuel:0.;for(auto t:fleet)total+=t.fuel;for(double d:supply.depot)total+=d;return total;}
};
}
