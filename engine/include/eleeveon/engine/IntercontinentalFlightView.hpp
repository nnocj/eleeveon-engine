#pragma once
#include "eleeveon/engine/MobilePresentation.hpp"
#include "IntercontinentalDeparture.hpp"
#include "FlightSafety.hpp"
#include "IntercontinentalRamp.hpp"
#include "PassengerFlightPacing.hpp"
#include "AirlineOperationsView.hpp"
#include "GlobalGPSView.hpp"
#include "IntercontinentalScene.hpp"
#include "raylib.h"
namespace eleeveon::engine::planet::aviation_global {
// Isolated previews do not change the calendar; connected journeys credit actual elapsed flight time.
struct Preview {
 double worldEpoch=0; JourneyClock journeyClock;
 bool active=false,typing=false,connected=false,connectedPlanning=false,passengerBooking=false,flightSelected=false,gamePace=false,bookingFromGround=false;ConnectedDispatch dispatch;RampService service;AirlineOperationsView operations;Class gateType=Class::Passenger;int goArounds=0;const char* safetyNotice="";int from=0,to=1,type=0,rate=1;std::string coordinates;Geo custom{};bool customValid=false;Flight flight;RunwayArrival arrival;RunwayDeparture departure;mutable chart::GPSView map;FlightScene scene;
 static constexpr std::array<int,4> rates{{1,30,120,240}};
 Class selected()const{return static_cast<Class>(type);}
 Plan current()const{if(to<0&&!customValid)return {};return plan(from,to,selected(),custom);}
 void open(){passengerBooking=flightSelected=gamePace=bookingFromGround=false;operations.close();service={};connected=false;connectedPlanning=false;scene.reset();from=0;to=1;type=0;goArounds=0;safetyNotice="";active=true;typing=false;flight={};arrival={};departure={};rate=1;map.catalogue.reset();map.catalogue.addInfrastructure();}
 void openConnected(){open();connected=true;connectedPlanning=true;from=0;to=gateType==Class::PrivateJet?2:1;type=int(gateType);}
 void openPassenger(int origin,bool reuse=false){if(!reuse)open();active=true;connected=true;connectedPlanning=true;passengerBooking=true;flightSelected=false;gamePace=true;bookingFromGround=true;from=origin;to=nextAirport(origin,origin);type=int(Class::Passenger);gateType=Class::Passenger;safetyNotice="";}
 void close(){passengerBooking=flightSelected=gamePace=bookingFromGround=false;operations.close();service={};connected=false;connectedPlanning=false;scene.reset();active=false;typing=false;flight={};arrival={};departure={};map.close();}
 void recenter(double span){span=std::clamp(span,750.,map.chart.maximum());if(std::abs(map.chart.span-span)>1||global::distance(map.chart.center,flight.location)>span*.08){map.chart.center=flight.location;map.chart.span=span;map.dirty=true;}}
 void input(float dt){
  if(operations.active){operations.input(dt);return;}
  if(!connected&&flight.state==State::Idle&&!typing&&IsKeyPressed(KEY_FIVE)){operations.open();return;}
  Flight old=flight; if(flight.state!=State::Idle&&!typing&&IsKeyPressed(KEY_F7))scene.view=(scene.view+1)%4;
  const bool creditTime=connected&&!connectedPlanning&&flight.state!=State::Idle;
  updateFlight(dt); if(creditTime&&connected)journeyClock.credit(old.elapsed,flight.elapsed); if(flight.state==State::Idle){if(old.state!=State::Idle)scene.reset();}else scene.observe(old,flight,departure,arrival);
 }
 double pace()const{if(!gamePace)return rates[rate];if(flight.state==State::Departure)return PassengerPacing::departure(departure);if(flight.state==State::ArrivalHold)return PassengerPacing::arrival(arrival);if(flight.state==State::Cruise&&flight.automatic&&flight.aero.engineEnabled)return PassengerPacing::cruise(flight.route);return 1.;}
 void updateFlight(float dt){
  if(typing){if(IsKeyPressed(KEY_ESCAPE)){typing=false;return;}int k=GetCharPressed();while(k){if(k>=32&&k<=126&&coordinates.size()<60)coordinates+=char(k);k=GetCharPressed();}if(IsKeyPressed(KEY_BACKSPACE)&&!coordinates.empty())coordinates.pop_back();if(IsKeyPressed(KEY_ENTER)){customValid=chart::parseCoordinates(coordinates,custom);typing=false;}return;}
  if(connected&&service.active()){if(IsKeyPressed(KEY_R)||IsKeyPressed(KEY_ESCAPE))service.cancel();else service.step(flight,arrival,dispatch,std::clamp(double(dt),0.,.25)*30.);safetyNotice=service.label();return;}
  if(connected&&IsKeyPressed(KEY_ESCAPE)){if(connectedPlanning){if(passengerBooking&&flightSelected){flightSelected=false;return;}connectedPlanning=false;if(bookingFromGround||flight.state==State::Idle){active=false;if(flight.state==State::Idle)connected=false;}if(bookingFromGround)passengerBooking=false;bookingFromGround=false;}return;}
  if(connected&&arrival.phase==RunwayArrival::Phase::Parked&&IsKeyPressed(KEY_N)){from=flight.route.to;to=nextAirport(from,from);connectedPlanning=true;flightSelected=false;bookingFromGround=false;return;}
  if(IsKeyPressed(KEY_ESCAPE)){if(flight.state!=State::Idle){flight={};arrival={};departure={};map.close();}else close();return;}
  if(flight.state==State::Idle||connectedPlanning){
   if(!connected&&IsKeyPressed(KEY_ONE)){departure={};from=(from+1)%airportCount;if(from==to)to=nextAirport(from,to);}
   if(passengerBooking&&!flightSelected){for(int i=0;i<airportCount;++i)if(i!=from&&IsKeyPressed(KEY_ONE+i))to=i;}else if(!passengerBooking&&IsKeyPressed(KEY_TWO)){if(connected){to=nextAirport(from,to);}else{departure={};to=(to+2)%(airportCount+1)-1;if(to==from)to=(to+2)%(airportCount+1)-1;}}
   if(!connected&&IsKeyPressed(KEY_THREE)){departure={};type=(type+1)%4;}
   if(!connected&&IsKeyPressed(KEY_FOUR)){departure={};to=-1;typing=true;coordinates.clear();customValid=false;if(type<2)type=2;return;}
   if(connected&&connectedPlanning&&IsKeyPressed(KEY_R)){if(service.start(flight,arrival,current()))safetyNotice="Ramp service started; R cancels";else safetyNotice="Service requires parked aircraft and feasible onward route";return;}
   if(IsKeyPressed(KEY_ENTER)){auto p=current();if(passengerBooking&&!flightSelected){if(p.valid&&RunwayDeparture::dispatchFuel(p)<=profile(p.type).capacity)flightSelected=true;else safetyNotice="Flight unavailable: range or runway clearance";return;}if(connected?dispatch.begin(flight,departure,p,flight.state!=State::Idle):departure.begin(flight,p)){flight.regionalWeather=true;flight.weatherEpoch=worldEpoch+(connected?journeyClock.seconds:0.);arrival={};service={};connectedPlanning=false;bookingFromGround=false;goArounds=0;safetyNotice="";rate=1;if(passengerBooking){scene.view=2;gamePace=true;}map.open(flight.location);map.chart.span=5000.;map.target.set(p.destination,p.to<0?"Private waypoint":airports()[p.to].code);}else if(connected)safetyNotice="Dispatch rejected: route, fuel supply or stand clearance";}
   return;
  }
  if(flight.state==State::Departure){if(departure.active()){if(IsKeyPressed(KEY_T)){if(gamePace){gamePace=false;rate=0;}else if(passengerBooking&&rate==3){gamePace=true;}else rate=(rate+1)%int(rates.size());}if(gamePace)PassengerPacing::depart(flight,departure,dt);else departure.step(flight,std::clamp(double(dt),0.,.25)*pace());if(flight.state==State::Cruise){map.chart.center=global::interpolate(flight.location,flight.route.destination,.5);map.chart.span=std::clamp(flight.remaining()*.65,5000.,map.chart.maximum());map.dirty=true;rate=2;}else recenter(departure.phase==RunwayDeparture::Phase::Climb?150000.:5000.);}return;}
  if(flight.state==State::ArrivalHold){
   if(IsKeyPressed(KEY_B)){if(requestGoAround(flight,arrival)){++goArounds;gamePace=false;rate=0;safetyNotice="Go-around: climbing before new approach";return;}safetyNotice="Go-around unavailable at current energy or altitude";}
   if((arrival.phase==RunwayArrival::Phase::Idle||arrival.phase==RunwayArrival::Phase::Rejected)&&(IsKeyPressed(KEY_ENTER)||(passengerBooking&&arrival.phase==RunwayArrival::Phase::Idle&&flight.automatic))){if(arrival.begin(flight))flight.automatic=true;rate=1;recenter(350000.);}
   if(arrival.active()){if(IsKeyPressed(KEY_T)){if(gamePace){gamePace=false;rate=0;}else if(passengerBooking&&rate==3){gamePace=true;}else rate=(rate+1)%int(rates.size());}auto priorPhase=arrival.phase;if(gamePace)PassengerPacing::arrive(flight,arrival,dt);else arrival.step(flight,std::clamp(double(dt),0.,.25)*pace());if(arrival.phase==RunwayArrival::Phase::Rejected&&(priorPhase==RunwayArrival::Phase::Final||priorPhase==RunwayArrival::Phase::Reposition)&&goArounds==0&&requestGoAround(flight,arrival)){++goArounds;gamePace=false;rate=0;safetyNotice="Automatic go-around: approach rejected";return;}recenter(arrival.phase==RunwayArrival::Phase::Taxi||arrival.phase==RunwayArrival::Phase::Rollout||arrival.phase==RunwayArrival::Phase::Parked?5000.:350000.);}
   return;
  }
  if(!flight.airborne())return;
  if(IsKeyPressed(KEY_V)){if(requestDiversion(flight,arrival)){gamePace=false;rate=0;map.target.set(flight.route.destination,airports()[flight.route.to].code);safetyNotice="Diversion selected - landing clearance not guaranteed";}else safetyNotice="No suitable airport within screened range";}
  if(IsKeyPressed(KEY_X)){flight.setEngine(!flight.aero.engineEnabled);gamePace=false;rate=0;}
  if(IsKeyPressed(KEY_P)){flight.automatic=false;flight.setDirectPitch(!flight.aero.directPitch);gamePace=false;rate=0;}
  if(IsKeyPressed(KEY_J))flight.setFlaps(flight.aero.flap-.25);
  if(IsKeyPressed(KEY_K))flight.setFlaps(flight.aero.flap+.25);
  if(IsKeyPressed(KEY_A)){flight.automatic=!flight.automatic;if(!flight.automatic){gamePace=false;rate=0;}}
  if(IsKeyPressed(KEY_T)&&flight.automatic&&flight.aero.engineEnabled){if(gamePace){gamePace=false;rate=0;}else if(passengerBooking&&rate==3)gamePace=true;else rate=(rate+1)%int(rates.size());}
  Controls c{double(IsKeyDown(KEY_RIGHT))-double(IsKeyDown(KEY_LEFT)),double(IsKeyDown(KEY_UP))-double(IsKeyDown(KEY_DOWN)),double(IsKeyDown(KEY_W))-double(IsKeyDown(KEY_S))};
  flight.step(std::clamp(double(dt),0.,.25)*pace(),c);
  if(!flight.aero.engineEnabled){gamePace=false;rate=0;}
  if(flight.state==State::ForcedContact&&assessEmergencyRunway(flight,arrival)){gamePace=false;rate=0;safetyNotice="Emergency runway contact accepted - braking without thrust";}
 }
 void draw(double epoch)const{
  if(operations.active){operations.draw();return;}
  ClearBackground({12,24,36,255});int w=GetScreenWidth(),h=GetScreenHeight();
  if(flight.state!=State::Idle&&scene.view!=3)scene.draw(flight,departure,arrival,epoch);
  DrawRectangle(0,0,w,62,{12,24,36,235});DrawText(connected?"ZEVOTU | CONNECTED AIRPORT JOURNEY":"ZEVOTU | INTERCONTINENTAL FLIGHT PREVIEW",16,12,20,RAYWHITE);
  auto a=airports();if(passengerBooking&&connectedPlanning){
   auto p=current();DrawText(TextFormat("Departures from %s",a[from].name),18,72,19,SKYBLUE);
   int y=105;for(int i=0;i<airportCount;++i)if(i!=from){auto route=plan(from,i,Class::Passenger);bool valid=route.valid&&RunwayDeparture::dispatchFuel(route)<=profile(route.type).capacity;Rectangle r{18.f,float(y-3),float(std::max(1,w-36)),28};if(i==to)DrawRectangleRec(r,{45,75,88,255});DrawText(TextFormat("%d  %s | ZV-%d | %.0f km%s",i+1,a[i].name,passengerFlightNumber(from,i),route.distance/1000,valid?"":" | unavailable"),24,y,16,i==to?GOLD:valid?RAYWHITE:ORANGE);y+=32;}
   DrawText(TextFormat("Flight ZV-%d | Long-range passenger | %.1f game hours cruise (~%.0f sec play time)",passengerFlightNumber(from,to),p.cruiseSeconds/3600,PassengerPacing::estimatedCruiseRealSeconds(p)),18,y+10,16,SKYBLUE);
   DrawText(flightSelected?"Flight selected. Enter: board and start flight":"Choose destination 1-6, then Enter: select flight",18,y+36,17,GOLD);
   DrawText(eleeveon::mobile::hint("Automatic taxi, takeoff, cruise, approach and parking | F7: views | T: pace","Automatic taxi, takeoff, cruise, approach and parking | Camera | Travel pace"),18,y+64,14,RAYWHITE);
   if(*safetyNotice)DrawText(safetyNotice,18,y+87,14,ORANGE);DrawText(eleeveon::mobile::hint("Esc: back / cancel","Back: cancel"),18,h-24,14,LIGHTGRAY);return;
  }if(flight.state==State::Idle||connectedPlanning){auto p=current();auto spec=profile(selected());int y=45;
   DrawText(TextFormat(connected?"Origin (locked): %s":"1  Origin: %s",a[from].code),18,y,17,SKYBLUE);y+=26;
   DrawText(TextFormat("2  Destination: %s",to<0?"Private coordinates":a[to].code),18,y,17,SKYBLUE);y+=26;
   DrawText(TextFormat(connected?"Aircraft (locked): %s":"3  Aircraft profile: %s",spec.name),18,y,17,SKYBLUE);y+=26;
   DrawText(connected?TextFormat("Airport depot: %.0f kg available",dispatch.depot[from]):"4  Enter private waypoint (latitude, longitude)",18,y,15,RAYWHITE);y+=25;
   if(typing||to<0){DrawText(TextFormat("Coordinates: %s%s",coordinates.c_str(),typing?"_":""),18,y,15,customValid?LIME:RAYWHITE);y+=23;}
   if(to>=0&&type<2){for(auto s:services)if(s.from==from&&s.to==to&&s.type==selected()){double next=nextDeparture(s,epoch);int minutes=int(std::fmod(next,86400.)/60);DrawText(TextFormat("Planned daily departure: %02d:%02d | in %.1f h",minutes/60,minutes%60,(next-epoch)/3600),18,y,15,RAYWHITE);y+=23;break;}}
   DrawText(TextFormat("Distance %.0f km | Cruise %.2f h",p.distance/1000,p.cruiseSeconds/3600),18,y,16,RAYWHITE);y+=24;
   DrawText(TextFormat("Dispatch fuel %.0f / %.0f kg (departure + reserve)",RunwayDeparture::dispatchFuel(p),spec.capacity),18,y,16,p.valid&&RunwayDeparture::dispatchFuel(p)<=spec.capacity?LIME:ORANGE);y+=24;
   if(connected&&flight.state!=State::Idle){DrawText(TextFormat(eleeveon::mobile::hint("R: ramp service | %s | Fuel %.0f / %.0f kg | Added %.0f kg","Ramp service | %s | Fuel %.0f / %.0f kg | Added %.0f kg"),service.label(),flight.fuel,service.phase==RampService::Phase::Idle?RunwayDeparture::dispatchFuel(p):service.target,service.delivered),18,y,15,service.active()?GOLD:SKYBLUE);y+=22;}
   DrawText(connected&&*safetyNotice?safetyNotice:departure.phase==RunwayDeparture::Phase::Rejected?departure.reason:p.reason,18,y,15,p.valid&&departure.phase!=RunwayDeparture::Phase::Rejected?SKYBLUE:ORANGE);y+=22;
   DrawText("AVR uses the proposed shared aerospace runway.",18,y,14,LIGHTGRAY);y+=20;
   DrawText(connected?(service.active()?eleeveon::mobile::hint("Service running at 30x | R or Esc: cancel","Service running at 30x | R or Back: cancel"):eleeveon::mobile::hint("Enter: dispatch with depot fuel | Esc: cancel planning","Enter: dispatch with depot fuel | Back: cancel planning")):"Enter: apron departure | 5: airline operations | Esc: return",18,std::min(y,h-44),15,RAYWHITE);
   DrawText(connected?"Connected journey | Origin and aircraft locked":"Isolated preview - taxi, take-off, cruise and arrival",18,h-22,14,GOLD);return;
  }
  if(eleeveon::mobile::compactHud()){
   if(scene.view==3)map.draw({12,62,float(std::max(1,w-24)),float(std::max(1,h-130))},flight.location,flight.weatherEpoch+flight.elapsed,false,flight.heading);
   int fs=std::clamp(h/34,12,16),cw=std::min(250,std::max(160,w/3)),ch=4*(fs+3)+10;
   DrawRectangleRounded({8,64,float(cw),float(ch)},.12f,4,{12,24,36,230});
   BeginScissorMode(12,64,cw-8,ch);
   DrawText(TextFormat("%s | %dx",label(flight.state),int(pace())),14,69,fs,SKYBLUE);
   DrawText(TextFormat("ALT %.0f m | %.0f km/h",flight.location.alt,flight.speed*3.6),14,69+fs+3,fs,RAYWHITE);
   DrawText(TextFormat("Fuel %.0f kg | %.0f km left",flight.fuel,flight.remaining()/1000),14,69+2*(fs+3),fs,RAYWHITE);
   DrawText(flight.aero.stall?"STALL - lower nose":flight.aero.overspeed?"OVERSPEED":*safetyNotice?safetyNotice:flight.automatic?"Automatic flight":"Manual flight",14,69+3*(fs+3),fs,GOLD);
   EndScissorMode();return;
  }
  DrawText(TextFormat("%s | %s | %dx simulated time",flight.state==State::Departure?departure.label():(flight.state==State::ArrivalHold&&arrival.phase!=RunwayArrival::Phase::Idle)?arrival.label():(flight.state==State::ArrivalHold?"Arrival hold - request approach":label(flight.state)),flight.automatic?"AUTO":flight.aero.directPitch?"DIRECT PITCH":"ASSISTED MANUAL",int(pace())),16,38,16,flight.state==State::Cruise?SKYBLUE:GOLD);
  Rectangle r{12,62,float(std::max(1,w-24)),float(std::max(1,h-166))};if(scene.view==3)map.draw(r,flight.location,flight.weatherEpoch+flight.elapsed,false,flight.heading);
  DrawRectangle(0,h-113,w,113,{12,24,36,235});
  DrawText(TextFormat("Air %.0f km/h | Ground %.0f km/h | Alt %.0f m | Fuel %.0f kg",flight.speed*3.6,(flight.airborne()?flight.groundSpeed:flight.speed)*3.6,flight.location.alt,flight.fuel),16,h-94,15,RAYWHITE);
  const double journeyEpoch=flight.weatherEpoch+flight.elapsed;const int journeyMinute=int(std::fmod(journeyEpoch/60.,1440.));
  DrawText(TextFormat("Remaining %.1f km | Game elapsed %.1f h | Day %d %02d:%02d",flight.remaining()/1000,flight.elapsed/3600,int(journeyEpoch/86400.)+1,journeyMinute/60,journeyMinute%60),16,h-72,15,RAYWHITE);if(flight.airborne()&&flight.aero.ready&&(flight.aero.stall||flight.aero.overspeed))DrawText(flight.aero.stall?"STALL - level wings, lower nose, add power":"OVERSPEED",16,70,20,ORANGE);
  if(*safetyNotice)DrawText(safetyNotice,16,94,15,GOLD);
  if(flight.state==State::ForcedContact)DrawText(TextFormat("Contact speed %.1f m/s | sink %.1f m/s - outcome unverified",flight.contactSpeed,flight.contactSink),16,h-49,14,ORANGE);
  if(flight.airborne()){DrawText(TextFormat("Engine %s | Flaps %.0f%% | %s",flight.aero.engineEnabled?"ON":"OFF",flight.aero.flap*100,flight.aero.engineEnabled?"J/K flaps (speed limited)":TextFormat("Ideal local glide range %.1f km",flight.glideRange()/1000)),16,h-52,14,flight.aero.engineEnabled?SKYBLUE:ORANGE);DrawText("A auto/manual | P pitch | X engine | V divert | Arrows | W/S | F7",16,h-32,13,SKYBLUE);}else DrawText("F7 views | T time rate",16,h-46,14,SKYBLUE);
  if(connected&&(flight.state==State::TerrainConflict||flight.state==State::ForcedContact||arrival.phase==RunwayArrival::Phase::EmergencyStopped||departure.phase==RunwayDeparture::Phase::Rejected||arrival.phase==RunwayArrival::Phase::Rejected))DrawText("Ctrl+Esc: abandon failed journey and restore Averon checkpoint",16,h-23,14,ORANGE);else if(!flight.airborne())DrawText(flight.state==State::ForcedContact?"Emergency contact - Esc: end preview":arrival.phase==RunwayArrival::Phase::EmergencyStopped?"Emergency stop - rescue clearance required | Esc: end preview":flight.state==State::ArrivalHold?(arrival.phase==RunwayArrival::Phase::Idle?"Enter: request terrain-checked automatic approach | Esc: return":arrival.phase==RunwayArrival::Phase::Parked?(connected?"E: disembark | N: plan next leg":flight.route.to>0?"E: exit to airport survey | Esc: return to planner":"Parked at shared-use candidate | AVR exit not integrated"):"Automatic arrival | B: go-around | T: time rate | Esc: return"):"Esc: return to planner | Enter at arrival hold to request approach",16,h-23,14,GOLD);
 }
};
}
