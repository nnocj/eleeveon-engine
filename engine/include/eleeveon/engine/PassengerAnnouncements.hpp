#pragma once
#include "IntercontinentalDeparture.hpp"
namespace eleeveon::engine::planet::aviation_global {
// Phase-driven passenger safety calls, independent of accelerated world time.
// Only issue events for the occupied passenger aircraft, not cargo/private flights.
inline constexpr int passengerCallCount=7;
inline constexpr const char* passengerCalls[passengerCallCount]={
 "Welcome aboard. Please take your seat, fasten your seat belt and keep the aisle clear.",
 "Cabin crew, prepare for takeoff. Please remain seated with your seat belt fastened.",
 "We are climbing. Please remain seated until the aircraft has reached cruising altitude.",
 "We have reached cruise. Keep your seat belt fastened whenever seated.",
 "We are preparing to land. Please secure your belongings and fasten your seat belt.",
 "Welcome to our destination. Please remain seated until the aircraft has stopped at the stand.",
 "The aircraft is parked. Check your belongings and follow the crew instructions to disembark."
};
inline int passengerCue(const Flight& f,const RunwayDeparture& d,const RunwayArrival& a,bool planning){
 if(f.route.type!=Class::Passenger)return -1;
 if(a.phase==RunwayArrival::Phase::Parked)return planning?0:6;
 if(a.phase==RunwayArrival::Phase::Rollout||a.phase==RunwayArrival::Phase::Taxi)return 5;
 if(a.phase==RunwayArrival::Phase::Reposition||a.phase==RunwayArrival::Phase::Final)return 4;
 if(f.state==State::Cruise)return 3;
 if(d.phase==RunwayDeparture::Phase::Climb)return 2;
 if(d.phase==RunwayDeparture::Phase::Roll)return 1;
 if(d.phase==RunwayDeparture::Phase::Taxi||planning)return 0;
 return -1;
}
struct PassengerCallState {int previous=-1;int update(int cue){if(cue==previous)return -1;previous=cue;return cue;}};
}
