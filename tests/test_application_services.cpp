#include "eleeveon/application/Services.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <filesystem>
namespace fs=std::filesystem;
using namespace eleeveon::application;
void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
template<class F> void rejects(F f){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}check(rejected,"expected rejection");}
int main(int argc,char** argv){try{
    if(argc!=2)throw std::runtime_error("fixture path required");
    const fs::path base=argv[1];fs::create_directories(base);
    // Do not delete caller data; use an unused test directory.
    auto root=base/"run";for(unsigned i=0;fs::exists(root);++i)root=base/("run-"+std::to_string(i));
    Services worlds(root,"eleeveon.worlds"),studio(root,"eleeveon.studio");
    check(worlds.loadSettings().empty(),"empty defaults");
    Settings settings{{"graphics.quality","medium"},{"ui.label","a \"quote\" and \\ slash"},{"empty",""}};
    worlds.saveSettings(settings);check(worlds.loadSettings()==settings,"settings round trip");check(studio.loadSettings().empty(),"settings isolation");
    settings["graphics.quality"]="low";worlds.saveSettings(settings);check(worlds.loadSettings()==settings,"settings overwrite");
    rejects([&]{worlds.saveSettings({{"../escape","x"}});});rejects([&]{worlds.saveSettings({{"bad","a\nb"}});});
    Settings huge;for(int i=0;i<20;++i)huge["value-"+std::to_string(i)]=std::string(4096,'x');rejects([&]{worlds.saveSettings(huge);});check(worlds.loadSettings()==settings,"rejected writes preserve settings");
    auto slot=worlds.storage();slot.saveNew("test","saved");check(slot.load("test")=="saved","shared storage works");rejects([&]{studio.storage().load("test");});
    check(worlds.log(LogLevel::Info,"hello\nworld"),"logging failed");
    for(int i=0;i<160;++i)check(worlds.log(LogLevel::Warning,std::string(2048,'x')),"log rotation failed");
    check(fs::file_size(worlds.root()/"runtime.log")<=Services::maxLogBytes,"log size");check(fs::file_size(worlds.root()/"runtime.previous.log")<=Services::maxLogBytes,"previous log size");
    worlds.suspend();worlds.suspend();check(worlds.state()==eleeveon::platform::Lifecycle::Suspended,"suspend");worlds.resume();check(worlds.state()==eleeveon::platform::Lifecycle::Active,"resume");worlds.stop();worlds.stop();rejects([&]{worlds.resume();});
    // Use binary I/O so Windows newline translation cannot change fixture bytes.
    auto p=studio.root()/"settings.v1";
    const std::string corrupt="bad data\n";
    {std::ofstream out(p,std::ios::binary|std::ios::trunc);out<<corrupt;out.close();check(bool(out),"write corrupt fixture");}
    rejects([&]{studio.loadSettings();});rejects([&]{studio.saveSettings(settings);});
    {std::ifstream in(p,std::ios::binary);check(bool(in),"read preserved corrupt fixture");
     const std::string preserved((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
     check(!in.bad()&&preserved==corrupt,"corrupt data preserved");}
    {std::ofstream tmp(worlds.root()/"settings.v1.tmp");tmp<<"interrupted";}rejects([&]{worlds.saveSettings(settings);});check(worlds.loadSettings()==settings,"interrupted settings preserved");
    rejects([&]{Services invalid(root,"../outside");});rejects([&]{Services invalid(root,"eleeveon.");});rejects([&]{Services invalid(root,"con.worlds");});
    std::error_code ec;fs::create_symlink(p,root/"eleeveon.link",ec);if(!ec)rejects([&]{Services invalid(root,"eleeveon.link");});
    std::cout<<"Application settings, storage, logs, lifecycle and recovery checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
