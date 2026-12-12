#include "eleeveon/engine/PassengerAnnouncements.hpp"
#include "eleeveon/engine/ContinentalAirportServices.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine::planet;
int main(){using namespace infrastructure;using namespace aviation_global;for(auto s:sites){assert(s.runwayLength>=3600);for(size_t i=0;i<stands.size();++i){auto st=stands[i];auto d=eleeveon::engine::aviation::design(st.model);for(double x:{st.x-d.span*.5,st.x+d.span*.5})for(double z:{st.z-d.length*.5,st.z+d.length*.5})assert(onApron(s,{x,z},5));for(size_t j=i+1;j<stands.size();++j)assert(std::abs(st.z-stands[j].z)>50);}}
 Flight f;RunwayDeparture d;RunwayArrival a;PassengerCallState s;assert(s.update(passengerCue(f,d,a,true))==0);assert(s.update(0)==-1);d.phase=RunwayDeparture::Phase::Roll;assert(s.update(passengerCue(f,d,a,false))==1);d.phase=RunwayDeparture::Phase::Climb;assert(passengerCue(f,d,a,false)==2);f.state=State::Cruise;assert(passengerCue(f,d,a,false)==3);a.phase=RunwayArrival::Phase::Final;assert(passengerCue(f,d,a,false)==4);a.phase=RunwayArrival::Phase::Taxi;assert(passengerCue(f,d,a,false)==5);a.phase=RunwayArrival::Phase::Parked;assert(passengerCue(f,d,a,false)==6);f.route.type=Class::Cargo;assert(passengerCue(f,d,a,false)==-1);std::cout<<"8 stand envelopes and 7 passenger phase cues verified\n";}
