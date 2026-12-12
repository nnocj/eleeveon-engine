#pragma once
#include "PlanetaryFrame.hpp"
#include "RegionalPlan.hpp"
namespace eleeveon::engine::space {
inline planet::Vec surfaceFlightPosition(planet::Planet p,planet::Vec position,double time){return planet::geoToAtlas(p,planet::geographic(p,planet::rotateToInertial(p,position,time)));}
inline bool recoveryExitPosition(planet::Vec q,bool landed,bool failed){return landed&&!failed&&region::inTarget({q.x,q.z})&&std::isfinite(q.y);}
inline constexpr double recoveryWorldHeight=18000.;
inline bool surfaceFlightVisible(planet::Vec q,bool returning,bool orbit){return !orbit&&std::isfinite(q.x)&&std::isfinite(q.y)&&std::isfinite(q.z)&&q.x>=0&&q.z>=0&&q.x<=region::sideMetres()&&q.z<=region::sideMetres()&&q.y<(returning?recoveryWorldHeight:1200.);}
}
