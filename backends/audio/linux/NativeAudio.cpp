#include "eleeveon/audio/Audio.hpp"
#include <dlfcn.h>
#include <stdexcept>
#include <cerrno>
namespace eleeveon::audio {
namespace { struct snd_pcm;using Pcm=snd_pcm;struct Alsa {void* lib=nullptr;Pcm* handle=nullptr;int(*close)(Pcm*)=nullptr;~Alsa(){if(handle&&close)close(handle);if(lib)dlclose(lib);}template<class T>T get(const char*n){auto p=reinterpret_cast<T>(dlsym(lib,n));if(!p)throw std::runtime_error(std::string("ALSA missing ")+n);return p;}}; }
void streamNative(const StreamSource& source,unsigned rate,const std::string& device){if(!source||rate<8000||rate>192000||device.empty())throw std::invalid_argument("invalid output buffer");Alsa a;a.lib=dlopen("libasound.so.2",RTLD_NOW|RTLD_LOCAL);if(!a.lib)throw std::runtime_error("ALSA runtime unavailable");auto open=a.get<int(*)(Pcm**,const char*,int,int)>("snd_pcm_open");a.close=a.get<int(*)(Pcm*)>("snd_pcm_close");auto params=a.get<int(*)(Pcm*,int,int,unsigned,unsigned,int,unsigned)>("snd_pcm_set_params");auto write=a.get<long(*)(Pcm*,const void*,unsigned long)>("snd_pcm_writei");auto recover=a.get<int(*)(Pcm*,int,int)>("snd_pcm_recover");auto drain=a.get<int(*)(Pcm*)>("snd_pcm_drain");if(open(&a.handle,device.c_str(),0,0)<0)throw std::runtime_error("cannot open ALSA output: "+device); // ALSA enum: playback=0, S16_LE=2, RW_INTERLEAVED=3
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
 constexpr int format=3; // S16_BE
#else
 constexpr int format=2;
#endif
 if(params(a.handle,format,3,2,rate,1,100000)<0)throw std::runtime_error("ALSA format rejected");for(;;){auto data=source();if(data.empty())break;if(data.size()%2||data.size()/2>30u*rate)throw std::invalid_argument("invalid stream block");std::size_t done=0;int retries=0;while(done<data.size()/2){long n=write(a.handle,data.data()+2*done,data.size()/2-done);if(n<=0){if(++retries>8||n==0||recover(a.handle,int(n),1)<0)throw std::runtime_error("ALSA write failed");continue;}if(std::size_t(n)>data.size()/2-done)throw std::runtime_error("invalid ALSA frame count");done+=std::size_t(n);retries=0;}}if(drain(a.handle)<0)throw std::runtime_error("ALSA drain failed");}
void playNative(const std::vector<std::int16_t>& data,unsigned rate,const std::string& device){if(data.empty())throw std::invalid_argument("empty audio");bool sent=false;streamNative([&]{if(sent)return std::vector<std::int16_t>{};sent=true;return data;},rate,device);}
}
