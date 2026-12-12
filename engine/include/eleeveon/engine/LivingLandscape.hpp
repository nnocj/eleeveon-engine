#pragma once
#include <array>
#include <cmath>
namespace eleeveon::engine {
struct LandscapeRGB { unsigned char r,g,b; };
inline LandscapeRGB foliageColor(unsigned seed){constexpr std::array<LandscapeRGB,6> colors{{{64,120,53},{95,145,55},{42,91,49},{133,145,65},{78,132,83},{158,133,59}}};return colors[seed%colors.size()];}
inline LandscapeRGB flowerColor(unsigned seed){constexpr std::array<LandscapeRGB,6> colors{{{220,54,60},{245,205,45},{151,83,205},{242,116,175},{245,132,40},{240,240,225}}};return colors[seed%colors.size()];}
struct FlightPoint {float x,y,z;};
inline FlightPoint circularFlight(float x,float z,float radius,float altitude,float time,float speed,float phase=0){float a=time*speed/radius+phase;return {x+radius*std::cos(a),altitude,z+radius*std::sin(a)};}
}
