#include "eleeveon/worlds/NativeSpace.hpp"
#include <sstream>
#include <iomanip>
#include <locale>
#include <cstdint>
#include <type_traits>
namespace eleeveon::worlds::native {
namespace planet=engine::planet;
namespace {
// Stable field order and decimal round-trip precision. No pointers, padding or native byte order.
struct Writer {std::ostream& out;template<class T>void operator()(T& v){if constexpr(std::is_enum_v<T>)out<<static_cast<int>(v)<<' ';else out<<v<<' ';}};
struct Reader {std::istream& in;template<class T>void operator()(T& v){if constexpr(std::is_enum_v<T>){int x=0;in>>x;if(x<0||x>16)in.setstate(std::ios::failbit);else v=static_cast<T>(x);}else {in>>v;if constexpr(std::is_floating_point_v<T>)if(!std::isfinite(v)||std::abs(v)>1e25)in.setstate(std::ios::failbit);}}};
template<class A,class T>void field(A& a,T& v){a(v);}
template<class A,class T,std::size_t N>void field(A& a,std::array<T,N>& v);
template<class A>void field(A& a,planet::Vec& v);
template<class A>void field(A& a,sp::StageRecovery& v);
template<class A>void field(A& a,sp::OrbitalObject& v);
template<class A>void field(A& a,sp::DeorbitPlan& v);
template<class A>void field(A& a,sp::Flight& v);
template<class A>void field(A& a,sp::Transfer& v);
template<class A>void field(A& a,sp::RoundTripBudget& v);
template<class A>void field(A& a,sp::DestinationOrbit& v);
template<class A>void field(A& a,sp::TransferPlan& v);
template<class A>void field(A& a,sp::MissionTrajectory& v);
template<class A>void field(A& a,sp::TransferExecution& v);
template<class A>void field(A& a,sp::RobotFuelSite& v);
template<class A>void field(A& a,sp::RobotFuelIndustry& v);
template<class A>void field(A& a,sp::OrbitalFuelTender& v);
template<class A>void field(A& a,sp::DestinationDescent& v);
template<class A>void field(A& a,sp::DestinationAscent& v);
template<class A>void field(A& a,sp::SurfaceExploration& v);
template<class A>void field(A& a,sp::Astronaut& v);
template<class A,class T,std::size_t N>void field(A& a,std::array<T,N>& v){for(auto& item:v)field(a,item);}
template<class A>void field(A& a,planet::Vec& v){field(a,v.x);field(a,v.y);field(a,v.z);}
template<class A>void field(A& a,sp::StageRecovery& v){field(a,v.state);field(a,v.p);field(a,v.v);field(a,v.fuel);field(a,v.capacity);field(a,v.dry);field(a,v.flow);field(a,v.exhaust);field(a,v.consumption);field(a,v.tower);field(a,v.site);field(a,v.elapsed);field(a,v.arms);field(a,v.boostbackDone);field(a,v.entryDone);}
template<class A>void field(A& a,sp::OrbitalObject& v){field(a,v.p);field(a,v.v);field(a,v.active);}
template<class A>void field(A& a,sp::DeorbitPlan& v){field(a,v.valid);field(a,v.wait);field(a,v.burn);field(a,v.fuel);field(a,v.entryTime);field(a,v.miss);field(a,v.entry);}
template<class A>void field(A& a,sp::Flight& v){field(a,v.vehicle);field(a,v.p);field(a,v.v);field(a,v.fuel);field(a,v.dry);field(a,v.time);field(a,v.throttle);field(a,v.pitch);field(a,v.yaw);field(a,v.launched);field(a,v.failed);field(a,v.stage);field(a,v.separated);field(a,v.automatic);field(a,v.orbit);field(a,v.booster);field(a,v.carriedUpperFuel);field(a,v.reuseCount);field(a,v.station);field(a,v.satellite);field(a,v.discardedStage);field(a,v.separationTime);field(a,v.separationPitch);field(a,v.rendezvous);field(a,v.docked);field(a,v.rcs);field(a,v.assistedRecovery);field(a,v.drogue);field(a,v.drogueAge);field(a,v.returning);field(a,v.chute);field(a,v.landed);field(a,v.chuteAge);field(a,v.touchdownSpeed);field(a,v.heat);field(a,v.peakHeat);field(a,v.shield);field(a,v.crewArms);field(a,v.crewCaptured);field(a,v.landingThrust);field(a,v.terminalEntry);field(a,v.landingBurnFuel);field(a,v.landingBurnSeconds);field(a,v.landingBurnPeakSink);field(a,v.capsuleEntryArea);field(a,v.deorbit);field(a,v.planningCoast);field(a,v.burnAt);field(a,v.runwayDirection);field(a,v.gearDeployed);field(a,v.groundHeading);field(a,v.shuttleTaxi);field(a,v.taxiLeg);field(a,v.shuttleRollout);field(a,v.rolloutDistance);field(a,v.runwayLaunch);field(a,v.launchRollSpeed);field(a,v.launchRollZ);field(a,v.launchClimbTime);}
template<class A>void field(A& a,sp::Transfer& v){field(a,v.active);field(a,v.arrived);field(a,v.destination);field(a,v.elapsed);field(a,v.duration);field(a,v.deltaV);field(a,v.startRadius);field(a,v.endRadius);field(a,v.mu);field(a,v.origin);}
template<class A>void field(A& a,sp::RoundTripBudget& v){field(a,v.outbound);field(a,v.inbound);field(a,v.recovery);field(a,v.reserve);field(a,v.fuelRequired);field(a,v.valid);field(a,v.affordable);}
template<class A>void field(A& a,sp::DestinationOrbit& v){field(a,v.body);field(a,v.p);field(a,v.v);field(a,v.epoch);field(a,v.valid);}
template<class A>void field(A& a,sp::TransferPlan& v){field(a,v.departure);field(a,v.arrival);field(a,v.wait);field(a,v.fuelRequired);field(a,v.availableDeltaV);field(a,v.exhaust);field(a,v.valid);field(a,v.affordable);}
template<class A>void field(A& a,sp::MissionTrajectory& v){field(a,v.origin);field(a,v.destination);field(a,v.centre);field(a,v.epoch);field(a,v.elapsed);field(a,v.longitude);field(a,v.position);field(a,v.velocity);}
template<class A>void field(A& a,sp::TransferExecution& v){field(a,v.roundTrip);field(a,v.phase);field(a,v.parking);field(a,v.plan);field(a,v.trajectory);field(a,v.waiting);field(a,v.clock);field(a,v.homeward);field(a,v.origin);field(a,v.departed);field(a,v.captured);field(a,v.rejected);}
template<class A>void field(A& a,sp::RobotFuelSite& v){field(a,v.reserve);field(a,v.raw);field(a,v.refined);field(a,v.cargo);field(a,v.waste);field(a,v.mined);field(a,v.produced);field(a,v.delivered);field(a,v.surfaceDelivered);field(a,v.robots);field(a,v.satellite);}
template<class A>void field(A& a,sp::RobotFuelIndustry& v){field(a,v.sites);field(a,v.surfaceStock);field(a,v.partialDay);field(a,v.elapsedDays);}
template<class A>void field(A& a,sp::OrbitalFuelTender& v){field(a,v.phase);field(a,v.body);field(a,v.range);field(a,v.rate);field(a,v.delivered);field(a,v.stock);field(a,v.industry);}
template<class A>void field(A& a,sp::DestinationDescent& v){field(a,v.body);field(a,v.altitude);field(a,v.speed);field(a,v.fuel);field(a,v.appliedThrottle);field(a,v.horizontal);field(a,v.dry);field(a,v.exhaust);field(a,v.flow);field(a,v.active);field(a,v.landed);field(a,v.failed);field(a,v.orbital);field(a,v.p);field(a,v.v);field(a,v.tilt);field(a,v.ascentReserve);field(a,v.returnReserve);field(a,v.dragArea);}
template<class A>void field(A& a,sp::DestinationAscent& v){field(a,v.phase);field(a,v.body);field(a,v.p);field(a,v.v);field(a,v.fuel);field(a,v.dry);field(a,v.exhaust);field(a,v.flow);field(a,v.elapsed);field(a,v.throttle);field(a,v.tilt);field(a,v.initialFuel);field(a,v.dragArea);}
template<class A>void field(A& a,sp::SurfaceExploration& v){field(a,v.body);field(a,v.x);field(a,v.z);field(a,v.y);field(a,v.vy);field(a,v.active);field(a,v.grounded);field(a,v.originLon);}
template<class A>void field(A& a,sp::Astronaut& v){field(a,v.selected);field(a,v.outside);field(a,v.oxygen);field(a,v.battery);field(a,v.propellant);field(a,v.x);field(a,v.y);field(a,v.vx);field(a,v.vy);field(a,v.z);field(a,v.vz);field(a,v.emergency);}
std::uint64_t checksum(const std::string& s){std::uint64_t h=14695981039346656037ull;for(unsigned char c:s){h^=c;h*=1099511628211ull;}return h;}
bool bounds(double x,double low,double high){return x>=low&&x<=high;}
bool optionalBody(int b){return b==-1||sp::validBody(b);}
bool validVec(planet::Vec v){return planet::norm(v)<1e18;}
}
std::string SpaceSession::checkpoint()const{
 auto c=*this;std::ostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(17);Writer a{out};
field(a,c.surfaceStocks_); field(a,c.practice_); field(a,c.tender_); field(a,c.descent_); field(a,c.ascent_); field(a,c.surface_); field(a,c.suit_); field(a,c.surfaceHeading_); field(a,c.flight_); field(a,c.transfer_); field(a,c.execution_); field(a,c.target_); field(a,c.warp_); field(a,c.map_); field(a,c.epoch_); field(a,c.remainder_);
 field(a,c.probe_.phase);field(a,c.probe_.body);field(a,c.probe_.p);field(a,c.probe_.v);field(a,c.probe_.elapsed);field(a,c.probe_.peakPressure);field(a,c.probe_.peakDynamicPressure);field(a,c.probe_.parachute);field(a,c.probeView_);
 auto payload=out.str();return "ELEEVEON_SPACE 2 "+std::to_string(checksum(payload))+"\n"+payload;
}
bool SpaceSession::restoreCheckpoint(const std::string& bytes){
 if(bytes.size()>65536)return false;auto nl=bytes.find('\n');if(nl==std::string::npos)return false;std::istringstream header(bytes.substr(0,nl));header.imbue(std::locale::classic());std::string magic;int version=0;std::uint64_t hash=0;if(!(header>>magic>>version>>hash)||magic!="ELEEVEON_SPACE"||(version!=1&&version!=2))return false;header>>std::ws;if(!header.eof())return false;auto payload=bytes.substr(nl+1);if(checksum(payload)!=hash)return false;
 SpaceSession c;std::istringstream in(payload);in.imbue(std::locale::classic());Reader a{in};
field(a,c.surfaceStocks_); field(a,c.practice_); field(a,c.tender_); field(a,c.descent_); field(a,c.ascent_); field(a,c.surface_); field(a,c.suit_); field(a,c.surfaceHeading_); field(a,c.flight_); field(a,c.transfer_); field(a,c.execution_); field(a,c.target_); field(a,c.warp_); field(a,c.map_); field(a,c.epoch_); field(a,c.remainder_);
 if(version==2){field(a,c.probe_.phase);field(a,c.probe_.body);field(a,c.probe_.p);field(a,c.probe_.v);field(a,c.probe_.elapsed);field(a,c.probe_.peakPressure);field(a,c.probe_.peakDynamicPressure);field(a,c.probe_.parachute);field(a,c.probeView_);}
 if(!in)return false;in>>std::ws;if(!in.eof())return false;
 auto& f=c.flight_;auto& t=c.transfer_;auto& e=c.execution_;auto& d=c.descent_;auto& u=c.ascent_;auto& s=c.surface_;auto& suit=c.suit_;auto& tender=c.tender_;
 if(!sp::validVehicle(f.vehicle)||f.stage<0||f.stage>1||!sp::validBody(c.target_)||c.target_==sp::homeBody||(c.warp_!=1&&c.warp_!=5&&c.warp_!=20)||c.epoch_<0||!bounds(c.remainder_,0,2)||!bounds(f.time,0,1e15)||!bounds(f.throttle,0,1)||!bounds(f.shield,0,1)||f.dry<=0||f.dry>1e8||!bounds(f.fuel,0,f.stageSpec(f.stage).propellant+1e-5)||f.separated!=(f.stage==1)||!validVec(f.p)||!validVec(f.v)||planet::norm(f.p)<f.planet.radius*.5||planet::norm(f.v)>1e7||!bounds(f.rcs,0,150)||(f.runwayDirection!=1&&f.runwayDirection!=-1)||f.taxiLeg<0||f.taxiLeg>3||f.runwayLaunch>sp::Flight::RunwayAirborne||f.booster.state>sp::StageRecovery::EntryBurn||f.booster.fuel<0||f.booster.fuel>f.booster.capacity+1e-5)return false;
 for(auto obj:{f.station,f.satellite,f.discardedStage})if(obj.active&&(!validVec(obj.p)||!validVec(obj.v)||planet::norm(obj.p)<1))return false;
 if(f.docked&&!f.station.active)return false;
 if(!sp::validBody(t.destination)||!sp::validBody(t.origin)||!sp::validBody(e.origin)||!optionalBody(e.parking.body)||!sp::validBody(e.trajectory.origin)||!sp::validBody(e.trajectory.destination)||!optionalBody(e.trajectory.centre)||e.phase>sp::TransferPhase::Failed||(t.active&&t.arrived)||t.elapsed<0||t.duration<0||t.elapsed>t.duration+1e-5||e.waiting<0)return false;
 if(t.active&&(!f.launched||f.stage!=1||!f.orbit||t.duration<=0||t.startRadius<=0||t.endRadius<=0||t.mu<=0||!e.plan.valid||e.plan.exhaust<=0))return false;
 if(e.parking.valid&&(!sp::validBody(e.parking.body)||planet::norm(e.parking.p)<1||!validVec(e.parking.p)||!validVec(e.parking.v)))return false;
 if(t.arrived&&(!e.captured||!e.parking.valid||e.parking.body!=t.destination))return false;
 if(!optionalBody(d.body)||!optionalBody(u.body)||!optionalBody(s.body)||u.phase>sp::DestinationAscent::Failed||suit.selected<0||suit.selected>=6||!bounds(suit.oxygen,0,sp::suits[suit.selected].oxygenSeconds)||!bounds(suit.battery,0,sp::suits[suit.selected].batterySeconds)||!bounds(suit.propellant,0,60)||!bounds(s.x,-120,120)||!bounds(s.z,-120,120))return false;
 if(c.lunarMission()&&(!t.arrived||!sp::validBody(d.body)||!sp::poweredSurfaceSupported(d.body)||d.body!=e.parking.body))return false;
 if((d.active||d.landed)&&(!d.orbital||d.dry<=0||d.exhaust<=0||d.flow<=0||d.fuel<0||planet::norm(d.p)<1||d.active==d.landed))return false;
 if(u.active()&&(!d.landed||u.body!=d.body||u.dry<=0||u.exhaust<=0||u.flow<=0||u.fuel<0||planet::norm(u.p)<1))return false;
 if(s.active&&(!c.lunarSurface()||s.body!=d.body||suit.outside))return false;
 if(tender.phase>sp::OrbitalFuelTender::Phase::Aborted||!optionalBody(tender.body)||!bounds(tender.range,0,80)||tender.delivered<0||tender.rate<0||(tender.active()&&(!sp::validBody(tender.body)||sp::OrbitalFuelTender::location(f,t,e)!=tender.body)))return false;
 for(double x:tender.stock)if(!bounds(x,0,sp::RobotFuelSite::depotCapacity+1e-5))return false;
 for(double x:c.surfaceStocks_)if(!bounds(x,0,sp::RobotFuelSite::surfaceCapacity+1e-5))return false;
 auto& industry=tender.industry;if(!bounds(industry.surfaceStock,0,sp::RobotFuelSite::surfaceCapacity+1e-5)||!bounds(industry.partialDay,0,1)||industry.elapsedDays<0)return false;
 for(auto& site:industry.sites)if(!bounds(site.reserve,0,40000000)||!bounds(site.raw,0,sp::RobotFuelSite::rawCapacity+1e-5)||!bounds(site.refined,0,sp::RobotFuelSite::refinedCapacity+1e-5)||!bounds(site.cargo,0,sp::RobotFuelSite::cargoCapacity+1e-5)||site.robots>40||site.waste<0||site.mined<0||site.produced<0||site.delivered<0||site.surfaceDelivered<0)return false;
 auto& q=c.probe_;
 if(q.phase>sp::AtmosphericProbe::Lost||q.elapsed<0||q.elapsed>200001||q.peakPressure<0||q.peakDynamicPressure<0)return false;
 if(q.phase==sp::AtmosphericProbe::Stowed){if(q.body!=-1||c.probeView_)return false;}else if(!sp::probeSupported(q.body)||!validVec(q.p)||!validVec(q.v)||planet::norm(q.p)<sp::celestial[q.body].radius*.95||planet::norm(q.v)>1e6)return false;
 if((q.active()||c.probeView_)&&(!t.arrived||!e.parking.valid||e.parking.body!=q.body||c.lunarMission()||tender.active()))return false;
 if(q.phase==sp::AtmosphericProbe::Touchdown&&!sp::celestial[q.body].solid)return false;
 if(q.phase==sp::AtmosphericProbe::SurveyLimit&&sp::celestial[q.body].solid)return false;
 // Status strings are presentation-only static pointers; rebuild rather than serializing addresses.
 c.notice_="Mission restored";f.returnStatus="Mission restored";u.status="Mission restored";*this=std::move(c);return true;
}
}
