#pragma once
#include "TerminalService.hpp"
#include "BoosterService.hpp"
namespace eleeveon::engine::space {
// Recovery-complex transport and mechanical launch-stack assembly.
inline constexpr double upperBayZ=1965.,upperCarrierDeck=1.,upperAnchorOffset=7.86,upperExclusion=18.,upperLaunchBayX=3160.,upperLaunchBayZ=1600.;
struct UpperStageHandling {
 enum Phase{Idle,Lowering,OnCarrier,Moving,Received,Interrupted,Onward,LaunchBay,Hoisting,Overhead,Seating,Assembled};
 Phase phase=Idle; double x=0.,z=0.,height=0.,startHeight=0.,startZ=0.,mission=-1.,stackX=0.,stackZ=0.;
 bool assemblyStarted=false;
 static constexpr double hoistHeight=50.,seatRate=.25,hoistRate=.4,travelRate=.6;
 bool assembling()const{return phase==Hoisting||phase==Overhead||phase==Seating;}
 bool assembled()const{return phase==Assembled;}
 static constexpr double stackAnchor=boosterDeckHeight+boosterBodyHeight+upperAnchorOffset-upperCarrierDeck;
 bool active()const{return phase==Lowering||phase==Moving||phase==Onward||assembling();}
 bool engaged()const{return phase!=Idle;}
 static bool footprint(double x,double z){double base=recoveryGround(x,z);if(base<=.1)return false;for(double dx:{-3.,0.,3.})for(double dz:{-5.,0.,5.})if(!recoveryLand(x+dx,z+dz)||std::abs(recoveryGround(x+dx,z+dz)-base)>.06)return false;return true;}
 static double carrierHeight(double x,double z){return recoveryGround(x,z)+upperAnchorOffset;}
 bool request(const Flight& f,const TerminalService& s,const TowerAccess& a,bool clear){
  if(phase!=Idle||!clear||a.phase!=TowerAccess::Ground||!TowerAccess::secured(f)||s.phase!=TerminalService::Phase::Ready||s.vehicle!=f.vehicle||std::abs(f.fuel-f.stageSpec(1).propellant)>1e-6||f.shield!=1.)return false;
  auto q=surfaceFlightPosition(f.planet,f.p,f.time);if(!std::isfinite(q.y)||q.y<carrierHeight(q.x,q.z)||q.z<=upperBayZ)return false;
  for(double v=upperBayZ;v<=q.z;v+=.5)if(!footprint(q.x,v))return false;if(!footprint(q.x,q.z))return false;
  x=q.x;z=startZ=q.z;height=startHeight=q.y;mission=f.separationTime;phase=Lowering;return true;
 }
 bool consistent(const Flight& f)const{auto q=surfaceFlightPosition(f.planet,f.p,f.time);return f.vehicle==reusableStarship&&f.separationTime==mission&&f.landed&&f.returning&&!f.failed&&!f.orbit&&f.separated&&std::isfinite(q.y)&&std::hypot(q.x-x,q.z-z)<.1&&std::abs(q.y-height)<.1&&(phase==Lowering?f.crewCaptured&&f.crewArms>=.95:!f.crewCaptured);}
 bool dispatch(const Flight& f,bool clear){if(phase!=OnCarrier||!clear||!consistent(f))return false;phase=Moving;return true;}
 static bool onwardFootprint(double x,double z){for(double dx:{-6.,0.,6.})for(double dz:{-6.,0.,6.})if(!footprint(x+dx,z+dz)||std::hypot(x+dx-crewCaptureTower.x,z+dz-crewCaptureTower.z)<23.||std::hypot(x+dx-boosterLandingSite.x,z+dz-boosterLandingSite.z)<30.)return false;return true;}
 template<class Surface> bool dispatchOnward(const Flight& f,bool clear,Surface surface){if(phase!=Received||!clear||!consistent(f))return false;double d=std::hypot(upperLaunchBayX-x,upperLaunchBayZ-z);int steps=std::max(1,int(std::ceil(d/.5)));for(int i=0;i<=steps;++i){double t=double(i)/steps,px=x+(upperLaunchBayX-x)*t,pz=z+(upperLaunchBayZ-z)*t;if(!onwardFootprint(px,pz)||!surface(px,pz))return false;}phase=Onward;return true;}
 template<class Clear> void update(Flight& f,double dt,Clear clear){
  if(!active()||assembling()||!std::isfinite(dt)||dt<=0)return;if(!consistent(f)){phase=Interrupted;return;}dt=std::min(dt,.1);
  double nx=x,nz=z,nh=height;if(phase==Lowering)nh=std::max(carrierHeight(x,z),height-.4*dt);else if(phase==Moving){nz=std::max(upperBayZ,z-.7*dt);nh=carrierHeight(x,nz);}else{double dx=upperLaunchBayX-x,dz=upperLaunchBayZ-z,d=std::hypot(dx,dz),move=std::min(d,.7*dt);if(d>1e-8){nx+=dx*move/d;nz+=dz*move/d;}nh=carrierHeight(nx,nz);}
  if(!footprint(nx,nz)||(phase==Onward&&!onwardFootprint(nx,nz))){phase=Interrupted;return;}if(!clear(x,z)||!clear(nx,nz))return;
  x=nx;z=nz;height=nh;f.time+=dt;f.p=rotateToInertial(f.planet,position(f.planet,atlasToGeo(f.planet,x,z,height)),-f.time);f.v=rotatingAirVelocity(f.planet,f.p);
  if(phase==Lowering&&height<=carrierHeight(x,z)+1e-7){phase=OnCarrier;f.crewCaptured=false;f.crewArms=0.;f.returnStatus="Upper stage secured on ground carrier";}
  if(phase==Moving&&z<=upperBayZ+1e-7){phase=Received;f.returnStatus="Upper stage received at local staging bay - onward transport available";}
  if(phase==Onward&&std::hypot(x-upperLaunchBayX,z-upperLaunchBayZ)<1e-6){phase=LaunchBay;f.returnStatus="Upper stage received at launch-side assembly bay";}
 }
 bool requestAssembly(const Flight& f,const TerminalService& upper,const BoosterService& booster,bool clear){
  if(phase!=LaunchBay||!clear||!consistent(f)||!componentsServiced(f,upper,booster))return false;
  const auto q=boosterWorldPose(f).contact;
  if(std::hypot(q.x-boosterLandingSite.x,q.z-boosterLandingSite.z)>2.||std::abs(q.y-boosterDeckHeight)>.01||height>=hoistHeight)return false;
  stackX=q.x;stackZ=q.z;assemblyStarted=true;phase=Hoisting;return true;
 }
 template<class Clear> void updateAssembly(Flight& f,const TerminalService& upper,const BoosterService& booster,double dt,Clear clear){
  if(!assembling()||!std::isfinite(dt)||dt<=0.)return;
  auto b=boosterWorldPose(f).contact;
  if(!consistent(f)||!componentsServiced(f,upper,booster)||std::hypot(b.x-stackX,b.z-stackZ)>.01||std::abs(b.y-boosterDeckHeight)>.01){phase=Interrupted;return;}
  dt=std::min(dt,.1);double nx=x,nz=z,nh=height;
  if(phase==Hoisting)nh=std::min(hoistHeight,height+hoistRate*dt);
  else if(phase==Overhead){double dx=stackX-x,dz=stackZ-z,d=std::hypot(dx,dz),move=std::min(d,travelRate*dt);if(d>1e-9){nx+=dx*move/d;nz+=dz*move/d;}}
  else nh=std::max(stackAnchor,height-seatRate*dt);
  if(!clear(x,z)||!clear(nx,nz)||!clear(stackX,stackZ))return;
  x=nx;z=nz;height=nh;f.time+=dt;f.p=rotateToInertial(f.planet,position(f.planet,atlasToGeo(f.planet,x,z,height)),-f.time);f.v=rotatingAirVelocity(f.planet,f.p);
  if(phase==Hoisting&&height>=hoistHeight-1e-8)phase=Overhead;
  if(phase==Overhead&&std::hypot(x-stackX,z-stackZ)<1e-7)phase=Seating;
  if(phase==Seating&&height<=stackAnchor+1e-8){phase=Assembled;f.returnStatus="Stack mechanically seated - crew boarding and launch clearance pending";}
 }
 bool stackReady(const Flight& f,const TerminalService& upper,const BoosterService& booster)const{
  auto b=boosterWorldPose(f).contact;return assembled()&&consistent(f)&&componentsServiced(f,upper,booster)&&std::hypot(x-b.x,z-b.z)<.01&&std::abs(height-stackAnchor)<.01&&std::abs(b.y-boosterDeckHeight)<.01;
 }
 // Independent crew lift at the launch stack, outside the engine footprint.
 template<class Walkable> bool prepareCrew(const Flight& f,const TerminalService& u,const BoosterService& b,TowerAccess& a,Walkable walkable)const{
  if(!stackReady(f,u,b)||a.moving())return false;
  TowerAccess next;next.hatch={x,height+5.,z+1.65};next.lift={x,height+5.,z+8.};next.exit={x,recoveryGround(x,z+13.),z+13.};
  if(!recoveryLand(next.exit.x,next.exit.z)||!walkable(next.exit.x,next.exit.z)||!walkable(next.lift.x,next.lift.z))return false;
  next.phase=TowerAccess::Ground;a=next;return true;
 }
 bool relaunch(Flight& f,const TerminalService& u,const BoosterService& b,const TowerAccess& a,bool clear)const{
  if(!clear||a.phase!=TowerAccess::Ready||!stackReady(f,u,b)||std::hypot(a.hatch.x-x,a.hatch.z-z-1.65)>.01||std::abs(a.hatch.y-height-5.)>.01)return false;
  Flight next;next.vehicle=f.vehicle;next.planet=f.planet;next.time=f.time;next.station=f.station;next.satellite=f.satellite;next.reuseCount=f.reuseCount+1;
  next.fuel=f.booster.fuel;next.carriedUpperFuel=f.fuel;next.dry=next.stageSpec(0).dry+next.stageSpec(1).dry+next.carriedUpperFuel+vehicles[next.vehicle].payload;
  next.p=rotateToInertial(next.planet,position(next.planet,atlasToGeo(next.planet,stackX,stackZ,boosterDeckHeight)),-next.time);next.v=rotatingAirVelocity(next.planet,next.p);
  next.launched=next.automatic=true;next.returnStatus="Recovered stack cleared - automatic ascent";f=next;return true;
 }
 const char* status()const{switch(phase){case Idle:return "Awaiting upper-stage handling";case Lowering:return "Lowering upper stage onto carrier";case OnCarrier:return "Secured on carrier - request local transfer";case Moving:return "Carrier moving to local staging bay";case Received:return "Local staging - request launch-side transfer";case Onward:return "Carrier moving to launch-side bay";case LaunchBay:return "At launch-side bay - request mechanical assembly";case Hoisting:return "Gantry hoisting upper stage";case Overhead:return "Gantry traversing above booster";case Seating:return "Lowering onto booster interface";case Assembled:return "Stack seated - crew boarding pending";default:return "Handling interrupted - interlock";}}
};
}
