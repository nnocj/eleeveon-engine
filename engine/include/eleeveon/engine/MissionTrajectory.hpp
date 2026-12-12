#pragma once
#include "Interplanetary.hpp"
namespace eleeveon::engine::space {
// SI state in the transfer's central-body inertial frame. Not a local capture solver.
struct MissionTrajectory {
 int origin=2, destination=2, centre=-1; double epoch=0, elapsed=0, longitude=0;
 Vec position{}, velocity{};
 bool sample(const Transfer& t,double seconds){
  if(!(t.startRadius>0&&t.endRadius>0&&t.mu>0&&t.duration>0)||!std::isfinite(seconds))return false;
  elapsed=std::clamp(seconds,0.,t.duration);
  const double a=(t.startRadius+t.endRadius)/2,e=(t.endRadius-t.startRadius)/(2*a),n=std::sqrt(t.mu/(a*a*a));
  double m=n*elapsed,E=m;
  for(int i=0;i<24;++i) E-=(E-e*std::sin(E)-m)/(1-e*std::cos(E));
  double b=std::sqrt(1-e*e), rate=n/(1-e*std::cos(E));
  auto rotate=[this](Vec q){return Vec{q.x*std::cos(longitude)-q.z*std::sin(longitude),0,q.x*std::sin(longitude)+q.z*std::cos(longitude)};};
  position=rotate({a*(std::cos(E)-e),0,a*b*std::sin(E)});
  velocity=rotate({-a*std::sin(E)*rate,0,a*b*std::cos(E)*rate});return true;
 }
};
}
