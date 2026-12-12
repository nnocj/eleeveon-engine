#pragma once
#include "TransferPlanning.hpp"
namespace eleeveon::engine::space {
// Coplanar impulsive patched-conic budget, not finite-thrust propagation.
inline double localEscapeDeltaV(int body,double radius,double excess){
 if(!validBody(body)||!std::isfinite(radius)||radius<=celestial[body].radius||!std::isfinite(excess)||excess<0)return INFINITY;
 const double circular=std::sqrt(6.67430e-11*celestial[body].mass/radius);
 return std::hypot(std::sqrt(2.)*circular,excess)-circular;
}
// Dedicated fictional high-efficiency cruise propulsion on the two long-range carriers.
// Impulsive equivalent exhaust; the chemical launch, landing and lunar engines are unchanged.
inline double transferExhaust(const Flight& f,int origin,int destination){
 return f.stage==1&&(f.vehicle==3||f.vehicle==5||f.vehicle==reusableStarship)&&origin!=7&&destination!=7?14500.:f.stageSpec(f.stage).exhaust;
}
inline TransferPlan localBurnBudget(TransferPlan p,const Flight& f,int origin,int destination,double originRadius,double destinationRadius){
 if(!p.valid)return p;
 // Lunar transfers are already planet-relative at the home endpoint.
 if(destination!=7&&origin!=7)p.departure=localEscapeDeltaV(origin,originRadius,p.departure);
 if(origin!=7&&destination!=7)p.arrival=localEscapeDeltaV(destination,destinationRadius,p.arrival);
 // For lunar legs only the moon endpoint needs a local hyperbolic patch.
 if(destination==7)p.arrival=localEscapeDeltaV(7,destinationRadius,p.arrival); 
 if(origin==7){p.departure=localEscapeDeltaV(7,originRadius,p.departure); /* retain home arrival */}
 const double exhaust=transferExhaust(f,origin,destination);p.exhaust=exhaust;p.availableDeltaV=exhaust*std::log1p(f.fuel/f.dry);
 p.valid=std::isfinite(p.departure+p.arrival)&&exhaust>0;
 p.fuelRequired=(f.dry+f.fuel)*(-std::expm1(-(p.departure+p.arrival)/exhaust));
 p.affordable=p.valid&&p.departure+p.arrival<=p.availableDeltaV;return p;
}
}
