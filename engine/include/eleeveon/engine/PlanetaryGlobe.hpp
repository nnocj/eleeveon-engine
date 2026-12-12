#pragma once
#include "PlanetaryFrame.hpp"
namespace eleeveon::engine::planet {
// Orthographic globe in a camera-centred tangent frame; positive depth faces viewer.
inline Vec globeProject(Planet p, Frame view, Geo g){auto v=position(p,g);return {dot(v,view.east)/p.radius,dot(v,view.south)/p.radius,dot(v,view.up)/p.radius};}
inline Vec renderRelative(Planet p, Geo anchor, Geo object){return frame(p,anchor).local(position(p,object));}
inline double surfaceDistance(Planet p, Geo a, Geo b){auto u=position(p,{a.lat,a.lon,0})*(1/p.radius),v=position(p,{b.lat,b.lon,0})*(1/p.radius);return 2*p.radius*std::asin(std::min(1.,norm(u-v)*.5));}
}
