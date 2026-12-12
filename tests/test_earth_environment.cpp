#include "eleeveon/environment/Environment.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace eleeveon::environment;
void check(bool ok,const char* msg){if(!ok) throw std::runtime_error(msg);}
int main(int argc,char** argv){try{
    check(argc==2,"catalog path required"); auto c=Catalog::load(argv[1]);
    check(c.nodes().size()==25,"node count");
    check(c.children("sun").size()==8,"eight planets");
    check(c.at("moon").parent=="earth","Moon parent");
    check(c.children("earth").size()==8,"seven continents plus Moon");
    check(!c.at("jupiter").body->solid && !c.at("neptune").body->solid,"giants not solid");
    check(std::abs(*c.conditions("earth").gravity-9.82)<.03,"Earth gravity");
    check(std::abs(c.orbitalPeriod("earth")/86400-365.25)<1,"Earth year");
    check(std::abs(c.orbitalPeriod("moon")/86400-27.3)<.2,"Moon period");
    for(const auto& id:c.children("sun")){
        auto p=c.orbitalPosition(id,0),q=c.orbitalPosition(id,86400);
        check(p.finite() && q.finite() && (p-q).norm()>1000,"planet moves");
        check((c.orbitalPosition(id,c.orbitalPeriod(id))-p).norm()<1.,"orbit closure");
    }
    for(const auto& kv:c.nodes()) if(kv.second.kind=="settlement"){
        check(c.placement(kv.first).frame=="earth","Earth geographic frame");
        check(std::abs(c.placement(kv.first).transform.translation.norm()-6371000)<.01,"surface anchor");
        check(*c.conditions(kv.first).pressure==101325,"inherits Earth pressure");
    }
    check(*c.conditions("moon").pressure==0,"Moon does not inherit pressure");
    auto a=*c.at("accra").geo,b=*c.at("london").geo;
    check(std::abs(surfaceDistance(*c.at("earth").body,a,b)/1000-5100)<150,"Accra London distance");
    std::cout<<"Earth catalog, orbital motion, gravity, geographic frames and distances passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
