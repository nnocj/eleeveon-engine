#include "eleeveon/engine/RegionalGroundPlay.hpp"
#include "eleeveon/engine/FlightMinimapTrack.hpp"
#include "eleeveon/engine/CivilArrivalEstimate.hpp"
#include "eleeveon/engine/CivilFlightWorld.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
using namespace eleeveon::engine::planet;
int main(){
 // Every remote airport supports all six ordinary road vehicle designs and
 // preserves the player's geographic position through drive/park/reboard.
 for(int i=0;i<5;++i)for(int k=0;k<6;++k){
  stream::Survey s;assert(s.beginInfrastructure(i));stream::RegionalGroundPlay g;
  assert(!g.spawn(s,k,[](Geo,const VehicleDesign&){return false;}));assert(g.spawn(s,k));
  Geo start=s.location;VehicleInput in{};in.throttle=1;
  for(int j=0;j<120;++j){s.update();assert(g.step(s,1.f/30,in,1,[](Geo,const VehicleDesign&){return true;}));}
  assert(global::distance(start,s.location)>1);assert(!g.exit(s));
  auto before=s.location;assert(!g.step(s,1.f/30,in,1,[](Geo,const VehicleDesign&){return false;}));assert(global::distance(before,s.location)<.01);
  in={};in.brake=1;for(int j=0;j<180;++j){s.update();g.step(s,1.f/30,in,1,[](Geo,const VehicleDesign&){return true;});}
  assert(g.exit(s));assert(g.parked&&!g.driving);assert(g.reboard(s));assert(g.driving&&!g.parked);
 }
 std::cout<<"30 regional ground vehicle cycles passed\n";

 // Recovery from a crash must not depend on being inside the local airport zone.
 const auto recoveryAirports=aviation_global::airports();
 for(int i=0;i<int(recoveryAirports.size());++i){
  const auto origin=recoveryAirports[i].location;
  assert(CivilFlightWorld::recoveryAirport(origin)==i);
  for(double heading:{0.,pi/2,pi,3*pi/2}){
   const auto far=aviation_global::advance(origin,heading,302440.);
   assert(!infrastructure::nearby(far,10000));
   assert(CivilFlightWorld::recoveryAirport(far)==i);
  }
  if(i>0){const auto& site=infrastructure::sites[i-1];auto start=infrastructure::at(site,infrastructure::runwayX,-site.runwayLength/2+60.);assert(infrastructure::nearby(start)==&site);assert(aviation_global::RunwayArrival::onRunway(i,start));}
 }

 // Runway-aware GPS: exact airport geometry, both reciprocal directions,
 // stable selected end, entry before threshold, touchdown in the first 350 m.
 for(int airport=-1;airport<aviation_global::airportCount;++airport){
  const double length=airport==-1?runwayLength:aviation_global::airports()[airport].runway;
  if(airport>=0)assert(length==aerospaceRunwayLength);
  for(int side:{-1,1}){
   CivilRunwayTrack nav;chart::Waypoint target;
   auto name=airport==-1?"Averon Civil Airport":aviation_global::airports()[airport].name;
   target.set(CivilRunwayTrack::point(airport,side,length*.5),name);
   auto far= CivilRunwayTrack::point(airport,side,-18000.);
   auto gate=CivilRunwayTrack::point(airport,side,-5000.);
   auto threshold=CivilRunwayTrack::point(airport,side,0.);
   const double hd=chart::bearing(gate,threshold)*deg;
   auto path=nav.update(target,far,hd);assert(path.valid&&!path.final&&nav.side==side);
   assert(std::abs(global::distance(path.gate,path.threshold)-5000.)<2.);
   assert(std::abs(global::distance(path.threshold,path.touchdown)-std::min(350.,length*.15))<1.);
   assert(global::distance(path.next,path.gate)<.001);
   auto lateral=aviation_global::advance(gate,hd+pi/2,1000.);path=nav.update(target,lateral,hd);assert(!path.final&&nav.side==side);
   path=nav.update(target,gate,hd);assert(path.final&&global::distance(path.next,path.touchdown)<.001);
   assert(std::abs(std::remainder(chart::bearing(gate,path.touchdown)*deg-hd,2*pi))<.001);
   path=nav.update(target,path.touchdown,hd,3.,true);assert(path.complete&&path.remaining==0.);
   target.clear();assert(!nav.update(target,far,hd).valid&&nav.side==0);
   if(airport>0){auto site=infrastructure::sites[airport-1];assert(site.runwayLength==5000&&infrastructure::runwayWidth==100);for(double z:{-2499.,2499.}){auto g=infrastructure::at(site,infrastructure::runwayX,z);assert(aviation_global::RunwayArrival::onRunway(airport,g));assert(infrastructure::nearby(g));assert(std::abs(geography(g).elevation-site.centre.alt)<.001);}}
  }
 }
 // GPS overlay geometry: north/east, heading-up, off-screen and nearby tracks.
 auto north=FlightMinimapTrack::project(100000,0,0,.01,90,60,40);
 assert(north.valid&&north.offscreen&&std::abs(north.x)<1e-8&&std::abs(north.y+60)<1e-8);
 auto east=FlightMinimapTrack::project(100000,pi/2,0,.01,90,60,40);
 assert(east.offscreen&&std::abs(east.x-90)<1e-8&&std::abs(east.y)<1e-8);
 auto headingUp=FlightMinimapTrack::project(100000,pi/2,-pi/2,.01,90,60,40);
 assert(headingUp.offscreen&&std::abs(headingUp.y+60)<1e-8);
 auto southeast=FlightMinimapTrack::project(100000,3*pi/4,0,.01,90,60,40);
 assert(southeast.offscreen&&std::abs(southeast.x-40)<1e-8&&std::abs(southeast.y-40)<1e-8);
 auto nearby=FlightMinimapTrack::project(1000,pi/2,0,.01,90,60,40);
 assert(nearby.valid&&!nearby.offscreen&&std::abs(nearby.x-10)<1e-8);
 auto zoomed=FlightMinimapTrack::project(1000,pi/2,0,.2,90,60,40);
 assert(zoomed.offscreen&&std::abs(zoomed.x-90)<1e-8);
 auto hereTrack=FlightMinimapTrack::project(0,0,0,.01,90,60,40);
 assert(hereTrack.valid&&!hereTrack.offscreen&&hereTrack.x==0&&hereTrack.y==0);
 assert(!FlightMinimapTrack::project(-1,0,0,.01,90,60,40).valid);

 // ETA uses achieved pace, not selected pace; approach cannot stay at cruise warp.
 auto waypointEta=CivilArrivalEstimate::calculate(12000000.,60.,960);
 assert(waypointEta.valid&&waypointEta.realValid&&std::abs(waypointEta.gameSeconds-200000.)<1e-8);
 auto slowerEta=CivilArrivalEstimate::calculate(12000000.,60.,480);
 assert(std::abs(slowerEta.realSeconds-2*waypointEta.realSeconds)<1e-8);
 auto landingEta=CivilArrivalEstimate::calculate(12000000.,60.,960,true,100000.);
 assert(landingEta.valid&&landingEta.gameSeconds>waypointEta.gameSeconds&&landingEta.realSeconds>waypointEta.realSeconds+40.);
 auto final960=CivilArrivalEstimate::calculate(800.,40.,960,true,10000.);
 auto final1=CivilArrivalEstimate::calculate(800.,40.,1,true,10000.);
 assert(std::abs(final960.realSeconds-final1.realSeconds)<1e-8&&final1.realSeconds>20.);
 assert(!CivilArrivalEstimate::calculate(1000.,0.,960).valid);
 assert(!CivilArrivalEstimate::calculate(1000.,60.,0).realValid);
 assert(CivilArrivalEstimate::duration(65.)=="1m 5s"&&CivilArrivalEstimate::duration(90000.)=="1d 1h");
 CivilFlightWorld w; AircraftPhysics a; FlightAssist h; a.position={region::sideMetres()+1,2200,2000};a.grounded=false;a.velocity={52,0,0};a.forward={1,0,0};a.right={0,0,-1};a.up={0,1,0};h.active=true;h.heading=pi/2;h.altitude=2200;
 w.enter(a); assert(w.remote&&!w.inside(w.location));auto start=w.location;assert(a.position.x==0&&a.position.z==0);assert(w.rate(a,0,true,false,true)==1);
 for(int i=0;i<4;++i)w.cycle();assert(w.rate(a,0,true,false,true)==960);assert(w.rate(a,0,false,false,true)==8);assert(w.rate(a,0,true,true,true)==1);assert(w.rate(a,0,true,false,false)==1);a.grounded=true;assert(w.rate(a,0,true,false,true)==1);a.grounded=false;a.position.y=70;assert(w.rate(a,0,true,false,true)==480);a.position.y=2200;
 // Verify the five requested levels, wrap, and safety caps.
 constexpr std::array<int,5> expected{{1,8,64,480,960}};
 assert(CivilFlightWorld::rates==expected);
 w.cancel();for(int target:expected){assert(w.rate(a,0,true,false,true)==target);assert(w.rate(a,0,false,false,true)==std::min(8,target));assert(w.rate(a,1800,true,false,true)==std::min(480,target));assert(w.rate(a,0,true,true,true)==1);assert(w.rate(a,0,true,false,false)==1);a.telemetry.stalled=true;assert(w.rate(a,0,true,false,true)==1);a.telemetry.stalled=false;a.damaged=true;assert(w.rate(a,0,true,false,true)==1);a.damaged=false;w.cycle();}assert(w.pace==0);
 assert(CivilFlightWorld::airportGuard(aviation_global::airports()[0].location));
 assert(CivilFlightWorld::approachGuard(aviation_global::airports()[0].location,600));assert(!CivilFlightWorld::approachGuard(aviation_global::airports()[0].location,1200));
 a.position.y=600;assert(CivilFlightWorld::canHold(a,AircraftAir{}));w.pace=4;assert(w.rate(a,0,true,false,true)==960);assert(w.rate(a,200,true,false,true)==480);a.position.y=2200;w.cancel();
 auto climate=weather::at(w.location,0);climate.visibility=10000;climate.condition=weather::Condition::Clear;assert(!CivilFlightWorld::weatherGuard(climate));climate.condition=weather::Condition::Storm;assert(CivilFlightWorld::weatherGuard(climate));climate.condition=weather::Condition::Blizzard;assert(CivilFlightWorld::weatherGuard(climate));climate.condition=weather::Condition::Fog;climate.visibility=1000;assert(CivilFlightWorld::weatherGuard(climate));
 // Weather cap must never increase ground, terrain, manual or approach limits.
 static_assert(CivilFlightWorld::hazardousWeatherCap==480);
 for(int target:expected){assert(CivilFlightWorld::weatherRate(target,false)==target);assert(CivilFlightWorld::weatherRate(target,true)==std::min(target,480));}
 for(int safety:{1,8,64})assert(CivilFlightWorld::weatherRate(safety,true)==safety);
 w.pace=4;assert(CivilFlightWorld::weatherRate(w.rate(a,0,true,false,true),true)==480);assert(w.pace==4);
 assert(CivilFlightWorld::weatherRate(w.rate(a,0,true,false,true),false)==960);
 assert(CivilFlightWorld::weatherRate(w.rate(a,1800,true,false,true),true)==480);w.cancel();
 // Hazard appears partway through a 30 FPS frame: cap total simulated time
 // at 16 seconds unless the earlier clear-air portion already exceeded it.
 int weatherPace=960;double budget=32.;
 assert(CivilFlightWorld::applyWeatherCap(weatherPace,budget,0.,1./30.,true));assert(weatherPace==480&&budget==16.);
 assert(!CivilFlightWorld::applyWeatherCap(weatherPace,budget,0.,1./30.,true));
 weatherPace=960;budget=22.;assert(CivilFlightWorld::applyWeatherCap(weatherPace,budget,10.,1./30.,true));assert(weatherPace==480&&budget==6.);
 weatherPace=960;budget=12.;assert(CivilFlightWorld::applyWeatherCap(weatherPace,budget,20.,1./30.,true));assert(weatherPace==480&&budget==0.);
 weatherPace=960;budget=32.;assert(!CivilFlightWorld::applyWeatherCap(weatherPace,budget,0.,1./30.,false));assert(weatherPace==960&&budget==32.);
 assert(CivilFlightWorld::deliveredRate(16.,1./30.,480)==480);
 assert(CivilFlightWorld::deliveredRate(32.,1./30.,960)==960);assert(CivilFlightWorld::deliveredRate(30.,1./30.,960)==900);assert(CivilFlightWorld::deliveredRate(0.,0.,960)==0);
 
 double speed=a.velocity.length();for(int i=0;i<5000;++i){a.position.x=a.velocity.x*2.;a.position.z=a.velocity.z*2.;w.rebase(a,h);assert(std::abs(a.velocity.length()-speed)<1e-6);assert(std::abs(a.forward.dot(a.right))<1e-8);assert(std::abs(a.forward.dot(a.up))<1e-8);}
 assert(std::abs(global::distance(start,w.location)-520000)<1e-3);assert(std::abs(w.location.alt-2200)<1e-9);
 // Exercise the maximum selected rate through the normal 120 Hz aircraft
 // integrator with geographic rebasing, in a controlled clear-air cruise.
 CivilFlightWorld fast;AircraftPhysics craft;FlightAssist cruise;AircraftAir clear{};
 fast.remote=true;fast.location={0,0,2200};craft.position={0,2200,0};craft.grounded=false;craft.velocity={0,0,55};craft.telemetry=craft.measure(clear);assert(cruise.engage(craft,clear));fast.pace=int(expected.size())-1;
 auto origin=fast.location;double duration=fast.rate(craft,0,true,false,true)/30.;
 while(fast.clock+1e-8<duration){double step=std::min(.1,duration-fast.clock);AircraftInput neutral{};auto input=cruise.update(craft,clear,neutral,true);input.assisted=true;input.pitch=input.roll=input.yaw=0;input.climbTarget=std::clamp((cruise.altitude-craft.position.y)*.08,-3.,3.);input.bankTarget=std::clamp(std::remainder(cruise.heading-craft.yaw(),2*pi)*.65,-.25,.25);craft.step(step,input,clear);fast.clock+=step;fast.rebase(craft,cruise);assert(cruise.active&&!craft.damaged&&!craft.grounded&&!craft.telemetry.stalled);}
 assert(std::abs(fast.clock-32.)<1e-6);assert(std::abs(craft.position.y-2200)<10);assert(global::distance(origin,fast.location)>1000);assert(fast.minutes()==0&&std::abs(fast.clock-32.)<1e-6);
 // Cruise-only reduced integration actually advances the same aircraft and
 // clock at the highest request, while keeping bounded geographic steps.
 CivilFlightWorld express; AircraftPhysics jet; FlightAssist held; express.remote=true;express.location={0,0,2200};jet.position={0,2200,0};jet.grounded=false;jet.velocity={0,0,55};jet.telemetry=jet.measure(clear);assert(held.engage(jet,clear));express.pace=4;
 auto from=express.location;int segments=0;double remaining=32.;
 while(remaining>1e-7){AircraftInput input=held.update(jet,clear,AircraftInput{},true);input.assisted=true;input.pitch=input.roll=input.yaw=0;input.climbTarget=std::clamp((held.altitude-jet.position.y)*.08,-3.,3.);input.bankTarget=std::clamp(std::remainder(held.heading-jet.yaw(),2*pi)*.65,-.25,.25);double span=CivilFlightWorld::steady(jet,held,clear)?CivilFlightWorld::cruiseSpan(jet,remaining):std::min(.1,remaining);double used=CivilFlightWorld::advanceHeldCruise(jet,held,input,clear,span);remaining-=used;express.clock+=used;express.rebase(jet,held);++segments;assert(!jet.damaged&&!jet.grounded&&!jet.telemetry.stalled&&held.active);}
 assert(segments<1000);assert(std::abs(express.clock-32.)<1e-6);assert(global::distance(from,express.location)>1000);assert(std::abs(jet.position.y-2200)<25);assert(jet.velocity.length()<80);
 // High-rate request uses actual frame duration, not a 0.1 s clipping limit.
 assert(CivilFlightWorld::requestedSeconds(1./30.,960)==32.);
 assert(std::abs(CivilFlightWorld::requestedSeconds(.333,960)-319.68)<1e-8);
 assert(CivilLandingGuidance::intercontinentalLocal(aerospaceStandX,aerospaceStandZ));
 assert(!CivilLandingGuidance::intercontinentalLocal(playerStandX,playerStandZ));
 auto localStart=CivilLandingGuidance::localStart(true);assert(localStart.x==aerospaceRunwayX&&localStart.z>aerospaceRunwayNorth);
 // Test approaching a remote runway from the south at high altitude and on final.
 auto airport=aviation_global::airports()[1];AircraftPhysics inbound;inbound.grounded=false;inbound.position.y=airport.location.alt+4000;inbound.forward={0,0,-1};inbound.right={-1,0,0};inbound.velocity={0,0,-52};
 auto approaching=aviation_global::advance(airport.location,pi,70000);approaching.alt=inbound.position.y;
 auto advice=CivilLandingGuidance::evaluate(inbound,approaching,clear);assert(advice.stage==CivilLandingGuidance::Descend||advice.stage==CivilLandingGuidance::Prepare);assert(advice.cap==64&&advice.distance>60000&&advice.topOfDescent>70000);
 inbound.forward={0,0,1};inbound.right={1,0,0};inbound.velocity={0,0,52};assert(CivilLandingGuidance::evaluate(inbound,approaching,clear).stage==CivilLandingGuidance::None);
 inbound.forward={0,0,-1};inbound.right={-1,0,0};inbound.velocity={0,-1.5,-34};inbound.position.y=airport.location.alt+55;auto final=aviation_global::advance(airport.location,pi,airport.runway*.5+850);final.alt=inbound.position.y;
 auto finalAdvice=CivilLandingGuidance::evaluate(inbound,final,clear);assert(finalAdvice.stage==CivilLandingGuidance::Final&&finalAdvice.cap==1&&CivilLandingGuidance::error(finalAdvice.runwayHeading,0)<.01);
 inbound.velocity={0,-8,-65};assert(CivilLandingGuidance::evaluate(inbound,final,clear).stage==CivilLandingGuidance::GoAround);
 advice.screenTerrain(approaching,inbound,[](Geo){return 10000.;});assert(advice.terrainCaution&&advice.targetAltitude>=10130.);
 inbound.grounded=true;inbound.velocity={0,0,-20};inbound.position.y=airport.location.alt+1.2;assert(CivilLandingGuidance::evaluate(inbound,airport.location,clear).stage==CivilLandingGuidance::None);auto rollout=CivilLandingGuidance::evaluate(inbound,airport.location,clear,3.,45000.,false,true);assert(rollout.stage==CivilLandingGuidance::Rollout&&rollout.cap==1);
 // Landing panel is independent from automatic approach limits, retains a live
 // target through turns, and clears only after landing/rollout or a reset.
 CivilFlightWorld guide;guide.wasAirborne=true;
 auto flat=[](Geo){return 0.;};
 inbound.grounded=false;inbound.position.y=airport.location.alt+4000;inbound.forward={0,0,-1};inbound.velocity={0,0,-52};
 guide.landing=CivilLandingGuidance::evaluate(inbound,approaching,clear);
 guide.updateLandingGuide(inbound,approaching,clear,3.,45000.,false,flat);
 assert(guide.displayedLanding.stage!=CivilLandingGuidance::None&&guide.landingGuideVisible);
 const auto tracked=guide.displayedLanding.airport;const auto previousDistance=guide.displayedLanding.distance;
 guide.toggleLandingGuide();assert(!guide.landingGuideVisible);
 inbound.forward={0,0,1};inbound.velocity={0,0,52};
 auto away=aviation_global::advance(airport.location,pi,80000.);
 guide.landing=CivilLandingGuidance::evaluate(inbound,away,clear);assert(guide.landing.stage==CivilLandingGuidance::None);
 guide.updateLandingGuide(inbound,away,clear,3.,45000.,false,flat);
 assert(guide.displayedLanding.stage==CivilLandingGuidance::Rejoin&&!std::strcmp(tracked,guide.displayedLanding.airport));
 assert(guide.displayedLanding.distance>previousDistance&&guide.landing.cap==960&&!guide.landingGuideVisible);
 guide.cancel();assert(!guide.landingGuideVisible&&guide.displayedLanding.stage==CivilLandingGuidance::Rejoin);
 guide.toggleLandingGuide();assert(guide.landingGuideVisible);
 inbound.forward={0,0,-1};inbound.velocity={0,-1.5,-34};inbound.position.y=airport.location.alt+55.;
 guide.landing=CivilLandingGuidance::evaluate(inbound,final,clear);
 guide.updateLandingGuide(inbound,final,clear,3.,45000.,false,flat);
 assert(guide.displayedLanding.stage==CivilLandingGuidance::Final&&guide.landing.cap==1);
 inbound.grounded=true;inbound.velocity={0,0,-20};inbound.position.y=airport.location.alt+1.2;
 guide.landing=CivilLandingGuidance::evaluate(inbound,airport.location,clear,3.,45000.,false,true);
 guide.updateLandingGuide(inbound,airport.location,clear,3.,45000.,false,flat);
 assert(guide.displayedLanding.stage==CivilLandingGuidance::Rollout);
 inbound.velocity={0,0,0};guide.landing={};guide.updateLandingGuide(inbound,airport.location,clear,3.,45000.,false,flat);
 assert(guide.displayedLanding.stage==CivilLandingGuidance::None);guide.reset();assert(guide.landingGuideVisible);
 // Every continental airport yields an early approach advisory on either runway axis.
 for(const auto& ap:aviation_global::airports()){
  AircraftPhysics plane;plane.grounded=false;plane.position.y=ap.location.alt+3000;plane.velocity={0,0,-50};plane.forward={0,0,-1};plane.right={-1,0,0};auto pos=aviation_global::advance(ap.location,pi,50000);pos.alt=plane.position.y;auto g=CivilLandingGuidance::evaluate(plane,pos,clear);assert(g.stage!=CivilLandingGuidance::None&&g.cap==64&&g.distance>45000);
 }
 // Simulate a one-third-second render frame in settled cruise, with a 960x
 // request. Verify actual aircraft displacement and game clock, not the label.
 CivilFlightWorld slow; AircraftPhysics low;FlightAssist lowHold;slow.remote=true;slow.location={0,0,2200};low.grounded=false;low.position={0,2200,0};low.velocity={0,0,55};low.telemetry=low.measure(clear);assert(lowHold.engage(low,clear));slow.pace=4;
 double wall=1./3.,left=CivilFlightWorld::requestedSeconds(wall,960);auto lowOrigin=slow.location;
 while(left>1e-8){AircraftInput input=lowHold.update(low,clear,AircraftInput{},true);input.assisted=true;input.pitch=input.roll=input.yaw=0;input.climbTarget=std::clamp((lowHold.altitude-low.position.y)*.08,-3.,3.);input.bankTarget=std::clamp(std::remainder(lowHold.heading-low.yaw(),2*pi)*.65,-.25,.25);double span=CivilFlightWorld::steady(low,lowHold,clear)?CivilFlightWorld::cruiseSpan(low,left):std::min(.1,left);double used=CivilFlightWorld::advanceHeldCruise(low,lowHold,input,clear,span);left-=used;slow.clock+=used;slow.rebase(low,lowHold);assert(!low.damaged&&!low.grounded&&!low.telemetry.stalled&&lowHold.active);}
 assert(std::abs(slow.clock-320.)<1e-6&&CivilFlightWorld::deliveredRate(slow.clock,wall,960)==960);assert(global::distance(lowOrigin,slow.location)>14000&&low.velocity.length()<80);
 // Reproduce the screenshot: 2869 m MSL over a high plateau, flaps 0,
 // 960x selected. The same assisted aerodynamic solver must climb, retain
 // the selected rate and subsequently deliver 960x without changing flaps.
 CivilFlightWorld hill; AircraftPhysics prop; FlightAssist terrainHold;
 prop.grounded=false;prop.position={0,2869,0};prop.velocity={0,0,65};prop.flapPosition=0;
 AircraftAir plateau{{},2600.};prop.telemetry=prop.measure(plateau);hill.pace=4;
 assert(terrainHold.engage(prop,plateau));hill.protectCruise(prop,terrainHold,plateau,2700.,false,true,false);
 assert(hill.terrainClimb&&terrainHold.altitude==3400.&&hill.pace==4);
 assert(hill.terrainRate(hill.rate(prop,2600.,true,false,true))==8);
 double climbTime=0;
 for(;climbTime<360.;climbTime+=.1){
  hill.protectCruise(prop,terrainHold,plateau,2700.,false,true,false);
  AircraftInput neutral{};auto input=terrainHold.update(prop,plateau,neutral,true);
  input.assisted=true;input.pitch=input.roll=input.yaw=0;input.climbTarget=std::clamp((terrainHold.altitude-prop.position.y)*.08,-3.,3.);input.bankTarget=0;
  prop.step(.1,input,plateau);
  assert(terrainHold.active&&!prop.damaged&&!prop.grounded&&!prop.telemetry.stalled&&prop.flapPosition==0);
  if(!hill.terrainClimb&&CivilFlightWorld::steady(prop,terrainHold,plateau))break;
 }
 assert(climbTime<360.&&hill.pace==4&&hill.terrainRate(hill.rate(prop,2600.,true,false,true))==960);
 double leftCruise=32.,actual=0;while(leftCruise>1e-8){auto input=terrainHold.update(prop,plateau,AircraftInput{},true);input.assisted=true;input.pitch=input.roll=input.yaw=0;input.climbTarget=std::clamp((terrainHold.altitude-prop.position.y)*.08,-3.,3.);input.bankTarget=0;double span=CivilFlightWorld::steady(prop,terrainHold,plateau)?CivilFlightWorld::cruiseSpan(prop,leftCruise):std::min(.1,leftCruise);double used=CivilFlightWorld::advanceHeldCruise(prop,terrainHold,input,plateau,span);leftCruise-=used;actual+=used;assert(!prop.damaged&&!prop.grounded&&prop.flapPosition==0);}
 assert(CivilFlightWorld::deliveredRate(actual,1./30.,960)==960);
 auto holdBefore=terrainHold.altitude;hill.landing.stage=CivilLandingGuidance::Final;hill.protectCruise(prop,terrainHold,plateau,4500.,false,true,false);assert(!hill.terrainClimb&&terrainHold.altitude==holdBefore);
 hill.landing={};hill.protectCruise(prop,terrainHold,plateau,4500.,true,true,false);assert(!hill.terrainClimb&&terrainHold.altitude==holdBefore);
 hill.protectCruise(prop,terrainHold,plateau,4500.,false,true,true);assert(hill.terrainClimb&&terrainHold.altitude==5200.);
 auto highAhead=CivilFlightWorld::terrainAhead({0,0,0},prop,2600.,[](Geo g){return g.lat<-.0001?3200.:2600.;});assert(highAhead==3200.);
 // Temporary manual input is a restriction, not a new pace selection.
 CivilFlightWorld resume;resume.pace=4; AircraftPhysics fresh;fresh.grounded=false;fresh.position={0,2200,0};fresh.velocity={0,0,55};fresh.telemetry=fresh.measure(clear);FlightAssist resumed;
 assert(resume.rate(fresh,0,false,true,true)==1&&resume.pace==4);
 resume.protectCruise(fresh,resumed,clear,0.,true,true,false);assert(!resumed.active);
 resume.protectCruise(fresh,resumed,clear,0.,false,true,false);assert(resumed.active&&!resume.terrainClimb&&resume.rate(fresh,0,true,false,true)==960);
 assert(CivilFlightWorld::weatherRate(resume.rate(fresh,0,true,false,true),true)==480);
 // Dedicated fast descent uses normal aircraft physics and stops above terrain.
 CivilFlightWorld down;AircraftPhysics descending;FlightAssist dh;AircraftAir dry{};
 descending.position={0,2200,0};descending.grounded=false;descending.velocity={0,0,55};descending.telemetry=descending.measure(dry);
 assert(down.toggleDescent(descending,dh,dry,false,true));assert(down.pace==2);
 assert(down.planDescent(descending,dh,dry,0.,false,true));assert(down.descentTarget==40.);
 for(int i=0;i<20000&&down.fastDescent;++i){
  auto input=dh.update(descending,dry,AircraftInput{},true);input.assisted=true;input.pitch=input.roll=input.yaw=0;input.climbTarget=std::clamp((dh.altitude-descending.position.y)*.08,-3.,3.);input.bankTarget=0;
  descending.step(.1,input,dry);assert(!descending.damaged&&!descending.grounded&&!descending.telemetry.stalled);down.descentReached(descending,dh);
 }
 assert(!down.fastDescent&&down.pace==0&&descending.position.y>45.&&descending.position.y<55.&&!dh.active);
 descending.position.y=2200.;descending.velocity={0,0,55};descending.telemetry=descending.measure(dry);
 assert(down.toggleDescent(descending,dh,dry,false,true));assert(!down.planDescent(descending,dh,dry,2180.,false,true));assert(!down.fastDescent&&down.pace==0);
 assert(down.toggleDescent(descending,dh,dry,false,true));down.landing.stage=CivilLandingGuidance::Final;down.landing.cap=1;assert(down.planDescent(descending,dh,dry,0.,false,true));down.stopDescent(descending,dh);
 down.landing={};assert(down.toggleDescent(descending,dh,dry,false,true));assert(!down.toggleDescent(descending,dh,dry,false,true));assert(down.pace==0);
 // Low-altitude activation, including explicit airport approach; manual authority returns on cancellation.
 for(double altitude:{600.,300.,120.,75.}){
  CivilFlightWorld low;FlightAssist hold;AircraftPhysics plane;plane.grounded=false;plane.position={0,altitude,0};plane.velocity={0,0,55};plane.telemetry=plane.measure(dry);low.manualArrival=true;
  assert(low.toggleDescent(plane,hold,dry,false,true));
  assert(low.planDescent(plane,hold,dry,0.,false,true));
  assert(low.rate(plane,0.,true,false,true)==(altitude<=80.?8:64));
  assert(low.rate(plane,0.,true,true,true)==1);
  low.stopDescent(plane,hold);assert(!hold.active&&!low.fastDescent);
 }
 {CivilFlightWorld low;FlightAssist lowHold;AircraftPhysics lowPlane;lowPlane.grounded=false;lowPlane.position={0,49.,0};lowPlane.velocity={0,0,55};lowPlane.telemetry=lowPlane.measure(dry);assert(!low.toggleDescent(lowPlane,lowHold,dry,false,true));}
 // Actual arrival-zone handoff keeps a pilot-requested descent active.
 for(const auto& ap:aviation_global::airports()){
  CivilFlightWorld approach;FlightAssist assist;AircraftPhysics plane;AircraftAir air{{},ap.location.alt};
  plane.grounded=false;plane.position={0,ap.location.alt+120.,0};plane.velocity={0,0,55};plane.telemetry=plane.measure(air);
  approach.updateArrivalAuthority(assist,plane,ap.location,3.,false);
  assert(approach.manualArrival&&approach.toggleDescent(plane,assist,air,false,true));
  approach.updateArrivalAuthority(assist,plane,ap.location,3.,false);
  assert(approach.fastDescent&&assist.active&&approach.planDescent(plane,assist,air,ap.location.alt,false,true));
  assert(approach.rate(plane,ap.location.alt,true,false,true)==64);
  for(int i=0;i<3000&&approach.fastDescent;++i){
   auto input=assist.update(plane,air,AircraftInput{},true);input.assisted=true;input.pitch=input.roll=input.yaw=0;input.climbTarget=std::clamp((assist.altitude-plane.position.y)*.08,-3.,3.);input.bankTarget=0.;
   plane.step(.1,input,air);assert(!plane.damaged&&!plane.grounded&&!plane.telemetry.stalled);approach.descentReached(plane,assist);
  }
  assert(!approach.fastDescent&&!assist.active&&plane.position.y-ap.location.alt>45.&&plane.position.y-ap.location.alt<55.);
 }
 // The real terrain underneath, not the terrain at a future position, owns contact.
 {AircraftPhysics craft;craft.grounded=false;craft.position={0,526,0};craft.velocity={0,0,55};AircraftInput input;input.assisted=true;input.throttle=.6;input.climbTarget=0.;AircraftAir air{{},100.};
  craft.stepTerrain(.1,input,air,530.,[](AirVector){return 100.;});assert(!craft.grounded&&!craft.damaged&&craft.position.y>525.);
  // Same altitude over an actual plateau is contact, and a banked touchdown records the reason.
  craft.position.y=526.5;craft.right={.9,-.435889894,0};craft.up={.435889894,.9,0};craft.forward={0,0,1};craft.velocity={0,-1,45};input.assisted=false;
  craft.stepTerrain(.02,input,air,526.,[](AirVector){return 526.;});assert(craft.grounded&&craft.damaged&&craft.damageCause==AircraftPhysics::Damage::BankedTouchdown);assert(craft.impactSurface==526.&&craft.impactAltitude>525.);
 }
 // Explicit low-altitude descent keeps T active. Only the last part is tapered.
 for(const auto& ap:aviation_global::airports()){
  CivilFlightWorld descent;FlightAssist hold;AircraftPhysics plane;AircraftAir air{{},ap.location.alt};plane.grounded=false;plane.position={0,ap.location.alt+250.,0};plane.velocity={0,0,55};plane.telemetry=plane.measure(air);descent.manualArrival=true;
  assert(descent.toggleDescent(plane,hold,air,false,true));assert(descent.planDescent(plane,hold,air,ap.location.alt,false,true));
  descent.cycleDescentPace();assert(descent.fastDescent&&descent.rate(plane,air.groundHeight,true,false,true)==480);
  descent.cycleDescentPace();assert(descent.rate(plane,air.groundHeight,true,false,true)==8);descent.cycleDescentPace();descent.cycleDescentPace();assert(descent.pace==3);
  double elapsed=0.;bool full=false,medium=false,slow=false;
  for(int i=0;i<2000&&descent.fastDescent;++i){double budget=descent.descentRate(plane,air.groundHeight)/30.;
   while(budget>1e-8&&descent.fastDescent){int rate=descent.descentRate(plane,air.groundHeight);full|=rate==480;medium|=rate==64;slow|=rate==8;double step=std::min(.1,budget);auto in=hold.update(plane,air,AircraftInput{},true);in.assisted=true;in.pitch=in.roll=in.yaw=0;in.climbTarget=std::clamp((hold.altitude-plane.position.y)*.08,-3.,3.);in.bankTarget=0.;plane.stepTerrain(step,in,air,air.groundHeight,[&](AirVector){return air.groundHeight;});assert(!plane.damaged&&!plane.grounded);elapsed+=step;budget-=step;descent.descentReached(plane,hold);if(descent.fastDescent&&descent.descentRate(plane,air.groundHeight)<rate)break;}
  }
  assert(full&&medium&&slow&&!descent.fastDescent&&elapsed>0.&&plane.position.y-air.groundHeight>45.&&plane.position.y-air.groundHeight<55.);
 }
 for(int i=0;i<aviation_global::airportCount;++i)assert(CivilFlightWorld::solidGround(CivilRunwayTrack::point(i,1,350.)));
 // Down must override the full-throttle automatic +3 m/s climb request.
 // Exercise the same manual input helper used by both flight loops.
 for(double flap:{0.,.5,1.})for(double power:{.65,1.}){
  AircraftPhysics pilot;pilot.grounded=false;pilot.position={0,3900,0};pilot.velocity={0,0,65};pilot.flapPosition=flap;
  AircraftInput input;input.assisted=true;input.flaps=flap;input.throttle=power;input.pitch=-1.;input.climbTarget=power>.85?3.:0.;
  CivilFlightWorld::manualVertical(pilot,input,clear);assert(input.pitch==0.&&input.climbTarget==-5.);
  for(int i=0;i<100;++i)pilot.step(.1,input,clear);
  assert(!pilot.damaged&&!pilot.grounded&&!pilot.telemetry.stalled&&pilot.position.y<3880.&&pilot.telemetry.verticalSpeed< -2.);
 }
 AircraftPhysics lowApproach;lowApproach.grounded=false;lowApproach.position.y=20.;AircraftInput lower;lower.pitch=-1.;lower.climbTarget=3.;CivilFlightWorld::manualVertical(lowApproach,lower,clear);assert(lower.climbTarget==-2.5);
 AircraftInput raise;raise.pitch=1.;CivilFlightWorld::manualVertical(lowApproach,raise,clear);assert(raise.climbTarget==4.);
 lowApproach.grounded=true;AircraftInput taxi;taxi.pitch=-1.;CivilFlightWorld::manualVertical(lowApproach,taxi,clear);assert(taxi.pitch==-1.);
 // Low-level cruise over flat terrain does not automatically climb to 700m.
 assert(CivilFlightWorld::throttleAxis(false,false)==0.&&CivilFlightWorld::throttleAxis(true,false)==1.&&CivilFlightWorld::throttleAxis(false,true)==-1.);
 CivilFlightWorld lowCruise;FlightAssist lowCruiseHold;AircraftPhysics lowCraft;AircraftAir lowAir{{},515.};
 lowCraft.grounded=false;lowCraft.position.y=615.;lowCraft.velocity={0,0,60.};lowCraft.telemetry=lowCraft.measure(lowAir);lowCruise.pace=4;
 lowCruise.protectCruise(lowCraft,lowCruiseHold,lowAir,515.,false,true,false);
 assert(lowCruiseHold.active&&!lowCruise.terrainClimb&&lowCruiseHold.altitude==615.);
 assert(lowCruise.rate(lowCraft,515.,true,false,true)==480);
 // No distance-based speed cap. Even directly over an airport, altitude,
 // aircraft condition and pilot input determine the permitted rate.
 for(auto ap:aviation_global::airports())for(double d:{0.,5000.,12000.,49000.,51000.}){
  auto near=aviation_global::advance(ap.location,0.,d);CivilFlightWorld arrival;FlightAssist h;AircraftPhysics plane=lowCraft;plane.position.y=ap.location.alt+100.;arrival.pace=4;arrival.updateArrivalAuthority(h,plane,near,3.,false);
  assert(arrival.rate(plane,ap.location.alt,true,false,true)==480);
  if(arrival.manualArrival)assert(arrival.rate(plane,ap.location.alt,false,false,true)==480&&!h.active);
 }
 assert(CivilFlightWorld::clearanceRate(30.,480)==8&&CivilFlightWorld::clearanceRate(20.,480)==1);
 AircraftInput lowDown;lowDown.throttle=.38;lowDown.pitch=-1.;CivilFlightWorld::manualVertical(lowCraft,lowDown,lowAir);assert(lowDown.throttle==.38&&lowDown.climbTarget==-5.);
 // Full frame of low-level 480x cruise over flat ground, using normal cruise integration.
 double lowRemaining=16.,lowElapsed=0.;while(lowRemaining>1e-8){auto input=lowCruiseHold.update(lowCraft,lowAir,AircraftInput{},true);input.assisted=true;input.pitch=input.roll=input.yaw=0;input.climbTarget=std::clamp((lowCruiseHold.altitude-lowCraft.position.y)*.08,-3.,3.);input.bankTarget=0.;double span=CivilFlightWorld::steady(lowCraft,lowCruiseHold,lowAir)?std::min(CivilFlightWorld::cruiseSpan(lowCraft,lowRemaining),120./std::max(1.,lowCraft.telemetry.groundSpeed)):std::min(.1,lowRemaining);double used=CivilFlightWorld::advanceHeldCruise(lowCraft,lowCruiseHold,input,lowAir,span);lowRemaining-=used;lowElapsed+=used;assert(!lowCraft.grounded&&!lowCraft.damaged);}
 assert(CivilFlightWorld::deliveredRate(lowElapsed,1./30.,480)==480&&std::abs(lowCraft.position.y-615.)<10.);
 // Hold down from 20m AGL through real wheel contact without changing power.
 AircraftPhysics landingPilot;landingPilot.grounded=false;landingPilot.position.y=535.;landingPilot.velocity={0,0,55.};landingPilot.flapPosition=.5;
 for(int step=0;step<2000&&!landingPilot.grounded&&!landingPilot.damaged;++step){AircraftInput command;command.assisted=true;command.pitch=-1.;command.throttle=.38;command.flaps=.5;CivilFlightWorld::manualVertical(landingPilot,command,lowAir);assert(command.throttle==.38);landingPilot.step(.025,command,lowAir);}
 assert(landingPilot.grounded&&!landingPilot.damaged&&std::abs(landingPilot.position.y-516.2)<1e-6);
 lowCraft.position.y=516.2;lowCraft.grounded=true;assert(lowCruise.rate(lowCraft,515.,true,false,true)==1);
 AircraftInput groundDown;groundDown.throttle=.38;groundDown.pitch=-1.;CivilFlightWorld::manualVertical(lowCraft,groundDown,lowAir);assert(groundDown.throttle==.38);
 // T selection is accepted even when manual input or a stall limits the active rate.
 CivilFlightWorld keys; AircraftPhysics keyPlane;keyPlane.grounded=false;keyPlane.position.y=2200;keyPlane.velocity={0,0,55};
 for(int n=1;n<=5;++n){assert(keys.selectPace(keyPlane,true));assert(keys.pace==n%5);assert(keys.rate(keyPlane,0,true,true,true)==1);}
 keyPlane.telemetry.stalled=true;assert(keys.selectPace(keyPlane,true));assert(keys.pace==1&&keys.rate(keyPlane,0,true,false,true)==1);keyPlane.telemetry.stalled=false;assert(keys.rate(keyPlane,0,true,false,true)==8);
 keyPlane.grounded=true;assert(!keys.selectPace(keyPlane,true)&&keys.pace==1);
 // Automatic flight uses selected pace, with reduced rates near touchdown.
 CivilFlightWorld autoPace;AircraftPhysics autoPlane;AircraftAir autoAir{};
 autoPlane.grounded=false;autoPlane.position.y=300;autoPlane.velocity={0,0,45};
 autoPace.pace=4;autoPace.beginAutomatic();assert(autoPace.pace==4);
 assert(autoPace.automaticRate(autoPlane,autoAir,true,false,false)==64);
 assert(autoPace.automaticRate(autoPlane,autoAir,true,false,true)==8);
 assert(autoPace.automaticRate(autoPlane,autoAir,false,false,false)==8);
 autoPlane.position.y=80;assert(autoPace.automaticRate(autoPlane,autoAir,false,false,false)==1);
 autoPlane.grounded=true;assert(autoPace.automaticRate(autoPlane,autoAir,false,false,false)==1);
 assert(autoPace.automaticRate(autoPlane,autoAir,false,true,false)==8);
 assert(autoPace.selectPace(autoPlane,true,true)&&autoPace.pace==0);
 double rem=64./30.;int rate=64;assert(CivilFlightWorld::restrictFrameRate(8,rate,rem,.1,1./30.));assert(rate==8&&std::abs(rem-(8./30.-.1))<1e-9);
 // Controlled, level runway approaches with the same private prop physics.
 // This is not a full terrain/weather or graphical integration test.
 for(auto ap:aviation_global::airports())for(double direction:{0.,pi}){
  CivilFlightWorld flight;AircraftPhysics plane;FlightAssist unused;AircraftAir runwayAir{{},ap.location.alt};
  flight.remote=true;flight.location=aviation_global::advance(ap.location,direction,6500.);
  const double sign=direction==0.?1.:-1.;plane.position={0,ap.location.alt+300.,0};plane.grounded=false;plane.velocity={0,0,45*sign};plane.forward={0,0,sign};plane.right={sign,0,0};plane.telemetry=plane.measure(runwayAir);
  auto& automatic=flight.autoLand;assert(automatic.start(plane,flight.location,runwayAir,3.,ap.name));
  for(int j=0;j<18000&&automatic.active()&&!plane.damaged;++j){auto command=automatic.update(plane,flight.location,runwayAir,[&](Geo){return runwayAir.groundHeight;});plane.step(.1,command,runwayAir);flight.rebase(plane,unused);}
  assert(automatic.phase==CivilAutoLanding::Stopped&&!plane.damaged&&plane.grounded&&plane.velocity.length()<.5);
  auto q=automatic.coords(flight.location);assert(std::abs(q.x)<automatic.width*.5&&std::abs(q.z)<automatic.length*.5);
 }
 // Frame-budgeted accelerated landings, using identical controller and step
 // sizing as the game loop. Compare progress at 1x and selected 960x.
 for(auto ap:aviation_global::airports())for(double direction:{0.,pi}){
  auto simulate=[&](int selected){CivilFlightWorld flight;AircraftPhysics plane;FlightAssist unused;AircraftAir runwayAir{{},ap.location.alt};
   flight.remote=true;flight.location=aviation_global::advance(ap.location,direction,6500.);flight.pace=selected;
   const double sign=direction==0.?1.:-1.;plane.position={0,ap.location.alt+300.,0};plane.grounded=false;plane.velocity={0,0,45*sign};plane.forward={0,0,sign};plane.right={sign,0,0};plane.telemetry=plane.measure(runwayAir);
   auto& automatic=flight.autoLand;assert(automatic.start(plane,flight.location,runwayAir,3.,ap.name));
   int frames=0;bool accelerated=false;auto cap=[&](){return flight.automaticRate(plane,runwayAir,automatic.phase==CivilAutoLanding::Intercept,false,false);};
   for(;frames<60000&&automatic.active()&&!plane.damaged;++frames){const double wall=1./30.;int rate=cap();accelerated|=rate>1;double rem=CivilFlightWorld::requestedSeconds(wall,rate),elapsed=0;
    while(rem>1e-8&&automatic.active()&&!plane.damaged){CivilFlightWorld::restrictFrameRate(cap(),rate,rem,elapsed,wall);if(rem<=1e-8)break;
     auto command=automatic.update(plane,flight.location,runwayAir,[&](Geo){return runwayAir.groundHeight;});if(!automatic.active())break;
     CivilFlightWorld::restrictFrameRate(cap(),rate,rem,elapsed,wall);if(rem<=1e-8)break;
     double h=CivilFlightWorld::automaticStep(rem,plane,runwayAir);assert(h<=.10000001);plane.step(h,command,runwayAir);flight.rebase(plane,unused);rem-=h;elapsed+=h;
    }
   }
   assert(automatic.phase==CivilAutoLanding::Stopped&&!plane.damaged&&plane.grounded&&plane.velocity.length()<.5);auto q=automatic.coords(flight.location);assert(std::abs(q.x)<automatic.width*.5&&std::abs(q.z)<automatic.length*.5);if(selected)assert(accelerated);return frames;
  };int normal=simulate(0),quick=simulate(4);assert(quick<normal);std::cout<<ap.name<<" auto landing frames "<<normal<<" -> "<<quick<<"\n";
 }
 // Low-energy and terrain cautions must not modify manual controls.
 CivilFlightProtection safety; AircraftPhysics endangered; AircraftAir hillAir{{},500.};
 endangered.grounded=false;endangered.position.y=526.;endangered.velocity={0,-3,19};endangered.flapPosition=1.;
 AircraftInput danger;danger.throttle=.14;danger.roll=.9;danger.pitch=-1.;danger.climbTarget=-5.;
 assert(safety.guard(endangered,danger,hillAir,500.,false,true));assert(danger.throttle==.14&&danger.roll==.9&&danger.pitch==-1.&&danger.climbTarget==-5.);
 // Safe aligned runway approach is not blocked solely because it is low.
 AircraftPhysics onFinal;onFinal.grounded=false;onFinal.position.y=520.;onFinal.velocity={0,-1.,42.};onFinal.flapPosition=1.;AircraftInput finalInput;finalInput.climbTarget=-1.;
 assert(!safety.guard(onFinal,finalInput,hillAir,500.,true,true));assert(finalInput.climbTarget==-1.);
 assert(safety.guard(onFinal,finalInput,hillAir,500.,false,true));assert(finalInput.climbTarget==-1.);
 // Give a banked low-level pilot an early advisory, without controlling the aircraft.
 AircraftPhysics lowBank; lowBank.grounded=false; lowBank.position.y=620.;lowBank.velocity={0,-.5,50.};
 lowBank.right={std::cos(.44),-std::sin(.44),0};lowBank.up={std::sin(.44),std::cos(.44),0};
 AircraftAir lowBankSurface{{},570.};AircraftInput pilotInput;pilotInput.throttle=.38;pilotInput.pitch=-1.;pilotInput.roll=.5;
 assert(safety.guard(lowBank,pilotInput,lowBankSurface,570.,false,true));assert(safety.reason==CivilFlightProtection::Bank);
 assert(pilotInput.throttle==.38&&pilotInput.pitch==-1.&&pilotInput.roll==.5&&!lowBank.damaged);
 assert(safety.guard(lowBank,pilotInput,lowBankSurface,570.,true,false)); // engine-off warning still available
 // Every airport must keep manual authority independent of approach heading.
 for(auto ap:aviation_global::airports()){CivilFlightWorld authority;FlightAssist held;AircraftPhysics pilot;pilot.grounded=false;pilot.position.y=ap.location.alt+200.;pilot.velocity={0,0,50};held.active=true;authority.pace=4;authority.updateArrivalAuthority(held,pilot,ap.location,3.,false);assert(authority.manualArrival&&!held.active&&authority.rate(pilot,ap.location.alt,false,false,true)==480&&authority.pace==4);authority.protectCruise(pilot,held,AircraftAir{{},ap.location.alt},ap.location.alt+2000.,false,true,false);assert(!held.active&&!authority.terrainClimb);}
 for(auto site:infrastructure::sites)for(double side:{-1.,1.})for(double d:{0.,1000.,3000.,5000.})for(double x:{-1000.,0.,1000.}){auto g=infrastructure::at(site,infrastructure::runwayX+x,side*(site.runwayLength*.5+d));auto a=geography(g);assert(a.land&&!a.river&&!a.lake&&std::abs(a.elevation-site.centre.alt)<.001);assert(infrastructure::clearVegetation(g));}
 // Exercise the real collision detector and the explicit gameplay rescue.
 AircraftPhysics collision;collision.grounded=false;collision.position.y=503.;collision.velocity={0,-12.,35.};auto preCollision=collision;AircraftInput noHelp;
 for(int i=0;i<10&&!collision.damaged;++i)collision.step(.1,noHelp,hillAir);
 assert(collision.damaged);assert(safety.rescue(collision,preCollision,hillAir,540.,true));assert(!collision.damaged&&!collision.grounded&&collision.position.y>=690.&&std::abs(collision.roll())<1e-9&&safety.recoveries==1);
 assert(collision.measure(hillAir).airspeed>=CivilFlightProtection::safeSpeed(collision,hillAir));
 collision.impact();assert(!safety.rescue(collision,preCollision,hillAir,540.,false));
 // Across the antimeridian and near the pole, pose remains orthonormal.
 w.location={80*pi/180,179*pi/180,2200};a.forward={0,0,-1};a.right={-1,0,0};a.up={0,1,0};a.velocity={0,0,-60};h.heading=pi;
 for(int i=0;i<1000;++i){a.position.x=a.velocity.x*100.;a.position.z=a.velocity.z*100.;w.rebase(a,h);assert(std::isfinite(w.location.lat)&&std::isfinite(w.location.lon));assert(std::abs(a.velocity.length()-60)<1e-6);assert(std::abs(a.right.dot(a.up))<1e-7);}
 // Return to the authored chart without resetting aircraft state.
 w.location=atlasToGeo(Planet{},3000,2800,2200);w.exit(a);assert(!w.remote&&std::abs(a.position.x-3000)<1e-5&&std::abs(a.position.z-2800)<1e-5);assert(std::abs(a.velocity.length()-60)<1e-6);
 w.clock=125.5;assert(w.minutes()==2&&std::abs(w.clock-5.5)<1e-8);w.cancel();assert(w.pace==0&&w.activeRate==1);
 // Takeoff: at every continental runway, compare identical physics at 1x and
 // 4x. Use the frame loop's ground substep and departure handoff rules.
 for(int airport=0;airport<6;++airport)for(int direction:{-1,1}){
  auto ap=aviation_global::airports()[airport];AircraftAir air{{},ap.location.alt};
  auto simulate=[&](bool boost){AircraftPhysics plane;plane.position={0,air.groundHeight+1.2,0};plane.forward={0,0,double(direction)};plane.right={double(direction),0,0};AircraftInput cmd;cmd.throttle=1.;cmd.pitch=1.;cmd.flaps=.5;cmd.assisted=true;
   double cx=airport==0?aerospaceRunwayX:infrastructure::runwayX,cz=airport==0?aerospaceRunwayCenter:0.,width=aerospaceRunwayWidth,length=aerospaceRunwayLength;
   double start=cz-direction*(length*.5-60.);int frames=0;double simulated=0.;
   auto aligned=[&](){if(airport==0){auto copy=plane;copy.position.x+=cx;copy.position.z+=start;return CivilFlightWorld::localTakeoffRunway(copy);}auto g=infrastructure::at(infrastructure::sites[airport-1],cx+plane.position.x,start+plane.position.z);return CivilFlightWorld::regionalTakeoffRunway(plane,g);};
   assert(aligned());assert(CivilFlightWorld::boostTakeoff(plane,cmd,true,aligned(),false));assert(!CivilFlightWorld::boostTakeoff(plane,cmd,true,aligned(),true));auto braking=cmd;braking.brake=1;assert(!CivilFlightWorld::boostTakeoff(plane,braking,true,aligned(),false));auto steering=cmd;steering.yaw=1.;assert(!CivilFlightWorld::boostTakeoff(plane,steering,true,aligned(),false));
   while(plane.grounded&&frames<1800){++frames;int rate=boost&&CivilFlightWorld::boostTakeoff(plane,cmd,true,aligned(),false)?CivilFlightWorld::takeoffPace:1;double left=CivilFlightWorld::requestedSeconds(1./30.,rate);
    while(left>1e-8&&plane.grounded){assert(!CivilFlightWorld::arrivalHandoff(plane,rate,false,false,true));double step=std::min(left,.025);plane.step(step,cmd,air);simulated+=step;left-=step;assert(!plane.damaged);if(rate>1&&!CivilFlightWorld::boostTakeoff(plane,cmd,true,aligned(),false))break;}
   }
   assert(!plane.grounded&&!plane.damaged&&std::abs(plane.position.z)<500.);assert(!CivilFlightWorld::boostTakeoff(plane,cmd,true,aligned(),false));assert(!CivilFlightWorld::arrivalHandoff(plane,1,false,false,true));return std::array<double,3>{frames/30.,std::abs(plane.position.z),simulated};
  };
  auto normal=simulate(false),quick=simulate(true);assert(quick[0]<normal[0]*.28&&std::abs(normal[1]-quick[1])<3.&&std::abs(normal[2]-quick[2])<.1);
  std::cout<<ap.code<<" runway direction "<<direction<<" takeoff "<<normal[0]<<" -> "<<quick[0]<<" s; roll "<<quick[1]<<" m\n";
 }
 std::cout<<"Civil flight world handoff, pose transport and pace limits passed\n";
}
