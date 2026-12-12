#pragma once
#include <string>
#include <fstream>
#include <sstream>
#include <cmath>
#include <vector>
#include <filesystem>
#include <algorithm>
namespace eleeveon::engine {
struct RuntimeConfig {
 std::string title="Eleeveon Worlds: Zevotu"; int width=1024,height=640,targetFPS=60; float musicVolume=.3f,maxFrameDelta=.07f; bool profiler=false; unsigned modelIdleFrames=1800;
 // Planning metadata only; does not rescale existing world geometry.
 double plannedWidthKm=8,plannedLengthKm=8;
 static RuntimeConfig load(const std::string& path,std::vector<std::string>& warnings){
  RuntimeConfig c; std::ifstream in(path); if(!in){warnings.push_back("Configuration unavailable; using defaults: "+path);return c;}
  auto trim=[](std::string s){auto a=s.find_first_not_of(" \t\r\n");return a==std::string::npos?std::string{}:s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);};
  std::string line; int n=0; while(std::getline(in,line)){++n;line=trim(line);if(line.empty()||line[0]=='#')continue;auto p=line.find('=');if(p==std::string::npos){warnings.push_back("Invalid line "+std::to_string(n));continue;}auto k=trim(line.substr(0,p)),v=trim(line.substr(p+1));
   auto number=[&](double lo,double hi,bool integer=false){size_t used=0;double x=std::stod(v,&used);if(used!=v.size()||!std::isfinite(x)||x<lo||x>hi||(integer&&std::floor(x)!=x))throw std::invalid_argument("range");return x;};
   try{if(k=="title"){if(v.empty()||v.size()>120)throw std::invalid_argument("title");c.title=v;}else if(k=="width")c.width=int(number(640,7680,true));else if(k=="height")c.height=int(number(480,4320,true));else if(k=="target_fps")c.targetFPS=int(number(15,240,true));else if(k=="music_volume")c.musicVolume=float(number(0,1));else if(k=="max_frame_delta")c.maxFrameDelta=float(number(.01,.1));else if(k=="profiler"){if(v!="true"&&v!="false")throw std::invalid_argument("bool");c.profiler=v=="true";}else if(k=="model_idle_frames")c.modelIdleFrames=unsigned(number(0,36000,true));else if(k=="planned_width_km")c.plannedWidthKm=number(1,100);else if(k=="planned_length_km")c.plannedLengthKm=number(1,100);else warnings.push_back("Unknown setting: "+k);}catch(const std::exception&){warnings.push_back("Invalid setting: "+k);}
  }return c;
 }
};
struct FrameProfiler { double seconds=0; unsigned frames=0; double fps=0; void sample(double dt){if(!std::isfinite(dt)||dt<=0)return;seconds+=dt;++frames;if(seconds>=1){fps=frames/seconds;seconds=0;frames=0;}} };
inline std::vector<std::filesystem::path> discoverAssets(const std::filesystem::path& root){std::vector<std::filesystem::path> result;std::error_code ec;std::filesystem::recursive_directory_iterator it(root,std::filesystem::directory_options::skip_permission_denied,ec),end;while(!ec&&it!=end){if(it->is_regular_file(ec)&&!ec)result.push_back(it->path());if(ec)break;it.increment(ec);}std::sort(result.begin(),result.end());return result;}
}
