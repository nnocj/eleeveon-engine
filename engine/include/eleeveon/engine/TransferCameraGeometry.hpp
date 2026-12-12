#pragma once
#include "CelestialScale.hpp"
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::space {
struct TransferCameraGeometry { double originDistance, destinationDistance; };
// Approximate visual approach distances; transfer solver does not model local capture.
inline TransferCameraGeometry transferCameraGeometry(int body,double progress,double departureAltitude){
 progress=std::clamp(progress,0.,1.);
 double span=body==7?celestial[7].orbit:std::abs(celestial[body].orbit-celestial[2].orbit);
 return {celestial[2].radius+std::max(200000.,departureAltitude)+span*progress,
 celestial[body].radius+200000.+span*(1-progress)};
}
}
