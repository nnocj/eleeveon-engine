#pragma once
#include "eleeveon/engine/OrbitalFuelTender.hpp"
#include "eleeveon/engine/LunarMissionService.hpp"
#include "eleeveon/engine/SurfaceExploration.hpp"
#include "eleeveon/engine/AtmosphericProbe.hpp"
#include "eleeveon/ui/UI.hpp"
#include <set>
#include <map>
namespace eleeveon::worlds::native {
namespace sp=engine::space;
struct SpaceControls {bool launch=false,manual=false,vehicle=false,pace=false,recover=false,stage=false,station=false,dock=false,satellite=false,destination=false,transfer=false,map=false,reset=false;double power=0,pitch=0,yaw=0;bool refuel=false,land=false,ascend=false,surface=false,suit=false,jump=false,probe=false;};
class SpaceSession {
 std::array<double,sp::bodyCount> surfaceStocks_=[] {std::array<double,sp::bodyCount> a{};a.fill(200000.);return a;}();bool practice_=false;sp::OrbitalFuelTender tender_;sp::DestinationDescent descent_;sp::DestinationAscent ascent_;sp::SurfaceExploration surface_;sp::Astronaut suit_;double surfaceHeading_=0;
 sp::AtmosphericProbe probe_;bool probeView_=false;
 sp::Flight flight_;sp::Transfer transfer_;sp::TransferExecution execution_;int target_=sp::moonBody,warp_=1;bool map_=false;double epoch_=0;std::string notice_;double remainder_=0;
public:
 SpaceSession(){select(0);}
 bool deployProbe();const auto& probe()const{return probe_;}bool probeView()const{return probeView_;}
 bool requestFuel();bool landMoon();bool ascendMoon();bool toggleSurface();
 bool practiceOrbit(int body,int vehicle=0);bool practice()const{return practice_;} double surfaceStock(int b)const{return !sp::validBody(b)?0:b==sp::moonBody?tender_.industry.surfaceStock:surfaceStocks_[b];}
 bool lunarSurface()const{return descent_.landed&&!ascent_.active()&&ascent_.phase!=sp::DestinationAscent::Failed;}
 bool lunarMission()const{return descent_.active||descent_.landed||descent_.failed||ascent_.active()||ascent_.phase==sp::DestinationAscent::Failed;}
 const auto& tender()const{return tender_;}const auto& descent()const{return descent_;}const auto& ascent()const{return ascent_;}const auto& surface()const{return surface_;}const auto& suit()const{return suit_;}double surfaceHeading()const{return surfaceHeading_;}
 bool select(int vehicle);bool launch(bool automatic=true);bool recover();bool beginTransfer();void step(double dt,SpaceControls={});
 const auto& flight()const{return flight_;}const auto& transfer()const{return transfer_;}const auto& execution()const{return execution_;}
 int target()const{return target_;}int warp()const{return warp_;}bool map()const{return map_;}double epoch()const{return epoch_;}const auto& notice()const{return notice_;}
 bool canLeave()const{return !lunarMission()&&!transfer_.active&&!transfer_.arrived&&(!flight_.launched||flight_.landed||flight_.failed);}
 double rate()const;
 std::string checkpoint()const;
 bool restoreCheckpoint(const std::string& bytes);
};
struct SpaceButton {std::string key,label;ui::Rect rect;};
std::vector<SpaceButton> spaceButtons(int w,int h);
class SpaceInput {std::set<std::string> keys_;std::map<unsigned,std::string> contacts_;public:SpaceControls poll(int w,int h,const std::vector<platform::WindowEvent>&);};
void drawSpace(const SpaceSession&,graphics::DrawList&,int w,int h);
graphics::Color spaceSky(const SpaceSession&);
}
