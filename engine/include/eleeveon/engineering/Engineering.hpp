#pragma once
#include "eleeveon/transport/Transport.hpp"
#include <vector>
namespace eleeveon::engineering {
using transport::require;using transport::positive;using transport::nonnegative;
struct CircuitResult {double current,power;std::vector<double> drops;};
// Ideal DC voltage source and series resistors. No transient or AC behaviour.
inline CircuitResult seriesCircuit(double voltage,const std::vector<double>& resistances){require(std::isfinite(voltage)&&!resistances.empty(),"invalid series circuit");double total=0;for(double r:resistances){require(nonnegative(r),"invalid resistance");total+=r;}require(positive(total),"short circuit or resistance overflow");double i=voltage/total;CircuitResult out{i,voltage*i,{}};require(std::isfinite(i)&&std::isfinite(out.power),"circuit overflow");for(double r:resistances)out.drops.push_back(i*r);return out;}
// Uniform temperature, constant heating and linear heat loss to fixed ambient.
inline double thermalStep(double temperature,double ambient,double capacity,double conductance,double watts,double dt){require(nonnegative(temperature)&&nonnegative(ambient)&&positive(capacity)&&nonnegative(conductance)&&std::isfinite(watts)&&positive(dt),"invalid thermal model");double k=conductance/capacity;double gain=k>0?-std::expm1(-k*dt)/k:dt;double result=temperature+gain*((watts/capacity)-k*(temperature-ambient));require(nonnegative(result),"invalid resulting temperature");return result;}
// Incompressible steady orifice, signed pressure difference; not a pipe-network solver.
inline double orificeFlow(double area,double coefficient,double density,double pressureDifference){require(nonnegative(area)&&nonnegative(coefficient)&&coefficient<=1&&positive(density)&&std::isfinite(pressureDifference),"invalid orifice model");double q=std::copysign(area*coefficient*std::sqrt(2*std::abs(pressureDifference)/density),pressureDifference);require(std::isfinite(q),"flow overflow");return q;}
struct AxialResult {double stressPa,extensionM;};
// Linear-elastic uniform bar, axial loading only.
inline AxialResult axialBar(double force,double area,double length,double modulus){require(std::isfinite(force)&&positive(area)&&positive(length)&&positive(modulus),"invalid axial bar");AxialResult r{force/area,force/area/modulus*length};require(std::isfinite(r.stressPa)&&std::isfinite(r.extensionM),"axial model overflow");return r;}
// Single-axis ideal rate-limited joint, not a dynamics or collision model.
inline double jointStep(double angle,double target,double minAngle,double maxAngle,double rate,double dt){require(std::isfinite(angle)&&std::isfinite(target)&&std::isfinite(minAngle)&&std::isfinite(maxAngle)&&minAngle<=angle&&angle<=maxAngle&&nonnegative(rate)&&positive(dt),"invalid joint model");double desired=std::clamp(target,minAngle,maxAngle);return std::clamp(angle+std::clamp(desired-angle,-rate*dt,rate*dt),minAngle,maxAngle);}
}
