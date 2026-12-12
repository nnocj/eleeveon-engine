#pragma once
#include <cmath>
namespace eleeveon::physics {
// Unchecked elementary kernels for use in validated solvers and legacy hot loops.
inline double dynamicPressure(double density,double speed){return .5*density*speed*speed;}
inline double propellantForDeltaV(double mass,double deltaV,double exhaustSpeed){return mass*(-std::expm1(-std::abs(deltaV)/exhaustSpeed));}
}
