#pragma once
#include <array>
#include <cmath>
#include <string_view>
namespace eleeveon::engine::region {
// Existing atlas uses ten map units per physical metre. Never scale assets to expand the region.
inline constexpr double metresPerAtlasUnit=0.1;
inline constexpr double legacySideMetres=4000;
inline constexpr double targetAreaM2=32000000;
inline constexpr double sideMetres(){return 5656.85424949238;}
inline constexpr double sideAtlasUnits(){return sideMetres()/metresPerAtlasUnit;}
inline double atlasToMetres(double v){return v*metresPerAtlasUnit;}
inline double metresToAtlas(double v){return v/metresPerAtlasUnit;}
struct District {std::string_view id; double areaKm2; unsigned minBlocks;};
inline constexpr std::array<District,8> districts{{
 {"metropolitan",8,80},{"secondary-city",5,50},{"suburbs",4,40},
 {"torman-port",3,20},{"coastal",2,15},{"aerospace",3,8},
 {"countryside",5,0},{"waterways",2,0}}};
inline constexpr double allocatedArea(){double a=0;for(auto d:districts)a+=d.areaKm2;return a;}
struct Point {double x,z;};
inline bool inTarget(Point p){return std::isfinite(p.x)&&std::isfinite(p.z)&&p.x>=0&&p.z>=0&&p.x<=sideMetres()&&p.z<=sideMetres();}
inline bool inLegacy(Point p){return std::isfinite(p.x)&&std::isfinite(p.z)&&p.x>=0&&p.z>=0&&p.x<=legacySideMetres&&p.z<=legacySideMetres;}
// Candidate extension only: existing terrain and object coordinates are untouched.
inline bool inExtension(Point p){return inTarget(p)&&!inLegacy(p);}
struct Chunk {int x,z;};
inline constexpr double chunkMetres=128;
inline Chunk chunkFor(Point p){if(!inTarget(p))return {-1,-1};return {int(std::floor(p.x/chunkMetres)),int(std::floor(p.z/chunkMetres))};}
inline int chunksPerSide(){return int(std::ceil(sideMetres()/chunkMetres));}
static_assert(allocatedArea()==32,"Regional area budget must sum to 32 km2");
}
