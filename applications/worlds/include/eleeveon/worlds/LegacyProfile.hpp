#pragma once
#include "eleeveon/simulation/Simulation.hpp"
#include <stdexcept>
namespace eleeveon::worlds {
// Only this application knows how to dispatch to the compiled legacy world.
inline simulation::Registry legacyRegistry(const simulation::Profile& p) {
    using namespace simulation;
    if(p.backend!="legacy-worlds"||p.mode!=Mode::Graphical||p.scope!="universe"||p.universe!="zevotu")
        throw std::runtime_error("Only the legacy Zevotu graphical backend is available in this release");
    auto r=coreRegistry();r.add({"worlds-legacy",{"clock"},false,true,{},{},{}});
    auto order=r.resolve(p);
    if(order.size()!=2||order.back()!="worlds-legacy")throw std::runtime_error("Worlds profile requires worlds-legacy module");
    return r;
}
}
