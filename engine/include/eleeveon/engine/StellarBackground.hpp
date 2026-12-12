#pragma once
#include "CelestialPopulation.hpp"
#include <array>
namespace eleeveon::engine::space {
struct BackgroundStar {double x,y,brightness; unsigned temperature;};
// Fixed screen-space sky catalogue, independent of frame rate and resolution.
inline const std::array<BackgroundStar,512>& backgroundStars(){
 static const auto stars=[] {std::array<BackgroundStar,512> result{};for(unsigned i=0;i<result.size();++i){double u=randomUnit(i*13+3);result[i]={randomUnit(i*13+1),randomUnit(i*13+2),.15+.85*std::pow(u,4),unsigned(3000+9000*randomUnit(i*13+4))};}return result;}();return stars;
}
inline unsigned skyBudget(int width,int height){if(width<=0||height<=0)return 0;return unsigned(std::clamp(double(width)*height/4000.,64.,512.));}
}
