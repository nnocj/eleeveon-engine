#include "eleeveon/components/Assembly.hpp"
#include "eleeveon/physics/PointMass.hpp"
#include "eleeveon/simulation/Scheduler.hpp"
#include <iostream>
#include <iomanip>
#include <map>
#include <stdexcept>
int main(int argc,char** argv){try{
    using namespace eleeveon;using physics::PointMass;
    if(argc!=5){std::cerr<<"Usage: eleeveon-components ASSEMBLY_DIR ASSEMBLY_ID TICK_HZ STEPS\n";return 2;}
    auto integer=[](const std::string& s,unsigned max){if(s.empty()||s.size()>8||s.find_first_not_of("0123456789")!=std::string::npos)throw std::invalid_argument("invalid integer");auto n=std::stoul(s);if(n==0||n>max)throw std::invalid_argument("integer outside supported range");return static_cast<unsigned>(n);};
    auto hz=integer(argv[3],1000),steps=integer(argv[4],1000000);
    auto a=components::loadAssembly(argv[1],argv[2],components::mechanicalRegistry());
    std::map<std::string,PointMass> bodies;std::map<std::string,double> forces;
    for(auto& kv:a.components()){auto& c=kv.second;if(c.type=="point-mass")bodies.emplace(c.id,PointMass{c.properties.at("mass").si,c.properties.at("position").si,c.properties.at("velocity").si});}
    for(auto& c:a.connections()){auto& source=a.component(c.source.component);auto& target=a.component(c.target.component);if(source.type!="force-source"||target.type!="point-mass")throw std::invalid_argument("unsupported mechanical connection");forces.emplace(target.id,source.properties.at("force").si);}
    if(bodies.empty()||forces.size()!=bodies.size())throw std::invalid_argument("each point mass requires a force source");
    simulation::Scheduler s(hz);for(auto& kv:bodies){auto id=kv.first;s.add(id,1,[&,id](double dt){bodies.at(id).step(forces.at(id),dt);});}
    for(unsigned i=0;i<steps;++i)s.step();
    std::cout<<std::setprecision(12)<<"ticks="<<s.ticks()<<" simulated_seconds="<<s.seconds()<<'\n';
    for(auto& kv:bodies)std::cout<<kv.first<<" position_m="<<kv.second.positionM<<" velocity_mps="<<kv.second.velocityMps<<'\n';
    return 0;
}catch(const std::exception& e){std::cerr<<"Component simulation error: "<<e.what()<<'\n';return 1;}}
