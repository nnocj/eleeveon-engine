#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::space {
struct RecoveryCrew {
 double elapsed=0; bool active=false;
 void start(){elapsed=0;active=true;}
 void update(double dt){if(active&&std::isfinite(dt))elapsed=std::min(20.,elapsed+std::clamp(dt,0.,.25));}
 double vehicleDistance()const{return std::max(8.,48.-elapsed*5.);}
 double personDistance()const{return std::max(3.,8.-std::max(0.,elapsed-8.)*1.5);}
 bool arrived()const{return active&&elapsed>=12.;}
};
}
