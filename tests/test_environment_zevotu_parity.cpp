#include "eleeveon/environment/Environment.hpp"
#include "eleeveon/engine/IntercontinentalFlight.hpp"
#include "eleeveon/engine/Aerospace.hpp"
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <cctype>
namespace e=eleeveon::environment;
namespace old=eleeveon::engine;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void near(double a,double b,double tol){check(std::abs(a-b)<=tol,"legacy parity mismatch");}
std::string lower(std::string s){for(char& c:s)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));return s;}
int main(int argc,char** argv){try{check(argc==2,"catalog path required");auto c=e::Catalog::load(argv[1]);for(int i=0;i<old::space::bodyCount;++i){auto& a=old::space::celestial[i];auto& n=c.at(lower(old::space::bodies[i].name));check(n.legacyId==i&&n.body->solid==a.solid,"body id or solid mismatch");near(n.body->radius,a.radius,1e-6);near(n.body->mass/a.mass,1,1e-15);near(n.orbit->semiMajor/a.orbit,1,1e-15);near(n.orbit->phase,old::space::initialLongitude[i],1e-14);near(c.orbitalPeriod(n.id),2*old::planet::pi/old::space::orbitalAngularRate(i),.01);for(double t:{0.,86400.,1e7}){auto p=c.orbitalPosition(n.id,t)-c.orbitalPosition(n.parent,t);auto l=old::space::orbitalLongitude(i,t);near(p.x/a.orbit,std::cos(l),1e-9);near(p.z/a.orbit,std::sin(l),1e-9);}}
for(auto a:old::planet::continents){auto n=c.at(lower(a.name));check(n.legacyId==a.id&&n.inhabited==a.inhabited,"continent id mismatch");near(n.geo->latitude,a.latitude,1e-13);near(n.geo->longitude,a.longitude,1e-13);near(*n.eastRadius,a.eastRadius,1e-13);near(*n.northRadius,a.northRadius,1e-13);}
for(auto a:old::planet::aviation_global::airports()){auto n=c.at(lower(a.code));near(n.geo->latitude,a.location.lat,1e-13);near(n.geo->longitude,a.location.lon,1e-13);near(n.geo->altitude,a.location.alt,1e-8);near(*n.runwayLength,a.runway,1e-8);}
near(*c.conditions("zevotu").gravity,old::space::zevotuGravity,1e-12);std::cout<<"16 celestial bodies, 6 continents, 6 airports: legacy numerical parity passed\n";return 0;}catch(const std::exception& ex){std::cerr<<ex.what()<<'\n';return 1;}}
