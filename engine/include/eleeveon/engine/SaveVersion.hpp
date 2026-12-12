#pragma once
#include <istream>
#include <string>
#include <filesystem>
#include <fstream>
namespace eleeveon::engine {
// Version 1 and 2 share a payload. Future migrations belong in the decoder.
inline bool readSaveVersion(std::istream& in,int& version){std::string magic;return bool(in>>magic>>version)&&magic=="LABADI_V03"&&(version==1||version==2);}
// Single-writer save replacement. Keep the previous file if publishing fails.
inline bool publishSave(const std::filesystem::path& path){
 namespace fs=std::filesystem; std::error_code ec; auto tmp=path;tmp+=".tmp";auto bak=path;bak+=".bak";
 if(!fs::is_regular_file(tmp,ec)||ec)return false;
 bool exists=fs::exists(path,ec);if(ec)return false;
 if(exists){if(!fs::is_regular_file(path,ec)||ec)return false;fs::copy_file(path,bak,fs::copy_options::overwrite_existing,ec);if(ec)return false;}
 fs::rename(tmp,path,ec);return !ec;
}
}
