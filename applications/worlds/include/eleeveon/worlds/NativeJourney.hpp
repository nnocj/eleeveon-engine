#pragma once
#include "eleeveon/worlds/NativeAveron.hpp"
#include "eleeveon/worlds/NativeTours.hpp"
#include "eleeveon/worlds/NativeFlight.hpp"
#include "eleeveon/worlds/NativeSpace.hpp"
#include "eleeveon/platform/Platform.hpp"
#include <optional>
namespace eleeveon::worlds::native {
// Native vertical slice. A single flight session survives boarding/disembarking.
class Journey {
 AveronSession local_; RegionalSession remote_; FlightSession flight_;
 SpaceSession space_;bool inSpace_=false;
 int region_=0;bool flying_=false,aircraftPlaced_=false;std::string notice_;
 bool placeBeside(const FlightSession&);
 int destination_=-1;
 int place_=-1;
 double epoch_=0;
public:
 bool selectAirport(int airport);
 bool selectPlace(int index);
 bool quickTour(int index);
 int placeCount()const{return int(local_.places().size()+tours().size());}
 std::string placeName(int index)const;
 std::optional<p::Geo> placeLocation(int index)const;
 int placeIndex()const{return place_;}
 std::string targetName()const;
 std::optional<p::Geo> targetLocation()const;
 int destination()const{return flying_?flight_.destination():destination_;}
 bool saveGround(const platform::Storage&,const std::string& slot);
 bool loadGround(const platform::Storage&,const std::string& slot);
 bool saveSession(const platform::Storage&,const std::string& slot);
 bool loadSession(const platform::Storage&,const std::string& slot);
 void message(std::string text){notice_=std::move(text);}
private:
 std::string groundCheckpoint()const;
 bool restoreGround(const std::string&);
public:
 bool start(const std::filesystem::path& atlas);
 bool quickAirport(int airport); // explicit preview convenience; never automatic on arrival
 bool board();bool disembark();
 bool quickSchool();
 bool quickSpaceCentre();bool canBoardSpace()const;bool boardSpace();bool exitSpace();
 bool inSpace()const{return inSpace_;}const auto& space()const{return space_;}
 void spaceStep(double dt,SpaceControls c){if(inSpace_)space_.step(dt,c);}
 bool practiceArrival(int airport); // explicit test/practice scenario
 AircraftVisual visual()const;
 bool canBoard()const;double aircraftDistance()const;
 p::Geo position()const;
 double environmentTime()const{return flying_?flight_.world().clock:epoch_;}
 void groundStep(double dt,Controls c);void flightStep(double dt,FlightControls c);
 bool flying()const{return flying_;}int region()const{return region_;}
 bool aircraftPlaced()const{return aircraftPlaced_;}
 const auto& local()const{return local_;}const auto& remote()const{return remote_;}const auto& flight()const{return flight_;}const auto& notice()const{return notice_;}
};
}
