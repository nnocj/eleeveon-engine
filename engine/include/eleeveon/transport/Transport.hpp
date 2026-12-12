#pragma once
#include "eleeveon/math/Math.hpp"
#include "eleeveon/physics/ForceLaws.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace eleeveon::transport {
using math::Vec3;
inline void require(bool b,const char* s){if(!b)throw std::invalid_argument(s);}
inline bool nonnegative(double v){return std::isfinite(v)&&v>=0;}
inline bool positive(double v){return std::isfinite(v)&&v>0;}
struct State {Vec3 position{},velocity{};};
struct Environment {Vec3 gravity{},flow{};double density=0;};
struct Body {double mass=1,area=1,dragCoefficient=0;};
inline Vec3 drag(const Body& b,const Environment& e,Vec3 velocity){require(positive(b.mass)&&nonnegative(b.area)&&nonnegative(b.dragCoefficient)&&nonnegative(e.density)&&e.flow.finite()&&velocity.finite(),"invalid drag inputs");auto relative=velocity-e.flow;auto force=relative*(-.5*e.density*b.area*b.dragCoefficient*relative.norm());require(force.finite(),"drag overflow");return force;}
inline State advance(State s,Vec3 acceleration,double dt){require(s.position.finite()&&s.velocity.finite()&&acceleration.finite()&&positive(dt),"invalid motion step");State n{s.position+s.velocity*dt+acceleration*(.5*dt*dt),s.velocity+acceleration*dt};require(n.position.finite()&&n.velocity.finite(),"motion overflow");return n;}
// Longitudinal test-track model; no steering/suspension/collisions. Rolling resistance opposes motion.
struct RoadSpec {double mass=1000,drive=4000,brake=8000,rolling=.015,drag=0;};
struct RoadState {double distance=0,speed=0;};
inline RoadState roadStep(RoadState s,RoadSpec b,double throttle,double braking,double gravity,double slope,double dt){require(positive(b.mass)&&nonnegative(b.drive)&&nonnegative(b.brake)&&nonnegative(b.rolling)&&nonnegative(b.drag)&&std::isfinite(s.distance)&&std::isfinite(s.speed)&&std::isfinite(throttle)&&std::abs(throttle)<=1&&nonnegative(braking)&&braking<=1&&nonnegative(gravity)&&std::isfinite(slope)&&std::abs(slope)<=math::pi/2&&positive(dt),"invalid road step");double force=throttle*b.drive-b.mass*gravity*std::sin(slope)-b.drag*s.speed*std::abs(s.speed);double resistance=b.rolling*b.mass*gravity*std::cos(slope)+braking*b.brake;double predicted=s.speed+force/b.mass*dt;double v=std::copysign(std::max(0.,std::abs(predicted)-resistance/b.mass*dt),predicted);RoadState n{s.distance+(s.speed+v)*.5*dt,v};require(std::isfinite(n.distance)&&std::isfinite(n.speed),"road overflow");return n;}
// Prescribed attitude aerodynamic forces, no stall/flight controller or ground contact.
inline Vec3 aircraftForce(const Body& b,const Environment& e,Vec3 velocity,Vec3 forward,Vec3 up,double thrust,double liftCoefficient){require(nonnegative(thrust)&&std::isfinite(liftCoefficient)&&e.gravity.finite(),"invalid aircraft inputs");auto d=drag(b,e,velocity);auto v=velocity-e.flow;auto dir=forward.normalized();Vec3 lift{};if(v.norm()>0){auto flow=v.normalized();auto normal=up-flow*up.dot(flow);if(normal.norm()>1e-12)lift=normal.normalized()*(physics::dynamicPressure(e.density,v.norm())*b.area*liftCoefficient);}auto f=dir*thrust+d+lift+e.gravity*b.mass;require(f.finite(),"aircraft force overflow");return f;}
// Prescribed thrust and fluid drag, no buoyancy/hull model; useful for tow-tank scenarios.
inline Vec3 marineForce(const Body& b,const Environment& e,Vec3 velocity,Vec3 direction,double thrust){require(nonnegative(thrust),"invalid marine thrust");auto f=direction.normalized()*thrust+drag(b,e,velocity);require(f.finite(),"marine force overflow");return f;}
struct Tank {double dryMass=1,fuel=0;};
struct Burn {Tank tank;double used=0,deltaV=0;};
// Ideal rocket equation, exact for a finite fuel draw with constant exhaust speed.
inline Burn burn(Tank t,double flow,double exhaust,double throttle,double dt){require(positive(t.dryMass)&&nonnegative(t.fuel)&&nonnegative(flow)&&positive(exhaust)&&nonnegative(throttle)&&throttle<=1&&positive(dt)&&std::isfinite(t.dryMass+t.fuel),"invalid rocket burn");double used=std::min(t.fuel,flow*throttle*dt);double dv=exhaust*std::log1p(used/(t.dryMass+t.fuel-used));require(std::isfinite(dv),"rocket burn overflow");return {{t.dryMass,t.fuel-used},used,dv};}
struct EnergyStore {double capacityJ=0,energyJ=0;};
struct EnergyUse {EnergyStore store;double deliveredJ=0;};
inline EnergyUse consume(EnergyStore s,double outputW,double efficiency,double dt){require(nonnegative(s.capacityJ)&&nonnegative(s.energyJ)&&s.energyJ<=s.capacityJ&&nonnegative(outputW)&&positive(efficiency)&&efficiency<=1&&positive(dt),"invalid energy store");double used=std::min(s.energyJ,outputW/efficiency*dt);return {{s.capacityJ,s.energyJ-used},used*efficiency};}
}
