#include "eleeveon/engine/ViewCulling.hpp"
#pragma once
#include "raylib.h"
#include "eleeveon/engine/SurfaceMaterials.hpp"
#include "eleeveon/engine/GraphicsQuality.hpp"
#include "labadi/Atlas.hpp"
#include "eleeveon/engine/RoadSurface.hpp"
#include <functional>
#include "labadi/Climate.hpp"
namespace eleeveon::engine { struct VehiclePhysics; struct VehicleDesign; struct DrivenVehicle; struct WeatherEffects; }
namespace labadi {
using eleeveon::engine::Terrain;
using eleeveon::engine::Point2;
inline constexpr float S=Terrain::scale;
using AmbientFunction=std::function<Color(Color)>;
using LightFunction=std::function<Color(Color,Vector3)>;
Point2 xy(Vector2);
Vector3 point(Vector2,float h=0);
float roadWidth(const AtlasRoad&);
const Terrain& terrainFor(const Atlas&);
bool insideDryRoad(const Atlas&,Vector2,float);
const std::vector<eleeveon::engine::RoadSurface>& roadProfiles(const Atlas&,const std::function<void(int)>& progress={});
std::pair<float,float> buildingSite(const Terrain&,const AtlasBuilding&);
bool accessible(const AtlasBuilding&,float);
void terrainRoad(const eleeveon::engine::RoadSurface&,const AtlasRoad&,const Terrain&,const std::vector<eleeveon::engine::RoadSurface>&,size_t,float,bool,float,const eleeveon::engine::ViewCulling&);
void stopTerrainStreaming();
void renderTerrain(const Atlas&,const Terrain&,const LightFunction&,int,float,const eleeveon::engine::ViewCulling&);
const eleeveon::engine::GraphicsQuality& renderQuality();
void graphicsInput();
void resetGpuLights(Vector3);
void addGpuLight(Vector3,Vector3,float,float);
void configureSurfaceSun(Vector3,float);
void releaseGraphics();
void releaseEnvironmentInstances();
bool beginShadowMap(Vector3,Vector3,float);
void endShadowMap();
bool beginShadowReceiver();
void endShadowReceiver();
void drawSurfaceCube(Vector3,float,float,float,Color,eleeveon::engine::SurfaceMaterial);
void drawOcean(Vector3,Vector2,Color,float,float,Vector3,Color);
void projectedShadow(Vector3,float,float,Vector3,float);
void contactShadow(Vector3,float,float);
void renderVehicle(const eleeveon::engine::VehicleDesign&,Vector3,float,Color,const eleeveon::engine::VehiclePhysics&,bool lights=false,float door=0,bool occupied=false);
void block(Vector2,float,float,float,Color,float base=0);
void strip(Vector2,Vector2,float,float,Color);
void person(Vector2,Color,float base=0,unsigned id=0,float motion=0,float heading=0,float run=0,float crouch=0,float air=0,float landing=0,bool riding=false,float seated=-1.f);
void architecture(Vector2,float,float,float,int,const std::string&,float,float,bool,const LightFunction&,bool enterable=false);
LightFunction worldLighting(const Atlas&,const Camera3D&,float,bool,Color,const eleeveon::engine::WeatherEffects&,const std::vector<eleeveon::engine::DrivenVehicle>&);
void renderSky(const Camera3D&,const ClimateSnapshot&,int,const AmbientFunction&);
void renderWaves(const Camera3D&,const Terrain&,float,const eleeveon::engine::WeatherEffects&,const AmbientFunction&);
void renderRain(float,const eleeveon::engine::WeatherEffects&);
void renderEnvironment(const Atlas&,const Terrain&,const Camera3D&,const LightFunction&,float,const eleeveon::engine::WeatherEffects&,bool shadowOnly=false,bool dark=false,bool recoveryApronOccupied=false);
}
