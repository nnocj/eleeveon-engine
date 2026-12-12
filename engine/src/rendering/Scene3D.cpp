#include "eleeveon/engine/MobilePresentation.hpp"
#include "eleeveon/engine/CampusNavigation.hpp"
#include "eleeveon/engine/RegionalAirportRenderer.hpp"
#include "eleeveon/engine/RegionalFlightMap.hpp"
#include "eleeveon/engine/FlightMinimapTrack.hpp"
#include "eleeveon/engine/GlobalNavigation.hpp"
#include "eleeveon/engine/CivilArrivalEstimate.hpp"
#include "eleeveon/engine/AircraftVisual.hpp"
#include "eleeveon/engine/RecoveryFacilityVisual.hpp"
#include "eleeveon/engine/OrbitalCamera.hpp"
#include "eleeveon/engine/SurfaceFlightView.hpp"
#include "eleeveon/engine/PhysicalOrbitCamera.hpp"
#include "eleeveon/engine/RecoveryVisual.hpp"
#include "eleeveon/engine/Aerospace.hpp"
#include "eleeveon/engine/AscentVisual.hpp"
#include "eleeveon/engine/SpacecraftVisual.hpp"
#include "eleeveon/engine/ArchitectureCache.hpp"
#include "eleeveon/engine/PlanetaryView.hpp"
#include "eleeveon/engine/PlanetaryHorizon.hpp"
#include "eleeveon/engine/PlanetaryGlobe.hpp"
#include "eleeveon/engine/PlanetaryClimate.hpp"
#include "eleeveon/engine/PlanetaryFrame.hpp"
#include "eleeveon/engine/FlightPresentation.hpp"
#include "eleeveon/engine/RegionalWeatherView.hpp"
#include "eleeveon/engine/AviationLighting.hpp"
#include "eleeveon/engine/FacilityLayout.hpp"
#include "eleeveon/engine/WaterEffects.hpp"
#include "eleeveon/engine/SpaceVehicles.hpp"
#include "eleeveon/engine/WorldCoasts.hpp"
#include "SceneRenderInternal.hpp"
#include "rlgl.h"
#include "eleeveon/engine/Cinematic.hpp"
#include "labadi/Scene3D.hpp"
#include "eleeveon/engine/WeatherSystem.hpp"
#include "labadi/World.hpp"
#include "labadi/Atlas.hpp"
#include "labadi/Environment.hpp"
#include "eleeveon/engine/RoadEngineering.hpp"
#include "eleeveon/engine/NetworkProfiles.hpp"
#include "eleeveon/engine/Atmosphere.hpp"
#include "labadi/Climate.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include "eleeveon/engine/ViewCulling.hpp"
#include "eleeveon/engine/SpatialGrid.hpp"
#include "UtilityRenderer.inl"
namespace labadi {
#include "AviationLights.inl"
#include "PlanetaryGlobe.inl"
#include "PlanetaryHorizon.inl"
void Scene3D::unload(){stopTerrainStreaming();releaseGraphics();}
Camera3D Scene3D::civilCamera(Vector3 p)const{
 using namespace eleeveon::engine;
 Camera3D cam{};cam.up={0,1,0};cam.fovy=60;cam.projection=CAMERA_PERSPECTIVE;auto f=aircraft_.forward,u=aircraft_.up,r=aircraft_.right;
 auto vec=[](AirVector a){return Vector3{float(a.x),float(a.y),float(a.z)};};AirVector base{p.x,p.y,p.z};
 cam.target=p;float a=yaw_,e=pitch_,d=25*zoom_;
 if(mode_==0||mode_==7){auto eye=base+r*(mode_==0?-.30:0.)+u*.25+f*(mode_==0?1.0:1.35);cam.position=vec(eye);cam.target=vec(eye+f*(mode_==0?30.:-30.)+u*(mode_==0?-.5:-2.5));cam.up=vec(u);}
 else if(mode_==1){cam.position=vec(base-f*(22*zoom_)+AirVector{0,8*zoom_+f.y*10*zoom_,0});}
 else if(mode_==6){cam.position=vec(base+f*(24*zoom_)+AirVector{0,3,0});}
 else {if(mode_==2){e=1.56f;d=100*zoom_;cam.projection=CAMERA_ORTHOGRAPHIC;cam.fovy=100*zoom_;}if(mode_==3){e=.75f;d=95*zoom_;cam.projection=CAMERA_ORTHOGRAPHIC;cam.fovy=90*zoom_;}if(mode_==4){a+=1.5707963f;e=.08f;d=35*zoom_;}if(mode_==5){e=.35f;d=80*zoom_;}cam.position={p.x+std::sin(a)*std::cos(e)*d,p.y+std::sin(e)*d,p.z+std::cos(a)*std::cos(e)*d};}
 return cam;
}
void Scene3D::drawCivilAircraft(Vector3 p,double time,bool runway,bool night)const{
 using namespace eleeveon::engine;auto r=aircraft_.right,u=aircraft_.up,f=aircraft_.forward;
 float m[16]={float(r.x),float(r.y),float(r.z),0,float(u.x),float(u.y),float(u.z),0,float(f.x),float(f.y),float(f.z),0,0,0,0,1};
 rlPushMatrix();rlTranslatef(p.x,p.y,p.z);rlMultMatrixf(m);
 if(flying_&&(mode_==0||mode_==7))aviation::cabin(aviation::Model::PrivateProp,mode_==0);
 else aviation::exterior(aviation::Model::PrivateProp,true,true,float(aircraft_.flapPosition),float(throttle_),time,aviationLights(time,engineOn_,!aircraft_.grounded,runway,aircraft_.telemetry.groundSpeed>.5,night));
 rlPopMatrix();
}
void Scene3D::drawCivilHud()const{
 using namespace eleeveon::engine;
 if(eleeveon::mobile::compactHud()){
  const auto t=aircraft_.telemetry;const auto f=flightInstruments(aircraft_);int w=std::min(252,std::max(156,GetScreenWidth()/3)),x=8,y=34,fs=std::clamp(GetScreenHeight()/35,12,16);
  DrawRectangleRounded({float(x),float(y),float(w),float(5*(fs+3)+10)},.10f,4,{12,24,36,225});
  auto line=[&](const char* msg,int i,Color c){BeginScissorMode(x+5,y,w-10,5*(fs+3)+10);DrawText(msg,x+7,y+5+i*(fs+3),fs,c);EndScissorMode();};
  line(TextFormat("ALT %.0f m | IAS %.0f kt",aircraft_.position.y,f.indicatedKnots),0,RAYWHITE);
  line(TextFormat("HDG %03.0f | VS %+.1f",std::fmod(180.-f.heading+360.,360.),t.verticalSpeed),1,RAYWHITE);
  line(TextFormat("Power %.0f%% | Flaps %d",throttle_*100,flapSetting_),2,SKYBLUE);
  line(aircraft_.damaged?"AIRCRAFT DAMAGED":t.stalled?"STALL - lower nose":aircraft_.grounded?"Ground | Takeoff ready":civil_.autoLand.active()?civil_.autoLand.label():autoReturn_.active()?autoReturn_.label():"Manual flight",3,(aircraft_.damaged||t.stalled)?RED:GOLD);
  const auto& g=civil_.displayedLanding;double clearance=std::max(0.,aircraft_.position.y-civil_.groundAltitude);line(TextFormat("AGL %.0f m | %dx",clearance,civil_.activeRate),4,clearance<150&&!aircraft_.grounded?ORANGE:SKYBLUE);if(g.stage!=CivilLandingGuidance::None&&civil_.landingGuideVisible&&!aircraft_.damaged&&!t.stalled){DrawRectangle(x+5,y+5+3*(fs+3),w-10,fs+3,{12,24,36,255});line(g.label(),3,GOLD);}
  return;
 }

 auto t=aircraft_.telemetry;DrawRectangle(12,38,460,104,Fade(BLACK,.75f));DrawText(TextFormat("Throttle %.0f%% | TAS %.0f km/h",throttle_*100,t.airspeed*3.6),20,44,18,RAYWHITE);DrawText(TextFormat("Altitude %.0f m | VS %.1f m/s",aircraft_.position.y,t.verticalSpeed),20,66,18,RAYWHITE);DrawText(aircraft_.damaged?"AIRCRAFT DAMAGED - R to recover":t.stalled?"STALL - lower nose":(aircraft_.grounded?"ON GROUND | W/S power | Hold Up: fast takeoff":"W/S throttle | Up/Down altitude | A/D roll"),20,88,16,(aircraft_.damaged||t.stalled)?RED:RAYWHITE);DrawText(TextFormat("Y Engine %s | O Brake %s | U Flaps %d",engineOn_?"ON":"OFF",parkingBrake_?"SET":"OFF",flapSetting_),20,110,16,RAYWHITE);
 auto f=flightInstruments(aircraft_);int x=12,y=146;DrawRectangle(x,y,350,108,Fade(BLACK,.75f));DrawText(TextFormat("HDG %03.0f | IAS %.0f kt",std::fmod(180.-f.heading+360.,360.),f.indicatedKnots),x+8,y+6,18,RAYWHITE);DrawText(TextFormat("ALT %.0f ft | VSI %+.0f ft/min",f.altitudeFeet,f.verticalFeetPerMinute),x+8,y+29,16,RAYWHITE);DrawText(TextFormat("Pitch %+.1f | Bank %+.1f",f.pitch,f.bank),x+8,y+51,16,RAYWHITE);DrawText(civil_.autoLand.phase!=CivilAutoLanding::Off?civil_.autoLand.label():autoReturn_.phase!=AutoReturn::Off?autoReturn_.label():(flightAssist_.active?TextFormat(eleeveon::mobile::hint("J: Hold | Target %.0f m/s","Hold | Target %.0f m/s"),flightAssist_.speed):(civil_.remote||CivilLandingGuidance::intercontinentalLocal(aircraft_.position.x,aircraft_.position.z))?eleeveon::mobile::hint("J: Hold | Landing guidance","Hold | Landing guidance"):eleeveon::mobile::hint("J: Hold | L: Civil auto return","Hold | Auto return")),x+8,y+76,16,RAYWHITE);
 int requested=CivilFlightWorld::rates[civil_.pace],effective=civil_.activeRate;
 DrawRectangle(12,258,460,civil_.terrainClimb||civil_.fastDescent?82:requested>effective?82:64,Fade(BLACK,.75f));DrawText(aircraft_.grounded&&effective>1&&!civil_.autoLand.active()&&!autoReturn_.active()?TextFormat("TAKEOFF PACE | Active %dx",effective):TextFormat("T: selected %dx | Active %dx",requested,effective),20,263,15,requested>1||effective>1?GOLD:RAYWHITE);
 if(requested>effective){const char* reason=CivilFlightWorld::limitName(civil_.limit);DrawText(TextFormat("Limited: %s",*reason?reason:"frame processing / handoff"),20,301,14,ORANGE);}
 DrawText(TextFormat("Ground %.0f m | AGL %.0f m | Ahead %.0f m",civil_.groundAltitude,aircraft_.position.y-civil_.groundAltitude,civil_.aheadAltitude),20,282,13,LIGHTGRAY);
 if(civil_.terrainClimb)DrawText(TextFormat("Cruise climbing to %.0f m; pace resumes when clear",flightAssist_.altitude),20,321,13,SKYBLUE);
 else if(civil_.fastDescent)DrawText(TextFormat(eleeveon::mobile::hint("DESCENT to %.0f m | T: pace | Shift+T: stop","DESCENT to %.0f m | Travel pace | Shift+T: stop"),civil_.descentTarget),20,321,13,SKYBLUE);
 else DrawText(civil_.autoLand.active()||autoReturn_.active()?"T: auto flight pace | Manual input: cancel auto":"Shift+T: fast descent | T: cruise pace",20,requested>effective?321:301,13,SKYBLUE);
 if(aircraft_.damaged){DrawRectangle(12,344,460,44,Fade(BLACK,.85f));DrawText(aircraft_.damageLabel(),20,349,15,RED);DrawText(TextFormat("Impact ALT %.0f | Surface %.0f m | Sink %.1f | Bank %.0f",aircraft_.impactAltitude,aircraft_.impactSurface,aircraft_.impactSink,aircraft_.impactBank*180/planet::pi),20,369,13,RAYWHITE);}
 else if(civil_.protection.noticeSeconds>0){DrawRectangle(12,344,460,24,Fade(BLACK,.8f));DrawText(civil_.protection.label(),20,349,13,GOLD);}
 // Radio altitude is the relevant height for terrain contact, not the MSL altimeter.
 const double agl=std::max(0.,aircraft_.position.y-civil_.groundAltitude);
 if(!aircraft_.damaged&&!aircraft_.grounded&&agl<300.){
  const bool bankRisk=agl<150.&&std::abs(aircraft_.roll())>.25;
  const bool terrainRisk=civil_.protection.reason==CivilFlightProtection::Terrain&&civil_.protection.noticeSeconds>0.;
  const char* message=bankRisk?"LEVEL WINGS BEFORE TOUCHDOWN":terrainRisk?"TERRAIN CLOSE / AHEAD - CHECK CLEARANCE":agl<30.?"GROUND VERY CLOSE - CHECK LANDING SURFACE":"LOW ALTITUDE - MONITOR CLEARANCE";
  int bw=std::min(420,GetScreenWidth()-24),bx=(GetScreenWidth()-bw)/2,by=GetScreenWidth()<1360?GetScreenHeight()/2-80:38;
  DrawRectangle(bx,by,bw,65,Fade(BLACK,.88f));Color warning=agl<30.||bankRisk?RED:GOLD;
  DrawText(TextFormat("GROUND CLEARANCE (AGL): %.0f m",agl),bx+8,by+6,19,warning);
  DrawText(message,bx+8,by+30,13,warning);
  DrawText("Advisory only | You retain flight control",bx+8,by+47,12,LIGHTGRAY);
 }
 const auto& g=civil_.displayedLanding;
 if(g.stage!=CivilLandingGuidance::None&&!civil_.landingGuideVisible){
  const char* hint=eleeveon::mobile::hint("Landing guide hidden | H: show","Landing guide hidden | Show guide");int tw=MeasureText(hint,14);int hx=std::max(12,GetScreenWidth()-tw-24);DrawRectangle(hx,88,tw+12,25,Fade(BLACK,.75f));DrawText(hint,hx+6,94,14,SKYBLUE);
 }
 if(g.stage!=CivilLandingGuidance::None&&civil_.landingGuideVisible){
  int w=std::min(420,GetScreenWidth()-24),x=std::max(12,GetScreenWidth()-w-12),y=88;
  DrawRectangle(x,y,w,194,Fade(BLACK,.83f));Color status=g.stage==CivilLandingGuidance::GoAround?RED:GOLD;
  DrawText(g.label(),x+8,y+6,17,status);
  DrawText(TextFormat("%s | %.1f km",g.airport,g.distance/1000.),x+8,y+29,14,SKYBLUE);
  DrawText(TextFormat("Course %03.0f | Runway %03.0f | %.0f m",std::fmod(g.course*180/planet::pi+360.,360.),std::fmod(g.runwayHeading*180/planet::pi+360.,360.),g.runwayLength),x+8,y+49,15,RAYWHITE);
  DrawText(TextFormat("Target ALT %.0f m | Speed %.0f km/h",g.targetAltitude,g.targetSpeed*3.6),x+8,y+69,15,RAYWHITE);
  DrawText(TextFormat("Throttle %.0f%% | VS %+.1f m/s | Flaps %d",g.targetThrottle*100,g.descentRate,g.flaps),x+8,y+89,15,RAYWHITE);
  const char* action=g.stage==CivilLandingGuidance::Rollout?"Throttle idle; hold SPACE to brake":g.stage==CivilLandingGuidance::GoAround?"Advisory: consider go-around":g.stage==CivilLandingGuidance::Rejoin?"Rejoin approach; maintain safe altitude":g.stage==CivilLandingGuidance::Flare?"Level wings; gently raise nose":g.terrainCaution?"Terrain ahead: maintain clearance":g.weatherCaution?"Wind / visibility caution - consider diversion":g.stage==CivilLandingGuidance::Prepare?"Plan descent; adjust throttle gradually":"Adjust W/S, arrows and U gradually";
  DrawText(action,x+8,y+110,14,status);
  const char* power=throttle_>g.targetThrottle+.05?"Reduce throttle":throttle_<g.targetThrottle-.05?"Increase throttle":"Maintain throttle";
  const char* height=g.stage==CivilLandingGuidance::Rollout?"Brake":g.stage==CivilLandingGuidance::Rejoin?"Maintain safe altitude":g.stage==CivilLandingGuidance::Flare?"Flare gently":aircraft_.position.y>g.targetAltitude+25?"Descend gradually":aircraft_.position.y<g.targetAltitude-25?"Climb / maintain clearance":"Maintain altitude";
  DrawText(TextFormat("%s | %s",power,height),x+8,y+130,14,RAYWHITE);DrawText(TextFormat("Crosswind %.0f km/h | T limit %dx",g.crosswind*3.6,civil_.landing.cap),x+8,y+150,14,RAYWHITE);DrawText(eleeveon::mobile::hint("H: hide | Advisory only | Shift+L: auto land","Hide guide | Advisory only | Shift+L: auto land"),x+8,y+170,13,LIGHTGRAY);
 }

}
eleeveon::engine::CivilRunwayTrack::Path Scene3D::civilRunwayPath(const eleeveon::engine::planet::chart::Waypoint& target)const{
 using namespace eleeveon::engine;using namespace planet;
 if(!flying_||aircraft_.damaged){civil_.gpsRunway.clear();return {};}
 auto here=civil_.remote?civil_.location:atlasToGeo(Planet{},aircraft_.position.x,aircraft_.position.z,aircraft_.position.y);
 return civil_.gpsRunway.update(target,here,civilHeading(),3.,aircraft_.grounded);
}
void Scene3D::drawCivilArrival(const eleeveon::engine::planet::chart::Waypoint& waypoint,int y)const{
 using namespace eleeveon::engine;using namespace planet;
 if(!flying_||aircraft_.grounded||aircraft_.damaged)return;
 const auto here=civil_.remote?civil_.location:atlasToGeo(Planet{},aircraft_.position.x,aircraft_.position.z,aircraft_.position.y);
 const auto& g=civil_.landing;
 Geo target=waypoint.location;std::string name=waypoint.name;bool isAirport=false,hasTarget=waypoint.marked;
 double runway=0.;
 const auto key=chart::folded(waypoint.name);
 if(waypoint.marked){
  for(const auto& ap:aviation_global::airports()){
   bool named=key==chart::folded(ap.name)||key==chart::folded(ap.code)||(ap.sharedUse&&(key=="averon intercontinental airport"||key=="averon intercontinental boarding"));
   if(named){target=ap.location;name=ap.name;runway=ap.runway;isAirport=true;break;}
  }
  if(key=="averon civil airport"){target=atlasToGeo(Planet{},runwayX,runwayCenter,waypoint.location.alt);name="Averon Civil Airport";runway=runwayLength;isAirport=true;}
 }
 // An active nearby approach is the fallback when no airport is explicitly selected.
 bool usingGuidance=false;
 if(g.stage!=CivilLandingGuidance::None){
  if(isAirport)usingGuidance=name==g.airport;
  else{usingGuidance=true;isAirport=true;hasTarget=true;name=g.airport;runway=g.runwayLength;}
 }
 if(!hasTarget)return;
 const double direct=usingGuidance?g.distance:global::distance(here,target);
 const auto route=civilRunwayPath(waypoint);
 const double distance=route.valid?route.remaining:isAirport?(usingGuidance?g.thresholdDistance:std::max(0.,direct-runway*.5)):direct;
 const double speed=aircraft_.telemetry.groundSpeed;
 const double course=route.valid?CivilLandingGuidance::bearing(here,route.next):usingGuidance?g.course:CivilLandingGuidance::bearing(here,target);
 const double track=std::atan2(aircraft_.velocity.x,-aircraft_.velocity.z);
 const bool turning=distance>500.&&CivilLandingGuidance::error(track,course)>planet::pi/3.;
 const bool unstable=usingGuidance&&g.stage==CivilLandingGuidance::GoAround;
 const double tod=usingGuidance?g.topOfDescent:CivilLandingGuidance::descentDistance(aircraft_.position.y,target.alt,speed);
 const double finalSpeed=usingGuidance&&g.stage==CivilLandingGuidance::Final?g.targetSpeed:34.;
 auto eta=CivilArrivalEstimate::calculate(distance,speed,civil_.activeRate,isAirport,tod,45.,finalSpeed,route.valid?0.:120.);
 std::string line1=(isAirport?"Landing estimate: ":"Waypoint ETA: ")+name;
 std::string line2;
 if(unstable)line2="Go around - landing ETA unavailable";
 else if(turning)line2="Turn towards destination / approach for ETA";
 else if(!eta.valid)line2="ETA unavailable - insufficient ground speed";
 else line2="Game: "+CivilArrivalEstimate::duration(eta.gameSeconds)+" | Real: "+(eta.realValid?CivilArrivalEstimate::duration(eta.realSeconds):"paused / unavailable");
 std::string line3=unstable||turning?"Live estimate resumes on a stable approach":isAirport?"Estimated touchdown | approach limits included":"Direct route assumed | current active pace";
 if(eta.valid&&eta.realValid&&!unstable&&!turning)line3+=" | "+std::to_string(civil_.activeRate)+"x now";
 int width=std::max({MeasureText(line1.c_str(),14),MeasureText(line2.c_str(),16),MeasureText(line3.c_str(),12)})+20;
 width=std::min(width,GetScreenWidth()-16);if(width<=0)return;
 int x=std::max(8,(GetScreenWidth()-width)/2);y=std::max(8,y-66);
 DrawRectangle(x,y,width,62,{12,24,36,225});BeginScissorMode(x,y,width,62);
 DrawText(line1.c_str(),x+10,y+5,14,SKYBLUE);DrawText(line2.c_str(),x+10,y+24,16,GOLD);DrawText(line3.c_str(),x+10,y+44,12,LIGHTGRAY);EndScissorMode();
}
void Scene3D::drawRegional(double epoch)const{
 using namespace eleeveon::engine;using namespace planet;namespace ag=aviation_global;
 auto local=frame(Planet{},civil_.location);auto vec=[](Vec v){return Vector3{float(v.x),float(v.y),float(v.z)};};
 auto w=weather::at(civil_.location,epoch);auto sky=weather::sky(w);auto cam=civilCamera({0,0,0});
 // Camera, aircraft, instrumentation and lighting are shared with the authored scene.
 // The streamed spherical landscape replaces only the terrain source outside it.
 weather::celestialSky(w,civil_.location,epoch,cam);rlSetClipPlanes(.12,180000.);BeginMode3D(cam);
 civilLandscape_.update(civil_.location);
 if(civilLandscape_.ready){std::array<Vector3,ag::viewSide*ag::viewSide> v{};for(size_t i=0;i<v.size();++i)v[i]=vec(local.local(civilLandscape_.vertices[i].world));
 auto tri=[&](size_t i,size_t j,size_t k){auto a=v[i],b=v[j],c=v[k];if((b.z-a.z)*(c.x-a.x)-(b.x-a.x)*(c.z-a.z)<0)std::swap(b,c);auto x=civilLandscape_.vertices[i].color,y=civilLandscape_.vertices[j].color,z=civilLandscape_.vertices[k].color;double d=std::hypot((a.x+b.x+c.x)/3.,(a.z+b.z+c.z)/3.),h=1-std::exp(-d/std::max(1500.,w.visibility));auto ch=[&](double a,double b,double c,double sky){return static_cast<unsigned char>(std::clamp((a+b+c)/3.*(.40+.60*w.daylight)*(1-h)+sky*h,0.,255.));};DrawTriangle3D(a,b,c,{ch(x.r,y.r,z.r,sky.r),ch(x.g,y.g,z.g,sky.g),ch(x.b,y.b,z.b,sky.b),255});};
 for(size_t j=0;j+1<ag::viewSide;++j)for(size_t i=0;i+1<ag::viewSide;++i){size_t k=j*ag::viewSide+i;tri(k,k+1,k+ag::viewSide+1);tri(k,k+ag::viewSide+1,k+ag::viewSide);}}
 for(int i=0;i<ag::airportCount;++i){auto ap=ag::airports()[i];if(global::distance(civil_.location,ap.location)>22000)continue;
 auto at=[&](double x,double z,double h){auto g=ag::RunwayArrival::local(i,x,z);g.alt+=h;return vec(local.local(position(Planet{},g)));};
 auto patch=[&](double x,double z,double width,double length,double h,Color color){int n=std::max(1,int(std::ceil(length/80.)));for(int j=0;j<n;++j){double z0=z-length/2+length*j/n,z1=z-length/2+length*(j+1)/n;aviation::quad(at(x-width/2,z0,h),at(x+width/2,z0,h),at(x+width/2,z1,h),at(x-width/2,z1,h),color);}};
 if(i==0){for(auto r:aerospaceSurfaces)patch(r.x,r.z,r.width,r.length,.22f,DARKGRAY);for(double z=aerospaceRunwayNorth+100;z<aerospaceRunwaySouth-100;z+=60)patch(aerospaceRunwayX,z,1.6,30,.3,RAYWHITE);}
 else{infrastructure::drawRegionalAirport(infrastructure::sites[i-1],local,epoch,w.daylight,false);}
 }
 drawCivilAircraft({0,0,0},epoch,false,w.daylight<.25);EndMode3D();rlSetClipPlanes(.15,6500.);weather::particles(w,GetTime());drawCivilHud();
}
void Scene3D::drawParkedRegional(eleeveon::engine::planet::Geo observer,double epoch)const{
 using namespace eleeveon::engine;using namespace planet;if(!remoteParked())return;auto q=frame(Planet{},observer).local(position(Planet{},civil_.location));if(std::hypot(q.x,q.z)>1000)return;drawCivilAircraft({float(q.x),float(q.y),float(q.z)},epoch,false,false);
}
void Scene3D::drawRegionalMini(Rectangle r,float rotation,float coverage)const{drawRegionalMiniAt(r,rotation,coverage,civil_.location,civilHeading(),false);}
void Scene3D::drawRegionalMiniAt(Rectangle r,float rotation,float coverage,eleeveon::engine::planet::Geo here,double heading,bool ground){
 using namespace eleeveon::engine;using namespace planet;
 if(r.width<=0||r.height<=0)return;
 const double width=RegionalFlightMap::metresAcross(coverage)*(ground?.25:1.),height=width*r.height/r.width,scale=r.width/width,rot=rotation*deg;
 static RegionalFlightMap map;map.update(here,rot,width,height);
 BeginScissorMode(int(r.x),int(r.y),int(r.width),int(r.height));
 float cw=r.width/RegionalFlightMap::columns,ch=r.height/RegionalFlightMap::rows;
 for(int j=0;j<RegionalFlightMap::rows;++j)for(int i=0;i<RegionalFlightMap::columns;++i){auto c=map.cells[j*RegionalFlightMap::columns+i];DrawRectangleRec({r.x+i*cw,r.y+j*ch,cw+.5f,ch+.5f},{static_cast<unsigned char>(c.r),static_cast<unsigned char>(c.g),static_cast<unsigned char>(c.b),255});}
 auto site=infrastructure::nearby(here,std::hypot(width,height)*.5);
 auto screen=[&](Geo g){auto p=RegionalFlightMap::project(here,g,rot);return Vector2{r.x+r.width*.5f+float(p[0]*scale),r.y+r.height*.5f+float(p[1]*scale)};};
 for(const auto& airport:infrastructure::sites){if(global::distance(here,airport.centre)>std::hypot(width,height)*.5+5000.)continue;
  auto plot=[&](infrastructure::Rect b,Color color){auto a=screen(infrastructure::at(airport,b.x-b.w/2,b.z-b.d/2)),c=screen(infrastructure::at(airport,b.x+b.w/2,b.z-b.d/2)),d=screen(infrastructure::at(airport,b.x+b.w/2,b.z+b.d/2)),e=screen(infrastructure::at(airport,b.x-b.w/2,b.z+b.d/2));DrawTriangle(a,e,d,color);DrawTriangle(a,d,c,color);};
  for(auto b:infrastructure::surfaces(airport))plot(b,b.kind==infrastructure::Kind::Runway?Color{57,60,67,255}:Color{157,160,162,255});
  for(auto b:infrastructure::structures())plot(b,{214,201,177,255});
  DrawLineEx(screen(infrastructure::at(airport,infrastructure::runwayX,-airport.runwayLength/2)),screen(infrastructure::at(airport,infrastructure::runwayX,airport.runwayLength/2)),1.5f,RAYWHITE);
 }
 float x=r.x+r.width*.5f,y=r.y+r.height*.5f,h=float(heading+rotation*deg);Vector2 a{x+std::sin(h)*10,y-std::cos(h)*10},b{x+std::sin(h+2.5f)*8,y-std::cos(h+2.5f)*8},c{x+std::sin(h-2.5f)*8,y-std::cos(h-2.5f)*8};DrawTriangle(a,c,b,RED);DrawTriangleLines(a,b,c,WHITE);EndScissorMode();DrawRectangleLinesEx(r,1,WHITE);
 Vector2 n{r.x+r.width-23,r.y+23};float angle=rotation*float(deg);DrawLineEx(n,{n.x+12*std::sin(angle),n.y-12*std::cos(angle)},2,RAYWHITE);DrawText("N",int(n.x-4),int(n.y+3),12,WHITE);
 DrawText(site?site->code:"PLANETARY GPS",int(r.x+5),int(r.y+r.height-17),12,WHITE);
}
void Scene3D::drawRegionalGroundTrack(Rectangle r,const eleeveon::engine::planet::chart::Waypoint& target,float rotation,float coverage,eleeveon::engine::planet::Geo here){
 using namespace eleeveon::engine;using namespace planet;
 if(!target.marked||r.width<60||r.height<60)return;
 const double metres=global::distance(here,target.location),bearing=chart::bearing(here,target.location),scale=r.width/(RegionalFlightMap::metresAcross(coverage)*.25);
 const auto route=FlightMinimapTrack::project(metres,bearing*deg,rotation*deg,scale,r.width*.5-12,r.height*.5-23,r.height*.5-24);
 if(!route.valid)return;Vector2 c{r.x+r.width*.5f,r.y+r.height*.5f},e{c.x+float(route.x),c.y+float(route.y)};
 BeginScissorMode(int(r.x)+2,int(r.y)+2,int(r.width)-4,int(r.height)-4);
 DrawLineEx(c,e,2,GOLD);if(route.offscreen){float dx=float(route.dx),dy=float(route.dy);DrawTriangle(e,{e.x-dx*10+dy*5,e.y-dy*10-dx*5},{e.x-dx*10-dy*5,e.y-dy*10+dx*5},GOLD);}else DrawCircleLines(int(e.x),int(e.y),6,GOLD);
 const char* label=TextFormat("%.1f km | %03.0f deg",metres/1000.,std::fmod(std::round(bearing),360.));DrawRectangle(int(r.x)+4,int(r.y)+4,MeasureText(label,12)+8,16,{12,24,36,220});DrawText(label,int(r.x)+8,int(r.y)+6,12,GOLD);EndScissorMode();
}
void Scene3D::drawCivilMiniTrack(Rectangle r,const eleeveon::engine::planet::chart::Waypoint& target,float rotation,float coverage)const{
 using namespace eleeveon::engine;using namespace planet;
 if(!flying_||!target.marked||r.width<60||r.height<60)return;
 const Geo here=civil_.remote?civil_.location:atlasToGeo(Planet{},aircraft_.position.x,aircraft_.position.z,aircraft_.position.y);
 const auto runway=civilRunwayPath(target);if(runway.complete)return;const auto next=runway.valid?runway.next:target.location;
 const double metres=global::distance(here,next),bearing=chart::bearing(here,next);
 // Match the scale of the existing atlas map or the regional airport map.
 const double zoom=std::max(.1f,coverage);
 const double scale=civil_.remote?r.width/RegionalFlightMap::metresAcross(coverage):.17*r.width/216./zoom/region::metresPerAtlasUnit;
 const auto route=FlightMinimapTrack::project(metres,bearing*deg,rotation*deg,scale,r.width*.5-12,r.height*.5-23,r.height*.5-(civil_.remote?24:39));
 if(!route.valid)return;
 const Vector2 centre{r.x+r.width*.5f,r.y+r.height*.5f},end{centre.x+float(route.x),centre.y+float(route.y)};
 const float dx=float(route.dx),dy=float(route.dy),length=float(std::hypot(route.x,route.y));
 BeginScissorMode(int(r.x)+2,int(r.y)+2,int(r.width)-4,int(r.height)-4);
 if(length>13){Vector2 start{centre.x+dx*12,centre.y+dy*12};DrawLineEx(start,end,4,Color{24,32,36,220});DrawLineEx(start,end,2,GOLD);}
 if(route.offscreen){Vector2 left{end.x-dx*10-dy*5,end.y-dy*10+dx*5},right{end.x-dx*10+dy*5,end.y-dy*10-dx*5};DrawTriangle(end,right,left,GOLD);DrawTriangleLines(end,left,right,BLACK);}
 else {DrawCircleLines(int(end.x),int(end.y),7,GOLD);if(length>10)DrawCircleV(end,3,GOLD);}
 if(runway.valid&&!runway.final&&!route.offscreen){
  const double d=global::distance(here,runway.touchdown),a=(chart::bearing(here,runway.touchdown)+rotation)*deg;
  // If the second leg lies nearby, render the actual centreline extension.
  if(d*scale<4.*std::max(r.width,r.height)){Vector2 touch{centre.x+float(std::sin(a)*d*scale),centre.y-float(std::cos(a)*d*scale)};DrawLineEx(end,touch,2,GOLD);}
 }
 const char* label=runway.valid?TextFormat("%s | %.1f km",runway.leg(),metres/1000.):TextFormat("%.1f km | %03.0f deg",metres/1000.,std::fmod(std::round(bearing),360.));
 const int width=MeasureText(label,12)+8;DrawRectangle(int(r.x)+4,int(r.y)+4,width,16,Color{12,24,36,220});DrawText(label,int(r.x)+8,int(r.y)+6,12,GOLD);
 EndScissorMode();
}
void Scene3D::draw(const World& world,const Atlas& atlas,const Environment& env,Vector2 cruise,bool ready,float cinematic,const eleeveon::engine::space::Flight* launch,float launchYaw,float launchPitch,float launchZoom,int launchCamera,bool trackBooster)const{
 using namespace eleeveon::engine::space;
 const auto boosterPose=launch?boosterWorldPose(*launch):liveBooster_;
 const bool boosterCamera=trackBooster&&launch&&boosterPose.local;
 if(cinematic<0)graphicsInput();
 bool global=(launch||cinematic>=0||world.state.story==Story::Cruise)&&ready;Vector2 pos=global?cruise:Vector2{world.state.position.x,world.state.position.y};
 const auto& terrain=terrainFor(atlas);
 float ground=initialized_&&global_==global?body_.height:(global?terrain.height(xy(pos)):0);
 Vector3 p=point(pos,ground), target{p.x,p.y+3-.65f*crouchBlend_,p.z};Camera3D cam{};cam.up={0,1,0};cam.fovy=60;cam.projection=CAMERA_PERSPECTIVE;
 float a=yaw_,e=pitch_,d=25*zoom_;
 if(mode_==2){e=1.56f;d=100*zoom_;cam.projection=CAMERA_ORTHOGRAPHIC;cam.fovy=100*zoom_;}
 if(mode_==3){e=.75f;d=95*zoom_;cam.projection=CAMERA_ORTHOGRAPHIC;cam.fovy=90*zoom_;}
 if(mode_==4){a+=1.5707963f;e=.08f;d=35*zoom_;}
 if(mode_==5){target.x+=freeOffset_.x;target.y+=freeOffset_.y+15;target.z+=freeOffset_.z;d=80*zoom_;}
 cam.target=target;cam.position={target.x+std::sin(a)*std::cos(e)*d,target.y+std::sin(e)*d,target.z+std::cos(a)*std::cos(e)*d};
 if(mode_==0){cam.position=point(pos,ground+4.2f*(1-.19f*crouchBlend_));cam.target={p.x-std::sin(a)*20,ground+4.2f*(1-.19f*crouchBlend_)-std::sin(e)*20,p.z-std::cos(a)*20};}
 if(cinematic<0&&global&&talking_>=0){const auto& npc=pedestrians_[talking_];int y=GetScreenHeight()-145;DrawRectangle(12,y,GetScreenWidth()-24,120,Color{20,25,32,235});DrawText(npc.identity.name.c_str(),24,y+8,20,RAYWHITE);DrawText(reply_.c_str(),24,y+35,18,RAYWHITE);DrawText(TextFormat("Trust: %d | 1 Work | 2 Friendly | 3 Rude | E Close",dialogue_.relationship(npc.id).trust),24,y+75,16,RAYWHITE);}
 if(global&&driver_>=0){const auto& v=fleet_[driver_];float h=v.motion.heading;cam.target={p.x,p.y+1.5f,p.z};if(mode_==0){cam.position={p.x,p.y+v.design.height*.85f,p.z};cam.target={p.x+std::sin(h)*20,cam.position.y,p.z+std::cos(h)*20};}else if(mode_==1&&cinematic<0){cam.position={p.x-std::sin(h)*12*zoom_,p.y+5*zoom_,p.z-std::cos(h)*12*zoom_};}}
 if(global&&boatKind_>=0&&cinematic<0){float h=boat_.heading;if(mode_==0){cam.position={p.x,p.y+1.7f,p.z};cam.target={p.x+std::sin(h)*20,cam.position.y,p.z+std::cos(h)*20};}else if(mode_==1){cam.target={p.x,p.y+1,p.z};cam.position={p.x-std::sin(h)*15*zoom_,p.y+6*zoom_,p.z-std::cos(h)*15*zoom_};}}
 if(global&&flying_&&cinematic<0)cam=civilCamera(p);
 if(mode_==6&&cinematic<0){
  float fx=-std::sin(yaw_),fz=-std::cos(yaw_),distance=10*zoom_,height=3;
  if(global&&driver_>=0){const auto& v=fleet_[driver_];fx=std::sin(v.motion.heading);fz=std::cos(v.motion.heading);distance=std::max(v.design.length*1.8f,8.f)*zoom_;height=v.design.height*.8f;}
  if(global&&boatKind_>=0){fx=std::sin(boat_.heading);fz=std::cos(boat_.heading);distance=18*zoom_;height=2;}
  if(global&&flying_){fx=float(aircraft_.forward.x);fz=float(aircraft_.forward.z);distance=24*zoom_;height=0;}
  cam.target={p.x,p.y+height,p.z};cam.position={p.x+fx*distance,p.y+height+3+(flying_?float(aircraft_.forward.y)*distance:0),p.z+fz*distance};
 }
 if(mode_==1||mode_==6){
  Vector3 end=cam.position,start=cam.target;float dx=end.x-start.x,dy=end.y-start.y,dz=end.z-start.z;
  float allowed=eleeveon::engine::cameraClearance(std::sqrt(dx*dx+dy*dy+dz*dz),[&](float t){
   Vector3 q{start.x+dx*t,start.y+dy*t,start.z+dz*t};
   if(!global)return q.y<.35f;
   if(q.y<terrain.height({q.x/S,q.z/S})+.35f)return true;
   for(auto index:atlas.nearbyBuildings({q.x/S,q.z/S},.35f/S)){const auto& b=atlas.buildings()[index];
    if(std::abs(q.x-b.position.x*S)>b.width*S/2+.35f||std::abs(q.z-b.position.y*S)>b.depth*S/2+.35f)continue;
    auto site=buildingSite(terrain,b);if(q.y>=site.first-.35f&&q.y<=site.second+b.heightMeters+.35f){
     // Ignore the enclosing enterable building when the camera target is inside it.
     if(accessible(b,site.second-site.first)&&std::abs(start.x-b.position.x*S)<b.width*S/2&&std::abs(start.z-b.position.y*S)<b.depth*S/2&&start.y<site.second+b.heightMeters)continue;
     return true;}
   }return false;
  });
  cameraFraction_=eleeveon::engine::cameraRecovery(cameraFraction_,allowed,GetFrameTime());
  float f=std::max(.001f,cameraFraction_);cam.position={start.x+dx*f,start.y+dy*f,start.z+dz*f};
 }else if(cinematic<0)cameraFraction_=1;
 int minute=eleeveon::engine::lightingMinute(lightingMode_,world.state.minute);
 if(cinematic>=0&&ready){auto shot=eleeveon::engine::cinematicShot(cinematic); minute=shot.minute; cam.projection=CAMERA_PERSPECTIVE;cam.fovy=55;cam.target=point({shot.x,shot.z},terrain.height({shot.x,shot.z})+8);cam.position={cam.target.x+std::sin(shot.angle)*shot.radius,cam.target.y+shot.height,cam.target.z+std::cos(shot.angle)*shot.radius};}
 if(boosterCamera){
  auto q=boosterPose.contact;float base=terrain.height({float(q.x)/S,float(q.z)/S});
  float az=launchYaw+orbitalCameraOffset(launchCamera),pitch=launchCamera==4?1.50f:launchPitch;
  float distance=float(std::clamp(cinematicChaseDistance(q.y,launch->planet.radius,launchZoom,orbitalCameraDistance(launchCamera),launchCamera),38.,240.));
  cam.projection=CAMERA_PERSPECTIVE;cam.fovy=45;cam.target={float(q.x),float(boosterPose.centerY),float(q.z)};
  cam.position={cam.target.x+distance*std::cos(pitch)*std::sin(az),std::max(base+2.f,cam.target.y+distance*std::sin(pitch)),cam.target.z+distance*std::cos(pitch)*std::cos(az)};
 }else if(launch){auto q=eleeveon::engine::space::surfaceFlightPosition(launch->planet,launch->p,launch->time);if(launch->landed&&marineRecovery_.aboard()){auto passenger=marineRecovery_.passengerPosition();q.x=passenger.x;q.z=passenger.z;}float base=terrain.height({float(q.x)/S,float(q.z)/S});float h=float(std::max(0.,launch->altitude()-(launch->returning?double(base):5.)));cam.projection=CAMERA_PERSPECTIVE;cam.fovy=45;cam.target={float(q.x),base+h+(launchCamera==2?5.f:13.f),float(q.z)};float az=launchYaw+(eleeveon::engine::space::orbitalCameraOffset(launchCamera));float distance=float(eleeveon::engine::space::physicalChaseDistance(launch->altitude(),launch->planet.radius,launchZoom,eleeveon::engine::space::orbitalCameraDistance(launchCamera)));if(launch->returning&&(launch->chute||launch->drogue)){distance=std::max(distance,65.f);cam.target.y=base+h+10.f;}cam.position={cam.target.x+distance*std::cos(launchPitch)*std::sin(az),std::max(base+1.f,cam.target.y+distance*std::sin(launchPitch)),cam.target.z+distance*std::cos(launchPitch)*std::cos(az)};}
 if(launch&&towerAccess_.moving()&&!boosterCamera){auto q=towerAccess_.passenger();cam.projection=CAMERA_PERSPECTIVE;cam.fovy=55;cam.target={float(q.x),float(q.y+1.2),float(q.z)};cam.position={float(q.x-11),float(q.y+7),float(q.z+12)};}
 const auto observer=eleeveon::engine::planet::observer({},global?cam.position.y:0.);
 if(global) minute=int(eleeveon::engine::planet::localSolarMinute(minute,eleeveon::engine::planet::atlasToGeo({},p.x,p.z)));
 const auto climate=climateAt(world.state.day,minute,world.state.story==Story::Bruku?1:0);
 const auto weather=eleeveon::engine::weatherEffects(climate.weather==Weather::Cloudy,climate.weather==Weather::Rain,climate.weather==Weather::Storm);
 const float time=float(GetTime());
 const float light=eleeveon::engine::ambientLight(climate.daylight)*weather.transmission;
 auto lit=[&](Color c){return Color{(unsigned char)(c.r*light),(unsigned char)(c.g*light),(unsigned char)(c.b*light),c.a};};
 Color sky{(unsigned char)(15+145*climate.daylight),(unsigned char)(24+176*climate.daylight),(unsigned char)(49+175*climate.daylight),255};
 if(climate.phase==DayPhase::Dawn||climate.phase==DayPhase::Dusk)sky={194,126,105,255};
 if(climate.weather==Weather::Cloudy||climate.weather==Weather::Rain||climate.weather==Weather::Storm)sky=lit({145,157,174,255});
 if(global){auto fade=[&](unsigned char c,unsigned char space){return static_cast<unsigned char>(space+(c-space)*observer.sky);};sky={fade(sky.r,3),fade(sky.g,5),fade(sky.b,12),255};}
 auto cv=[](Vector3 v){return eleeveon::engine::CullVec{v.x,v.y,v.z};};
 const eleeveon::engine::ViewCulling view(cv(cam.position),cv(cam.target),cv(cam.up),cam.fovy,float(GetScreenWidth())/std::max(1,GetScreenHeight()),cam.projection==CAMERA_ORTHOGRAPHIC);
 unsigned considered=0,culled=0;
 auto visible=[&](Vector3 p,float r){++considered;if(view.visible(cv(p),r))return true;++culled;return false;};
 eleeveon::engine::SpatialGrid trafficGrid, pedestrianGrid;
 if(global){
 for(size_t i=0;i<traffic_.size();++i){const auto& a=traffic_[i];trafficGrid.insert(a.vehicle.motion.x,a.vehicle.motion.z,i);}
 for(size_t i=0;i<pedestrians_.size();++i){const auto& npc=pedestrians_[i];pedestrianGrid.insert(npc.position.x*S,npc.position.z*S,i);}
 }
 resetGpuLights(cam.position);
 auto surfaceSun=eleeveon::engine::sunDirection(minute);configureSurfaceSun({surfaceSun.x,surfaceSun.y,surfaceSun.z},climate.daylight*weather.transmission);
 // Local shadow map uses inexpensive caster proxies, independent of view culling.
 if(!launch&&cinematic<0&&global&&beginShadowMap(p,{surfaceSun.x,surfaceSun.y,surfaceSun.z},climate.daylight*weather.transmission)){
 auto nearby=[&](Vector3 q){return std::hypot(q.x-p.x,q.z-p.z)<145.f;};
 for(auto i:atlas.nearbyBuildings({p.x/S,p.z/S},145.f/S)){const auto& b=atlas.buildings()[i];auto q=point(b.position,terrain.height(xy(b.position))+b.heightMeters*.5f);if(nearby(q))DrawCube(q,b.width*S,b.heightMeters,b.depth*S,WHITE);}
 for(const auto& v:fleet_){Vector3 q{v.motion.x,v.height+v.design.height*.5f,v.motion.z};if(nearby(q))DrawCube(q,v.design.width,v.design.height,v.design.length,WHITE);}
 for(auto i:trafficGrid.candidates(p.x,p.z,145.f)){const auto& a=traffic_[i];const auto& v=a.vehicle;Vector3 q{v.motion.x,v.height+v.design.height*.5f,v.motion.z};if(nearby(q))DrawCube(q,v.design.width,v.design.height,v.design.length,WHITE);}
 for(auto i:pedestrianGrid.candidates(p.x,p.z,145.f)){const auto& npc=pedestrians_[i];Vector3 q{npc.position.x*S,npc.height+.9f,npc.position.z*S};if(nearby(q))DrawCube(q,.6f,1.8f,.6f,WHITE);}
 if(flying_&&aircraft_.grounded){auto q=aircraft_.position;DrawCube({float(q.x),float(q.y),float(q.z)},1.3f,1.2f,7,WHITE);DrawCube({float(q.x),float(q.y),float(q.z)},10.9f,.18f,1.7f,WHITE);}
 if(driver_<0&&!flying_)DrawCube({p.x,p.y+.9f,p.z},.6f,1.8f,.6f,WHITE);
 Camera3D casterCamera=cam;casterCamera.position=p;renderEnvironment(atlas,terrain,casterCamera,[](Color c,Vector3){return c;},time,weather,true);
 endShadowMap();}
 // Older mobile GPUs have limited depth precision. In a ground chase view the
 // camera has ample clearance, so move the near plane out slightly to reduce z-fighting.
 const double nearClip=global&&driver_>=0&&mode_==1&&!flying_&&!launch&&!boosterCamera&&cameraFraction_>.8f&&zoom_>=.8f?.40:.15;
 ClearBackground(sky);rlSetClipPlanes(nearClip,boosterCamera?std::max(6500.,boosterPose.contact.y+12000.):launch&&launch->returning?std::max(6500.,launch->altitude()+12000.):6500.0);BeginMode3D(cam);
 renderSky(cam,climate,minute,lit);
 if(global){
 const bool dryCamera=insideDryRoad(atlas,{cam.position.x/S,cam.position.z/S},cam.position.y);
 const Color oceanColor=lit({62,132,170,255});
 bool localRecoveryOcean=false;
 Vector3 oceanCenter{Atlas::Width*S/2,-1,Atlas::Height*S/2};
 Vector2 oceanSize{Atlas::Width*S+500,Atlas::Height*S+500};
 if(!boosterCamera&&launch&&launch->returning&&(launch->chute||launch->drogue)&&eleeveon::engine::space::validVehicle(launch->vehicle)){
  using namespace eleeveon::engine::space;
  if(recoveryProfiles[launch->vehicle].crew==RecoveryMode::CapsuleOcean){
   auto q=surfaceFlightPosition(launch->planet,launch->p,launch->time);
   localRecoveryOcean=true;
   oceanCenter={float(q.x),-1,float(q.z)};
   oceanSize={1800,1800};
  }
 }
 if(!dryCamera){
  if(localRecoveryOcean){
   drawCurvedRecoveryOcean(oceanCenter,oceanColor);
   drawOcean(oceanCenter,oceanSize,oceanColor,time,weather.wind,cam.position,sky);
  }else{
   drawPlanetaryOceanExtension(oceanColor);
   drawOcean({Atlas::Width*S/2,-1,Atlas::Height*S/2},{Atlas::Width*S+500,Atlas::Height*S+500},oceanColor,time,weather.wind,cam.position,sky);
  }
 }
 // Spatially indexed point-light attenuation on world geometry (CPU lighting).
 const auto& profiles=roadProfiles(atlas);bool lamps=eleeveon::engine::streetlightsOn(climate.daylight,climate.weather==Weather::Storm?.35f:climate.weather==Weather::Rain?.65f:1.f);
 auto localLit=worldLighting(atlas,cam,light,lamps,sky,weather,fleet_);
 bool receiving=beginShadowReceiver();
 renderTerrain(atlas,terrain,localLit,minute,climate.daylight,view);
 if(receiving)endShadowReceiver();
 for(size_t i=0;i<atlas.roads().size();++i)if(atlas.roads()[i].kind!="rail_tunnel")terrainRoad(profiles[i],atlas.roads()[i],terrain,profiles,i,light,lamps,weather.wetness,view);
 renderUtilities(atlas,terrain,profiles,cam.position,lamps,light);
 // Bounded surface decals: only the occupied vehicle, no extra shadow-map pass.
 auto groundHeightForLight=[&](float x,float z,float reference){float y=terrain.height({x/S,z/S});for(const auto& road:profiles){float h=road.sample({x/S,z/S});if(std::isfinite(h)&&std::abs(h-reference)<2.f)y=h;}return y;};
 auto beam=[&](float x,float z,float y,float fx,float fz,float length,float width){
  float n=std::hypot(fx,fz);if(n<.01f)return;fx/=n;fz/=n;
  auto at=[&](float d,float side){float xx=x+fx*d+fz*side,zz=z+fz*d-fx*side;float yy=groundHeightForLight(xx,zz,y);return Vector3{xx,yy+.09f,zz};};
  for(int i=0;i<8;++i){float a=length*i/8,b=length*(i+1)/8;float wa=.45f+width*i/8,wb=.45f+width*(i+1)/8;auto l=at(a,-wa),r=at(a,wa),u=at(b,-wb),v=at(b,wb);if(std::abs(l.y-y)>3||std::abs(r.y-y)>3||std::abs(u.y-y)>3||std::abs(v.y-y)>3)continue;Color c{255,241,183,static_cast<unsigned char>(90*(1-i/8.f))};DrawTriangle3D(l,u,r,c);DrawTriangle3D(r,u,v,c);}
 };
 if(cinematic<0&&driver_>=0){const auto& v=fleet_[driver_];float fx=std::sin(v.motion.heading),fz=std::cos(v.motion.heading);if(climate.daylight>.1f)DrawCircle3D({v.motion.x,v.height+.065f,v.motion.z},v.design.width*.65f,{1,0,0},90,Color{10,15,20,75});if(v.lights)for(float side:{-1.f,1.f})beam(v.motion.x+fx*v.design.length*.5f+fz*side*v.design.width*.3f,v.motion.z+fz*v.design.length*.5f-fx*side*v.design.width*.3f,v.height,fx,fz,26,2.5f);}
 if(cinematic<0&&flying_&&aircraft_.grounded){auto q=aircraft_.position;float x=float(q.x),z=float(q.z),y=this->ground(atlas,{x/S,z/S},true);if(climate.daylight>.1f)DrawCircle3D({x,y+.065f,z},3.2f,{1,0,0},90,Color{10,15,20,75});if(engineOn_&&lamps)beam(x,z,y,float(aircraft_.forward.x),float(aircraft_.forward.z),40,5);}
 for(size_t i=0;i<fleet_.size();++i){const auto& v=fleet_[i];if(int(i)==driver_&&mode_==0)continue;if(!visible({v.motion.x,v.height+v.design.height*.5f,v.motion.z},v.design.length+v.design.height))continue;renderVehicle(v.design,{v.motion.x,v.height+.03f,v.motion.z},v.motion.heading,lit(i%2?Color{205,205,195,255}:Color{50,105,165,255}),v.motion,v.lights,(int(i)==driver_&&boarding_.active)?std::sin(boarding_.progress()*3.14159265f):0.f,int(i)==driver_&&!boarding_.active);if(v.lights)DrawSphere({v.motion.x+std::sin(v.motion.heading)*v.design.length/2,v.height+.65f,v.motion.z+std::cos(v.motion.heading)*v.design.length/2},.18f,YELLOW);}
 for(auto i:trafficGrid.candidates(cam.position.x,cam.position.z,renderQuality().actorRange)){const auto& a=traffic_[i];const auto& v=a.vehicle;if(std::hypot(v.motion.x-cam.position.x,v.motion.z-cam.position.z)>renderQuality().actorRange)continue;if(!visible({v.motion.x,v.height+v.design.height*.5f,v.motion.z},v.design.length+v.design.height))continue;if(std::hypot(v.motion.x-cam.position.x,v.motion.z-cam.position.z)>65.f){rlPushMatrix();rlTranslatef(v.motion.x,v.height,v.motion.z);rlRotatef(v.motion.heading*RAD2DEG,0,1,0);DrawCube({0,v.design.height*.45f,0},v.design.width,v.design.height*.9f,v.design.length,lit(Color{160,155,140,255}));rlPopMatrix();}else renderVehicle(v.design,{v.motion.x,v.height+.03f,v.motion.z},v.motion.heading,lit(Color{160,155,140,255}),v.motion,false,0,true);}
 for(auto i:pedestrianGrid.candidates(cam.position.x,cam.position.z,renderQuality().actorRange)){const auto& p=pedestrians_[i];if(std::hypot(p.position.x*S-cam.position.x,p.position.z*S-cam.position.z)<renderQuality().actorRange&&visible({p.position.x*S,p.height+1.f,p.position.z*S},3.f)){if(std::hypot(p.position.x*S-cam.position.x,p.position.z*S-cam.position.z)>45.f){DrawCube({p.position.x*S,p.height+.8f,p.position.z*S},.45f,1.4f,.35f,lit(p.id%2?MAROON:BLUE));}else person({p.position.x,p.position.z},lit(p.id%2?MAROON:BLUE),p.height,p.id,p.motion,p.heading);}}
 renderEnvironment(atlas,terrain,cam,localLit,time,weather,false,lamps,recoveredCapsule_&&(recoveredVehicle_==1||recoveredVehicle_==7));
 {const float sx=float(boosterLandingSite.x),sz=float(boosterLandingSite.z); if(std::hypot(cam.position.x-sx,cam.position.z-sz)<std::max(850.,boosterCamera?boosterPose.contact.y+1000.:850.)){
 float sy=terrain.height({sx/S,sz/S});rlPushMatrix();rlTranslatef(sx,sy+.1f,sz);launchComplexVisual(!launch&&!recoveredCapsule_&&!boosterPose.valid&&!recoveredBooster_.valid);rlPopMatrix();
 boosterRecoveryFacilityVisual({sx,float(boosterDeckHeight),sz},true,boosterPose.valid&&boosterPose.tower?boosterPose.arms:recoveredBooster_.tower?recoveredBooster_.arms:0.,boosterPose.local&&boosterPose.secured&&boosterPose.tower?float(boosterPose.contact.y-boosterDeckHeight):25.f);
 }}
 if(boosterPose.local){const auto q=boosterPose.contact;
  if(boosterCamera||visible({float(q.x),float(boosterPose.centerY),float(q.z)},16.f)){
   rlPushMatrix();rlTranslatef(float(q.x),float(boosterPose.centerY),float(q.z));
   DrawCylinder({0,-7,0},1.65f,1.65f,14,12,lit(boosterPose.failed?DARKGRAY:LIGHTGRAY));
   // Cylinder is based at -7 m (raylib DrawCylinder starts at its base).
   DrawCylinder({0,-7,0},1.65f,1.65f,.25f,12,lit(GRAY));
   DrawCylinder({0,-7,0},.9f,1.4f,.5f,12,lit(DARKGRAY));
   if(!boosterPose.secured&&!boosterPose.failed&&boosterPose.flow>0){float length=float(std::clamp(boosterPose.flow*.006,1.,5.));DrawCylinder({0,-7.f-length,0},.85f,.07f,length,12,ORANGE);}
   rlPopMatrix();
  }
 }
 {using namespace eleeveon::engine::space;const auto site=crewCaptureTower;
 if(std::hypot(cam.position.x-site.x,cam.position.z-site.z)<1800.){
  const bool access=towerAccess_.phase!=TowerAccess::Idle&&!stackGantry_.assembled();
  const float base=recoveryGround(site.x,site.z);
  boosterRecoveryFacilityVisual({float(site.x),base,float(site.z)},true,launch&&launch->towerRecovery()?launch->crewArms:upperCarrierVisible_?upperCarrierArms_:access?1.:0.,upperCarrierVisible_?std::max(0.f,upperCarrierHeight_):25.f);
  const float x=float(site.x),z=float(site.z+8),top=access?float(towerAccess_.lift.y):base+float(crewCaptureHeight)+3.f;
  // Independent lift guides and ground landing; no movement of captured vehicle.
  for(float dx:{-1.4f,1.4f})for(float dz:{-1.4f,1.4f})DrawCube({x+dx,(base+top)/2,z+dz},.22f,top-base+.5f,.22f,GRAY);
  DrawCube({x,base+.05f,z+3.2f},3.2f,.15f,7.f,LIGHTGRAY);
  if(access){
   const auto& t=towerAccess_;const float hy=float(t.hatch.y),hz=float(t.hatch.z),hx=float(t.hatch.x),lx=float(t.lift.x),lz=float(t.lift.z),cy=float(t.liftHeight());
   const float deckLength=std::hypot(lx-hx,lz-hz);rlPushMatrix();rlTranslatef((hx+lx)/2,hy-.13f,(hz+lz)/2);rlRotatef(float(std::atan2(lx-hx,lz-hz)*180/eleeveon::engine::planet::pi),0,1,0);DrawCube({0,0,0},1.7f,.24f,deckLength,LIGHTGRAY);for(float side:{-.8f,.8f})DrawCube({side,1.f,0},.07f,.12f,deckLength,YELLOW);rlPopMatrix();
   DrawCube({lx,cy-.1f,lz},2.6f,.2f,2.6f,GRAY);for(float side:{-1.2f,1.2f}){DrawCube({lx+side,cy+.65f,lz},.12f,1.3f,2.4f,LIGHTGRAY);}
   if(t.moving()){auto q=t.passenger();person({float(q.x)/S,float(q.z)/S},BLUE,float(q.y),945,t.phase==TowerAccess::Descending||t.phase==TowerAccess::Ascending?0.f:1.f,0.f);}
   if(terminalServicePhase_==TerminalServicePhase::Refuelling){DrawCylinderEx({x+1.4f,base+.3f,z},{x+1.4f,top,z},.09f,.09f,6,DARKGRAY);DrawCylinderEx({x+1.4f,top,z},{hx+1.5f,hy,hz},.09f,.09f,6,DARKGRAY);}
  }
 }}
 // Draw a bounded strip of river surface; terrain and road decks occlude it.
 {using namespace eleeveon::engine;for(float z=30200;z<34000;z+=25){
 if(std::hypot(riverCenter(z)*S-cam.position.x,z*S-cam.position.z)>650)continue;
 auto vertex=[&](float zz,float side){return Vector3{(riverCenter(zz)+side*riverWidth(zz))*S,2.f+(zz-30200)*.002f+.025f,zz*S};};
 auto a=vertex(z,-1),b=vertex(z,1),c=vertex(z+25,1),d=vertex(z+25,-1);
 float ripple=riverRipple(z,time);
 auto col=localLit(Color{static_cast<unsigned char>(40+12*ripple),static_cast<unsigned char>(108+22*ripple),static_cast<unsigned char>(130+18*ripple),255},a);DrawTriangle3D(a,c,b,col);DrawTriangle3D(a,d,c,col);
 if(std::hypot(a.x-cam.position.x,a.z-cam.position.z)<110.f){
 for(float side:{-1.f,1.f}){auto f=vertex(z,side*.87f),g=vertex(z+25,side*.87f);f.y+=.015f;g.y+=.015f;auto foam=localLit(Color{155,193,190,static_cast<unsigned char>(65+150*riverFoam(side,z,time))},f);DrawLine3D(f,g,foam);}
 }
 }}
 if(boatKind_>=0&&cinematic<0){auto spec=eleeveon::engine::vesselSpecs[boatKind_];rlPushMatrix();rlTranslatef(p.x,ground-.65f,p.z);rlRotatef(boat_.heading*57.2957795f,0,1,0);DrawCube({0,.2f,0},spec.width,.65f,spec.length*.85f,lit(DARKBLUE));DrawCube({0,.65f,0},spec.width*.9f,.2f,spec.length*.8f,lit(LIGHTGRAY));if(boatKind_>0)DrawCube({0,1.3f,-spec.length*.2f},spec.width*.6f,1.2f,spec.length*.22f,lit(WHITE));rlPopMatrix();}
 // Short, bounded wake strokes behind the active vessel.
 if(boatKind_>=0&&cinematic<0&&std::abs(boat_.speed)>.35f){
  using namespace eleeveon::engine;auto spec=vesselSpecs[boatKind_];float direction=boat_.speed>=0?1.f:-1.f;
  float fx=std::sin(boat_.heading)*direction,fz=std::cos(boat_.heading)*direction;
  for(int i=0;i<8;++i){float d=spec.length*.5f+i*.7f+std::fmod(time*std::abs(boat_.speed),.7f);float width=spec.width*.45f+d*.22f;
   for(float side:{-1.f,1.f}){float x=p.x-fx*d+fz*width*side,z=p.z-fz*d-fx*width*side;Point2 q{x/S,z/S};
    if(!openWater(q,worldCoasts())&&inlandWater(q.x,q.z).depth<=0)continue;
    float y=vesselSurface(q,time)+.04f;DrawLine3D({x,y,z},{x-fx*.45f,y,z-fz*.45f},lit(Color{190,220,222,static_cast<unsigned char>(150-i*15)}));}
  }
 }
 // Local riverbed vegetation: fixed spatial cells, bounded detail budget.
 {using namespace eleeveon::engine;int cell=int(cam.position.z/8.f); const int weedRadius=renderQuality().actorRange<100?2:4; const int weedCount=renderQuality().actorRange<160?2:3;
 for(int j=-weedRadius;j<=weedRadius;++j){float z=(cell+j)*8.f;float az=z/S;for(float side:{-.65f,.65f}){float ax=riverCenter(az)+riverWidth(az)*side;auto w=inlandWater(ax,az);if(w.depth<.5f)continue;float x=ax*S,y=terrain.height({ax,az});if(std::hypot(x-cam.position.x,z-cam.position.z)>45.f)continue;
 for(int k=0;k<weedCount;++k){float dx=(k-1)*.18f;DrawLine3D({x+dx,y,z},{x+dx+weedSway(time,k+j),y+.35f,z+.12f},lit(Color{48,105,65,255}));}}}
 }
 // Scenic cascade at the named Bruku Falls site. Visual only, not a new water collider.
 {using namespace eleeveon::engine;
  const float x=14700*S,z=34300*S;
  if(std::hypot(x-cam.position.x,z-cam.position.z)<180.f){
   const float base=terrain.height({14700,34300});
   Vector3 a{x-2,base+7,z},b{x+2,base+7,z},c{x+2,base+.15f,z-3},d{x-2,base+.15f,z-3};
   auto water=lit(Color{100,173,194,255});
   DrawTriangle3D(a,b,c,water);DrawTriangle3D(a,c,d,water);
   DrawTriangle3D(c,b,a,water);DrawTriangle3D(d,c,a,water);
   for(int i=0;i<12;++i){float t=std::fmod(time*.8f+i/12.f,1.f);float xx=x-1.8f+3.6f*(i%4)/3.f;
    DrawLine3D({xx,base+7-6.8f*t,z-3*t-.04f},{xx,base+7-6.8f*std::min(1.f,t+.08f),z-3*std::min(1.f,t+.08f)-.04f},lit(Color{205,230,233,220}));}
   if(std::hypot(x-cam.position.x,z-cam.position.z)<65.f)for(int i=0;i<(renderQuality().actorRange<100?4:renderQuality().actorRange<160?8:16);++i){auto v=waterfallSpray(i,time);DrawSphere({x+v.x,base+.2f+v.y,z-3+v.z},.06f,lit(Color{220,239,240,static_cast<unsigned char>(v.alpha*180)}));}
  }
 }
 // Static atlas building elevations: compute once, only when visible nearby.
 static std::map<const AtlasBuilding*,std::pair<float,float>> sites;
 for(auto bi:atlas.nearbyBuildings({cam.position.x/S,cam.position.z/S},(eleeveon::engine::skylineRange(renderQuality())+200.f)/S)){const auto& b=atlas.buildings()[bi];float distance=std::hypot(b.position.x*S-cam.position.x,b.position.y*S-cam.position.z);if(cam.projection==CAMERA_PERSPECTIVE&&distance>eleeveon::engine::skylineRange(renderQuality())+std::hypot(b.width*S,b.depth*S))continue;auto it=sites.find(&b);if(it==sites.end())it=sites.emplace(&b,buildingSite(terrain,b)).first;float low=it->second.first,high=it->second.second;if(!visible(point(b.position,high+b.heightMeters*.5f),std::hypot(b.width*S,b.depth*S)+b.heightMeters+high-low+5.f))continue;if(distance>std::max(eleeveon::engine::campus::group(b.id)?90.f:0.f,(renderQuality().actorRange<100?35.f:renderQuality().actorRange<160?180.f:400.f))){block(b.position,b.width,b.depth,b.heightMeters,lit({184,183,175,255}),high);if(b.heightMeters>12.f)block(b.position,b.width*.92f,b.depth*.92f,.5f,lit({115,125,132,255}),high+b.heightMeters);continue;}if(!accessible(b,high-low) && b.width*S<=100 && b.depth*S<=100 && b.heightMeters<=100 && b.floors>0 && b.floors<=40 && b.width>0 && b.depth>0 && b.heightMeters>0){
  if(const auto* archetype=eleeveon::architecture::atlasArchetype(b.visual)){
   static eleeveon::architecture::MeshCache cache(64);
   const auto& mesh=cache.get(*archetype,b.width*S,b.depth*S,b.heightMeters,unsigned(b.floors),eleeveon::architecture::stablePalette(b.id),distance<120);
   if(high>low)block(b.position,b.width,b.depth,high-low,lit({123,118,108,255}),low);
   auto at=[&](eleeveon::architecture::Point q){return Vector3{b.position.x*S+q.x,high+q.y,b.position.y*S+q.z};};
   auto shadeAt=point(b.position,high+b.heightMeters*.5f);
   // Submit bounded triangle groups, reusing lighting for identical material colors.
   static thread_local std::vector<std::pair<unsigned,Color>> shades; shades.clear();
   for(size_t offset=0;offset<mesh.size();offset+=128){const auto end=std::min(offset+128,mesh.size());
    rlCheckRenderBatchLimit(int((end-offset)*6));rlBegin(RL_TRIANGLES);
    for(size_t j=offset;j<end;++j){const auto& t=mesh[j];auto a=at(t.a),c=at(t.b),d=at(t.c);
     unsigned key=(unsigned(t.color.r)<<24)|(unsigned(t.color.g)<<16)|(unsigned(t.color.b)<<8)|unsigned(t.color.a);
     auto it=std::find_if(shades.begin(),shades.end(),[&](const auto& entry){return entry.first==key;});if(it==shades.end()){shades.emplace_back(key,localLit(Color{t.color.r,t.color.g,t.color.b,t.color.a},shadeAt));it=std::prev(shades.end());}
     auto col=it->second;rlColor4ub(col.r,col.g,col.b,col.a);
     auto emit=[](Vector3 v){rlVertex3f(v.x,v.y,v.z);};emit(a);emit(c);emit(d);emit(d);emit(c);emit(a);
    }rlEnd();
   }
   continue;
  }
 }architecture(b.position,b.width,b.depth,b.heightMeters,b.floors,b.visual,high,high-low,distance<120,localLit,accessible(b,high-low));
 if(eleeveon::engine::campus::group(b.id)&&accessible(b,high-low)&&distance<90.f){float x=b.position.x*S,z=(b.position.y+b.depth*.5f)*S;Color trim=eleeveon::engine::campus::group(b.id)==1?Color{224,179,70,255}:Color{70,178,192,255};for(float side:{-1.f,1.f})DrawCube({x+side*1.6f,high+2.3f,z+.1f},.18f,4.6f,.24f,localLit(trim,{x,high+2,z}));DrawCube({x,high+4.7f,z+.1f},3.4f,.2f,.24f,localLit(trim,{x,high+4.7f,z}));}
 }
 }else{
 DrawPlane({Environment::Width*S/2,0,Environment::Height*S/2},{Environment::Width*S,Environment::Height*S},lit({145,175,108,255}));
 if(world.state.area==1)DrawPlane({Environment::Width*S/2,.02f,26.5f},{Environment::Width*S,53},{62,132,170,255});
 for(const auto& o:env.objects()){float s=std::max(.1f,o.size);if(o.type=="road"){float l=std::max(100.f,850*s);bool v=o.style.find("vertical")!=std::string::npos;strip(o.position,{o.position.x+(v?0:l),o.position.y+(v?l:0)},54,.06f,GRAY);}else if(o.type=="building")architecture(o.position,96*s,70*s,7*s,2,o.style,0,0,true,[&](Color c,Vector3){return lit(c);});else if(o.type=="tree"){block(o.position,6*s,6*s,3*s,BROWN);DrawSphere(point(o.position,4*s),1.5f*s,DARKGREEN);}else block(o.position,25*s,20*s,1.5f*s,o.type=="water"?BLUE:GRAY);}
 for(const auto& place:world.currentArea().places)block({place.pos.x,place.pos.y},84,60,6,BEIGE);
 unsigned npcIndex=1;for(const auto& c:world.state.characters){if(c.homeArea==world.state.area)person({c.pos.x,c.pos.y},MAROON,0,npcIndex);++npcIndex;}
 }
 if(global)renderWaves(cam,terrain,time,weather,lit);
 if(!launch&&global&&!flying_&&driver_<0&&std::abs(ground-terrain.height(xy(pos)))<.25f){contactShadow(point(pos,ground+.035f),.65f,climate.daylight);auto sun=eleeveon::engine::sunDirection(minute);projectedShadow(point(pos,ground+.045f),.45f,1.8f,{sun.x,sun.y,sun.z},climate.daylight);}
 if(!launch&&mode_!=0&&boarding_.active&&driver_>=0){const auto& v=fleet_[driver_];person(pos,BLUE,v.height+.10f,0,0,v.motion.heading,0,0,0,0,v.design.width<1.f,boarding_.seated());}
 if(!launch&&mode_!=0&&!flying_&&driver_<0&&boatKind_<0){
 using namespace eleeveon::engine;auto q=xy(pos);auto w=inlandWater(q.x,q.z);float surface=vesselSurface(q,time);
 bool swimming=global&&!insideDryRoad(atlas,pos,ground)&&!ferryPassenger_&&!onFerryDock(q)&&(w.depth>.5f||openWater(q,worldCoasts()))&&ground<surface+.15f;
 if(swimming){float stroke=swimStroke(time,follow_.motion);float fx=std::sin(follow_.heading),fz=std::cos(follow_.heading);
 Vector3 chest{p.x,ground+.25f,p.z};DrawSphere(chest,.25f,BLUE);DrawSphere({p.x+fx*.45f,ground+.38f,p.z+fz*.45f},.18f,BEIGE);
 for(float side:{-1.f,1.f}){Vector3 hand{p.x+fz*side*.45f+fx*stroke*side*.4f,ground+.2f+std::abs(stroke)*.18f,p.z-fx*side*.45f+fz*stroke*side*.4f};DrawLine3D(chest,hand,BLUE);DrawSphere(hand,.07f,BEIGE);}
 if(std::abs(ground-surface)<.7f)for(int i=0;i<10;++i){auto v=swimSplash(i,time,std::max(follow_.motion,std::clamp(std::abs(body_.velocity)*.25f,0.f,1.f)));DrawSphere({p.x+v.x,surface+v.y,p.z+v.z},.035f,Color{215,239,245,static_cast<unsigned char>(v.alpha*190)});}
 }else person(pos,BLUE,ground,0,follow_.motion,follow_.heading,runBlend_,crouchBlend_,airPose_.airborne,airPose_.landing);
 }
 if(global&&(flying_||(!flying_&&aircraftParked_&&std::hypot(p.x-aircraft_.position.x,p.z-aircraft_.position.z)<350)))drawCivilAircraft({float(aircraft_.position.x),float(aircraft_.position.y),float(aircraft_.position.z)},time,eleeveon::engine::airportPavement(float(aircraft_.position.x),float(aircraft_.position.z))&&std::abs(aircraft_.position.x-eleeveon::engine::runwayX)<eleeveon::engine::runwayWidth/2,eleeveon::engine::streetlightsOn(climate.daylight,climate.weather==Weather::Storm?.35f:climate.weather==Weather::Rain?.65f:1.f));
 if(!launch&&global&&gateVisible_&&!flying_&&(!aircraftParked_||std::hypot(aircraft_.position.x-eleeveon::engine::aerospaceStandX,aircraft_.position.z-eleeveon::engine::aerospaceStandZ)>10)){using namespace eleeveon::engine;using namespace planet::aviation_global;auto q=planet::geoToAtlas(planet::Planet{},gatePlane_.location);if(std::hypot(cam.position.x-q.x,cam.position.z-q.z)<1000.){auto model=aviation::Model::PrivateProp;auto d=aviation::design(model);rlPushMatrix();rlTranslatef(float(q.x),float(gatePlane_.location.alt)+d.gearDepth,float(q.z));rlRotatef(float(180-gatePlane_.heading*180/planet::pi),0,1,0);aviation::exterior(model,std::hypot(cam.position.x-q.x,cam.position.z-q.z)<180,true,0,0,time,{false,false,false,false,false,true});rlPopMatrix();}}
 if(global&&marineRecovery_.visible()){
  using namespace eleeveon::engine;using namespace eleeveon::engine::space;
  const auto& rescue=marineRecovery_;auto b=marineAtlas(rescue.boat);float by=vesselSurface(b,time);
  if(std::hypot(cam.position.x-rescue.boat.x,cam.position.z-rescue.boat.z)<800.){
   rlPushMatrix();rlTranslatef(float(rescue.boat.x),by,float(rescue.boat.z));rlRotatef(float(rescue.heading*180/planet::pi),0,1,0);
   DrawCube({0,.2f,0},3.f,.8f,8.f,ORANGE);DrawCube({0,.68f,0},2.8f,.2f,7.7f,LIGHTGRAY);DrawCube({0,1.3f,-1.8f},2.1f,1.25f,2.5f,RAYWHITE);DrawCube({0,1.45f,-.53f},1.9f,.65f,.06f,SKYBLUE);
   DrawCube({-.7f,1.25f,1.2f},.45f,.9f,.36f,ORANGE);DrawSphere({-.7f,1.87f,1.2f},.19f,BEIGE);if(rescue.aboard()&&rescue.phase!=MarineRecovery::WalkingPier){DrawCube({.7f,1.1f,1.2f},.4f,.75f,.4f,BLUE);DrawSphere({.7f,1.65f,1.2f},.17f,BEIGE);}rlPopMatrix();
   if(rescue.ready()||rescue.phase==MarineRecovery::WalkingPier||rescue.phase==MarineRecovery::Complete){auto end=dockEnd(0);auto d=ferryDock(0);float deck=dockDeckHeight(terrain.height(d.shore));Vector3 from{end.x*S,deck+.06f,end.z*S},to{float(rescue.boat.x),by+.79f,float(rescue.boat.z-1.5)};for(float side:{-.55f,.55f})DrawCylinderEx({from.x+side,from.y,from.z},{to.x+side,to.y,to.z},.075f,.075f,6,LIGHTGRAY);DrawTriangle3D({from.x-.55f,from.y,from.z},{to.x+.55f,to.y,to.z},{from.x+.55f,from.y,from.z},GRAY);DrawTriangle3D({from.x-.55f,from.y,from.z},{to.x-.55f,to.y,to.z},{to.x+.55f,to.y,to.z},GRAY);
    if(rescue.phase==MarineRecovery::WalkingPier){auto passenger=rescue.passengerPosition();auto pa=marineAtlas(passenger);float h=to.y+(from.y-to.y)*float(rescue.walkProgress());person({pa.x,pa.z},BLUE,h,944,1.f,float(planet::pi));}}
   if(rescue.phase==MarineRecovery::Pickup){double u=std::clamp(rescue.pickupTime/6.,0.,1.);auto a=rescue.capsule,bow=region::Point{rescue.boat.x+std::sin(rescue.heading)*3.,rescue.boat.z+std::cos(rescue.heading)*3.};auto cp=marineAtlas({a.x+(bow.x-a.x)*u,a.z+(bow.z-a.z)*u});person({cp.x,cp.z},BLUE,vesselSurface(cp,time)+float(.65*u),944,1.f,float(rescue.heading+planet::pi));}
  }
  if(!launch&&std::hypot(cam.position.x-rescue.capsule.x,cam.position.z-rescue.capsule.z)<800.){auto c=marineAtlas(rescue.capsule);rlPushMatrix();rlTranslatef(float(rescue.capsule.x),vesselSurface(c,time)+.1f,float(rescue.capsule.z));recoveryCapsuleVisual();rlPopMatrix();}
 }
 if(!launch&&global&&recoveredCapsule_&&std::hypot(cam.position.x-recoveredCapsulePosition_.x*S,cam.position.z-recoveredCapsulePosition_.y*S)<1200.f){auto cp=point(recoveredCapsulePosition_,(recoveredDeck_>=0?recoveredDeck_:terrain.height(xy(recoveredCapsulePosition_)))+(recoveredVehicle_==1||recoveredVehicle_==7?2.9f:.24f));rlPushMatrix();rlTranslatef(cp.x,cp.y,cp.z);eleeveon::engine::space::recoveryVehicleVisual(recoveredVehicle_,0.,recoveredHeading_);rlPopMatrix();}
 // Overhead assembly gantry: independent of the original capture tower.
 if(global&&stackGantry_.assemblyStarted&&std::hypot(cam.position.x-3130.f,cam.position.z-1600.f)<500.f){
  using namespace eleeveon::engine::space;const auto& h=stackGantry_;const float beamY=72.f;
  for(float x:{3087.f,3173.f})for(float z:{1588.f,1612.f}){float base=recoveryGround(x,z);DrawCube({x,(beamY+base)*.5f,z},1.1f,beamY-base,1.1f,GRAY);}
  for(float z:{1588.f,1612.f})DrawCube({3130.f,beamY,z},87.f,1.3f,1.1f,GRAY);
  float carriageX=h.assembled()?3160.f:float(h.x);DrawCube({carriageX,beamY-.9f,1600.f},2.f,1.3f,25.f,ORANGE);
  if(!h.assembled()){float top=float(h.height+13.44);DrawCylinderEx({carriageX,beamY-1.6f,float(h.z)},{carriageX,top,float(h.z)},.07f,.07f,6,DARKGRAY);DrawCube({carriageX,top-.1f,float(h.z)},2.8f,.25f,2.8f,ORANGE);}
  // Original carrier remains at staging bay while the upper stage is lifted.
  float by=recoveryGround(upperLaunchBayX,upperLaunchBayZ);DrawCube({float(upperLaunchBayX),by+.8f,float(upperLaunchBayZ)},6.f,.4f,10.f,ORANGE);
  for(float dx:{-2.5f,2.5f})for(float dz:{-3.5f,-1.2f,1.2f,3.5f})DrawCylinderEx({float(upperLaunchBayX)+dx-.35f,by+.35f,float(upperLaunchBayZ)+dz},{float(upperLaunchBayX)+dx+.35f,by+.35f,float(upperLaunchBayZ)+dz},.35f,.35f,8,DARKGRAY);
  if(h.assembled()){
   const float x=float(h.stackX),z=float(h.stackZ+8.),top=float(h.height+5.),base=recoveryGround(x,z);
   for(float dx:{-1.4f,1.4f})for(float dz:{-1.4f,1.4f})DrawCube({x+dx,(base+top)*.5f,z+dz},.22f,top-base,.22f,GRAY);
   DrawCube({x,base+.05f,z+5.f},3.2f,.15f,10.f,LIGHTGRAY);
   DrawCube({x,base+.15f,z+5.f},2.5f,.12f,2.5f,YELLOW);
   const auto& t=towerAccess_;float cy=t.moving()||t.phase==TowerAccess::Ready?float(t.liftHeight()):base+.1f;
   DrawCube({x,cy-.1f,z},2.6f,.2f,2.6f,GRAY);
   DrawCube({x,top-.12f,z-3.175f},1.7f,.24f,6.35f,LIGHTGRAY);
   for(float dx:{-.8f,.8f})DrawCube({x+dx,top+1.f,z-3.175f},.08f,.12f,6.35f,YELLOW);
   if(t.moving()){auto q=t.passenger();person({float(q.x)/S,float(q.z)/S},BLUE,float(q.y),945,t.phase==TowerAccess::Ascending?0.f:1.f,0.f);}
  }
  if(h.assembled())for(int i=0;i<8;++i){float a=float(i*eleeveon::engine::planet::pi/4);DrawCube({float(h.stackX)+1.53f*std::cos(a),float(boosterDeckHeight+boosterBodyHeight+1.05),float(h.stackZ)+1.53f*std::sin(a)},.24f,2.1f,.24f,GRAY);}
 }
 if(!launch&&global&&upperCarrierVisible_&&std::hypot(cam.position.x-recoveredCapsulePosition_.x*S,cam.position.z-recoveredCapsulePosition_.y*S)<400.f){auto p=point(recoveredCapsulePosition_,terrain.height(xy(recoveredCapsulePosition_)));DrawCube({p.x,p.y+.8f,p.z},6.f,.4f,10.f,ORANGE);for(float dx:{-2.5f,2.5f})for(float dz:{-3.5f,-1.2f,1.2f,3.5f})DrawCylinderEx({p.x+dx-.35f,p.y+.35f,p.z+dz},{p.x+dx+.35f,p.y+.35f,p.z+dz},.35f,.35f,8,DARKGRAY);}
 if(!launch&&global&&terminalTowVisible_&&std::hypot(cam.position.x-terminalTugPosition_.x*S,cam.position.z-terminalTugPosition_.y*S)<300.f){
  auto t=point(terminalTugPosition_,terminalTugDeck_>=0?terminalTugDeck_:terrain.height(xy(terminalTugPosition_)));rlPushMatrix();rlTranslatef(t.x,t.y,t.z);rlRotatef(float(terminalTugHeading_*180/eleeveon::engine::planet::pi),0,1,0);
  DrawCube({0,.65f,0},2.4f,1.1f,4.f,ORANGE);DrawCube({0,1.35f,.65f},2.1f,.8f,1.5f,DARKGRAY);DrawCube({0,1.5f,1.42f},1.9f,.45f,.1f,SKYBLUE);
  for(float x:{-1.1f,1.1f})for(float z:{-1.25f,1.25f})DrawCylinderEx({x-.15f,.4f,z},{x+.15f,.4f,z},.42f,.42f,8,DARKGRAY);rlPopMatrix();
  auto cp=point(recoveredCapsulePosition_,(recoveredDeck_>=0?recoveredDeck_:terrain.height(xy(recoveredCapsulePosition_)))+.45f);DrawCylinderEx({t.x-1.7f*float(std::sin(terminalTugHeading_)),t.y+.45f,t.z-1.7f*float(std::cos(terminalTugHeading_))},{cp.x+8.f*float(std::sin(recoveredHeading_)),cp.y,cp.z+8.f*float(std::cos(recoveredHeading_))},.09f,.09f,6,YELLOW);
 }
 if((!launch||launch->landed)&&global&&recoveredCapsule_&&recoveryCrew_.active&&std::hypot(cam.position.x-recoveredCapsulePosition_.x*S,cam.position.z-recoveredCapsulePosition_.y*S)<180.f){
  using namespace eleeveon::engine::space;
  Vector2 site=recoveredCapsulePosition_;const bool winged=recoveredVehicle_==1||recoveredVehicle_==7;
  auto relative=[&](TerminalSupportPose p){return Vector2{site.x+float(p.x)/S,site.y+float(p.z)/S};};
  Vector2 van=relative(winged?terminalVan(recoveryCrew_.elapsed):TerminalSupportPose{0.,recoveryCrew_.vehicleDistance()});
  if(atlas.walkable(van,15.f)){auto v=point(van,terrain.height(xy(van)));DrawCube({v.x,v.y+.95f,v.z},2.1f,1.7f,4.6f,RAYWHITE);DrawCube({v.x,v.y+1.45f,v.z-1.4f},1.85f,.5f,.9f,SKYBLUE);DrawCube({v.x,v.y+1.85f,v.z},.7f,.15f,.4f,ORANGE);for(float side:{-1.f,1.f})for(float end:{-1.4f,1.4f})DrawCylinderEx({v.x+side*.9f,v.y+.36f,v.z+end},{v.x+side*1.12f,v.y+.36f,v.z+end},.36f,.36f,8,DARKGRAY);}
  if(recoveryCrew_.elapsed>=8.)for(int i=0;i<2;++i){Vector2 crew=relative(winged?terminalCrew(recoveryCrew_.elapsed,i):TerminalSupportPose{i?1.:-1.,recoveryCrew_.personDistance()});if(atlas.walkable(crew,15.f))person(crew,ORANGE,terrain.height(xy(crew)),unsigned(900+i),recoveryCrew_.arrived()?0.f:1.f,0.f);}
  using Phase=TerminalServicePhase;
  if(winged&&terminalServicePhase_!=Phase::Idle&&terminalServicePhase_!=Phase::Ready&&terminalServicePhase_!=Phase::Interrupted){
   Vector2 truck=relative(terminalTanker(terminalServicePhase_==Phase::Inspection?terminalServiceProgress_:1.));if(atlas.walkable(truck,15.f)){auto t=point(truck,terrain.height(xy(truck)));DrawCube({t.x,t.y+.65f,t.z},2.2f,.55f,6.2f,DARKGRAY);DrawCube({t.x,t.y+1.35f,t.z-2.2f},2.1f,1.8f,1.7f,ORANGE);DrawCube({t.x,t.y+1.75f,t.z-3.04f},1.8f,.55f,.12f,SKYBLUE);DrawCylinderEx({t.x,t.y+1.5f,t.z-1.2f},{t.x,t.y+1.5f,t.z+2.6f},.95f,.95f,10,LIGHTGRAY);for(float side:{-1.f,1.f})for(float end:{-2.1f,1.8f})DrawCylinderEx({t.x+side*.92f,t.y+.43f,t.z+end},{t.x+side*1.18f,t.y+.43f,t.z+end},.43f,.43f,8,DARKGRAY);
    if(terminalServicePhase_==Phase::Refuelling){auto target=point(relative({-3.,-3.}),terrain.height(xy(site))+1.1f);Vector3 outlet{t.x+1.f,t.y+1.f,t.z+1.f},mid{outlet.x+2.f,t.y+.12f,outlet.z+2.f};DrawCylinderEx(outlet,mid,.065f,.065f,5,DARKGRAY);DrawCylinderEx(mid,target,.065f,.065f,5,DARKGRAY);}
   }
  }
 }
 if(launch&&!boosterCamera){using namespace eleeveon::engine::space;auto q=eleeveon::engine::space::surfaceFlightPosition(launch->planet,launch->p,launch->time);float base=terrain.height({float(q.x)/S,float(q.z)/S});rlPushMatrix();rlTranslatef(float(q.x),(launch->runwayLaunch!=Flight::VerticalLaunch&&!launch->returning?float(std::max(double(base),launch->altitude()-5.)):base+float(std::max(0.,launch->altitude()-(launch->returning?double(base):5.))))+(launch->returning&&!launch->runwayRecovery()?.24f:2.9f),float(q.z));if(launch->returning){if(launch->landed&&launch->activeRecoveryMode()==RecoveryMode::CapsuleOcean){float y=base+float(std::max(0.,launch->altitude()-double(base)))+.24f;rlTranslatef(0,eleeveon::engine::vesselSurface({float(q.x)/S,float(q.z)/S},time)+.1f-y,0);}recoveryFlightVisual(*launch);auto rv=recoveryVisualState(launch->heat,launch->chute?launch->chuteAge/2.4:launch->drogueAge/1.2,launch->altitude(),eleeveon::engine::planet::dot(launch->p,launch->v)/std::max(1.,eleeveon::engine::planet::norm(launch->p)),launch->chute||launch->drogue,launch->landed,launch->failed);if(!launch->chute)rv.canopy*=.35;recoveryEffects(rv,launch->time);}else{if(launch->runwayLaunch!=Flight::VerticalLaunch){rlRotatef(float((eleeveon::engine::planet::pi/2+launch->yaw)*180/eleeveon::engine::planet::pi+180),0,1,0);rlRotatef(float(-launch->pitch*180/eleeveon::engine::planet::pi),1,0,0);}else rlRotatef(float(-launch->pitch*180/eleeveon::engine::planet::pi),0,0,1);if(launch->vehicle==reusableStarship&&launch->reuseCount&&launch->stage==0){rlPushMatrix();rlTranslatef(0,-2.9f,0);DrawCylinder({0,0,0},1.65f,1.65f,14,16,LIGHTGRAY);DrawCylinder({0,0,0},.9f,1.4f,.5f,12,DARKGRAY);rlTranslatef(0,16.1f,0);spacecraftVisual(launch->vehicle,1);rlPopMatrix();}else spacecraftVisual(launch->vehicle,launch->stage);if(launch->runwayLaunch==Flight::RunwayReady||launch->runwayLaunch==Flight::RunwayRoll)runwayCarrierGearVisual();if(launch->launched&&!launch->failed&&launch->fuel>0&&launch->throttle>0)ascentExhaust(launch->time,launch->throttle,launch->altitude(),launch->runwayLaunch==Flight::VerticalLaunch);}rlPopMatrix();}
 EndMode3D();
 if(global){using namespace eleeveon::engine;Point2 q{cam.position.x/S,cam.position.z/S};auto w=inlandWater(q.x,q.z);bool wet=!insideDryRoad(atlas,{q.x,q.z},cam.position.y)&&(w.depth>0||openWater(q,worldCoasts()));float tint=underwaterTint(cam.position.y,vesselSurface(q,time),wet);if(tint>0)DrawRectangle(0,0,GetScreenWidth(),GetScreenHeight(),Color{12,74,96,static_cast<unsigned char>(tint*255)});}
 renderRain(time,weather);
 if(cinematic>=0||launch)return;
 if(global&&flying_)drawCivilHud();
 if(global&&!flying_&&std::hypot(p.x-eleeveon::engine::runwayX,p.z-eleeveon::engine::runwayZ)<220){int x=12,y=145;DrawRectangle(x,y,340,100,Fade(BLACK,.8f));DrawText("ZEVOTU AIRPORT / FLIGHT INFORMATION",x+8,y+6,15,RAYWHITE);for(int i=0;i<2;++i){auto b=eleeveon::engine::airportBoard(time,i);DrawText(TextFormat("LB10%d  %s | dep %.0fs",i+1,b.status,b.nextDeparture),x+8,y+28+i*20,15,RAYWHITE);if(b.announcement[0])DrawText(TextFormat("LB10%d: %s",i+1,b.announcement),x+8,y+72,14,YELLOW);}}
 if(cinematic<0&&global&&talking_>=0){const auto& npc=pedestrians_[talking_];int y=GetScreenHeight()-145;DrawRectangle(12,y,GetScreenWidth()-24,120,Color{20,25,32,235});DrawText(npc.identity.name.c_str(),24,y+8,20,RAYWHITE);DrawText(reply_.c_str(),24,y+35,18,RAYWHITE);DrawText(TextFormat("Trust: %d | 1 Work | 2 Friendly | 3 Rude | E Close",dialogue_.relationship(npc.id).trust),24,y+75,16,RAYWHITE);}
 if(!launch&&global&&!driving()&&!ferryPassenger_){using namespace eleeveon::engine;int terminal=nearbyFerryTerminal({pos.x,pos.y});if(terminal>=0){auto arrival=ferryArrival(time,terminal);bool board=ferryBoardAtPier({pos.x,pos.y},resortFerryPose(time));DrawText(board?TextFormat(eleeveon::mobile::hint("E board ferry | departs in %.0f s","Use to board ferry | departs in %.0f s"),arrival.seconds):arrival.docked?"Ferry docked | walk to pier end":TextFormat("Resort ferry arrives in %.0f s",arrival.seconds),20,GetScreenHeight()-45,20,RAYWHITE);}}
 if(global&&!driving()&&aircraftParked_&&eleeveon::engine::aircraftBoardingRange(pos.x*S,pos.y*S,aircraft_.position.x,aircraft_.position.z))DrawText(aircraft_.damaged?"Aircraft damaged":eleeveon::mobile::hint("E board aircraft","Use to board aircraft"),20,GetScreenHeight()-70,20,RAYWHITE);
 if(global&&ferryPassenger_)DrawText(eleeveon::mobile::hint("Resort ferry | E disembark at terminal","Resort ferry | Use to disembark at terminal"),20,GetScreenHeight()-45,20,RAYWHITE);
 if(global&&boatKind_>=0&&!eleeveon::mobile::compactHud())DrawText(TextFormat(eleeveon::mobile::hint("Boat %.1f km/h | WASD steer | SPACE slow | E exit to water","Boat %.1f km/h | WASD steer | Brake | Use to exit to water"),boat_.speed*3.6f),20,GetScreenHeight()-45,20,RAYWHITE);
 if(global&&driver_>=0&&!eleeveon::mobile::compactHud()){const auto& v=fleet_[driver_];DrawText(TextFormat(eleeveon::mobile::hint("%.0f km/h | %s | E exit | H lights | Z/X signals | SPACE brake","%.0f km/h | %s | Use to exit | H lights | Z/X signals | Brake"),v.motion.kmh(),v.motion.speed<0?"R":"D"),20,GetScreenHeight()-45,20,RAYWHITE);}
 if(global){struct Sign {Vector3 position;std::string label;};
 static const auto signs=[&]{std::vector<Sign> out;const auto& profiles=roadProfiles(atlas);for(size_t k=0;k<profiles.size();++k){const auto& r=profiles[k];for(size_t i=20,j=40;std::min(i,j)<r.sections.size();){size_t n=std::min(i,j);if(i==n)i+=75;if(j==n)j+=90;auto q=eleeveon::engine::roadEdge(r.sections[n],r.width/2+(n%75==20?35:20));out.push_back({{q.x*S,r.heights[n]+(n%75==20?6.f:4.f),q.z*S},n%75==20?"VISIT ZEVOTU":atlas.roads()[k].id});}}return out;}();
 static const auto signGrid=[&]{eleeveon::engine::SpatialGrid g;for(size_t i=0;i<signs.size();++i)g.insert(signs[i].position.x,signs[i].position.z,i);return g;}();
 for(auto index:signGrid.candidates(cam.position.x,cam.position.z,50.f)){const auto& sign=signs[index];auto v=sign.position;float dx=v.x-cam.position.x,dy=v.y-cam.position.y,dz=v.z-cam.position.z;if(dx*dx+dy*dy+dz*dz>2500)continue;if(dx*(cam.target.x-cam.position.x)+dy*(cam.target.y-cam.position.y)+dz*(cam.target.z-cam.position.z)<=0)continue;auto screen=GetWorldToScreen(v,cam);const char* label=sign.label.c_str();int w=MeasureText(label,12);DrawRectangle(int(screen.x)-w/2-3,int(screen.y)-8,w+6,16,DARKGREEN);DrawText(label,int(screen.x)-w/2,int(screen.y)-6,12,RAYWHITE);}}

 if(global&&!flying_){using namespace eleeveon::engine;const AtlasBuilding* closest=nullptr;float best=65.f;for(auto i:atlas.nearbyBuildings(pos,700.f)){const auto& b=atlas.buildings()[i];int g=campus::group(b.id);if(!g)continue;auto e=campus::entrance(b);float d=std::hypot((pos.x-e.x)*S,(pos.y-e.y)*S);if(d<best){closest=&b;best=d;}if(d>55.f)continue;auto site=buildingSite(terrain,b);if(!accessible(b,site.second-site.first))continue;Vector3 v{b.position.x*S,site.second+4.9f,(b.position.y+b.depth*.5f)*S+.2f};float dx=v.x-cam.position.x,dy=v.y-cam.position.y,dz=v.z-cam.position.z;if(dx*(cam.target.x-cam.position.x)+dy*(cam.target.y-cam.position.y)+dz*(cam.target.z-cam.position.z)<=0)continue;auto q=GetWorldToScreen(v,cam);if(q.x<0||q.x>GetScreenWidth()||q.y<0||q.y>GetScreenHeight())continue;auto label=campus::shortName(b.id)+" / Entrance";int w=MeasureText(label.c_str(),14);DrawRectangle(int(q.x)-w/2-4,int(q.y)-9,w+8,19,{15,40,48,235});DrawText(label.c_str(),int(q.x)-w/2,int(q.y)-7,14,RAYWHITE);}if(closest){auto label=std::string(campus::name(campus::group(closest->id)))+" | "+campus::shortName(closest->id);auto instruction=driving()?"Stop and press E to exit; follow entrance on foot":"Follow entrance marker; walk through the open doorway";int y=GetScreenHeight()-220;int w=std::max(MeasureText(label.c_str(),15),MeasureText(instruction,13))+16;int x=std::max(8,(GetScreenWidth()-w)/2);DrawRectangle(x,y,w,43,{12,24,36,230});DrawText(label.c_str(),x+8,y+5,15,GOLD);DrawText(instruction,x+8,y+24,13,RAYWHITE);}}

 if(global && cinematic<0 && IsKeyDown(KEY_LEFT_CONTROL) && IsKeyDown(KEY_P)){
  using namespace eleeveon::engine::planet;
  Planet planet; auto geo=atlasToGeo(planet,p.x,p.z,p.y);
  int y=GetScreenHeight()-155;
  DrawRectangle(12,y,390,105,Fade(BLACK,.82f));
  DrawText("ZEVOTU / PLANETARY COORDINATES",20,y+8,16,RAYWHITE);
  DrawText(TextFormat("Lat %.5f | Lon %.5f",geo.lat*180/pi,geo.lon*180/pi),20,y+30,16,RAYWHITE);
  DrawText(TextFormat("Altitude %.1f m | g %.3f m/s2",geo.alt,norm(gravity(planet,position(planet,geo)))),20,y+52,16,RAYWHITE);
  DrawText(TextFormat("Pressure %.1f kPa | Horizon %.2f km",pressure(planet,geo.alt)/1000,horizon(planet,geo.alt)/1000),20,y+74,15,RAYWHITE);
 }
 if(global&&!flying_){using namespace eleeveon::engine;const AtlasBuilding* closest=nullptr;float best=65.f;for(auto i:atlas.nearbyBuildings(pos,700.f)){const auto& b=atlas.buildings()[i];int g=campus::group(b.id);if(!g)continue;auto e=campus::entrance(b);float d=std::hypot((pos.x-e.x)*S,(pos.y-e.y)*S);if(d<best){closest=&b;best=d;}if(d>55.f)continue;auto site=buildingSite(terrain,b);if(!accessible(b,site.second-site.first))continue;Vector3 v{b.position.x*S,site.second+4.9f,(b.position.y+b.depth*.5f)*S+.2f};float dx=v.x-cam.position.x,dy=v.y-cam.position.y,dz=v.z-cam.position.z;if(dx*(cam.target.x-cam.position.x)+dy*(cam.target.y-cam.position.y)+dz*(cam.target.z-cam.position.z)<=0)continue;auto q=GetWorldToScreen(v,cam);if(q.x<0||q.x>GetScreenWidth()||q.y<0||q.y>GetScreenHeight())continue;auto label=campus::shortName(b.id)+" / Entrance";int w=MeasureText(label.c_str(),14);DrawRectangle(int(q.x)-w/2-4,int(q.y)-9,w+8,19,{15,40,48,235});DrawText(label.c_str(),int(q.x)-w/2,int(q.y)-7,14,RAYWHITE);}if(closest){auto label=std::string(campus::name(campus::group(closest->id)))+" | "+campus::shortName(closest->id);auto instruction=driving()?"Stop and press E to exit; follow entrance on foot":"Follow entrance marker; walk through the open doorway";int y=GetScreenHeight()-220;int w=std::max(MeasureText(label.c_str(),15),MeasureText(instruction,13))+16;int x=std::max(8,(GetScreenWidth()-w)/2);DrawRectangle(x,y,w,43,{12,24,36,230});DrawText(label.c_str(),x+8,y+5,15,GOLD);DrawText(instruction,x+8,y+24,13,RAYWHITE);}}

 if(global && cinematic<0 && IsKeyDown(KEY_LEFT_CONTROL) && IsKeyDown(KEY_G)) drawPlanetaryGlobe(p.x,p.z);
 if(IsKeyDown(KEY_F6)){DrawRectangle(8,8,340,86,Color{20,25,32,220});DrawText(TextFormat("FPS: %d | Frame: %.2f ms",GetFPS(),GetFrameTime()*1000),16,20,16,RAYWHITE);DrawText(TextFormat("F10 Graphics: %s",renderQuality().name),16,42,16,RAYWHITE);DrawText(TextFormat("Frustum rejected: %u / %u",culled,considered),16,64,16,RAYWHITE);}
}
}
