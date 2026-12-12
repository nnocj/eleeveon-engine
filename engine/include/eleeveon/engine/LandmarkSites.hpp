#pragma once
#include "Terrain.hpp"
#include <array>
namespace eleeveon::engine {
enum class LandmarkKind { Lighthouse, Fort, FishingHarbour, Canopy, Waterfall, Pond, SheaFarm, Savannah, Rural };
struct LandmarkSite { const char* name; Point2 p; LandmarkKind kind; };
inline constexpr std::array<LandmarkSite,9> landmarkSites{{
 {"Old Harbour Lighthouse",{11120,15300},LandmarkKind::Lighthouse},
 {"Old Harbour Fort",{11250,15500},LandmarkKind::Fort},
 {"Fishing Harbour",{10960,15500},LandmarkKind::FishingHarbour},
 {"Evergreen Canopy Park",{11900,11400},LandmarkKind::Canopy},
 {"Bruku Falls",{14700,34300},LandmarkKind::Waterfall},
 {"Lac des Crocodiles",{25300,11700},LandmarkKind::Pond},
 {"Golden Shea Farm",{26000,33300},LandmarkKind::SheaFarm},
 {"Golden Plains",{30500,34500},LandmarkKind::Savannah},
 {"Forest Village",{10500,33500},LandmarkKind::Rural}
}};
inline float lighthouseBeam(float seconds){return std::fmod(seconds*36.f,360.f);}
}
