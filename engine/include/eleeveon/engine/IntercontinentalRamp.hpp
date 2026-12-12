#pragma once
#include "IntercontinentalArrival.hpp"
#include "ContinentalAirportServices.hpp"
namespace eleeveon::engine::planet::aviation_global {
// Regional survey handoff only. AVR is excluded until the authored world
// and shared-use runway have a proper player/vehicle handoff and clearance.
inline aviation::Model previewModel(Class type){return type==Class::Cargo?aviation::Model::CargoJet:type==Class::PrivateProp?aviation::Model::PrivateProp:aviation::Model::RegionalJet;}
inline bool parkedObstacle(const Flight& f,Geo g,double margin=.5){auto d=aviation::design(previewModel(f.route.type));auto local=frame(Planet{},f.location).local(position(Planet{},{g.lat,g.lon,f.location.alt}));double along=local.x*std::sin(f.heading)-local.z*std::cos(f.heading),side=local.x*std::cos(f.heading)+local.z*std::sin(f.heading);return (std::abs(along)<d.length*.5+margin&&std::abs(side)<d.radius+margin)||(std::abs(along)<d.wingChord+margin&&std::abs(side)<d.span*.5+margin);}
inline bool rampExit(const Flight& f,const RunwayArrival& a,Geo& out){if(a.phase!=RunwayArrival::Phase::Parked||f.route.to<=0||f.route.to>=airportCount||a.airport!=f.route.to||f.speed>.01)return false;auto d=aviation::design(previewModel(f.route.type));const auto& site=infrastructure::sites[f.route.to-1];for(int side:{1,-1}){auto q=advance(advance(f.location,f.heading,d.length*.33),f.heading+side*pi/2,d.radius+3.5);q.alt=f.location.alt;auto local=infrastructure::local(site,q);if(infrastructure::onApron(site,local,1)&&!infrastructure::blocked(q)&&!infrastructure::aircraftBlocked(q)&&!parkedObstacle(f,q)){out=q;return true;}}return false;}
}
