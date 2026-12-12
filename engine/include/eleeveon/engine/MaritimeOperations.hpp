#pragma once
#include "MarineEnvironment.hpp"
namespace eleeveon::engine::planet::marine {
// Local coastal route only: no automatic crossing of uncharted oceans.
inline double bearing(Geo from,Geo to){auto q=frame(Planet{},from).local(position(Planet{},to));return std::atan2(q.x,-q.z);}
struct CoastalRoute {
 std::array<Geo,3> waypoints{};size_t next=0;int destination=-1;bool active=false,moored=false;const char* status="Manual helm";
 bool plan(const Vehicle& v,int dest){if(!v.active||v.submarine||dest<0||dest>=int(ports.size())||std::abs(v.speed)>.6)return false;
  int origin=global::distance(v.location,portBerth(0))<global::distance(v.location,portBerth(1))?0:1;
  if(origin==dest||global::distance(v.location,portBerth(origin))>15)return false;
  std::array<Geo,3> points{portApproach(origin),portApproach(dest),portBerth(dest)};auto start=v.location;
  for(auto end:points){int n=std::max(1,int(std::ceil(global::distance(start,end)/15)));for(int j=0;j<=n;++j){auto q=global::interpolate(start,end,double(j)/n);if(!waterClear(q,v.kind,v.absoluteTime(),v.waveScale()))return false;}start=end;}
  waypoints=points;next=0;destination=dest;active=true;moored=false;status="Coastal route active";return true;
 }
 void cancel(){active=false;moored=false;status="Manual helm";}
 void step(Vehicle& v,double dt){if(!active||dt<=0)return;auto goal=waypoints[next];double dist=global::distance(v.location,goal);bool final=next+1==waypoints.size();
  if(!final&&dist<12){++next;return;}if(final&&dist<8&&std::abs(v.speed)<.35){active=false;moored=true;v.speed=0;status="Moored at destination";return;}
  if(v.batteryKWh<=0){active=false;status="Route stopped: energy exhausted";return;}
  double desired=std::min(profile(v.kind).speed*.8,std::sqrt(std::max(0.,dist-(final?4.:0.))*.30));if(final)desired=std::min(desired,dist*.16);
  double a=bearing(v.location,goal);auto w=sample(v.location);auto flow=v.current(w);double e=desired*std::sin(a)-flow[0],n=desired*std::cos(a)-flow[1];
  double err=std::remainder(std::atan2(e,n)-v.heading,2*pi),speed=std::hypot(e,n);double target=std::abs(err)>1.?0.:speed*std::max(0.,std::cos(err));
  double throttle=std::clamp((target-v.speed)*.8+target*target/(profile(v.kind).speed*profile(v.kind).speed),-1.,1.);
  if(final&&dist<6)throttle=std::clamp(-v.speed*2.,-1.,1.);
  if(!v.step(throttle,std::clamp(err*2.,-1.,1.),0,dt)){active=false;status="Route stopped: obstruction or shoal";}
 }
};
struct Fishery {
 double stockKg=1800,holdKg=0,landedKg=0;bool nets=false;static constexpr double capacity=240;
 bool deploy(const Vehicle& v){if(v.kind!=VehicleProfile::Fishing||std::abs(v.speed)>1.0||global::distance(v.location,fishingGround())>250||v.batteryKWh<=0||stockKg<=0||holdKg>=capacity)return false;nets=true;return true;}
 void step(const Vehicle& v,double dt){if(!nets||!std::isfinite(dt)||dt<=0)return;if(v.kind!=VehicleProfile::Fishing||std::abs(v.speed)>1.0||global::distance(v.location,fishingGround())>250||v.batteryKWh<=0){nets=false;return;}double q=std::min({stockKg,capacity-holdKg,.12*std::min(dt,.1)});stockKg-=q;holdKg+=q;if(stockKg<1e-8||holdKg>=capacity-1e-8)nets=false;}
 bool unload(const Vehicle& v){if(v.kind!=VehicleProfile::Fishing||std::abs(v.speed)>.35||holdKg<=0)return false;for(size_t i=0;i<ports.size();++i)if(global::distance(v.location,portBerth(i))<10){landedKg+=holdKg;holdKg=0;nets=false;return true;}return false;}
};
}
