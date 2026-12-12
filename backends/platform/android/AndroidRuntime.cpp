#include "AndroidRuntime.hpp"
#include "AssetStage.hpp"
#include <android_native_app_glue.h>
#include <android/asset_manager.h>
#include <android/log.h>
#include <array>
#include <memory>
#include <atomic>
#include <dlfcn.h>
#include <android/thermal.h>
#include <android/sensor.h>
#include <android/looper.h>
#include <chrono>
#include "eleeveon/input/TiltSteering.hpp"
// Raylib 5.5 exposes this platform accessor before invoking the game's main().
extern "C" android_app* GetAndroidApp(void);
namespace eleeveon::android {
namespace {
using Command=void(*)(android_app*,int32_t);
Command previousCommand=nullptr;
android_app* observedApp=nullptr;
std::atomic<bool> background{false},lowMemory{false},resumed{false};
ASensorManager* sensorManager=nullptr;
const ASensor* accelerometer=nullptr;
ASensorEventQueue* sensorQueue=nullptr;
bool tiltRunning=false;
eleeveon::input::TiltSteering tiltFilter;
float tiltValue=0;
std::chrono::steady_clock::time_point lastTilt{};
int readTilt(int, int, void*){
 if(!sensorQueue)return 0;
 ASensorEvent event{};
 while(ASensorEventQueue_getEvents(sensorQueue,&event,1)>0){
  if(tiltRunning&&event.type==ASENSOR_TYPE_ACCELEROMETER){
   // Fixed landscape orientation; the portrait Y axis is horizontal on screen.
   tiltValue=tiltFilter.sample(-event.acceleration.y);
   lastTilt=std::chrono::steady_clock::now();
  }
 }
 return 1;
}
bool focused=true,active=true; // Android command thread only (same as Raylib event loop)
void observe(android_app* app,int32_t cmd){
 const bool was=background.load();
 if(cmd==APP_CMD_LOST_FOCUS)focused=false;
 if(cmd==APP_CMD_GAINED_FOCUS)focused=true;
 if(cmd==APP_CMD_PAUSE||cmd==APP_CMD_STOP||cmd==APP_CMD_TERM_WINDOW)active=false;
 if(cmd==APP_CMD_RESUME)active=true;
 // Window recreation can occur without an extra resume command.
 if(cmd==APP_CMD_INIT_WINDOW&&app->activityState==APP_CMD_RESUME)active=true;
 if(cmd==APP_CMD_LOW_MEMORY)lowMemory.store(true);
 const bool now=!focused||!active;
 background.store(now);
 if(was&&!now)resumed.store(true);
 if(now)setTiltActive(false);
 if(previousCommand)previousCommand(app,cmd);
}
struct ThermalApi {
 void* library=dlopen("libandroid.so",RTLD_NOW|RTLD_LOCAL);
 using Acquire=AThermalManager*(*)();using Release=void(*)(AThermalManager*);using Status=AThermalStatus(*)(AThermalManager*);
 Acquire acquire=library?reinterpret_cast<Acquire>(dlsym(library,"AThermal_acquireManager")):nullptr;
 Release release=library?reinterpret_cast<Release>(dlsym(library,"AThermal_releaseManager")):nullptr;
 Status status=library?reinterpret_cast<Status>(dlsym(library,"AThermal_getCurrentThermalStatus")):nullptr;
 AThermalManager* manager=acquire&&release&&status?acquire():nullptr;
 ~ThermalApi(){if(manager)release(manager);if(library)dlclose(library);}
};
using Asset=std::unique_ptr<AAsset,decltype(&AAsset_close)>;
Asset open(AAssetManager* manager,const std::string& name){
    Asset asset(AAssetManager_open(manager,name.c_str(),AASSET_MODE_STREAMING),AAsset_close);
    if(!asset)throw std::runtime_error("APK asset missing: "+name);return asset;
}
void copy(AAssetManager* manager,const std::string& name,std::ostream& out){
    auto asset=open(manager,name);std::array<char,65536> buffer{};
    for(;;){int n=AAsset_read(asset.get(),buffer.data(),buffer.size());if(n<0)throw std::runtime_error("APK read failure: "+name);if(n==0)break;out.write(buffer.data(),n);if(!out)throw std::runtime_error("APK output failure: "+name);}
}
}
void attachLifecycle(){
 auto* app=GetAndroidApp();if(!app||observedApp)return;
 observedApp=app;previousCommand=app->onAppCmd;
 focused=true;active=true;background=false;lowMemory=false;resumed=false;
 app->onAppCmd=observe;
 // Use the NativeActivity thread looper with a callback; never consume Raylib events.
 sensorManager=ASensorManager_getInstance();
 if(sensorManager)accelerometer=ASensorManager_getDefaultSensor(sensorManager,ASENSOR_TYPE_ACCELEROMETER);
 if(accelerometer&&app->looper)sensorQueue=ASensorManager_createEventQueue(sensorManager,app->looper,ALOOPER_POLL_CALLBACK,readTilt,nullptr);

}
bool tiltAvailable(){return sensorQueue&&accelerometer;}
void recenterTilt(){tiltFilter.reset();tiltValue=0;lastTilt={};}
void setTiltActive(bool enabled){
 enabled=enabled&&tiltAvailable()&&!background.load();
 if(enabled==tiltRunning)return;
 if(enabled){if(ASensorEventQueue_enableSensor(sensorQueue,accelerometer)<0)return;ASensorEventQueue_setEventRate(sensorQueue,accelerometer,std::max(33333,ASensor_getMinDelay(accelerometer)));}
 else if(sensorQueue)ASensorEventQueue_disableSensor(sensorQueue,accelerometer);
 tiltRunning=enabled;recenterTilt();
}
float tiltAxis(){return tiltRunning&&std::chrono::steady_clock::now()-lastTilt<std::chrono::milliseconds(500)?tiltValue:0.f;}
void detachLifecycle(){setTiltActive(false);if(sensorQueue){ASensorManager_destroyEventQueue(sensorManager,sensorQueue);sensorQueue=nullptr;}accelerometer=nullptr;sensorManager=nullptr;if(observedApp&&observedApp->onAppCmd==observe)observedApp->onAppCmd=previousCommand;observedApp=nullptr;previousCommand=nullptr;}
bool backgrounded(){return background.load();}
bool consumeLowMemory(){return lowMemory.exchange(false);}
bool consumeResume(){return resumed.exchange(false);}
int thermalStatus(){static ThermalApi api;return api.manager?int(api.status(api.manager)):-1;}
void logStartupError(const char* message){__android_log_print(ANDROID_LOG_ERROR,"EleeveonWorlds","Startup: %s",message);}
void prepareRuntime(){
    auto* app=GetAndroidApp();
    if(!app||!app->activity||!app->activity->assetManager||!app->activity->internalDataPath)throw std::runtime_error("Android activity/storage unavailable");
    auto* manager=app->activity->assetManager;std::ostringstream manifest;
    copy(manager,"eleeveon-assets.manifest",manifest);
    const fs::path root(app->activity->internalDataPath);
    auto n=stageAssets(root,manifest.str(),[&](const std::string& name,std::ostream& out){copy(manager,name,out);});
    fs::current_path(root);
    __android_log_print(ANDROID_LOG_INFO,"EleeveonWorlds","Runtime assets ready; copied %zu files",n);
}
}
