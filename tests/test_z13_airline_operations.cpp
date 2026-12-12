#include "eleeveon/engine/AirlineOperations.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::planet;using namespace aviation_global;
int main(){AirlineOperations ops;ops.start(0);assert(ops.fleet.size()==12&&ops.totalFuel()==3000000.);for(int a=0;a<airportCount;++a)assert(ops.supply.depot[a]==(a<3?1000000.:0.));
 ConnectedDispatch passengerSupply;for(double depot:passengerSupply.depot)assert(depot==1000000.);
 ops.supply.depot[0]=1.;ops.start(0);assert(ops.totalFuel()==3000000.);
 double prior=ops.totalFuel();unsigned movements=0;bool departed=false,cruised=false,approached=false,parked=false;int lastTail=-1;
 for(int i=0;i<1500;++i){ops.step(240);assert(!ops.blocked);assert(ops.totalFuel()<=prior+1e-6);prior=ops.totalFuel();int missing=0;for(auto t:ops.fleet){if(t.airport<0)++missing;assert(t.fuel>=0&&t.fuel<=profile(t.type).capacity);}assert(missing==(ops.activeTail>=0?1:0));if(ops.activeRow>=0){auto s=services[ops.activeRow];assert(ops.reserved(s.from)&&ops.reserved(s.to)&&!ops.reserved(3-s.from-s.to));assert(ops.flight.route.type==s.type);assert(ops.activeTail>=0);if(lastTail<0)++movements;lastTail=ops.activeTail;departed|=ops.departure.active();cruised|=ops.flight.state==State::Cruise;approached|=ops.arrival.active();parked|=ops.arrival.phase==RunwayArrival::Phase::Parked;}else lastTail=-1;}
 assert(ops.completed>=5&&ops.cancelled>0&&departed&&cruised&&approached&&parked);unsigned passenger=0,cargo=0,total=0;for(size_t i=0;i<ops.rows.size();++i){auto r=ops.rows[i];assert(r.arrived<=r.launched&&r.lastDelay>=0&&r.next>ops.now);total+=r.arrived;(services[i].type==Class::Passenger?passenger:cargo)+=r.arrived;}assert(total==ops.completed&&passenger&&cargo);std::cout<<ops.completed<<" completed ("<<passenger<<" passenger, "<<cargo<<" cargo), "<<ops.cancelled<<" expired timetable entries; fuel remaining "<<ops.totalFuel()<<"\n";
 AirlineOperations noFuel;noFuel.start(0);noFuel.supply.depot.fill(0.);for(int i=0;i<800;++i)noFuel.step(240);assert(noFuel.activeRow<0&&noFuel.completed==0&&noFuel.cancelled>0&&noFuel.totalFuel()==0);
 AirlineOperations fault;fault.start(0);while(fault.activeRow<0)fault.step(240);auto id=fault.activeTail;auto row=fault.activeRow;fault.departure.phase=RunwayDeparture::Phase::Rejected;fault.step(30);assert(fault.blocked&&fault.activeTail==id&&fault.fleet[id].unavailable&&fault.rows[row].status==AirlineOperations::Status::Blocked);auto stamp=fault.now;fault.step(240);assert(fault.now==stamp&&fault.reserved(services[row].from));std::cout<<"Finite fleet, clearance, supply and fault checks passed\n";
}
