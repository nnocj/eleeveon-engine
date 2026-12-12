#pragma once
#include <array>
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::aviation {
enum class Model { PrivateProp, RegionalJet, CargoJet };
struct Design {float length,span,radius,gearDepth,wingChord; int rows,seatsAcross; bool prop,cargo;};
inline constexpr Design design(Model m){switch(m){case Model::RegionalJet:return {32,28,1.75f,2.7f,4.8f,18,4,false,false};case Model::CargoJet:return {37,33,2.1f,3.1f,5.5f,0,0,false,true};default:return {7,10.9f,.68f,1.2f,1.7f,2,2,true,false};}}
struct Ring {float z,rx,ry;};
inline std::array<Ring,8> fuselage(Design d){return {{{-.5f*d.length,.06f*d.radius,.08f*d.radius},{-.43f*d.length,.35f*d.radius,.46f*d.radius},{-.27f*d.length,.94f*d.radius,.94f*d.radius},{-.10f*d.length,d.radius,d.radius},{.20f*d.length,d.radius,d.radius},{.35f*d.length,.94f*d.radius,.92f*d.radius},{.45f*d.length,.60f*d.radius,.68f*d.radius},{.5f*d.length,.08f*d.radius,.10f*d.radius}}};}
inline constexpr int ringSegments(bool close){return close?16:8;}
inline constexpr int shellTriangles(bool close){return 7*ringSegments(close)*2;}
inline float seatZ(Design d,int row){return d.prop?.8f-row*1.02f: d.length*.29f-row*(d.length*.55f/std::max(1,d.rows-1));}
// Cabin seat positions stay inside the fuselage. A central aisle is provided
// for jet models; light aircraft have two seats per row, not a walkable aisle.
inline float seatX(Design d,int seat){return d.prop?(seat==0?-.32f:.32f): (seat<2?-1.f:1.f)*d.radius*(seat%2==(seat<2?0:1)?.67f:.30f);}
inline constexpr float wheelRadius(Design d){return d.prop?.25f:.48f;}
inline constexpr float wheelCentreY(Design d){return -d.gearDepth+wheelRadius(d);}
}
