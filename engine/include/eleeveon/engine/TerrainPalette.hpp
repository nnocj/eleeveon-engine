#pragma once
#include "NaturalRegions.hpp"
#include "LivingLandscape.hpp"
namespace eleeveon::engine {
inline LandscapeRGB terrainPalette(float height,float slope,float x,float z){
 const int shade=int(std::clamp(slope*2.f,0.f,25.f));
 LandscapeRGB col=height<.65f?LandscapeRGB{211,191,148}:height>55?LandscapeRGB{153,143,116}:LandscapeRGB{static_cast<unsigned char>(133-shade),static_cast<unsigned char>(166-shade),static_cast<unsigned char>(102-shade)};
 if(naturalRegion(x,z).wetland>.25f&&height>.65f&&height<8.f)col={112,145,105};
 return col;
}
}
