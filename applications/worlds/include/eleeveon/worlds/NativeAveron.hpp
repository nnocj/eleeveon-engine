#pragma once
#include "eleeveon/worlds/NativeRegional.hpp"
#include "eleeveon/worlds/NativeInterior.hpp"
#include "eleeveon/engine/RoadSurface.hpp"
#include "eleeveon/engine/BuildingChunks.hpp"
#include "eleeveon/engine/VegetationGeometry.hpp"
#include <filesystem>
namespace eleeveon::worlds::native {
struct LocalRoad {std::string id,kind;int level=0;engine::RoadSurface surface;};
struct LocalBuilding {std::string id,kind;engine::Point2 center;float width,depth,height,base;std::string visual;int floors=1;float foundation=0;};
struct LocalPlant {engine::Point2 center;float base;engine::Plant plant;};
struct LocalPlace {std::string name;engine::Point2 center;};
struct TerrainRenderSample {float height=0;bool land=false;};
struct TerrainRenderGrid {
 static constexpr int cells=48,stride=cells+1;
 float ax=0,az=0,spacing=0;
 std::array<TerrainRenderSample,stride*stride> nodes{};
 std::size_t refreshed=0;
 const TerrainRenderSample& at(int i,int j)const{return nodes[j*stride+i];}
};
// Coarse exterior ring; the inner hole matches the detailed grid boundary.
struct TerrainOuterGrid {
 static constexpr int cells=32,stride=cells+1,innerBegin=10,innerEnd=22;
 float ax=0,az=0,spacing=0;
 std::array<TerrainRenderSample,stride*stride> nodes{};
 std::size_t refreshed=0;
 const TerrainRenderSample& at(int i,int j)const{return nodes[j*stride+i];}
};
// Authored atlas coordinates remain in decimetres; motion uses metres.
class AveronSession {
 SchoolInterior school_;
 engine::Terrain terrain_;std::vector<LocalRoad> roads_;std::vector<LocalBuilding> buildings_;std::vector<LocalPlace> places_;engine::BuildingChunks chunks_;
 mutable TerrainRenderGrid renderGrid_;
 // Four 8 m offsets per axis: bounded phase caches reuse 32 m lattice samples.
 mutable std::array<TerrainOuterGrid,16> outerGrids_;
 mutable TerrainOuterGrid disabledOuterGrid_;
 mutable std::vector<LocalPlant> plants_; mutable int plantX_=-99999,plantZ_=-99999;
 engine::DrivenVehicle vehicle_{};bool driving_=false,parked_=false;int kind_=0;float x_=0,z_=0,y_=0,yaw_=0;std::string status_;
 bool clear(float x,float z,float previous,float radius,float& height)const;
 bool footprint(const engine::VehiclePhysics&,const engine::VehicleDesign&,float previous,float& height)const;
public:
 AveronSession();
 void load(const std::filesystem::path& atlas);
 bool start(std::string_view place="Labadi Beach");
 bool startAt(float x,float z,float yaw);
 bool startSchool();const auto& school()const{return school_;}
 void step(double seconds,Controls);
 bool checkpoint(GroundCheckpoint&)const;bool restoreCheckpoint(const GroundCheckpoint&);
 float surface(float x,float z,float previous)const;
 const TerrainRenderGrid& renderTerrain()const;
 const TerrainOuterGrid& renderOuterTerrain()const;
 std::vector<std::size_t> visibleBuildings(float radius)const{return chunks_.nearby(x_*10,z_*10,radius*10);}
 float groundHeight(float x,float z)const;
 float tunnelFloor(float x,float z)const;
 bool inTunnel(float x,float z,float feet)const;
 bool tunnelCovered(const LocalRoad& road,std::size_t section)const;
 const std::vector<LocalPlant>& vegetation()const;
 bool land(float x,float z)const;
 const auto& roads()const{return roads_;}const auto& buildings()const{return buildings_;}const auto& places()const{return places_;}
 const auto& vehicle()const{return vehicle_;}bool driving()const{return driving_;}bool parked()const{return parked_;}int vehicleKind()const{return kind_;}
 float x()const{return x_;}float z()const{return z_;}float y()const{return y_;}float yaw()const{return yaw_;}const auto& status()const{return status_;}
};
void drawAveron(const AveronSession&,graphics::DrawList&,int width,int height,const AircraftVisual* aircraft=nullptr,bool showMini=true,int camera=0);
}
