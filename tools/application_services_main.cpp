#include "eleeveon/application/Services.hpp"
#include <iostream>
#include <stdexcept>
int main(int argc,char** argv){
    try{
        if(argc<4)throw std::invalid_argument("Usage: eleeveon-app-services USER_DATA_ROOT APP_ID paths|check-settings|get KEY|set KEY VALUE");
        eleeveon::application::Services services(argv[1],argv[2]);
        const std::string command=argv[3];
        if(command=="paths"&&argc==4)std::cout<<services.root().string()<<'\n';
        else if(command=="check-settings"&&argc==4)std::cout<<"settings valid; entries="<<services.loadSettings().size()<<'\n';
        else if(command=="get"&&argc==5){auto s=services.loadSettings();auto i=s.find(argv[4]);if(i==s.end())return 2;std::cout<<i->second<<'\n';}
        else if(command=="set"&&argc==6){auto s=services.loadSettings();s[argv[4]]=argv[5];services.saveSettings(s);}
        else throw std::invalid_argument("Invalid service command or arguments");return 0;
    }catch(const std::exception& e){std::cerr<<"Application services: "<<e.what()<<'\n';return 1;}
}
