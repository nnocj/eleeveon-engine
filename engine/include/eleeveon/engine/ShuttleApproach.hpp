#pragma once
#include "PlanetaryFrame.hpp"
#include "FacilityLayout.hpp"
namespace eleeveon::engine::space {
struct ShuttleApproach { double crossTrack, alongTrack, headingError, range; bool aligned, onRunway; planet::Vec steering; double horizontalSpeed=0, verticalSpeed=0, stoppingDistance=0, remainingRunway=0, desiredSink=0; };
inline ShuttleApproach shuttleApproach(planet::Planet body,planet::Vec p,planet::Vec air,double time,int direction=1){
 using namespace planet; direction=direction<0?-1:1;
 auto fixed=rotateToInertial(body,p,time); auto q=geoToAtlas(body,geographic(body,fixed));
 auto f=frame(body,geographic(body,fixed)); auto av=rotateToInertial(body,air,time);
 double e=dot(av,f.east),s=dot(av,f.south),speed=std::hypot(e,s),h=std::max(0.,q.y-aerospaceRunwayElevation);
 double touchdown=direction>0?aerospaceTouchdownZ:aerospaceRunwaySouth-500;
 double cross=q.x-aerospaceRunwayX, along=(touchdown-q.z)*direction;
 double look=std::clamp(speed*8.,120.,5000.);
 double interceptZ=touchdown-direction*std::clamp(std::max(1800.,h*3.5),1800.,150000.);
 // Close to the final, look ahead along the runway; distant craft aim at an approach gate.
 bool final=along>=-std::max(100.,double(aerospaceRunwayLength)-1200.)&&std::abs(cross)<std::max(350.,along*.3)&&s*direction>0;
 double desired=final?std::atan2(-cross,direction*std::max(look,along)):std::atan2(-cross,interceptZ-q.z);
 double error=std::remainder(desired-std::atan2(e,s),2*pi);
 double accel=std::clamp(error*speed*.20,-5.5,5.5);
 auto steer=speed>1?rotateToInertial(body,f.east*(s*accel/speed)+f.south*(-e*accel/speed),-time):Vec{};
 bool aligned=s*direction>0&&std::abs(std::remainder(std::atan2(e,s)-(direction>0?0:pi),2*pi))<.08&&std::abs(cross)<aerospaceRunwayWidth*.35;
 double remaining=direction>0?aerospaceRunwaySouth-q.z:q.z-aerospaceRunwayNorth;
 // Energy-managed sink command: intercept a steep glide, then progressively flare.
 double sink=std::clamp(speed*h/std::max(90.,along),2.,110.);
 if(!final) sink=std::clamp(h*.007,4.,100.);
 if(h<180) sink=std::min(sink,1.2+h*.04);
 return {cross,along,error,std::hypot(cross,along),aligned,std::abs(cross)<aerospaceRunwayWidth*.5&&q.z>=aerospaceRunwayNorth&&q.z<=aerospaceRunwaySouth,steer,speed,dot(av,f.up),speed*speed/7.,remaining,sink};
}
inline bool safeShuttleTouchdown(const ShuttleApproach& a,double limit){return a.onRunway&&a.aligned&&a.horizontalSpeed>=20&&a.horizontalSpeed<=limit&&a.verticalSpeed<=0&&a.verticalSpeed>=-6&&a.stoppingDistance+80<a.remainingRunway;}
}
