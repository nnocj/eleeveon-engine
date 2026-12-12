#pragma once
#include "TransferExecution.hpp"
namespace eleeveon::engine::space {
struct TransferSceneGeometry { Vec home{}, destination{}, forward{}; int body=7; };
inline Vec unitOr(Vec v,Vec fallback){double n=norm(v);return n>1e-8?v*(1/n):fallback;}
// Coplanar visual ephemeris aligned to the analytical transfer endpoint.
// Local capture is still impulsive; prevent drawing the observer inside a body.
inline TransferSceneGeometry transferSceneGeometry(const Transfer& t,const TransferExecution& e){
 int body=e.homeward?e.origin:t.destination; if(!validBody(body)||body==2)body=7;
 double a=e.trajectory.longitude, elapsed=e.trajectory.elapsed;
 double orbitalElapsed=e.parking.valid&&!e.homeward?std::max(elapsed,e.parking.epoch-e.trajectory.epoch):elapsed;
 auto circle=[](double r,double angle){return Vec{r*std::cos(angle),0,r*std::sin(angle)};};
 double n=std::sqrt(t.mu/std::pow(celestial[body].orbit,3));
 Vec home{}, other{};
 if(body==7){other=circle(celestial[body].orbit,e.homeward?a+n*orbitalElapsed:a+pi+n*(orbitalElapsed-t.duration));}
 else {double nh=std::sqrt(t.mu/std::pow(celestial[2].orbit,3));home=circle(celestial[2].orbit,e.homeward?a+pi+nh*(orbitalElapsed-t.duration):a+nh*orbitalElapsed);other=circle(celestial[body].orbit,e.homeward?a+n*orbitalElapsed:a+pi+n*(orbitalElapsed-t.duration));}
 Vec craft=e.trajectory.position;
 // Blend into the local parking radius before the impulsive endpoint, rather
 // than clamping the camera at a fixed range for the final approach.
 if(!e.parking.valid && t.duration>0 && !(e.homeward && body==7)){
  double u=std::clamp(elapsed/t.duration,0.,1.);
  double blend=std::clamp((u-.90)/.10,0.,1.);blend=blend*blend*(3-2*blend);
  Vec centre=e.homeward?home:other;int id=e.homeward?2:body;
  Vec offset=unitOr(e.trajectory.position*-1,{1,0,0})*(celestial[id].radius+200000.);
  craft=craft+offset*blend;
 }
 if(e.parking.valid&&!e.homeward)craft=other+e.parking.p;
 Vec forward=unitOr(e.parking.valid?e.parking.v:e.trajectory.velocity,{0,0,1});
 auto relative=[&](Vec centre,int id){Vec d=centre-craft;double minimum=celestial[id].radius+200000.;return unitOr(d,forward*-1)*std::max(minimum,norm(d));};
 return {relative(home,2),relative(other,body),forward,body};
}
}
