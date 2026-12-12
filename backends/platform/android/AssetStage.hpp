#pragma once
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <set>
#include <algorithm>
#include <cstdint>
#include <cctype>
namespace eleeveon::android {
namespace fs = std::filesystem;
struct Entry { std::string path; std::uintmax_t bytes; };
inline std::vector<Entry> parseManifest(const std::string& manifest) {
    std::istringstream input(manifest); std::string line; std::vector<Entry> entries; std::set<std::string> seen;
    // Accept CRLF from older Windows-generated packages as well as canonical LF.
    const auto stripCR=[](std::string& value){if(!value.empty() && value.back()=='\r') value.pop_back();};
    if(!std::getline(input,line)) throw std::runtime_error("Empty Android asset manifest");
    stripCR(line);
    if(line!="ELEEVEON-ASSETS-1") throw std::runtime_error("Invalid Android asset manifest header (expected ELEEVEON-ASSETS-1)");
    while(std::getline(input,line)) {
        stripCR(line);
        if(line.empty()) continue;
        const auto a=line.find('\t'), b=a==std::string::npos?a:line.find('\t',a+1);
        if(a==std::string::npos||b==std::string::npos) throw std::runtime_error("Invalid asset entry");
        const auto hash=line.substr(0,a), size=line.substr(a+1,b-a-1), name=line.substr(b+1);
        if(hash.size()!=64 || !std::all_of(hash.begin(),hash.end(),[](unsigned char c){return std::isxdigit(c);}) || size.empty() || !std::all_of(size.begin(),size.end(),[](unsigned char c){return std::isdigit(c);})) throw std::runtime_error("Invalid asset digest/size");
        if(name.find('\\')!=std::string::npos||name.find(':')!=std::string::npos||name.find('\t')!=std::string::npos||name.find('\r')!=std::string::npos||name.find('\0')!=std::string::npos) throw std::runtime_error("Invalid asset path");
        fs::path path(name);
        if(path.empty()||path.is_absolute()||path.lexically_normal().generic_string()!=name) throw std::runtime_error("Unsafe asset path");
        for(const auto& part:path) if(part==".."||part=="."||part.empty()) throw std::runtime_error("Unsafe asset path");
        if(name.rfind("assets/",0)!=0 && name.rfind("configurations/profiles/",0)!=0 && name.rfind("universes/zevotu/",0)!=0) throw std::runtime_error("Asset outside package roots");
        if(name.rfind("assets/audio/custom/",0)==0||!seen.insert(name).second) throw std::runtime_error("Reserved or duplicate asset path");
        entries.push_back({name,std::stoull(size)});
    }
    if(entries.empty()) throw std::runtime_error("Empty Android asset manifest");
    return entries;
}
inline std::string readText(const fs::path& path) {std::ifstream in(path,std::ios::binary);return {std::istreambuf_iterator<char>(in),{}};}
inline bool validFile(const fs::path& path,std::uintmax_t bytes) {
    std::error_code ec; return fs::is_regular_file(path,ec)&&!ec&&fs::file_size(path,ec)==bytes&&!ec;
}
// Writer copies one packaged asset into the provided binary stream. The manifest
// fingerprint tracks package changes, not untrusted runtime integrity.
template<class Writer> std::size_t stageAssets(const fs::path& root,const std::string& manifest,Writer writer) {
    const auto entries=parseManifest(manifest); fs::create_directories(root);
    const auto marker=root/".eleeveon-android-assets";const bool same=readText(marker)==manifest;
    std::size_t copied=0;
    for(const auto& entry:entries) {
        const auto dest=root/entry.path;
        if(same&&validFile(dest,entry.bytes)) continue;
        fs::create_directories(dest.parent_path()); const auto tmp=dest.string()+".android-stage-tmp";
        try {
            std::ofstream out(tmp,std::ios::binary|std::ios::trunc);
            if(!out) throw std::runtime_error("Cannot open asset destination: "+entry.path);
            writer(entry.path,out);out.close();
            if(!out||!validFile(tmp,entry.bytes)) throw std::runtime_error("Incomplete packaged asset: "+entry.path);
            fs::rename(tmp,dest);++copied; // Android/Linux atomic replacement.
        } catch(...) {std::error_code ec;fs::remove(tmp,ec);throw;}
    }
    fs::create_directories(root/"assets/audio/custom");
    // Never write to game saves, player preferences or custom music.
    if(!same){const auto tmp=marker.string()+".tmp";std::ofstream out(tmp,std::ios::binary|std::ios::trunc);out<<manifest;out.close();if(!out)throw std::runtime_error("Cannot persist asset manifest");fs::rename(tmp,marker);}
    return copied;
}
}
