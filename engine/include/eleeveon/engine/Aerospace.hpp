#pragma once
#include "PlanetaryFrame.hpp"
#include "RecoveryPhysics.hpp"
#include "RecoveryTerrain.hpp"
#include "RecoveryDestination.hpp"
#include "ShuttleApproach.hpp"
#include "DeorbitPlan.hpp"
#include "CapsuleGuidance.hpp"
#include "SpaceVehicles.hpp"
#include "StageRecovery.hpp"
namespace eleeveon::engine::space {
using namespace planet;
struct Body {const char* name; double orbit,radius,period;};
inline const std::array<Body,bodyCount> bodies=[] { std::array<Body,bodyCount> result{}; constexpr const char* names[]={"Orveth","Kasoa","Zevotu","Niiman","Kavoran","Seravon","Velthar","Lumera","Iravon","Veyra","Otheryn","Nivarek","Asteron","Thalvek","Eryndor","Vaelith"}; for(int i=0;i<bodyCount;++i)result[i]={names[i],celestial[i].orbit/AU,celestial[i].radius/referenceRadius,2*pi/orbitalAngularRate(i)/86400.}; return result;}();
struct Stage {double propellant,dry,flow,exhaust;};
inline constexpr Stage stages[]={{180000,12000,900,3300},{45000,3000,150,4400}};
struct OrbitalObject { Vec p{},v{}; bool active=false; void step(Planet planet,double dt){if(active){v=v+gravity(planet,p)*dt;p=p+v*dt;}} };
struct Flight {
 int vehicle=0;
 const RecoveryProfile& recoveryProfile()const{return recoveryProfiles[vehicle];}
 // Preserve the selected vehicle recovery profile.
 bool runwayRecovery()const{return recoveryProfile().crew==RecoveryMode::RunwayGlide||recoveryProfile().crew==RecoveryMode::RunwayPowered;}
 RecoveryMode activeRecoveryMode()const{return recoveryProfile().crew;}
 bool capsuleRecovery()const{return activeRecoveryMode()==RecoveryMode::CapsuleOcean||activeRecoveryMode()==RecoveryMode::CapsuleLand;}
 bool poweredRecovery()const{return activeRecoveryMode()==RecoveryMode::VerticalPad||activeRecoveryMode()==RecoveryMode::TowerCapture;}
 Stage stageSpec(int i)const {auto s=stages[i];auto q=vehicles[vehicle];return {s.propellant*q.scale,s.dry*q.scale,s.flow*q.flowScale,s.exhaust};}
 bool selectVehicle(int i){if(!validVehicle(i)||launched)return false;vehicle=i;reset();return true;}
 Planet planet{}; Vec p{},v{}; double fuel=stages[0].propellant, dry=stages[0].dry+stages[1].propellant+stages[1].dry+600, time=0, throttle=1, pitch=0, yaw=0; bool launched=false, failed=false; int stage=0; bool separated=false; bool automatic=false, orbit=false;
 StageRecovery booster{};
 double carriedUpperFuel=-1.; unsigned reuseCount=0;
 double recoveryReserve()const{return stageSpec(0).propellant*(recoveryProfiles[vehicle].booster==RecoveryMode::TowerCapture?.24:.12);}
 double stageFuel(int i)const{return i==stage?fuel:i>stage?(carriedUpperFuel>=0?carriedUpperFuel:stageSpec(i).propellant):booster.fuel;}
 double activeFlow()const{return !(separated&&time-separationTime<1.5)&&launched&&!failed&&!landed&&!docked?std::min(stageSpec(stage).flow*std::clamp(throttle,0.,1.),std::max(0.,fuel-(stage==0?recoveryReserve():0.))/.02):0.;}
 OrbitalObject station{},satellite{},discardedStage{}; double separationTime=0, separationPitch=0; bool rendezvous=false,docked=false; double rcs=150;
 bool assistedRecovery=false;
 bool recoveryCapable()const{return vehicles[vehicle].recovery||assistedRecovery||runwayRecovery()||poweredRecovery()||capsuleRecovery();}
 bool drogue=false; double drogueAge=0;
 bool returning=false, chute=false, landed=false; double chuteAge=0, touchdownSpeed=0, heat=0, peakHeat=0, shield=1;
 RecoveryDestination destination()const{return recoveryDestination(activeRecoveryMode());}
 double crewArms=0; bool crewCaptured=false;
 bool towerRecovery()const{return activeRecoveryMode()==RecoveryMode::TowerCapture;}
 double contactSurface()const{double ground=recoverySurface(planet,p,time);return returning&&towerRecovery()&&recoveryRange(planet,p,time,destination())<12.?recoveryGround(destination().x,destination().z)+crewCaptureHeight:ground;}
 Vec landingThrust{}; bool terminalEntry=false; double landingBurnFuel=0.,landingBurnSeconds=0.,landingBurnPeakSink=0.;
 bool landingBurnActive()const{return returning&&!orbit&&terminalEntry&&poweredRecovery()&&activeFlow()>0.;} double capsuleEntryArea=12.;
 DeorbitPlan deorbit{}; bool planningCoast=false; double burnAt=0; int runwayDirection=1; bool gearDeployed=false; double groundHeading=0; bool shuttleTaxi=false; int taxiLeg=0; bool shuttleRollout=false; double rolloutDistance=0;
 const char* returnStatus="";
 bool startReturn(){if(returning){returnStatus="Return already active";return true;}if(!recoveryCapable()||!launched||failed||docked||landed||fuel<=0||altitude()<100000){returnStatus=!recoveryCapable()?"Recovery equipment required":!launched?"Launch first":failed?"Flight failed":docked?"Undock before return":landed?"Already landed":fuel<=0?"No deorbit fuel":"Altitude below recovery threshold";return false;}const Flight original=*this;if(periapsis()>85000){auto dest=destination();if(capsuleRecovery())capsuleEntryArea=std::max(recoveryProfile().dragArea,(dry+fuel)*.0014);deorbit=runwayRecovery()?planDeorbit(planet,p,v,time,dry+fuel,fuel,stageSpec(stage).flow,stageSpec(stage).exhaust,recoveryProfile().dragArea,recoveryProfile().liftToDrag):planDeorbit(planet,p,v,time,dry+fuel,fuel,stageSpec(stage).flow,stageSpec(stage).exhaust,capsuleRecovery()?capsuleEntryArea:recoveryProfile().dragArea,0,dest.x,dest.z,capsuleRecovery()?1250.:0.,capsuleRecovery()?2500.:4000.);if(!deorbit.valid){returnStatus="No reachable recovery corridor with current orbit/fuel";return false;}burnAt=time+deorbit.wait;planningCoast=deorbit.wait>.02;auto q=geoToAtlas(planet,geographic(planet,deorbit.entry));runwayDirection=q.z<aerospaceTouchdownZ?1:-1;}else if(!runwayRecovery()){returnStatus="Recovery corridor not established; restore safe orbit";return false;}orbit=true;returnStatus=planningCoast?"Coasting to deorbit window":"Deorbit burn";returning=true;automatic=false;rendezvous=false;throttle=0;if(!runwayRecovery()){
 // Validate the complete planned mission with the same integrator before committing fuel.
 Flight predicted=*this;predicted.booster.state=StageRecovery::Attached;predicted.station.active=false;predicted.satellite.active=false;
 for(int i=0;i<1800000&&predicted.returning&&!predicted.failed&&!predicted.landed;++i)predicted.step(.02);
 if(!predicted.landed||predicted.failed||predicted.fuel<0){*this=original;returnStatus="Recovery unavailable: predicted landing unsafe or insufficient fuel";return false;}
 }return true;}
 void recoveryGuide(){if(!returning)return; double a=altitude(); if(orbit){if(planningCoast){throttle=0;if(fuel<deorbit.fuel){returning=false;planningCoast=false;returnStatus="Recovery cancelled: insufficient planned fuel";return;}if(time<burnAt){returnStatus="Coasting to deorbit window";return;}planningCoast=false;returnStatus="Deorbit burn";}throttle=periapsis()>-14999.9&&fuel>0?1:0;if(throttle==0){if(periapsis()>-14999.9){returning=false;returnStatus="Recovery failed: insufficient deorbit fuel";return;}orbit=false;returnStatus="Coast to entry";}}else throttle=0; if(orbit)return; if(runwayRecovery()){drogue=false;chute=false;if(a<1000&&airSpeed()<150)gearDeployed=true;returnStatus=a>40000?"Shuttle atmospheric entry":a>3000?"Shuttle energy-managed glide":approach().aligned?"Shuttle aligned: final descent":"Shuttle intercepting approach corridor";return;} if(poweredRecovery()){drogue=false;chute=false;landingThrust={};returnStatus="Coast to powered landing corridor";if((a<30000&&airSpeed()<300)||terminalEntry){terminalEntry=true;double maxAccel=stageSpec(stage).flow*stageSpec(stage).exhaust/(dry+fuel);landingThrust=poweredLandingDemand(planet,p,v,time,maxAccel,destination());throttle=fuel>0?std::clamp(norm(landingThrust)/maxAccel,0.,1.):0;returnStatus=towerRecovery()?(fuel<=0?"Landing burn unavailable: fuel exhausted":crewArms>0?"Landing burn: tower capture alignment":"Landing burn: propulsive braking"):"Powered recovery: landing pad approach";}return;} double rho=density(planet,a), air=airSpeed(), radial=dot(p,v)/std::max(1.,norm(p)); if(a<85000&&!drogue&&!chute)returnStatus="Atmospheric entry"; if(!drogue&&!chute&&safeDrogue(a,rho,air,radial)){drogue=true;returnStatus="Drogue inflating";} if(drogue&&!chute&&drogueAge>=3&&safeMain(a,rho,air,radial)){chute=true;returnStatus="Main parachutes inflating";} if(chute&&chuteAge>=6)returnStatus="Main parachutes deployed";}
 ShuttleApproach approach()const{return shuttleApproach(planet,p,v-Vec{-p.z,0,p.x}*(2*pi/planet.rotationPeriod),time,runwayDirection);}
 double airSpeed()const{return norm(v-Vec{-p.z,0,p.x}*(2*pi/planet.rotationPeriod));}
 double recoveryArea()const{if(!capsuleRecovery())return recoveryProfile().dragArea;double main=chute?inflation(chuteAge,6.):0.;return capsuleEntryArea+(drogue?180.*inflation(drogueAge,3.)*(1-main):0.)+std::max(5000.,2*(dry+fuel)*planet.surfaceGravity/(1.1*5.5*5.5))*main;}

