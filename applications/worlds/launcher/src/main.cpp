#include "labadi/Game.hpp"
#include "eleeveon/worlds/LegacyProfile.hpp"
#include <iostream>
#include <memory>
#include "eleeveon/application/Services.hpp"
#include "eleeveon/worlds/ZevotuRuntime.hpp"
#include <stdexcept>
#ifdef __ANDROID__
#include "AndroidRuntime.hpp"
#endif
int main(int argc,char** argv){
    using namespace eleeveon::simulation;
    std::unique_ptr<eleeveon::application::Services> services;
    try {
#ifdef __ANDROID__
        eleeveon::android::prepareRuntime();
#endif
        try {
            services=std::make_unique<eleeveon::application::Services>("user-data","eleeveon.worlds");
            services->log(eleeveon::application::LogLevel::Info,"Worlds starting");
        }catch(const std::exception&){std::cerr<<"Application diagnostics unavailable; continuing\n";}
        std::string id="zevotu";
        if(argc!=1){if(argc==3&&std::string(argv[1])=="--profile")id=argv[2];else throw std::runtime_error("Usage: eleeveon-worlds [--profile zevotu]");}
        auto p=loadProfile("configurations/profiles",id);
        auto r=eleeveon::worlds::legacyRegistry(p);
        eleeveon::worlds::configureZevotu(eleeveon::environment::Catalog::load("universes/zevotu/configuration"));
        Session s(r,p);s.start();{labadi::Game game;game.run();}s.stop();if(services)services->stop();return 0;
    }catch(const std::exception& e){
        if(services){services->log(eleeveon::application::LogLevel::Error,"Worlds terminated with an exception");services->stop();}
#ifdef __ANDROID__
        eleeveon::android::logStartupError(e.what());
#endif
        std::cerr<<"Eleeveon Worlds startup error: "<<e.what()<<"\n";return 1;}
}
