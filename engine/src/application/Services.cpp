#include "eleeveon/application/Services.hpp"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace eleeveon::application {
namespace fs=std::filesystem;
namespace {
bool segment(const std::string& s) {
    if(s.empty()||s.size()>64||s[0]<'a'||s[0]>'z')return false;
    return std::all_of(s.begin(),s.end(),[](char c){return (c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-';});
}
bool dotted(const std::string& s,bool requireDot) {
    if(s.size()>128||(requireDot&&s.find('.')==std::string::npos))return false;
    std::size_t start=0;
    for(;;){auto end=s.find('.',start);if(!segment(s.substr(start,end==std::string::npos?end:end-start)))return false;if(end==std::string::npos)return true;start=end+1;}
}
bool validValue(const std::string& s){return s.size()<=4096&&std::none_of(s.begin(),s.end(),[](unsigned char c){return c<32||c==127;});}
void rejectLink(const fs::path& p){
    if(fs::is_symlink(fs::symlink_status(p)))throw std::runtime_error("linked application data refused");
#ifdef _WIN32
    const auto attr=GetFileAttributesW(p.c_str());
    if(attr!=INVALID_FILE_ATTRIBUTES&&(attr&FILE_ATTRIBUTE_REPARSE_POINT))throw std::runtime_error("linked application data refused");
#endif
}
void directory(const fs::path& p){rejectLink(p);fs::create_directories(p);rejectLink(p);if(!fs::is_directory(p))throw std::runtime_error("application data directory unavailable");}
void regularOrMissing(const fs::path& p){rejectLink(p);if(fs::exists(p)&&!fs::is_regular_file(p))throw std::runtime_error("application data must be a regular file");}
void replace(const fs::path& from,const fs::path& to){
#ifdef _WIN32
    if(!MoveFileExW(from.c_str(),to.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))throw std::runtime_error("settings replacement failed");
#else
    fs::rename(from,to);
#endif
}
}
Services::Services(const fs::path& userData,const std::string& id){
    if(userData.empty()||!dotted(id,true))throw std::invalid_argument("invalid application root or ID");
    const auto first=id.substr(0,id.find('.'));
    if(first=="con"||first=="prn"||first=="aux"||first=="nul"||
       (first.size()==4&&(first.substr(0,3)=="com"||first.substr(0,3)=="lpt")&&first[3]>='1'&&first[3]<='9'))throw std::invalid_argument("reserved application ID");
    directory(userData);root_=fs::canonical(userData)/id;directory(root_);
}
Settings Services::loadSettings() const {
    auto p=root_/"settings.v1";regularOrMissing(p);if(!fs::exists(p))return {};
    if(fs::file_size(p)>maxSettingsBytes)throw std::length_error("settings size limit");
    std::ifstream in(p,std::ios::binary);std::string line;
    if(!std::getline(in,line)||line!="ELEEVEON_SETTINGS_1")throw std::runtime_error("unsupported settings format");
    Settings result;
    while(std::getline(in,line)){
        std::istringstream row(line);std::string k,v;
        if((row>>std::ws).peek()!='"'||!(row>>std::quoted(k))||(row>>std::ws).peek()!='"'||!(row>>std::quoted(v))||!dotted(k,false)||!validValue(v)||!(row>>std::ws).eof()||!result.emplace(k,v).second)throw std::runtime_error("invalid settings entry");
    }
    if(!in.eof())throw std::runtime_error("settings read failed");return result;
}
void Services::saveSettings(const Settings& settings) const {
    std::ostringstream data;data<<"ELEEVEON_SETTINGS_1\n";
    for(const auto& e:settings){if(!dotted(e.first,false)||!validValue(e.second))throw std::invalid_argument("invalid settings entry");data<<std::quoted(e.first)<<' '<<std::quoted(e.second)<<'\n';if(static_cast<std::size_t>(data.tellp())>maxSettingsBytes)throw std::length_error("settings size limit");}
    auto p=root_/"settings.v1",tmp=root_/"settings.v1.tmp";regularOrMissing(p);regularOrMissing(tmp);
    // Refuse to overwrite an interrupted transaction or a malformed existing document.
    if(fs::exists(tmp))throw std::runtime_error("settings temporary file exists; inspect before recovery");
    if(fs::exists(p))loadSettings();
    try{std::ofstream out(tmp,std::ios::binary|std::ios::trunc);out<<data.str();out.close();if(!out)throw std::runtime_error("settings write failed");replace(tmp,p);}catch(...){std::error_code ec;fs::remove(tmp,ec);throw;}
}
platform::Storage Services::storage() const {auto p=root_/"saves";directory(p);return platform::Storage(p);}
bool Services::log(LogLevel level,const std::string& message) const noexcept {
    try{
        auto p=root_/"runtime.log",previous=root_/"runtime.previous.log";regularOrMissing(p);regularOrMissing(previous);
        std::string clean=message.substr(0,2048);for(char& c:clean)if(static_cast<unsigned char>(c)<32||c==127)c=' ';
        const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        std::string record=std::to_string(ms)+" "+(level==LogLevel::Error?"ERROR":level==LogLevel::Warning?"WARN":"INFO")+" "+clean+"\n";
        if(fs::exists(p)&&fs::file_size(p)+record.size()>maxLogBytes){if(fs::exists(previous))fs::remove(previous);fs::rename(p,previous);}
        std::ofstream out(p,std::ios::binary|std::ios::app);out<<record;out.close();return bool(out);
    }catch(...){return false;}
}
void Services::suspend(){if(state()==platform::Lifecycle::Suspended)return;lifecycle_.suspend();log(LogLevel::Info,"suspended");}
void Services::resume(){if(state()==platform::Lifecycle::Active)return;lifecycle_.resume();log(LogLevel::Info,"resumed");}
void Services::stop() noexcept {if(state()==platform::Lifecycle::Stopped)return;lifecycle_.stop();log(LogLevel::Info,"stopped");}
}
