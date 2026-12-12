#pragma once
#include "MarineEnvironment.hpp"
#include <cstdint>
namespace eleeveon::engine::planet::marine {
enum class Species {None,ReefFish,SchoolFish,KelpFish,FreshwaterFish,DeepFish,Ray,SmallCetacean};
struct Creature {Species species=Species::None;Geo where{};double length=0,heading=0;};
inline std::uint32_t cellHash(int x,int y,std::uint32_t salt){std::uint32_t h=std::uint32_t(x)*0x9e3779b9u^std::uint32_t(y)*0x85ebca6bu^salt;h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;return h^(h>>16);}
inline double fraction(std::uint32_t x){return double(x&65535u)/65535.;}
inline Species habitatSpecies(const Sample& w,std::uint32_t h){if(!w.navigable()||w.depth<3)return Species::None;switch(w.habitat){case Habitat::Freshwater:return Species::FreshwaterFish;case Habitat::ShallowReef:return h%7==0?Species::Ray:Species::ReefFish;case Habitat::Kelp:return Species::KelpFish;case Habitat::OpenWater:return h%29==0?Species::SmallCetacean:Species::SchoolFish;case Habitat::DeepSea:return h%29==0?Species::SmallCetacean:h%3==0?Species::DeepFish:Species::SchoolFish;default:return Species::None;}}
inline double speciesLength(Species s){switch(s){case Species::ReefFish:return .32;case Species::KelpFish:return .55;case Species::FreshwaterFish:return .38;case Species::SchoolFish:return .75;case Species::DeepFish:return .55;case Species::Ray:return 1.5;case Species::SmallCetacean:return 3.2;default:return 0;}}
// Fixed geographic lattice and stable deterministic identity within the survey.
// Each creature is confined to its source cell and validated against actual water.
inline Creature creature(Geo anchor,int x,int y,int member,double time){Creature c;if(member<0||member>3||!std::isfinite(time))return c;auto h=cellHash(x,y,0x42ab31u);auto center=move(anchor,x*32.,y*32.);auto habitat=sample(center);auto sp=habitatSpecies(habitat,h);if(sp==Species::None)return c;if((sp==Species::Ray||sp==Species::SmallCetacean||sp==Species::DeepFish)&&member>0)return c;
 double angle=std::remainder(time*(sp==Species::SmallCetacean?.045:.12)+fraction(h)*2*pi,2*pi),radius=7+5*fraction(h>>8);auto g=move(center,radius*std::cos(angle)+member*1.1,radius*std::sin(angle)+member*.7);auto w=sample(g);if(!w.navigable()||w.depth<3||w.water!=habitat.water||w.habitat!=habitat.habitat)return c;
 double dep=sp==Species::DeepFish?std::min(w.depth-2,std::max(300.+120*fraction(h),w.depth-25.-25*fraction(h))):sp==Species::Ray?std::min(w.depth-1,12.+3*std::sin(angle)):sp==Species::SmallCetacean?4.+2*std::sin(angle):4.+member*.5+1.2*std::sin(angle+member*.2);if(dep<.5||dep>w.depth-1)return c;
 c.species=sp;c.where={g.lat,g.lon,w.surface-dep};c.length=speciesLength(sp);c.heading=-angle;return c;}
inline double plantHeight(const Sample& s,std::uint32_t h){if(!s.navigable()||s.depth<1.5||s.depth>50)return 0.;if(s.habitat!=Habitat::Kelp&&s.habitat!=Habitat::ShallowReef&&s.habitat!=Habitat::Freshwater)return 0.;return std::min(s.depth-.6,(s.habitat==Habitat::Kelp?3.5:1.2)*(.45+.55*fraction(h)));}
}
