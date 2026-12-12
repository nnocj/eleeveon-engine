#include "eleeveon/simulation/Simulation.hpp"
#include <iostream>
#include <stdexcept>
int main(int argc,char** argv){
    using namespace eleeveon::simulation;
    try{
        if(argc<3||argc>4){std::cerr<<"Usage: eleeveon-sim PROFILE_DIRECTORY PROFILE_ID [STEPS]\n";return 2;}
        auto p=loadProfile(argv[1],argv[2]);validateBackend(p);auto r=coreRegistry();auto order=r.resolve(p);
        unsigned long long steps=0;if(argc==4){std::string n=argv[3];if(n.empty()||n.size()>8||n.find_first_not_of("0123456789")!=std::string::npos)throw std::runtime_error("invalid step count");steps=std::stoull(n);if(steps>1000000)throw std::runtime_error("maximum 1000000 steps");}
        std::cout<<p.id<<" ["<<p.scope<<"] modules:";for(auto& m:order)std::cout<<" "<<m;std::cout<<"\n";
        Session s(r,p);s.start();for(unsigned long long i=0;i<steps;++i)s.step();s.stop();std::cout<<"ticks="<<s.ticks()<<" simulated_seconds="<<s.seconds()<<"\n";return 0;
    }catch(const std::exception& e){std::cerr<<"Simulation error: "<<e.what()<<"\n";return 1;}
}
