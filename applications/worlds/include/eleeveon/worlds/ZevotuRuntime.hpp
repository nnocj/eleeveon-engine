#pragma once
#include "eleeveon/environment/Environment.hpp"
#include "eleeveon/engine/PlanetaryFrame.hpp"
#include <array>
#include <stdexcept>
namespace eleeveon::worlds {
// Load once before Game construction; legacy world remains fixed-size. Do not
// pretend that changing a radius or orbit shape can update all legacy solvers.
inline void configureZevotu(const environment::Catalog& c){
 namespace s=engine::space;namespace p=engine::planet;
 auto require=[](bool ok,const std::string& field){if(!ok)throw std::runtime_error("Unsupported Zevotu runtime configuration: "+field);};
 auto equal=[](double a,double b){return std::abs(a-b)<=1e-11*std::max(1.,std::abs(b));};
 require(equal(c.gravitationalConstant(),6.67430e-11)&&std::abs(c.gravitationalConstant()/6.67430e-11-1)<1e-12,"gravitational constant");
 auto& star=c.at("hunu");require(star.body&&equal(star.body->radius,s::stellarRadius)&&equal(star.body->mass*c.gravitationalConstant(),s::stellarMu),"stellar properties");
 std::array<double,s::bodyCount> phases{};std::array<bool,s::bodyCount> seen{};
 for(auto& kv:c.nodes()){auto& n=kv.second;if(n.kind!="planet"&&n.kind!="moon")continue;require(n.legacyId&&*n.legacyId>=0&&*n.legacyId<s::bodyCount&&n.body&&n.orbit,n.id+" identity");auto i=static_cast<int>(*n.legacyId);require(!seen[i],n.id+" duplicate body ID");seen[i]=true;auto b=s::celestial[i];require(n.parent==(i==s::moonBody?"zevotu":"hunu")&&n.body->solid==b.solid&&equal(n.body->radius,b.radius)&&equal(n.body->mass,b.mass)&&equal(n.orbit->semiMajor,b.orbit)&&n.orbit->eccentricity==0&&n.orbit->inclination==0,n.id+" legacy orbital/physical properties");phases[i]=n.orbit->phase;}
 for(bool present:seen)require(present,"missing body");
 auto& home=c.at("zevotu");require(home.legacyId==s::homeBody&&equal(home.body->rotationSeconds,86400)&&equal(home.body->tilt,23.4*p::pi/180),"home identity/rotation/tilt");auto conditions=c.conditions("zevotu");require(conditions.gravity&&equal(*conditions.gravity,s::zevotuGravity),"surface gravity");require(conditions.pressure&&*conditions.pressure>=50000&&*conditions.pressure<=150000&&conditions.temperature&&*conditions.temperature>=260&&*conditions.temperature<=320,"legacy atmosphere range");
 s::configuredLongitude=phases;p::configuredAtmosphere={*conditions.pressure,*conditions.temperature};
}
}
