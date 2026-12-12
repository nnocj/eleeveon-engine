#pragma once
#include <cmath>
#include <stdexcept>
namespace eleeveon::physics {
// One-dimensional constant-force model. SI quantities; no friction, constraints or gravity unless specified by net force.
struct PointMass {
    double massKg,positionM,velocityMps;
    void step(double forceN,double dt){if(!std::isfinite(massKg)||massKg<=0||!std::isfinite(positionM)||!std::isfinite(velocityMps)||!std::isfinite(forceN)||!std::isfinite(dt)||dt<=0)throw std::domain_error("invalid point mass step");double a=forceN/massKg,p=positionM+velocityMps*dt+0.5*a*dt*dt,v=velocityMps+a*dt;if(!std::isfinite(p)||!std::isfinite(v))throw std::overflow_error("point mass overflow");positionM=p;velocityMps=v;}
};
}
