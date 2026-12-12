#pragma once
#include "SurfaceFlightView.hpp"
#include "WorldCoasts.hpp"
namespace eleeveon::engine::space {
// Absolute atlas coordinates, never modulo a moving tile size.
inline float recoveryGround(double x,double z){
 static const Terrain terrain(worldCoasts());
 if(!region::inTarget({x,z})) return 0.f;
 return terrain.height({float(region::metresToAtlas(x)),float(region::metresToAtlas(z))});
}
inline double recoverySurface(planet::Planet body,planet::Vec position,double time){auto q=surfaceFlightPosition(body,position,time);return recoveryGround(q.x,q.z);}
inline bool recoveryLand(double x,double z){return recoveryGround(x,z)>.1f;}
inline double recoveryGridStep(double altitude){return std::clamp(altitude*.12,40.,1800.);}
}