 double range()const{return norm(station.p-p);}
 double relativeSpeed()const{return norm(station.v-v);}
 bool deploy(){if(!orbit||failed||satellite.active||docked)return false;satellite={p,v+v*(.5/std::max(1.,speed())),true};return true;}
 bool createStation(){if(!orbit||failed||station.active)return false; double a=200./norm(p); auto rot=[a](Vec q){return Vec{q.x*std::cos(a)-q.z*std::sin(a),q.y,q.x*std::sin(a)+q.z*std::cos(a)};};station={rot(p),rot(v),true};return true;}
 bool startRendezvous(){if(!orbit||failed||!station.active||docked||rcs<=0)return false; rendezvous=true;automatic=false;throttle=0;return true;}
 bool undock(){if(!docked)return false;docked=false;rendezvous=false;v=v+p*(.5/norm(p));return true;}
 double periapsis()const {double r=norm(p);if(r<=0)return -1;double h2=std::max(0.,dot(p,p)*dot(v,v)-dot(p,v)*dot(p,v));double ecc=norm(p*((dot(v,v)-planet.mu()/r)/planet.mu())-v*(dot(p,v)/planet.mu()));return h2/(planet.mu()*(1+ecc))-planet.radius;}
 void guide(){if(!automatic||orbit)return; if(stage==0&&fuel<=recoveryReserve()+1)separate(); if(stage==1&&fuel<=0){automatic=false;throttle=0;returnStatus="Fuel exhausted: no orbit";return;} double a=altitude(), r=norm(p), radial=dot(p,v)/r; double target=200000; if(periapsis()>195000&&apoapsis()<205000&&apoapsis()>0){orbit=true;automatic=false;throttle=0;if(runwayLaunch==RunwayAirborne)returnStatus="Spaceplane orbital insertion confirmed";return;} if(a<40000){pitch=std::clamp((a-1500)/38500,0.,1.)*1.25;throttle=1;}else if(apoapsis()<target){pitch=1.15;throttle=1;}else if(a<target-2500&&radial>80){throttle=0;}else{double desired=std::clamp((target-a)*.012,0.,65.);pitch=std::clamp(pi/2+(radial-desired)*.002,0.,pi);throttle=1;}
 if(runwayLaunch==RunwayAirborne&&throttle>0){
  // Cancel runway-induced cross-range while climbing; target equatorial orbital plane.
  double amax=stageSpec(stage).flow*stageSpec(stage).exhaust/(dry+fuel);
  double northDemand=std::clamp(-.0005*p.y-.045*v.y,-.55*amax,.55*amax);
  if(pitch<.55&&std::abs(northDemand)>.1)pitch=std::max(pitch,std::asin(std::min(.55,std::abs(northDemand)/amax)));
  yaw=std::asin(std::clamp(northDemand/std::max(.01,amax*std::sin(pitch)),-.97,.97));
 }
 }
 bool separate(){if(!launched||failed||stage!=0||fuel>recoveryReserve()+1)return false;const Vec axis=thrustDirection(); separationPitch=pitch; discardedStage={p-axis*14.,v-axis*2.,true};booster={StageRecovery::Coast,discardedStage.p,discardedStage.v,fuel,stageSpec(0).propellant,stageSpec(0).dry,stageSpec(0).flow,stageSpec(0).exhaust,0};booster.tower=recoveryProfiles[vehicle].booster==RecoveryMode::TowerCapture; booster.site=rotateToInertial(planet,position(planet,atlasToGeo(planet,boosterLandingSite.x,boosterLandingSite.z,5)),-time);separationTime=time;fuel=stageFuel(1);stage=1;separated=true;carriedUpperFuel=-1.;dry=stageSpec(1).dry+vehicles[vehicle].payload;return true;}
 // Runway-launched spaceplane carrier: the normal vertical launch remains available
 // for other vehicles and headless legacy missions. Ground roll uses the actual deck.
 enum RunwayLaunchPhase { VerticalLaunch, RunwayReady, RunwayRoll, RunwayClimb, RunwayAirborne };
 RunwayLaunchPhase runwayLaunch=VerticalLaunch;
 double launchRollSpeed=0,launchRollZ=0,launchClimbTime=0;
 bool prepareRunwayLaunch(){
  if(vehicle!=7||launched)return false;
  runwayLaunch=RunwayReady;launchRollSpeed=0;launchRollZ=aerospaceRunwayNorth+100;launchClimbTime=0;
  groundHeading=0;pitch=pi/2;yaw=-pi/2;throttle=0;
  p=rotateToInertial(planet,position(planet,atlasToGeo(planet,aerospaceRunwayX,launchRollZ,aerospaceRunwayElevation+5)),-time);
  v=rotatingAirVelocity(planet,p);returnStatus="Spaceplane on runway - L for automatic departure";return true;
 }
 bool runwayLaunchStep(double dt){
  if(runwayLaunch==VerticalLaunch||runwayLaunch==RunwayAirborne||returning||!launched||failed)return false;
  if(runwayLaunch==RunwayReady){runwayLaunch=RunwayRoll;automatic=true;returnStatus="Runway takeoff: accelerating";}
  auto spec=stageSpec(0);double used=std::min(spec.flow*dt,std::max(0.,fuel-recoveryReserve()));
  if(used<=0){failed=true;throttle=0;returnStatus="Runway launch aborted: insufficient propellant";return true;}
  throttle=used/(spec.flow*dt);double mass=dry+fuel;double thrust=used*spec.exhaust/dt;
  if(runwayLaunch==RunwayRoll){
   double rotation=std::clamp((launchRollSpeed-120.)/35.,0.,1.)*pi/12.;pitch=pi/2-rotation;
   double q=.5*density(planet,aerospaceRunwayElevation)*launchRollSpeed*launchRollSpeed;
   // Effective wing area for the winged carrier; lift acts only as airspeed develops.
   double lift=q*450.*(.15+.75*rotation/(pi/12.));
   double drag=q*35.;double accel=(thrust*std::cos(rotation)-drag-.018*std::max(0.,mass*planet.surfaceGravity-lift))/mass;
   double next=std::max(0.,launchRollSpeed+accel*dt);launchRollZ+=(launchRollSpeed+next)*.5*dt;launchRollSpeed=next;time+=dt;fuel-=used;
   auto geo=atlasToGeo(planet,aerospaceRunwayX,launchRollZ,aerospaceRunwayElevation+5);
   p=rotateToInertial(planet,position(planet,geo),-time);auto frameAt=frame(planet,geo);
   v=rotatingAirVelocity(planet,p)+rotateToInertial(planet,frameAt.south*launchRollSpeed,-time);
   if(launchRollZ>=aerospaceRunwaySouth-100){failed=true;throttle=0;returnStatus="Runway launch aborted: runway exhausted";return true;}
   if(launchRollSpeed>=135.&&lift+thrust*std::sin(rotation)>mass*planet.surfaceGravity*1.05){runwayLaunch=RunwayClimb;returnStatus="Spaceplane rotation and initial climb";}
   return true;
  }
  launchClimbTime+=dt;
  // Rotate from the runway heading towards the standard eastbound ascent corridor.
  pitch=std::max(0.,(pi/2-pi/12)*(1.-launchClimbTime/12.));yaw=-pi/2*std::max(0.,1.-launchClimbTime/10.);
  Vec up=p*(1/norm(p)),air=v-rotatingAirVelocity(planet,p);double airspeed=norm(air),q=.5*density(planet,altitude())*airspeed*airspeed;
  Vec wingLift=up*std::min(planet.surfaceGravity,q*450.*.85*std::sin(pitch)/mass);
  Vec drag=air*(-q*35./(mass*std::max(1.,airspeed)));
  v=v+(gravity(planet,p)+thrustDirection()*(thrust/mass)+wingLift+drag)*dt;p=p+v*dt;fuel-=used;time+=dt;
  auto fixed=rotateToInertial(planet,p,time);auto local=frame(planet,geographic(planet,fixed));auto av=rotateToInertial(planet,v-rotatingAirVelocity(planet,p),time);groundHeading=std::atan2(dot(av,local.east),dot(av,local.south));
  if(altitude()<aerospaceRunwayElevation+4){failed=true;throttle=0;returnStatus="Runway launch failed: surface contact";return true;}
  if(launchClimbTime>=12.&&altitude()>200.){runwayLaunch=RunwayAirborne;pitch=0;yaw=0;returnStatus="Spaceplane airborne - orbital ascent";}
  return true;
 }
 void reset(){int selected=vehicle;*this=Flight{};vehicle=selected;fuel=stageSpec(0).propellant;dry=stageSpec(0).dry+stageSpec(1).propellant+stageSpec(1).dry+vehicles[vehicle].payload;p={planet.radius+2,0,0};v={0,0,2*pi*p.x/planet.rotationPeriod};}
 double altitude()const{return norm(p)-planet.radius;}
 double speed()const{return norm(v);}
 double apoapsis()const {double r=norm(p);if(r<=0)return -1;double e=dot(v,v)/2-planet.mu()/r;if(e>=0)return -1;double ecc=norm(p*((dot(v,v)-planet.mu()/r)/planet.mu())-v*(dot(p,v)/planet.mu()));return -planet.mu()/(2*e)*(1+ecc)-planet.radius;}
 double recoveryClockRate()const {
 if(planningCoast&&returning&&!failed)return 20.;
 if(!returning||failed||landed||orbit||throttle>0||shield<.5)return 1.;
 const double a=altitude();
 if(shuttleTaxi||shuttleRollout||(drogue&&drogueAge<1.2)||(chute&&chuteAge<6.))return 1.;
 if(chute&&capsuleRecovery()){
 const double h[]={100.,500.,2000.,5000.}, r[]={1.,2.,4.,6.};
 if(a<=h[0])return 1.;
 for(int i=1;i<4;++i)if(a<h[i])return r[i-1]+(r[i]-r[i-1])*(a-h[i-1])/(h[i]-h[i-1]);
 return std::min(8.,6.+(a-5000.)/1000.);
 }
 if(a<=1000.||(runwayRecovery()&&a<=3000.))return 1.;
 const double heights[]={1000.,5000.,15000.,40000.,80000.,120000.,160000.,200000.};
 const double rates[]={1.,2.,3.,4.,5.,6.,8.,10.};
 double rate=10.;
 for(int i=1;i<8;++i)if(a<heights[i]){rate=rates[i-1]+(rates[i]-rates[i-1])*(a-heights[i-1])/(heights[i]-heights[i-1]);break;}
 if(heat>15000.)rate=std::min(rate,4.);
 return rate;
 }
 int safeWarp(int requested)const{return (!launched||failed||landed||returning||rendezvous||docked||!orbit||throttle>0||altitude()<150000)?1:std::clamp(requested,1,20);}
 Vec thrustDirection()const {double r=norm(p);if(r<=0)return {1,0,0};if(returning&&orbit&&norm(v)>0)return v*(-1/norm(v));Vec up=p*(1/r);if(returning&&poweredRecovery()&&!orbit&&norm(landingThrust)>0)return landingThrust*(1/norm(landingThrust));Vec east{-up.z,0,up.x};double e=norm(east);east=e>1e-9?east*(1/e):Vec{0,0,1};Vec north{east.y*up.z-east.z*up.y,east.z*up.x-east.x*up.z,east.x*up.y-east.y*up.x};return up*std::cos(pitch)+(east*std::cos(yaw)+north*std::sin(yaw))*std::sin(pitch);}
 void step(double dt){dt=std::clamp(dt,0.,.02);if(dt<=0)return;if(runwayLaunchStep(dt))return;if(separated){booster.step(planet,dt);discardedStage={booster.p,booster.v,booster.active()||booster.state==StageRecovery::Captured||booster.state==StageRecovery::Landed};}if(!launched||failed||landed)return;if(shuttleTaxi){auto fixed=rotateToInertial(planet,p,time);auto q=geoToAtlas(planet,geographic(planet,fixed));double tx=taxiLeg==0?aerospaceRunwayX:taxiLeg==1?aerospaceTaxiX:taxiLeg==2?aerospaceTaxiX:aerospaceStandX,tz=taxiLeg<2?aerospaceTerminalZ:aerospaceStandZ;double dx=tx-q.x,dz=tz-q.z,d=std::hypot(dx,dz);double travel=std::min(d,8.*dt);if(d>1e-8){groundHeading=std::atan2(dx,dz);q.x+=dx*travel/d;q.z+=dz*travel/d;}time+=dt;auto old=p;p=rotateToInertial(planet,position(planet,atlasToGeo(planet,q.x,q.z,aerospaceRunwayElevation)),-time);v=(p-old)*(1/dt);returnStatus="Shuttle taxi to aerospace terminal";if(d<=travel+1e-6){if(taxiLeg<3)++taxiLeg;else{shuttleTaxi=false;landed=true;v=Vec{-p.z,0,p.x}*(2*pi/planet.rotationPeriod);returnStatus="Shuttle parked at aerospace terminal";}}return;}if(shuttleRollout){Vec up=p*(1/norm(p));Vec air=v-Vec{-p.z,0,p.x}*(2*pi/planet.rotationPeriod);Vec tangent=air-up*dot(air,up);double speed=norm(tangent),next=std::max(0.,speed-3.5*dt);Vec motion=speed>0?tangent*(next/speed):Vec{};rolloutDistance+=(speed+next)*.5*dt;p=p+(motion+Vec{-p.z,0,p.x}*(2*pi/planet.rotationPeriod))*dt;p=p*((planet.radius+aerospaceRunwayElevation)/norm(p));v=motion+Vec{-p.z,0,p.x}*(2*pi/planet.rotationPeriod);time+=dt;returnStatus="Shuttle ground rollout";if(!approach().onRunway){shuttleRollout=false;failed=true;returnStatus="Recovery failed: runway excursion";return;}if(next<.1){shuttleRollout=false;shuttleTaxi=true;taxiLeg=0;returnStatus="Shuttle stopped: taxi clearance";}return;}if(docked){station.step(planet,dt);satellite.step(planet,dt);p=station.p;v=station.v;time+=dt;return;}bool wasSeparated=separated;guide();if(!wasSeparated&&separated){booster.step(planet,dt);discardedStage={booster.p,booster.v,true};}recoveryGuide();if(drogue)drogueAge+=dt;if(chute)chuteAge+=dt;double r=norm(p);Vec up=p*(1/r),east={-up.z,0,up.x};if(returning&&orbit&&throttle>0){double dv=deorbitDeltaV(planet,p,v,-15000);double needed=burnFuel(dry+fuel,dv,stageSpec(stage).exhaust);throttle=std::min(throttle,needed/(stageSpec(stage).flow*dt));}double flow=(separated&&time-separationTime<1.5)?0.:std::min(std::max(0.,fuel-(stage==0?recoveryReserve():0.))/dt,stageSpec(stage).flow*std::clamp(throttle,0.,1.));Vec thrust=thrustDirection()*(flow*stageSpec(stage).exhaust/(dry+fuel));if(returning&&!orbit&&terminalEntry&&poweredRecovery()&&flow>0){landingBurnFuel+=flow*dt;landingBurnSeconds+=dt;landingBurnPeakSink=std::max(landingBurnPeakSink,-dot(v-rotatingAirVelocity(planet,p),up));}double rho=density(planet,altitude()); if(returning){heat=std::sqrt(rho)*std::pow(norm(v-Vec{-p.z,0,p.x}*(2*pi/planet.rotationPeriod)),3)*1e-5;peakHeat=std::max(peakHeat,heat);shield=std::max(0.,shield-std::max(0.,heat-3000)*dt/5e7);if(shield<=0){failed=true;returnStatus="Recovery failed: heat shield depleted";return;}} Vec airVelocity=v-Vec{-p.z,0,p.x}*(2*pi/planet.rotationPeriod);Vec drag=airVelocity*(-.5*rho*norm(airVelocity)*(returning?(runwayRecovery()&&!orbit?recoveryArea()*shuttleDragFactor(norm(airVelocity)):recoveryArea()):3.)/(dry+fuel));Vec correction{};if(returning&&!orbit&&runwayRecovery()){auto ap=approach();correction=shuttleGuidedLift(up,airVelocity,rho,dry+fuel,recoveryProfile().dragArea,recoveryProfile().liftToDrag,altitude(),planet.surfaceGravity,planet.radius,altitude()>30000||norm(airVelocity)>300?100.:ap.desiredSink,altitude()>30000||norm(airVelocity)>300?Vec{}:ap.steering);}if(returning&&!orbit&&capsuleRecovery()){auto dest=destination();if(chute) correction=correction+capsuleGuidance(planet,p,airVelocity,time,inflation(chuteAge,6.),dest.x,dest.z).acceleration;}if(rendezvous&&station.active){Vec delta=station.p-p; Vec desired=delta*std::min(.05,5./std::max(1.,norm(delta))); correction=(station.v-v+desired)*.8;double mag=norm(correction);double limit=std::min(1.,rcs/dt);if(mag>limit)correction=correction*(limit/mag);rcs=std::max(0.,rcs-norm(correction)*dt);if(rcs<=0)rendezvous=false;}if(returning&&altitude()>130000){v=v+thrust*dt;orbitCoast(planet,p,v,dt);}else{v=v+(gravity(planet,p)+thrust+drag+correction)*dt;p=p+v*dt;}station.step(planet,dt);satellite.step(planet,dt);if(rendezvous&&range()<2&&relativeSpeed()<.3){docked=true;rendezvous=false;p=station.p;v=station.v;throttle=0;}fuel-=flow*dt;time+=dt;const double ground=returning?contactSurface():0.;if(returning&&towerRecovery()&&!orbit){double clearance=altitude()-ground,offset=recoveryRange(planet,p,time,destination());if(offset<2.&&clearance>=-.1&&clearance<12.&&airSpeed()<5.&&dot(thrustDirection(),p*(1/norm(p)))>.98&&fuel>0.&&flow>0.&&landingBurnSeconds>.5)crewArms=std::min(1.,crewArms+dt*2.);else crewArms=std::max(0.,crewArms-dt*2.);}if(altitude()<ground){touchdownSpeed=norm(v-Vec{-p.z,0,p.x}*(2*pi/planet.rotationPeriod));if(returning&&runwayRecovery()&&gearDeployed&&safeShuttleTouchdown(approach(),recoveryProfile().touchdownLimit)){p=p*((planet.radius+ground)/norm(p));groundHeading=runwayDirection>0?0:pi;shuttleRollout=true;throttle=0;returnStatus="Shuttle touchdown: braking";}else if(returning&&((capsuleRecovery()&&chute&&touchdownSpeed<8&&recoverySiteContact(planet,p,time,activeRecoveryMode()))||(poweredRecovery()&&(activeRecoveryMode()==RecoveryMode::VerticalPad||(towerRecovery()&&crewArms>=.95&&landingBurnSeconds>.5&&flow>0.))&&touchdownSpeed<=recoveryProfile().touchdownLimit&&recoverySiteContact(planet,p,time,activeRecoveryMode())))){p=p*((planet.radius+ground)/norm(p));v=Vec{-p.z,0,p.x}*(2*pi/planet.rotationPeriod);landed=true;crewCaptured=towerRecovery();throttle=0;returnStatus=crewCaptured?"Starship captured by crew tower":capsuleRecovery()&&activeRecoveryMode()==RecoveryMode::CapsuleOcean?"Safe splashdown: await marine recovery":"Recovery complete: designated site";}else {failed=true;throttle=0;returnStatus=returning&&!runwayRecovery()&&!recoverySiteContact(planet,p,time,activeRecoveryMode())?"Recovery failed: missed designated site":"Recovery failed: unsafe touchdown";}}}
};
}
