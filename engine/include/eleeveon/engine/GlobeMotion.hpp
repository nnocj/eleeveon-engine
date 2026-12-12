#pragma once
#include <cmath>
namespace eleeveon::engine::space {
inline constexpr double globeTau=6.2831853071795864769;
inline double globeSpin(double seconds,double period){return period>0?globeTau*std::remainder(seconds,period)/period:0.;}
inline double globeBodyLongitude(double inertialLongitude,double seconds,double period){return std::remainder(inertialLongitude-globeSpin(seconds,period),globeTau);}
}
