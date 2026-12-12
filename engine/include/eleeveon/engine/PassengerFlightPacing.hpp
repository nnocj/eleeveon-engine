#pragma once
#include "ConnectedAirportJourney.hpp"
namespace eleeveon::engine::planet::aviation_global {
inline int nextAirport(int origin,int selected){int n=(selected+1)%airportCount;return n==origin?(n+1)%airportCount:n;}
inline int passengerFlightNumber(int from,int to){return 100+from*airportCount+to;}
// Simulate the actual geographic flight at normal aircraft speeds. Only the
// amount of simulated time per real second changes. Ordinary world time is 180x.
struct PassengerPacing {
 static double cruise(const Plan& p){return std::clamp(p.cruiseSeconds/110.,60.,480.);}
 static double departure(const RunwayDeparture& d){return d.phase==RunwayDeparture::Phase::Roll?5.:d.phase==RunwayDeparture::Phase::Climb?35.:(d.airport>0?35.:25.);}
 static double arrival(const RunwayArrival& a){return a.phase==RunwayArrival::Phase::Rollout?5.:a.phase==RunwayArrival::Phase::Taxi?(a.airport>0?35.:25.):35.;}
 // Re-evaluate the pace after each small simulated step, including changes
 // from taxi to takeoff and approach to rollout within a single frame.
 template<class Controller,class Rate> static void ground(Flight& f,Controller& controller,double realSeconds,Rate rate){
  double left=std::clamp(realSeconds,0.,.25);
  while(left>1e-9&&controller.active()){
   const double multiplier=rate(controller),sim=std::min(1.,left*multiplier);
   const double before=f.elapsed;controller.step(f,sim);
   const double advanced=f.elapsed-before;if(advanced<=0)break;
   left-=advanced/multiplier;
  }
 }
 static void depart(Flight& f,RunwayDeparture& d,double realSeconds){ground(f,d,realSeconds,departure);}
 static void arrive(Flight& f,RunwayArrival& a,double realSeconds){ground(f,a,realSeconds,arrival);}
 static double estimatedCruiseRealSeconds(const Plan& p){return p.cruiseSeconds/cruise(p);}
};
// Credit only time the connected aircraft actually simulated. Keep fractional
// minutes between frames/legs so arrival time doesn't drift with frame rate.
struct JourneyClock {
 double seconds=0;
 void credit(double before,double after){if(std::isfinite(before)&&std::isfinite(after)&&after>before)seconds+=after-before;}
 int takeMinutes(){int minutes=int(seconds/60.);seconds-=minutes*60.;return minutes;}
};
inline int regionalAirport(Geo g){auto s=infrastructure::nearby(g);if(!s)return -1;return int(s-infrastructure::sites.data())+1;}
inline bool passengerDeskNearby(Geo g,int airport){if(airport<=0||airport>=airportCount)return false;auto& s=infrastructure::sites[airport-1];auto p=infrastructure::local(s,g);return std::hypot(p.x+320,p.z)<85||std::hypot(p.x+620,p.z)<65||std::hypot(p.x+480,p.z+100)<65;}
}
