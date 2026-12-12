#ifdef _WIN32
namespace eleeveon { void updateBrandedCaption(void* handle); }
#endif
#include "eleeveon/engine/MobilePresentation.hpp"
#include "eleeveon/engine/GraphicsQuality.hpp"
#include "MobileInput.hpp"
#ifdef __ANDROID__
#include "AndroidRuntime.hpp"
#include "eleeveon/engine/MobilePerformance.hpp"
#endif
#include "eleeveon/engine/NavigationSatellites.hpp"
#include "eleeveon/engine/SurfaceFlightView.hpp"
#include "eleeveon/engine/RecoveryInteraction.hpp"
#include "eleeveon/engine/AudioStreamSchedule.hpp"
#include <thread>
#include <mutex>
#include <atomic>
#include <future>
#include <exception>
#include "eleeveon/engine/MissionAudioPlayer.hpp"
#include "eleeveon/engine/AirportAudio.hpp"
#include "eleeveon/engine/PassengerAnnouncements.hpp"
#include "eleeveon/engine/AirportBilingual.hpp"
#include "eleeveon/engine/MaritimeTransit.hpp"
#include "eleeveon/engine/WaterPhysics.hpp"
#include "eleeveon/engine/WorldCoasts.hpp"
#include "eleeveon/engine/SurfaceSafety.hpp"
#include "eleeveon/engine/PerformanceWindow.hpp"
#include <chrono>
#include "eleeveon/engine/FrameTiming.hpp"
#include "eleeveon/engine/Controls.hpp"
#include "eleeveon/engine/Radio.hpp"
#include "eleeveon/engine/AudioMixer.hpp"
#include "eleeveon/engine/PresentationAudio.hpp"
#include "eleeveon/engine/Cinematic.hpp"
#include "eleeveon/engine/SceneState.hpp"
#include "eleeveon/engine/RuntimeConfig.hpp"
#include "eleeveon/engine/Foundation.hpp"
#include "eleeveon/engine/AssetManager.hpp"
#include "eleeveon/engine/BuildingServices.hpp"
#include "labadi/Game.hpp"
#include "eleeveon/engine/ReentryIntro.hpp"
#include "labadi/SkyCycle.hpp"
#include <algorithm>
#include <cmath>
#include <string>
#include <cstdio>

namespace labadi {
namespace {
const Color INK{31,46,61,255}, UI_BLUE{31,87,134,255}, SAND{218,198,156,255}, GRASS{82,142,90,255}, DARK{18,28,40,255}, PAPER{241,240,225,255};
void text(const std::string& s,int x,int y,int font=18,Color c=INK){DrawText(s.c_str(),x,y,font,c);}
// A compact receiver readout uses the same atlas coordinates as the existing
// map marker; the ideal GPS solution is computed from simulated pseudoranges.
void drawNavigationFix(Rectangle bounds,Vector2 atlasPosition,double altitude,double epoch,bool underground){
 using namespace eleeveon::engine;
 const auto g=planet::atlasToGeo({},atlasPosition.x*.1,atlasPosition.y*.1,altitude);
 const auto f=underground?navigation::Fix{}:navigation::receiver({},g,epoch);
 const int x=int(bounds.x+8),y=int(bounds.y+8),w=std::min(294,int(bounds.width-16));if(w<140)return;
 DrawRectangle(x,y,w,46,Color{15,32,43,222});
 DrawText(underground?"ZEVOTU GPS | Tunnel signal blocked":f.valid?TextFormat("ZEVOTU GPS | %d / 24 satellites",f.visible):"ZEVOTU GPS | No fix",x+7,y+5,12,f.valid?LIME:ORANGE);
 if(f.valid)DrawText(TextFormat("Lat %+.5f | Lon %+.5f",f.geo.lat*180/planet::pi,f.geo.lon*180/planet::pi),x+7,y+24,12,RAYWHITE);
 else DrawText("Local map still available",x+7,y+24,12,LIGHTGRAY);
}
void lineText(const std::string& s,int x,int y,int width,int font=17,Color color=INK){
 // Simple word wrap for short prototype strings.
 int chars=std::max(14,width/(font/2+1));int row=0;std::string current;
 std::string word;auto flush=[&](){if(!current.empty())text(current,x,y+row++*(font+7),font,color);current.clear();};
 for(size_t k=0;k<=s.size();k++){
 char ch=k==s.size()?' ':s[k];if(ch==' '||ch=='\n'){
 if(!word.empty()){if(int(current.size()+word.size()+1)>chars)flush();if(!current.empty())current+=' ';current+=word;word.clear();}
 if(ch=='\n')flush();
 }else word+=ch;
 }flush();
}
bool hit(Vector2 mouse, float x,float y,float w,float h){return CheckCollisionPointRec(mouse,{x,y,w,h});}
struct MobileTitleButtons { Rectangle play,audio,help; };
MobileTitleButtons mobileTitleButtons(float center,float width,float height){
 const float inset=float(eleeveon::mobile::controlInset(int(width),int(height)));
 const float bw=std::min(250.f,width*.32f), bh=std::clamp(height*.095f,30.f,52.f),gap=std::max(6.f,height*.02f);
 const float top=std::min(height*.49f,height-inset-3*bh-2*gap-8.f);
 return {{center-bw/2,top,bw,bh},{center-bw/2,top+bh+gap,bw,bh},{center-bw/2,top+2*(bh+gap),bw,bh}};
}

void choice(const std::string& label,int x,int y,int w=700,int font=18){
 Vector2 m=GetMousePosition();float z=std::min(float(GetScreenWidth())/1024.f,float(GetScreenHeight())/640.f);m.x=(m.x-(GetScreenWidth()-1024*z)/2)/z;m.y=(m.y-(GetScreenHeight()-640*z)/2)/z;bool over=hit(m,(float)x,(float)y,(float)w,37);
 DrawRectangleRounded({float(x),float(y),float(w),37},.13f,5,over?Color{207,225,222,255}:Color{231,232,222,255});
 DrawRectangleRoundedLinesEx({float(x),float(y),float(w),37},.13f,5,1,over?UI_BLUE:Color{187,198,190,255});
 text(label,x+13,y+9,font,INK);
}
void buttonHint(const std::string& s,int x,int y){DrawRectangleRounded({float(x),float(y),float(MeasureText(s.c_str(),15)+22),27},.25f,5,{223,232,232,255});text(s,x+11,y+6,15);}
}
void Game::open(Panel p){panel_=(panel_==p?Panel::None:p);selected_=0;scroll_=0;}
void Game::run(){
 using Clock=std::chrono::steady_clock;
 const auto launch=Clock::now();
 auto ms=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
 eleeveon::engine::PerformanceWindow timing;
 eleeveon::engine::PhaseWindow phases;
 double reportAt=0; bool firstWorld=true;
 std::vector<std::string> warnings;
 const auto config=eleeveon::engine::RuntimeConfig::load("assets/config/runtime.cfg",warnings);
 eleeveon::engine::desktopFrameTarget=config.targetFPS;
 for(const auto& warning:warnings)std::fprintf(stderr,"ENGINE: %s\n",warning.c_str());
 eleeveon::engine::FrameProfiler profiler;
 bool showPerformance=config.profiler;
 eleeveon::engine::AssetRegistry registry;
 if(!registry.scan("assets"))std::fprintf(stderr,"ENGINE: asset scan failed\n");
 eleeveon::engine::EventBus events;
 eleeveon::engine::SceneLifecycle lifecycle(events);
 events.subscribe([](const eleeveon::engine::Event& e){if(e.topic=="scene.enter")std::fprintf(stderr,"ENGINE scene: %s\n",e.value.c_str());});
 lifecycle.transition("loading");
 volume_=config.musicVolume;
 if(eleeveon::mobile::active){SetConfigFlags(FLAG_FULLSCREEN_MODE);InitWindow(0,0,config.title.c_str());}
 else{SetConfigFlags(FLAG_WINDOW_RESIZABLE);InitWindow(config.width,config.height,config.title.c_str());}SetTargetFPS(config.targetFPS);SetExitKey(KEY_NULL);
#ifdef __ANDROID__
 eleeveon::android::attachLifecycle();
 eleeveon::engine::MobilePerformance mobilePerformance;
 int mobileFPS=std::min(config.targetFPS,30),thermalStatus=-1;
 double nextThermal=0;
 SetTargetFPS(mobileFPS);
#endif
 if(FileExists("assets/branding/Zevotu-icon.png")){Image icon=LoadImage("assets/branding/Zevotu-icon.png");if(icon.data){SetWindowIcon(icon);UnloadImage(icon);}}
 auto loadingFrame=[&](int done,const char* label){
  BeginDrawing();ClearBackground({14,17,23,255});
  int w=GetScreenWidth(),h=GetScreenHeight();
  DrawText(label,24,h/2-35,20,RAYWHITE);
  DrawRectangle(24,h/2,w-48,5,DARK);
  DrawRectangle(24,h/2,int((w-48)*done/5.f),5,{226,170,90,255});
  EndDrawing();
 };
 eleeveon::engine::playReentryIntro();
 if(WindowShouldClose()){
#ifdef __ANDROID__
 eleeveon::android::detachLifecycle();
#endif
 CloseWindow();return;}
 loadingFrame(0,"Loading artwork");
 // The title screen must be detectable even if the installation omitted its asset.
 const char* coverPaths[]={"assets/ui/cover-original.png", "assets/ui/cover.jpg", "../assets/ui/cover.jpg"};
 for(const char* path:coverPaths){
  if(FileExists(path)){
   cover_=LoadTexture(path);
   coverLoaded_=cover_.id!=0;
   if(coverLoaded_){std::printf("ZEVOTU: cover loaded from %s (%d x %d)\n",path,cover_.width,cover_.height);break;}
  }
 }
 if(!coverLoaded_)std::fprintf(stderr,"ZEVOTU WARNING: missing game cover. Expected assets/ui/cover.jpg. Extract the COMPLETE project ZIP at the project root.\n");
 loadingFrame(1,"Loading audio");
 SetAudioStreamBufferSizeDefault(8192);
 InitAudioDevice();
 eleeveon::engine::space::MissionAudioPlayer missionAudio; missionAudio.load();
 Music menuMusic{};
 Sound introSounds[3]{}; bool introLoaded[3]{};
 const char* introPaths[]={"assets/audio/intro_studio.wav","assets/audio/intro_engine.wav","assets/audio/intro_montage.wav"};
 Sound flightCalls[7]{}; int lastFlightPhase=0; int activeFlightCall=-1;
 Sound passengerCalls[20]{}; eleeveon::engine::planet::aviation_global::PassengerCallState passengerScheduler; int activePassengerCall=-1,pendingPassengerCall=-1;
 Sound airportCalls[16]{}; eleeveon::engine::AirportBilingualScheduler airportScheduler; int activeAirportCall=-1;
 Sound worldSounds[6]{}; Music worldLoops[6]{}; float thunderClock=0;
 int activeCue=-1; float ambientGain=0.f;
 eleeveon::engine::AudioMixer mixer;
 eleeveon::engine::RadioClock radio; Music radioStream{}; int loadedStation=-1;
 if(IsAudioDeviceReady()){
  for(int i=1;i<7;++i){auto path=std::string("assets/audio/flight/")+std::to_string(i)+".wav";if(FileExists(path.c_str()))flightCalls[i]=LoadSound(path.c_str());}
  for(int i=0;i<20;++i){auto path=std::string("assets/audio/passenger/")+(i<10?"en":"fr")+std::to_string(i%10)+".wav";if(FileExists(path.c_str()))passengerCalls[i]=LoadSound(path.c_str());}
  for(int i=0;i<16;++i){auto path=std::string("assets/audio/airport/")+std::to_string(i)+".wav";if(FileExists(path.c_str()))airportCalls[i]=LoadSound(path.c_str());}
  const char* worldPaths[]={"assets/audio/world/engine.wav","assets/audio/world/wind.wav","assets/audio/world/footstep.wav","assets/audio/world/rain.wav","assets/audio/world/thunder.wav","assets/audio/world/industrial.wav"};
  for(int i=0;i<6;++i)if(i!=2&&FileExists(worldPaths[i])){if(i==4)worldSounds[i]=LoadSound(worldPaths[i]);else {worldLoops[i]=LoadMusicStream(worldPaths[i]);if(worldLoops[i].ctxData){worldLoops[i].looping=true;SetMusicVolume(worldLoops[i],0);PlayMusicStream(worldLoops[i]);}}}
  for(int i=0;i<3;++i)if(FileExists(introPaths[i])){introSounds[i]=LoadSound(introPaths[i]);introLoaded[i]=introSounds[i].frameCount>0;}
  if(FileExists("assets/audio/menu_groove.wav")){menuMusic=LoadMusicStream("assets/audio/menu_groove.wav");if(menuMusic.ctxData){menuMusic.looping=true;SetMusicVolume(menuMusic,0);PlayMusicStream(menuMusic);}}
  if(FileExists("assets/audio/custom/music.ogg"))ambient_=LoadMusicStream("assets/audio/custom/music.ogg");
  else if(FileExists("assets/audio/music.ogg"))ambient_=LoadMusicStream("assets/audio/music.ogg");
  else if(FileExists("assets/audio/ambient_loop.wav"))ambient_=LoadMusicStream("assets/audio/ambient_loop.wav");
  if(ambient_.ctxData){audioReady_=true;ambient_.looping=true;SetMusicVolume(ambient_,0.f);PlayMusicStream(ambient_);}
 }
 audioPreferences_.load("labadi-audio.cfg");
 preferences_.load("labadi-player.cfg");
 speedometer_.load();
 loadingFrame(2,"Loading environment");
 environment_.load(world_.state.area);loadedArea_=world_.state.area;
 loadingFrame(3,"Loading world atlas");
 atlasReady_=atlas_.load();
 globalGPS_.catalogue.reset();globalGPS_.catalogue.addInfrastructure();
 {using namespace eleeveon::engine;for(const auto& place:atlas_.places()){auto position=place.position;for(int g:{1,2})if(place.name==campus::name(g)){if(auto b=campus::nearestEntrance(atlas_,g,position))position=campus::entrance(*b);}globalGPS_.catalogue.add(place.name,place.kind,position.x,position.y);}for(const auto& b:atlas_.buildings()){int g=campus::group(b.id);if(!g)continue;auto e=campus::entrance(b);if(atlas_.walkable(e,11.f))globalGPS_.catalogue.add(std::string(campus::name(g))+" / "+campus::shortName(b.id),"Campus entrance",e.x,e.y);}globalGPS_.loadLocalDetail(atlas_);}
 globalGPS_.restore();
 // Upgrade old campus-centre pins to the new pedestrian entrance waypoint.
 if(globalGPS_.target.marked){for(const auto& d:globalGPS_.catalogue.entries)if(d.kind=="campus"&&d.name==globalGPS_.target.name){globalGPS_.target.set(d.location,d.name);globalGPS_.persist();break;}}eleeveon::engine::planet::chart::applyWaypoint(globalGPS_.target,mapView_);
 loadingFrame(4,"Loading sprites");
 sprites_.load();atlas_.setSprites(&sprites_);loadCruiseLocation();
 loadingFrame(5,"Ready");
 // Low-spec startup: bypass optional cinematic, retain title artwork.
 presentation_.skip();montageDone_=true;
 if(!atlasReady_)std::fprintf(stderr,"ZEVOTU: missing assets/world/atlas/roads.csv; check v0.5 installation.\n");
 panel_=Panel::None; lastMessage_=world_.message();messageUntil_=GetTime()+3;
 lifecycle.transition(eleeveon::engine::sceneName(eleeveon::engine::resolveScene(coverOpen_,panel_!=Panel::None,mapOpen_)));
 std::fprintf(stderr,"PERF startup_ms=%.1f\n",ms(launch,Clock::now()));
 double cachedP95=0; double nextP95=0;
 // One audio decoder worker; all stream operations serialized, no graphics calls.
 std::mutex streamMutex; std::atomic<bool> audioStop{false};
 std::thread audioWorker;
 bool radioActive=false,menuActive=false,ambientActive=false,loopActive[6]{};
 eleeveon::engine::AudioServiceStats audioStats;
 // Called only under streamMutex, or before the worker starts.
 auto streamGain=[](Music stream,bool& active,float gain){
  if(!stream.ctxData)return;
  const bool wanted=eleeveon::engine::streamWanted(active,gain);
  SetMusicVolume(stream,gain);
  if(wanted!=active){if(wanted)ResumeMusicStream(stream);else PauseMusicStream(stream);active=wanted;}
 };
 auto initiallyPause=[](Music stream){if(stream.ctxData)PauseMusicStream(stream);};
 initiallyPause(menuMusic);initiallyPause(ambient_);for(auto loop:worldLoops)initiallyPause(loop);

 if(IsAudioDeviceReady())audioWorker=std::thread([&]{
  auto previous=Clock::now();
#ifdef __ANDROID__
  bool suspended=false;
#endif
  while(!audioStop.load()){
#ifdef __ANDROID__
   const bool background=eleeveon::android::backgrounded();
   if(background!=suspended){
    std::lock_guard<std::mutex> lock(streamMutex);
    // Only this worker changes master gain; stream state remains owned by game logic.
    SetMasterVolume(background?0.f:1.f);
    auto setPaused=[&](Music stream,bool active){if(stream.ctxData&&active){if(background)PauseMusicStream(stream);else ResumeMusicStream(stream);}};
    setPaused(radioStream,radioActive);setPaused(menuMusic,menuActive);setPaused(ambient_,ambientActive);
    for(int i=0;i<6;++i)setPaused(worldLoops[i],loopActive[i]);
    suspended=background;
   }
   if(background){std::this_thread::sleep_for(std::chrono::milliseconds(100));previous=Clock::now();continue;}
#endif
   const auto start=Clock::now();
   {std::lock_guard<std::mutex> lock(streamMutex);
    if(radioActive&&radioStream.ctxData)UpdateMusicStream(radioStream);
    if(menuActive&&menuMusic.ctxData)UpdateMusicStream(menuMusic);
    if(ambientActive&&audioReady_)UpdateMusicStream(ambient_);
    for(int i=0;i<6;++i)if(loopActive[i]&&worldLoops[i].ctxData)UpdateMusicStream(worldLoops[i]);
    audioStats.record(ms(previous,start),ms(start,Clock::now()));
   }
   previous=start;
   std::this_thread::sleep_until(start+std::chrono::milliseconds(10));
  }
 });

 auto touchContext=[&](){using C=eleeveon::mobile::Context;
  if(globalGPS_.searching||panel_==Panel::WriteNote)return C::Text;
  if(coverOpen_)return panel_==Panel::None?C::Title:C::Menu;
  if(terminalServiceOpen_||panel_!=Panel::None)return C::Menu;
  if(mapOpen_||surveyGPSOpen_||(aerospace_.active&&aerospace_.chart))return C::Map;
  if(aerospace_.active){if(aerospace_.shell.popup||aerospace_.picker||aerospace_.help||aerospace_.suitPicker||aerospace_.destinationPicker)return C::Menu;if(aerospace_.surface.active||aerospace_.astronaut.outside||aerospace_.stationInterior.active)return C::Ground;return C::Space;}
  if(scene3d_.flying()||terrainSurvey_.flightPreview.active)return C::Flight;
  if(scene3d_.driving()||terrainSurvey_.groundPlay.driving||terrainSurvey_.marineSurvey.vehicle.active)return C::Drive;
  return C::Ground;
 };
 eleeveon::engine::SpatialGain industrialCached{}; double nextIndustrial=0;
 std::atomic<int> worldStage{0};
 std::future<void> worldPreparation;
 bool worldPrepared=false,worldLoading=false,firstPreparedFrame=false;
 std::string worldLoadError;
 auto loadStarted=Clock::now();
 double worldReadyUntil=0;
 auto worldLoadingFrame=[&](int stage){
  const auto info=eleeveon::mobile::worldLoadStage(stage);
  const int w=GetScreenWidth(),h=GetScreenHeight(),bw=std::max(20,int(w*.56f)),x=(w-bw)/2;
  const int fs=std::clamp(h/22,16,32), y=h/2;
  BeginDrawing();ClearBackground({14,17,23,255});
  DrawText("ZEVOTU",(w-MeasureText("ZEVOTU",fs+8))/2,y-3*fs,fs+8,RAYWHITE);
  DrawText(info.label,(w-MeasureText(info.label,fs))/2,y-fs,fs,LIGHTGRAY);
  DrawRectangle(x,y+fs,bw,8,{38,48,58,255});
  DrawRectangle(x,y+fs,bw*info.percent/100,8,{226,170,90,255});
  const char* percent=TextFormat("%d%%",info.percent);DrawText(percent,(w-MeasureText(percent,fs))/2,y+2*fs,fs,RAYWHITE);
  const float a=float(GetTime()*5.0);for(int i=0;i<8;++i){float t=a+i*.785398f;DrawCircle(int(w/2+std::cos(t)*18),int(y+4*fs+std::sin(t)*18),3,Fade(SKYBLUE,(i+1)/8.f));}
  EndDrawing();
 };
 while(!WindowShouldClose()){
#ifdef _WIN32
 eleeveon::updateBrandedCaption(GetWindowHandle());
#endif
#ifdef __ANDROID__
  // Raylib normally blocks in event polling on lost focus. If it returns
  // during a pause/window transition, don't submit GL or advance simulation.
  if(eleeveon::android::backgrounded()){PollInputEvents();std::this_thread::sleep_for(std::chrono::milliseconds(50));continue;}
#endif
  if(worldLoading){
   worldLoadingFrame(worldStage.load());
   if(worldPreparation.valid()&&worldPreparation.wait_for(std::chrono::seconds(0))==std::future_status::ready){
    try{worldPreparation.get();worldPrepared=true;worldLoading=false;firstPreparedFrame=true;worldStage.store(6);worldLoadingFrame(6);eleeveon::mobile::cancelTouches();timing={};phases.reset();}
    catch(const std::exception& e){worldLoading=false;coverOpen_=true;worldLoadError="World preparation failed. Select Play to retry.";TraceLog(LOG_ERROR,"World preparation: %s",e.what());eleeveon::mobile::cancelTouches();}
   }
   continue;
  }
  const auto frameStart=Clock::now();
  const bool wasCover=coverOpen_;
  float rawDt=GetFrameTime();
#ifdef __ANDROID__
  const bool resumed=eleeveon::android::consumeResume();
  if(resumed){rawDt=0;timing={};phases.reset();nextThermal=0;eleeveon::mobile::cancelTouches();}
  if(rawDt>1.f)rawDt=0; // do not advance passenger missions after an OS pause
  const auto now=GetTime();
  if(now>=nextThermal){thermalStatus=eleeveon::android::thermalStatus();nextThermal=now+10;}
  mobilePerformance.update(rawDt,thermalStatus,eleeveon::android::consumeLowMemory());
  auto& budget=eleeveon::engine::mobileBudget();
  auto nextBudget=mobilePerformance.budget();
  nextBudget.fps=std::min(config.targetFPS,nextBudget.fps);
  if(nextBudget.fps!=budget.fps||nextBudget.qualityCeiling!=budget.qualityCeiling||nextBudget.modelLimit!=budget.modelLimit)
   std::fprintf(stderr,"MOBILE budget fps=%d quality=%d models=%zu terrain_mib=%zu thermal=%d\n",nextBudget.fps,nextBudget.qualityCeiling,nextBudget.modelLimit,nextBudget.terrainMiB,thermalStatus);
  budget=nextBudget;
  const int desiredFPS=budget.fps;
  if(desiredFPS!=mobileFPS){mobileFPS=desiredFPS;SetTargetFPS(mobileFPS);}
#endif
  eleeveon::mobile::begin(touchContext());
  if(!eleeveon::mobile::active&&IsKeyDown(KEY_LEFT_CONTROL)&&IsKeyPressed(KEY_F12))eleeveon::mobile::toggleDesktopCompact();
  profiler.sample(rawDt);
  if(IsKeyDown(KEY_LEFT_CONTROL)&&IsKeyPressed(KEY_F6))showPerformance=!showPerformance;
  float dt=eleeveon::engine::responsiveDelta(rawDt,config.maxFrameDelta);
  if(IsKeyDown(KEY_LEFT_CONTROL)&&IsKeyPressed(KEY_F10)&&!IsWindowFullscreen()){
   if(GetScreenWidth()>800)SetWindowSize(800,500);else SetWindowSize(config.width,config.height);
  }
  // Automatic passenger journeys use bounded wall time even on slower GPUs.
  const auto& passenger=terrainSurvey_.flightPreview;
  input(passenger.active&&passenger.gamePace&&!passenger.connectedPlanning?std::clamp(rawDt,0.f,.25f):dt);
  if(wasCover&&!coverOpen_&&!worldPrepared&&atlasReady_){
   worldLoadError.clear();worldLoading=true;worldStage.store(1);loadStarted=Clock::now();
   worldLoadingFrame(1);const auto focus=cruisePosition_;
   try{worldPreparation=std::async(std::launch::async,[this,focus,&worldStage]{Scene3D::prepareWorldData(atlas_,focus,1,[&](int stage){worldStage.store(stage);});worldStage.store(5);Scene3D::prepareWorldData(atlas_,focus,2);worldStage.store(6);});}
   catch(const std::exception& e){worldLoading=false;coverOpen_=true;worldLoadError="Unable to start loading. Select Play to retry.";TraceLog(LOG_ERROR,"World preparation: %s",e.what());}
   eleeveon::mobile::cancelTouches();continue;
  }
  if(!terrainSurvey_.active()&&!scene3d_.remoteFlight())updateTerminalService(dt);
  const auto inputEnd=Clock::now();
  if(terrainSurvey_.civilArrival&&terrainSurvey_.survey.active){const auto& gp=terrainSurvey_.groundPlay;navigation_.step(float(gp.heading(terrainSurvey_.survey)*180/eleeveon::engine::planet::pi),gp.driving?gp.vehicle.motion.speed:0.f,dt);}
  else if(scene3d_.remoteFlight())navigation_.step(float(scene3d_.civilHeading()*180/eleeveon::engine::planet::pi),scene3d_.navigationSpeed(),dt);
  else if(!terrainSurvey_.active())navigation_.step(scene3d_.active()?scene3d_.navigationBearing():mapBearing_,scene3d_.navigationSpeed(),dt);
  const auto scene=eleeveon::engine::resolveScene(coverOpen_,panel_!=Panel::None,mapOpen_);
  lifecycle.transition(eleeveon::engine::sceneName(scene));
  if(world_.state.area!=loadedArea_){environment_.load(world_.state.area);loadedArea_=world_.state.area;}
  using namespace eleeveon::engine;
  const auto climate=climateAt(world_.state.day,world_.state.minute,world_.state.story==Story::Bruku?1:0);
  audioPreferences_.apply(mixer,volume_);
  mixer.mute(AudioBus::Music,!musicEnabled_); mixer.mute(AudioBus::Cinematic,!musicEnabled_);
  {std::lock_guard<std::mutex> lock(streamMutex);
  if(!coverOpen_)radio.tick(rawDt);
  if(!coverOpen_&&panel_!=Panel::AudioSettings&&IsKeyPressed(KEY_F12)&&!IsKeyDown(KEY_LEFT_CONTROL)){
   radio.next();
   if(radioStream.ctxData){UnloadMusicStream(radioStream);radioStream={};}
   loadedStation=-1;radioActive=false;
   if(radio.selected()>=0&&IsAudioDeviceReady()){
    const auto& station=radioStations[radio.selected()];
    std::string path=std::string("assets/audio/radio/")+station.file;
    if(FileExists(path.c_str()))radioStream=LoadMusicStream(path.c_str());
    if(radioStream.ctxData){loadedStation=radio.selected();radioStream.looping=true;PlayMusicStream(radioStream);SeekMusicStream(radioStream,float(radio.position(loadedStation)));radioActive=true;}
   }
  }
  mixer.mute(AudioBus::Radio,!musicEnabled_);
  if(radioStream.ctxData){streamGain(radioStream,radioActive,(coverOpen_||aerospace_.active)?0.f:mixer.gain(AudioBus::Radio));}
  int cue=int(introCue(coverOpen_,presentation_.elapsed,montageDone_,atlasReady_));
  if(cue!=activeCue){
   if(activeCue>=0&&activeCue<3&&introLoaded[activeCue])StopSound(introSounds[activeCue]);
   activeCue=cue;
   if(cue<3&&introLoaded[cue]){SetSoundVolume(introSounds[cue],mixer.gain(AudioBus::Cinematic));PlaySound(introSounds[cue]);}
  }
  if(cue<3&&introLoaded[cue])SetSoundVolume(introSounds[cue],mixer.gain(AudioBus::Cinematic));
  float adaptiveGain=coverOpen_?1.f:(scene3d_.driving()? .85f : .55f+.45f*climate.daylight);
  ambientGain=fadeGain(ambientGain,(loadedStation<0||coverOpen_)&&(cue>=3||!introLoaded[cue])?mixer.gain(AudioBus::Music)*adaptiveGain:0.f,dt);
  if(menuMusic.ctxData){streamGain(menuMusic,menuActive,coverOpen_&&cue>=3?mixer.gain(AudioBus::Music):0.f);}
  if(audioReady_){streamGain(ambient_,ambientActive,(aerospace_.active||(coverOpen_&&menuMusic.ctxData))?0.f:ambientGain); }
  }
  missionAudio.update(aerospace_,mixer);
  bool playing=!terrainSurvey_.active()&&!aerospace_.active&&!surveyGPSOpen_&&!coverOpen_&&panel_==Panel::None&&!mapOpen_;
  if(IsAudioDeviceReady()){
   {namespace ag=eleeveon::engine::planet::aviation_global;const auto& preview=terrainSurvey_.flightPreview;
    int cue=preview.active&&!preview.operations.active&&preview.flight.state!=ag::State::Idle?ag::passengerCue(preview.flight,preview.departure,preview.arrival,preview.connectedPlanning):-1;
    if(preview.active&&!preview.operations.active&&preview.connectedPlanning&&preview.selected()==ag::Class::Passenger)cue=0;
    if(cue<0&&terrainSurvey_.survey.active&&!preview.active){namespace inf=eleeveon::engine::planet::infrastructure;auto g=terrainSurvey_.survey.location;if(auto site=inf::nearby(g)){auto local=inf::local(*site,g);if(std::hypot(local.x+335,local.z-95)<180){double epoch=((world_.state.day-1)*1440.+world_.state.minute)*60.;cue=7+int(inf::rampPhase(epoch,0));}}}
    int changed=passengerScheduler.update(cue);
    auto playPassenger=[&](int i){if(i>=0&&i<20&&passengerCalls[i].frameCount){activePassengerCall=i;SetSoundVolume(passengerCalls[i],mixer.gain(AudioBus::Airport));PlaySound(passengerCalls[i]);}};
    if(cue<0||changed>=0){if(activePassengerCall>=0)StopSound(passengerCalls[activePassengerCall]);activePassengerCall=-1;pendingPassengerCall=-1;}
    if(changed>=0){playPassenger(changed+(audioPreferences_.language==2?10:0));if(audioPreferences_.language==0)pendingPassengerCall=changed+10;}
    if(cue>=0&&pendingPassengerCall>=0&&(activePassengerCall<0||!IsSoundPlaying(passengerCalls[activePassengerCall]))){int i=pendingPassengerCall;pendingPassengerCall=-1;playPassenger(i);}
    if(activePassengerCall>=0)SetSoundVolume(passengerCalls[activePassengerCall],mixer.gain(AudioBus::Airport));
   }
   int phase=scene3d_.flying()?scene3d_.autoReturnPhase():0;
   if(phase!=lastFlightPhase){if(phase>0&&phase<7&&flightCalls[phase].frameCount){if(activeFlightCall>0)StopSound(flightCalls[activeFlightCall]);activeFlightCall=phase;SetSoundVolume(flightCalls[phase],mixer.gain(AudioBus::Airport));PlaySound(flightCalls[phase]);}lastFlightPhase=phase;}
   if(activeFlightCall>0)SetSoundVolume(flightCalls[activeFlightCall],mixer.gain(AudioBus::Airport));
   auto airportGain=spatialGain({cruisePosition_.x*.1f,0,cruisePosition_.y*.1f},{eleeveon::engine::runwayX-62,0,eleeveon::engine::runwayZ},(180.f-scene3d_.navigationBearing())*.0174532925f,35,220);
   bool audible=playing&&!scene3d_.flying()&&atlasReady_&&world_.state.story==Story::Cruise&&airportGain.gain>.01f;
   bool busy=activeAirportCall>=0&&IsSoundPlaying(airportCalls[activeAirportCall]);
   if(busy&&!audible){StopSound(airportCalls[activeAirportCall]);busy=false;}
   int call=airportScheduler.update(GetTime(),audible,busy);
   if(call>=0&&(audioPreferences_.language==0||(audioPreferences_.language==1&&call<8)||(audioPreferences_.language==2&&call>=8))&&airportCalls[call].frameCount){activeAirportCall=call;SetSoundVolume(airportCalls[call],mixer.gain(AudioBus::Airport,airportGain.gain));PlaySound(airportCalls[call]);}
   if(activeAirportCall>=0&&airportCalls[activeAirportCall].frameCount){SetSoundVolume(airportCalls[activeAirportCall],mixer.gain(AudioBus::Airport,airportGain.gain));SetSoundPan(airportCalls[activeAirportCall],1.f-airportGain.pan);}
  }
  {std::lock_guard<std::mutex> lock(streamMutex);
  for(int i=0;i<2;++i)if(worldLoops[i].ctxData){bool wanted=playing&&(i==1||scene3d_.driving()||scene3d_.flying());streamGain(worldLoops[i],loopActive[i],wanted?mixer.gain(i==0?(scene3d_.flying()?AudioBus::Aircraft:AudioBus::Vehicle):AudioBus::Environment,i==0?.24f:(scene3d_.driving()?.018f:.035f)):0.f);if(i==0)SetMusicPitch(worldLoops[i],.75f+std::min(1.5f,std::abs(scene3d_.navigationSpeed())*.04f));}
  bool rain=playing&&(climate.weather==Weather::Rain||climate.weather==Weather::Storm);
  if(worldLoops[3].ctxData)streamGain(worldLoops[3],loopActive[3],rain?mixer.gain(AudioBus::Environment,scene3d_.driving()?.025f:.05f):0.f);
  }
  if(playing&&climate.weather==Weather::Storm){thunderClock+=dt;if(thunderClock>18.f){thunderClock=0;if(worldSounds[4].frameCount){SetSoundVolume(worldSounds[4],mixer.gain(AudioBus::Environment,.15f));PlaySound(worldSounds[4]);}}}else {thunderClock=0;if(worldSounds[4].frameCount)StopSound(worldSounds[4]);}
  if(worldLoops[5].ctxData){SpatialGain nearest=industrialCached;if(!playing){nearest={};nextIndustrial=0;}else if(GetTime()>=nextIndustrial){nextIndustrial=GetTime()+.25;nearest={};if(atlasReady_&&world_.state.story==Story::Cruise){for(auto bi:atlas_.nearbyBuildings(cruisePosition_,2500.f)){const auto& b=atlas_.buildings()[bi];if(b.visual!="factory"&&b.kind!="industrial")continue;auto g=spatialGain({cruisePosition_.x*.1f,0,cruisePosition_.y*.1f},{b.position.x*.1f,0,b.position.y*.1f},(180.f-scene3d_.navigationBearing())*.0174532925f,30,250);if(g.gain>nearest.gain)nearest=g;}}}industrialCached=nearest;{std::lock_guard<std::mutex> lock(streamMutex);streamGain(worldLoops[5],loopActive[5],nearest.gain>.001f?mixer.gain(AudioBus::Environment,nearest.gain*.09f):0.f);SetMusicPan(worldLoops[5],1.f-nearest.pan);}}
  if(!terrainSurvey_.active()&&!scene3d_.flying()&&eleeveon::engine::advancesWorld(scene))eleeveon::engine::substeps(dt,.1f,[&](float step){world_.tick(step);});
  if(lastMessage_!=world_.message()){lastMessage_=world_.message();messageUntil_=GetTime()+4;}
  const auto drawStart=Clock::now();
  BeginDrawing();ClearBackground(PAPER);draw();if(!aerospace_.active)drawTerminalService();if(aerospace_.active&&audioPreferences_.subtitles&&panel_!=Panel::AudioSettings)missionAudio.subtitle();
  const auto drawEnd=Clock::now();
  if(showPerformance && GetTime()>=nextP95){cachedP95=timing.percentile(.95);nextP95=GetTime()+.5;}
  if(showPerformance){DrawRectangle(8,GetScreenHeight()-55, std::min(550,GetScreenWidth()-16),48,{15,22,30,235});DrawText(TextFormat("FPS %.1f | frame %.1f ms | p95 %.1f ms",timing.fps(),rawDt*1000,cachedP95),16,GetScreenHeight()-49,16,WHITE);DrawText(TextFormat(eleeveon::mobile::hint("Hitches >50ms: %u | Ctrl+F6 hide","Hitches >50ms: %u | Hide diagnostics"),timing.hitches),16,GetScreenHeight()-28,16,WHITE);}
  if(!coverOpen_&&loadedStation>=0)DrawText(radioStations[loadedStation].name,12,12,18,WHITE);
  eleeveon::mobile::draw(touchContext());
  if(!coverOpen_&&!firstPreparedFrame&&GetTime()<worldReadyUntil){const char* ready="100% | World ready";const int x=(GetScreenWidth()-MeasureText(ready,18))/2;DrawRectangle(x-8,48,MeasureText(ready,18)+16,28,{14,24,32,230});DrawText(ready,x,53,18,LIME);}
  if(coverOpen_&&!worldLoadError.empty())DrawText(worldLoadError.c_str(),GetScreenWidth()/5,GetScreenHeight()/5,18,ORANGE);
  EndDrawing();
  if(firstPreparedFrame){firstPreparedFrame=false;worldStage.store(7);worldReadyUntil=GetTime()+1.0;TraceLog(LOG_INFO,"World ready: %.1f ms",ms(loadStarted,Clock::now()));}
  #ifdef __ANDROID__
  const auto& mobile=eleeveon::engine::mobileBudget();
  if(!eleeveon::android::backgrounded()&&!WindowShouldClose())
   eleeveon::engine::worldAssets().endFrame(config.modelIdleFrames?std::min(config.modelIdleFrames,mobile.modelIdleFrames):mobile.modelIdleFrames,mobile.modelLimit);
#else
  eleeveon::engine::worldAssets().endFrame(config.modelIdleFrames);
#endif
  const auto frameEnd=Clock::now();
  if(!coverOpen_){
   timing.sample(ms(frameStart,frameEnd));
   phases.sample({ms(frameStart,inputEnd),ms(inputEnd,drawStart),ms(drawStart,drawEnd),ms(drawEnd,frameEnd)});
   if(firstWorld){firstWorld=false;std::fprintf(stderr,"PERF first_world_frame_ms=%.1f input_ms=%.1f draw_ms=%.1f\n",ms(frameStart,frameEnd),ms(frameStart,inputEnd),ms(drawStart,drawEnd));}
   if(GetTime()>=reportAt){reportAt=GetTime()+5;std::fprintf(stderr,"PERF fps=%.1f p95_ms=%.1f hitches_over_50ms=%u samples=%zu input_ms=%.1f update_ms=%.1f draw_ms=%.1f present_and_cleanup_ms=%.1f\n",timing.fps(),timing.percentile(.95),timing.hitches,timing.count,phases.mean(0),phases.mean(1),phases.mean(2),phases.mean(3));std::fprintf(stderr,"PERF_PHASE samples=%u input_peak_ms=%.1f update_peak_ms=%.1f draw_peak_ms=%.1f cleanup_peak_ms=%.1f\n",phases.count,phases.peak[0],phases.peak[1],phases.peak[2],phases.peak[3]);phases.reset();}
  }
  if(coverOpen_){timing={};phases.reset();}
  if(wasCover&&!coverOpen_)std::fprintf(stderr,"PERF menu_to_world_frame_ms=%.1f\n",ms(frameStart,frameEnd));
 }
 if(worldPreparation.valid())worldPreparation.wait();
 audioStop.store(true);if(audioWorker.joinable())audioWorker.join();
 std::fprintf(stderr,"AUDIO service_ticks=%llu late_over_40ms=%llu max_gap_ms=%.1f max_service_ms=%.1f\n",audioStats.ticks,audioStats.late,audioStats.maxGapMs,audioStats.maxServiceMs);
 for(auto& loop:worldLoops)if(loop.ctxData)UnloadMusicStream(loop);
 preferences_.save("labadi-player.cfg");
 audioPreferences_.save("labadi-audio.cfg");
 lifecycle.transition("shutdown");
 missionAudio.unload();
 scene3d_.unload();
 for(auto sound:flightCalls)if(sound.frameCount){StopSound(sound);UnloadSound(sound);}
 for(auto sound:passengerCalls)if(sound.frameCount){StopSound(sound);UnloadSound(sound);}
 for(auto sound:airportCalls)if(sound.frameCount){StopSound(sound);UnloadSound(sound);}
 for(auto sound:worldSounds)if(sound.frameCount){StopSound(sound);UnloadSound(sound);}
 for(int i=0;i<3;++i)if(introLoaded[i]){StopSound(introSounds[i]);UnloadSound(introSounds[i]);}
 if(radioStream.ctxData)UnloadMusicStream(radioStream);
 if(menuMusic.ctxData)UnloadMusicStream(menuMusic);
 if(audioReady_)UnloadMusicStream(ambient_);
 if(coverLoaded_)UnloadTexture(cover_);
 sprites_.unload();
 eleeveon::engine::worldAssets().clear();if(IsAudioDeviceReady())CloseAudioDevice();
#ifdef __ANDROID__
 eleeveon::android::detachLifecycle();
#endif
 CloseWindow();
}
void Game::recoverPlayer(){
 if(world_.state.story!=Story::Cruise||!atlasReady_){world_.newMessage("Recovery is available in Cruise mode.");return;}
 Vector2 target=cruisePosition_;
 if(underground_.active()){auto q=underground_.position();target={q.x,q.z};}
 if(scene3d_.recoverToRoad(atlas_,target)){cruisePosition_=target;underground_.route=-1;panel_=Panel::None;world_.newMessage("Recovered to nearby surface road.");}else world_.newMessage("No suitable recovery road found.");
}
bool Game::flightLocalMap()const{
 using namespace eleeveon::engine;const auto& a=aerospace_;
 if(!atlasReady_||aerospaceMapOnly_)return false;
 if(a.trackBooster&&a.flight.separated)return space::boosterWorldPose(a.flight).local;
 return space::localSurfaceInterface(space::surfaceFlightPosition(a.flight.planet,a.flight.p,a.flight.time),a.surfaceLaunch||a.flight.returning,a.flight.orbit,a.transfer.active||a.transfer.arrived||a.ascent.active()||a.descent.active||a.surface.active,a.flight.failed);
}
Vector2 Game::flightMapPosition()const{
 using namespace eleeveon::engine;const auto& f=aerospace_.flight;auto q=space::surfaceFlightPosition(f.planet,f.p,f.time);
 if(aerospace_.active&&towerAccess_.moving()){auto p=towerAccess_.passenger();return {float(region::metresToAtlas(p.x)),float(region::metresToAtlas(p.z))};}
 if(aerospace_.active&&marineRecovery_.aboard()){auto p=space::marineAtlas(marineRecovery_.passengerPosition());return {p.x,p.z};}
 return {float(region::metresToAtlas(q.x)),float(region::metresToAtlas(q.z))};
}
Vector2 Game::trackedFlightMapPosition()const{
 using namespace eleeveon::engine;const auto& a=aerospace_;auto q=space::boosterWorldPose(a.flight);
 if(a.trackBooster&&q.local)return {float(region::metresToAtlas(q.contact.x)),float(region::metresToAtlas(q.contact.z))};return flightMapPosition();
}
void Game::openSpaceHelp(){
 auto& a=aerospace_;a.help=true;a.helpPage=a.flight.landed&&a.flight.returning?15:a.stationInterior.active||a.cabin.active?16:a.surface.active?9:a.astronaut.outside?8:a.suitPicker||a.picker?6:a.transfer.active||a.transfer.arrived?7:a.flight.orbit||a.flight.returning?5:4;
}
void Game::updateParkedRecovery(float dt){
 using namespace eleeveon::engine;auto& a=aerospace_;auto& f=a.flight;a.recoveryExitReady=false;
 if(!atlasReady_)return;
 if(f.separated)scene3d_.rememberBooster(space::recoveredBoosterPose(f.planet,f.booster,f.separationTime));
 if(f.crewCaptured){
  const auto q=space::surfaceFlightPosition(f.planet,f.p,f.time);const Vector2 target{float(region::metresToAtlas(q.x)),float(region::metresToAtlas(q.z))};
  if(!scene3d_.recoveryCrewAt(target))scene3d_.rememberCapsule(target,f.vehicle,f.groundHeading);
  scene3d_.updateRecoveryCrew(dt);
  auto clear=[&](double x,double z){return atlas_.walkable({float(region::metresToAtlas(x)),float(region::metresToAtlas(z))},12.f);};
  if(scene3d_.recoveryCrewArrived()&&towerAccess_.phase==space::TowerAccess::Idle)towerAccess_.prepare(f,clear);
  if(towerAccess_.moving()){a.trackBooster=false;a.cabin.active=false;towerAccess_.update(dt);}
  scene3d_.setTowerAccess(towerAccess_);
  a.recoveryExitReady=towerAccess_.phase==space::TowerAccess::Ready||towerAccess_.phase==space::TowerAccess::Ground;
  f.returnStatus=towerAccess_.phase==space::TowerAccess::Idle&&scene3d_.recoveryCrewArrived()?"Tower access blocked - waiting for safe clearance":towerAccess_.status();
  if(towerAccess_.phase==space::TowerAccess::Ground&&a.recoveryExitReady){if(!exitSpacecraft())a.recoveryExitReady=false;}return;
 }
 if(f.activeRecoveryMode()==space::RecoveryMode::CapsuleOcean){
  auto q=space::surfaceFlightPosition(f.planet,f.p,f.time);
  if(marineRecovery_.phase==space::MarineRecovery::Idle){marineRecovery_.begin({q.x,q.z});a.trackBooster=false;a.cabin.active=false;}
  marineRecovery_.update(dt,[&](region::Point next){
   // Give the existing passenger ferry priority at crossings and at its berth.
   return space::rescueFerryClear(marineRecovery_.boat,next,GetTime());
  });
  scene3d_.setMarineRecovery(marineRecovery_);
  auto pier=dockEnd(0);auto shore=ferryDock(0).shore;
  a.recoveryExitReady=(marineRecovery_.ready()||marineRecovery_.phase==space::MarineRecovery::Complete)&&onFerryDock(pier)&&atlas_.walkable({shore.x,shore.z},15.f);
  f.returnStatus=marineRecovery_.ready()&&!a.recoveryExitReady?"Rescue docked: shore access blocked":marineRecovery_.status();if(marineRecovery_.phase==space::MarineRecovery::Complete&&a.recoveryExitReady)exitSpacecraft();return;
 }
 const auto q=space::surfaceFlightPosition(f.planet,f.p,f.time);const Vector2 target=flightMapPosition();
 const auto exit=space::safeRecoveryExit(q,f.landed,f.failed,f.runwayRecovery(),f.groundHeading,[&](Point2 p){return atlas_.walkable({p.x,p.z},15.f);});
 if(!exit||!atlas_.onLandOrBridge(target)){f.returnStatus="Recovery awaiting transport: no safe local exit";return;}
 if(!scene3d_.recoveryCrewAt(target))scene3d_.rememberCapsule(target,f.vehicle,f.groundHeading);
 scene3d_.updateRecoveryCrew(dt);
 a.recoveryExitReady=scene3d_.recoveryCrewArrived();
 f.returnStatus=a.recoveryExitReady?"Parked - E or Exit spacecraft":"Recovery crew approaching: remain aboard";
}
bool Game::exitSpacecraft(){
 using namespace eleeveon::engine;auto& a=aerospace_;auto& f=a.flight;
 if(!a.recoveryExitReady||!space::parkedInteraction(f.returning,f.landed,f.failed,a.transfer.active||a.transfer.arrived))return false;
 const bool marine=f.activeRecoveryMode()==space::RecoveryMode::CapsuleOcean;
 if(marine){
  // A local transfer over the rescue gangway, not a relocation of the capsule.
  auto pier=dockEnd(0);auto shore=ferryDock(0).shore;
  if(!onFerryDock(pier)||!atlas_.walkable({shore.x,shore.z},15.f)){a.recoveryExitReady=false;return false;}
  if(marineRecovery_.ready()){marineRecovery_.disembark();scene3d_.setMarineRecovery(marineRecovery_);a.recoveryExitReady=false;return true;}
  if(marineRecovery_.phase!=space::MarineRecovery::Complete)return false;
  cruisePosition_={pier.x,pier.z};scene3d_.setMarineRecovery(marineRecovery_);
 }else if(f.crewCaptured){
  if(towerAccess_.phase==space::TowerAccess::Ready){if(towerAccess_.beginExit()){a.recoveryExitReady=false;a.trackBooster=false;a.cabin.active=false;a.chart=false;mapOpen_=false;scene3d_.setTowerAccess(towerAccess_);return true;}return false;}
  if(towerAccess_.phase!=space::TowerAccess::Ground)return false;
  auto q=towerAccess_.exit;Vector2 p{float(region::metresToAtlas(q.x)),float(region::metresToAtlas(q.z))};
  if(!atlas_.walkable(p,12.f)){f.returnStatus="Tower ground exit obstructed";return false;}cruisePosition_=p;
 }else{
  auto q=space::surfaceFlightPosition(f.planet,f.p,f.time);
  auto exit=space::safeRecoveryExit(q,f.landed,f.failed,f.runwayRecovery(),f.groundHeading,[&](Point2 p){return atlas_.walkable({p.x,p.z},15.f);});
  if(!exit){a.recoveryExitReady=false;return false;}
  cruisePosition_={float(region::metresToAtlas(exit->x)),float(region::metresToAtlas(exit->z))};
 }
 scene3d_.resetForDisembarkation();scene3d_.updatePhysics(atlas_,cruisePosition_,true,0.f);
 parkedSpacecraft_=!marine;a.active=false;a.chart=false;a.help=false;a.trackBooster=false;a.cabin.active=false;a.shell.popup=0;
 world_.state.story=Story::Cruise;underground_.route=-1;panel_=Panel::None;mapOpen_=false;mapView_.underground=false;mapView_.reset(Atlas::Width,Atlas::Height);navigation_.ready=false;
 world_.newMessage(marine?"Marine recovery complete. Walk along the pier to shore.":"Disembarked safely at recovery site. E near spacecraft to board.");return true;
}
bool Game::terminalServiceNearby()const{
 if(!parkedSpacecraft_||!atlasReady_||scene3d_.driving()||world_.state.story!=Story::Cruise||underground_.active())return false;
 auto p=flightMapPosition();return std::hypot(cruisePosition_.x-p.x,cruisePosition_.y-p.y)<=(aerospace_.flight.vehicle==eleeveon::engine::space::reusableStarship?400.f:150.f);
}
bool Game::boosterServiceNearby()const{
 using namespace eleeveon::engine;
 if(aerospace_.active||!atlasReady_||scene3d_.driving()||world_.state.story!=Story::Cruise||underground_.active()||!space::BoosterService::secured(aerospace_.flight))return false;
 const double d=std::hypot(region::atlasToMetres(cruisePosition_.x)-space::boosterLandingSite.x,region::atlasToMetres(cruisePosition_.y)-space::boosterLandingSite.z);
 return d>=18.&&d<=40.;
}
bool Game::boosterServiceClear()const{
 using namespace eleeveon::engine;
 return !aerospace_.active&&world_.state.story==Story::Cruise&&std::hypot(region::atlasToMetres(cruisePosition_.x)-space::boosterLandingSite.x,region::atlasToMetres(cruisePosition_.y)-space::boosterLandingSite.z)>=18.&&scene3d_.terminalTowClear(float(space::boosterLandingSite.x),float(space::boosterLandingSite.z));
}
bool Game::upperHandlingClear(double x,double z)const{
 using namespace eleeveon::engine;return !aerospace_.active&&parkedSpacecraft_&&world_.state.story==Story::Cruise&&std::hypot(region::atlasToMetres(cruisePosition_.x)-x,region::atlasToMetres(cruisePosition_.y)-z)>=space::upperExclusion&&atlas_.walkable({float(region::metresToAtlas(x)),float(region::metresToAtlas(z))},55.f)&&scene3d_.terminalTowClear(float(x),float(z));
}
bool Game::stackHandlingClear(double x,double z)const{
 using namespace eleeveon::engine;return !aerospace_.active&&parkedSpacecraft_&&world_.state.story==Story::Cruise&&!underground_.active()&&std::hypot(region::atlasToMetres(cruisePosition_.x)-x,region::atlasToMetres(cruisePosition_.y)-z)>=space::upperExclusion&&scene3d_.terminalTowClear(float(x),float(z));
}
void Game::updateTerminalService(float dt){
 using namespace eleeveon::engine::space;
 auto& a=aerospace_;auto& f=a.flight;
 if(!parkedInteraction(f.returning,f.landed,f.failed,a.transfer.active||a.transfer.arrived)){
  terminalTow_={};inlandTransport_={};upperHandling_={};terminalService_.clearMission();boosterService_.clearMission();boosterServiceOpen_=false;terminalServiceOpen_=false;scene3d_.setTerminalServicePhase(terminalService_.phase);return;
 }
 if(!atlasReady_||coverOpen_)return;
 if(boosterService_.busy())boosterService_.update(f,dt,boosterServiceClear());
 if(f.separated&&!a.active){scene3d_.setBoosterWorld(boosterWorldPose(f));scene3d_.rememberBooster(recoveredBoosterPose(f.planet,f.booster,f.separationTime));}
 terminalService_.update(f,scene3d_.recoveryCrewArrived()&&(!f.crewCaptured||(!a.active&&towerAccess_.phase==TowerAccess::Ground)),dt);
 if(upperHandling_.active()&&!a.active){
  auto previous=upperHandling_.phase;if(upperHandling_.assembling())upperHandling_.updateAssembly(f,terminalService_,boosterService_,dt,[&](double x,double z){return stackHandlingClear(x,z);});else upperHandling_.update(f,dt,[&](double x,double z){return upperHandlingClear(x,z);});
  auto q=surfaceFlightPosition(f.planet,f.p,f.time);scene3d_.setUpperCarrier(flightMapPosition(),float(q.y),f.crewArms,float(q.y-recoveryGround(crewCaptureTower.x,crewCaptureTower.z)));
  scene3d_.setStackGantry(upperHandling_);
  if(previous!=upperHandling_.phase)world_.newMessage(upperHandling_.status());
 }
 if(terminalTow_.active()&&!a.active&&parkedSpacecraft_&&world_.state.story==Story::Cruise){
  terminalTow_.update(f,dt,[&](TowPose pose){
   const Vector2 q{float(eleeveon::engine::region::metresToAtlas(pose.x)),float(eleeveon::engine::region::metresToAtlas(pose.z))};
   return std::hypot(cruisePosition_.x-q.x,cruisePosition_.y-q.y)>220.f&&atlas_.walkable(q,70.f)&&scene3d_.terminalTowClear(float(pose.x),float(pose.z));
  });
  auto craft=flightMapPosition();auto tug=terminalTowPose(terminalTow_.distance+12.);
  scene3d_.setTerminalTow(craft,f.groundHeading,{float(eleeveon::engine::region::metresToAtlas(tug.x)),float(eleeveon::engine::region::metresToAtlas(tug.z))},tug.heading,terminalTow_.active());
  if(terminalTow_.staged())world_.newMessage("Spacecraft staged. Inland transport and launch assembly still required.");
 }
 if(inlandTransport_.active()&&!a.active&&parkedSpacecraft_&&world_.state.story==Story::Cruise){
  inlandTransport_.update(f,dt,[&](InlandPose pose){auto q=inlandAtlas(pose);return std::hypot(cruisePosition_.x-q.x,cruisePosition_.y-q.z)>220.f&&atlas_.walkable({q.x,q.z},85.f)&&scene3d_.terminalTowClear(float(pose.x),float(pose.z));});
  auto tug=inlandAtlas(inlandPose(inlandTransport_.distance+12.));
  scene3d_.setTerminalTow(flightMapPosition(),f.groundHeading,{tug.x,tug.z},inlandPose(inlandTransport_.distance+12.).heading,inlandTransport_.active(),float(inlandDeck(inlandTransport_.distance)),float(inlandDeck(inlandTransport_.distance+12.)));
  if(inlandTransport_.received())world_.newMessage("Spacecraft received at East Coastal bay. Awaiting final launch-complex transport.");
 }
 scene3d_.setTerminalServicePhase(terminalService_.phase,terminalService_.progress(f));
}
namespace {
Rectangle serviceWindow(){float w=std::min(560.f,float(GetScreenWidth()-24)),h=std::min(350.f,float(GetScreenHeight()-24));return {(GetScreenWidth()-w)/2,(GetScreenHeight()-h)/2,w,h};}
Rectangle serviceClose(Rectangle r){return {r.x+r.width-94,r.y+12,80,30};}
Rectangle serviceRequest(Rectangle r){return {r.x+18,r.y+r.height-52,r.width-36,36};}
}
void Game::inputTerminalService(){
 using namespace eleeveon::engine::space;
 auto r=serviceWindow();bool click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);auto m=GetMousePosition();
 if(IsKeyPressed(KEY_ESCAPE)||(click&&CheckCollisionPointRec(m,serviceClose(r)))){terminalServiceOpen_=false;boosterServiceOpen_=false;return;}
 if(boosterServiceOpen_){if(IsKeyPressed(KEY_ENTER)||(click&&CheckCollisionPointRec(m,serviceRequest(r))))boosterService_.request(aerospace_.flight,boosterServiceNearby()&&boosterServiceClear());return;}
 if(IsKeyPressed(KEY_ENTER)||(click&&CheckCollisionPointRec(m,serviceRequest(r)))){
  if(terminalService_.phase==TerminalService::Phase::Ready){
   if(aerospace_.flight.vehicle==reusableStarship){auto& f=aerospace_.flight;auto q=surfaceFlightPosition(f.planet,f.p,f.time);bool clear=terminalServiceNearby()&&upperHandlingClear(q.x,q.z);bool accepted=upperHandling_.phase==UpperStageHandling::LaunchBay?upperHandling_.requestAssembly(f,terminalService_,boosterService_,terminalServiceNearby()&&stackHandlingClear(q.x,q.z)&&stackHandlingClear(boosterLandingSite.x,boosterLandingSite.z)):upperHandling_.phase==UpperStageHandling::Idle?upperHandling_.request(f,terminalService_,towerAccess_,clear):upperHandling_.phase==UpperStageHandling::Received?upperHandling_.dispatchOnward(f,clear,[&](double x,double z){return atlas_.walkable({float(eleeveon::engine::region::metresToAtlas(x)),float(eleeveon::engine::region::metresToAtlas(z))},55.f);}):upperHandling_.dispatch(f,clear);if(accepted){terminalServiceOpen_=false;world_.newMessage(upperHandling_.status());}else world_.newMessage("Upper-stage handling unavailable - clear the 18 m perimeter");return;}
   if(!aerospace_.flight.runwayRecovery())return;
   if(terminalTow_.staged()&&inlandTransport_.phase==InlandTransport::Phase::Idle){
    if(inlandTransport_.request(aerospace_.flight,terminalTow_,!aerospace_.active&&terminalServiceNearby(),[&](InlandPose p){auto q=inlandAtlas(p);return atlas_.walkable({q.x,q.z},95.f);})){terminalServiceOpen_=false;world_.newMessage("Heavy transfer assigned. Keep clear of the transport bridge.");}
    else world_.newMessage("Heavy transfer unavailable: staging, fuel or corridor clearance failed.");
   }else if(terminalTow_.request(aerospace_.flight,terminalService_,scene3d_.recoveryCrewArrived(),!aerospace_.active&&terminalServiceNearby())){terminalServiceOpen_=false;world_.newMessage("Tow assigned. Keep clear of the service road.");}
  }else terminalService_.request(aerospace_.flight,scene3d_.recoveryCrewArrived()&&(!aerospace_.flight.crewCaptured||(!aerospace_.active&&towerAccess_.phase==TowerAccess::Ground)));
 }
}
void Game::drawTerminalService()const{
 using namespace eleeveon::engine::space;
 if(!terminalServiceOpen_)return;auto r=serviceWindow();auto& f=aerospace_.flight;const auto& service=terminalService_;
 DrawRectangle(0,0,GetScreenWidth(),GetScreenHeight(),Fade(BLACK,.48f));DrawRectangleRounded(r,.035f,6,{14,30,43,250});
 if(boosterServiceOpen_){const auto& b=boosterService_;int x=int(r.x+18),y=int(r.y+18);DrawText("FIRST-STAGE RECOVERY SERVICE",x,y,18,SKYBLUE);DrawRectangleRec(serviceClose(r),{39,80,104,255});DrawText("Close",int(serviceClose(r).x+8),int(serviceClose(r).y+9),14,WHITE);y+=46;
 auto line=[&](const char* value,Color c=RAYWHITE){DrawText(value,x,y,14,c);y+=27;};line(vehicles[f.vehicle].name);line(b.status(),SKYBLUE);line(TextFormat("Booster fuel: %.0f / %.0f kg",f.booster.fuel,f.booster.capacity));line(TextFormat("Depot: %.0f kg | Transferred: %.0f kg",b.stock,b.transferred));line(b.busy()&&!boosterServiceClear()?"Safety hold - keep recovery pad clear":componentsServiced(f,service,b)?"Both stages serviced; assembly pending":"No launch clearance - assembly required",LIGHTGRAY);
 DrawRectangle(x,y,int(r.width-36),12,DARKGRAY);DrawRectangle(x,y,int((r.width-36)*b.progress(f)),12,SKYBLUE);auto button=serviceRequest(r);bool enabled=b.phase==BoosterService::Idle&&boosterServiceNearby()&&boosterServiceClear();DrawRectangleRec(button,enabled?Color{39,80,104,255}:Color{49,58,65,255});DrawText(enabled?"Enter / click: inspect and service booster":"Service status shown above",int(button.x+8),int(button.y+9),14,WHITE);return;}

 int x=int(r.x+18),y=int(r.y+17);DrawText("AEROSPACE TERMINAL",x,y,20,SKYBLUE);
 auto paint=[](Rectangle b,const char* label,bool enabled){DrawRectangleRec(b,enabled?Color{39,80,104,255}:Color{49,58,65,255});DrawText(label,int(b.x+8),int(b.y+9),14,enabled?RAYWHITE:GRAY);};
 paint(serviceClose(r),"Close",true);
 int fs=std::max(12,std::min(17,int(r.width/32)));y+=43;
 auto line=[&](const char* value,Color c=RAYWHITE){DrawText(value,x,y,fs,c);y+=28;};
 line(vehicles[f.vehicle].name);line(service.status(),service.phase==TerminalService::Phase::Ready?LIME:SKYBLUE);
 line(TextFormat("Upper tank: %.0f / %.0f kg",f.fuel,f.stageSpec(1).propellant));
 line(TextFormat("Heat shield: %.1f%% | Depot: %.0f kg",f.shield*100.,service.stock));
 line(TextFormat("Transferred: %.0f kg | Serviced: %u",service.transferred,service.completed));
 float barWidth=r.width-36;DrawRectangle(x,y,int(barWidth),12,{45,63,76,255});DrawRectangle(x,y,int(barWidth*service.progress(f)),12,SKYBLUE);y+=25;
 if(upperHandling_.engaged())line(upperHandling_.status(),LIGHTGRAY);
 else if(inlandTransport_.phase!=InlandTransport::Phase::Idle)line(inlandTransport_.active()?TextFormat("%s | %.0f m left",inlandTransport_.status(),inlandLength-inlandTransport_.distance):inlandTransport_.status(),LIGHTGRAY);
 else if(!f.runwayRecovery()&&service.phase==TerminalService::Phase::Ready)line("Ground servicing complete; transport pending.",LIGHTGRAY);
 else if(terminalService_.phase==TerminalService::Phase::Ready)line(terminalTow_.active()?TextFormat("%s | %.0f m left",terminalTow_.status(),eleeveon::engine::space::towLength-terminalTow_.distance):terminalTow_.status(),LIGHTGRAY);
 else line("No launch clearance: servicing required.",LIGHTGRAY);
 const bool enabled=service.phase==TerminalService::Phase::Idle&&TerminalService::eligible(f,scene3d_.recoveryCrewArrived()&&(!f.crewCaptured||(!aerospace_.active&&towerAccess_.phase==TowerAccess::Ground)));
 const bool towEnabled=f.runwayRecovery()&&service.phase==TerminalService::Phase::Ready&&terminalTow_.phase==TerminalTow::Phase::Idle&&!aerospace_.active&&terminalServiceNearby();
 const bool transferEnabled=f.runwayRecovery()&&service.phase==TerminalService::Phase::Ready&&terminalTow_.staged()&&inlandTransport_.phase==InlandTransport::Phase::Idle&&!aerospace_.active&&terminalServiceNearby();
 const auto q=surfaceFlightPosition(f.planet,f.p,f.time);const bool upperEnabled=f.vehicle==reusableStarship&&service.phase==TerminalService::Phase::Ready&&terminalServiceNearby()&&upperHandlingClear(q.x,q.z)&&(upperHandling_.phase==UpperStageHandling::Idle||upperHandling_.phase==UpperStageHandling::OnCarrier||upperHandling_.phase==UpperStageHandling::Received);
 if(f.vehicle==reusableStarship&&service.phase==TerminalService::Phase::Ready){if(upperHandling_.phase==UpperStageHandling::LaunchBay){bool ready=componentsServiced(f,service,boosterService_)&&terminalServiceNearby()&&stackHandlingClear(q.x,q.z)&&stackHandlingClear(boosterLandingSite.x,boosterLandingSite.z);paint(serviceRequest(r),ready?"Enter / click: assemble recovered stages":"Service both stages and clear assembly zone",ready);return;}paint(serviceRequest(r),upperEnabled?(upperHandling_.phase==UpperStageHandling::Idle?"Enter / click: lower onto carrier":upperHandling_.phase==UpperStageHandling::Received?"Enter / click: transfer to launch-side bay":"Enter / click: transfer to local staging bay"):"Handling status shown above - clear perimeter",upperEnabled);return;}
 paint(serviceRequest(r),transferEnabled?"Enter / click: transfer to East Coastal bay":enabled?"Enter / click: request inspection and refuelling":towEnabled?"Enter / click: tow to staging bay":service.phase==TerminalService::Phase::Ready&&aerospace_.active?"Disembark before requesting tow":f.crewCaptured&&aerospace_.active?"Disembark via lift before servicing":!f.runwayRecovery()&&service.phase==TerminalService::Phase::Ready?"Ground servicing complete":"Service request unavailable",enabled||towEnabled||transferEnabled);
}
void Game::inputFlightSurfaceMap(float dt){
 if(IsKeyPressed(KEY_ESCAPE)){mapOpen_=false;return;}
 if(!mapView_.initialized||IsKeyPressed(KEY_R))mapView_.reset(Atlas::Width,Atlas::Height);
 if(IsKeyPressed(KEY_HOME)){auto p=trackedFlightMapPosition();mapView_.x=p.x;mapView_.y=p.y;}
 if(IsKeyPressed(KEY_EQUAL))mapView_.scroll(1);if(IsKeyPressed(KEY_MINUS))mapView_.scroll(-1);
 float w=float(GetScreenWidth()),h=float(GetScreenHeight());Rectangle bounds{25,62.5f,w-50,h-125};
 mapControls_.input(mapView_,bounds,dt,Atlas::Width,Atlas::Height,false);
}
void Game::drawFlightSurfaceMap()const{
 int w=GetScreenWidth(),h=GetScreenHeight();ClearBackground({32,48,55,255});
 auto view=mapView_;if(!view.initialized)view.reset(Atlas::Width,Atlas::Height);view.underground=false;view.marked=false;
 Rectangle bounds{25,62.5f,float(w-50),float(h-125)};atlas_.drawMap(bounds,trackedFlightMapPosition(),view);
 const auto q=eleeveon::engine::space::boosterWorldPose(aerospace_.flight);
 if(q.local){using namespace eleeveon::engine;auto at=[&](double x,double z){auto p=view.worldToScreenOffset(float(region::metresToAtlas(x)),float(region::metresToAtlas(z)),view.scale(bounds.width,bounds.height,Atlas::Width,Atlas::Height));return Vector2{bounds.x+bounds.width/2+p.x,bounds.y+bounds.height/2+p.y};};
  auto craft=at(q.contact.x,q.contact.z),site=at(space::boosterLandingSite.x,space::boosterLandingSite.z);
  BeginScissorMode(int(bounds.x),int(bounds.y),int(bounds.width),int(bounds.height));
  if(!q.secured&&!q.failed)DrawLineEx(craft,site,2,ORANGE);DrawCircleLines(int(site.x),int(site.y),9,YELLOW);DrawCircleV(craft,5,ORANGE);
  DrawText(q.secured?"Recovered booster":"First-stage booster",int(craft.x)+8,int(craft.y)-12,13,WHITE);EndScissorMode();
 }mapControls_.draw(view,bounds);
 drawNavigationFix(bounds,trackedFlightMapPosition(),aerospace_.trackBooster&&q.local?q.contact.y:aerospace_.flight.altitude(),((world_.state.day-1)*1440.+world_.state.minute)*60.,false);
 text("ZEVOTU GPS SURFACE MAP",32,16,20,WHITE);text(aerospace_.trackBooster?"First stage | live recovery position":"Spacecraft position | surface geography",32,40,14,WHITE);
 text(eleeveon::mobile::hint("Left drag: pan | Right drag / Shift+wheel: rotate | Home: spacecraft | Tab / Esc: close","Drag: pan | Two-finger twist: rotate | Home: spacecraft | Tab / Esc: close"),32,h-31,14,WHITE);
}
bool Game::speedometerAvailable()const{
 if(coverOpen_||mapOpen_||panel_!=Panel::None||terminalServiceOpen_)return false;
 if(!aerospace_.active)return scene3d_.driving()||(terrainSurvey_.civilArrival&&terrainSurvey_.groundPlay.driving&&!surveyGPSOpen_);
 const auto& a=aerospace_;
 return !aerospaceMapOnly_&&!a.chart&&!a.help&&!a.picker&&!a.suitPicker&&!a.destinationPicker&&!a.surface.active&&!a.astronaut.outside&&!a.stationInterior.active&&!a.shell.popup&&!a.hud.editing;
}
eleeveon::engine::SpeedReading Game::speedometerReading()const{
 using namespace eleeveon::engine;using namespace eleeveon::engine::space;
 if(!aerospace_.active)return terrainSurvey_.civilArrival&&terrainSurvey_.groundPlay.driving?terrainSurvey_.groundPlay.reading():scene3d_.speedometerReading();
 const auto& a=aerospace_;const auto& f=a.flight;
 if(a.trackBooster&&f.separated){auto q=space::boosterWorldPose(f);return {q.secured?SpeedReference::Surface:SpeedReference::Air,q.speed,500.,false};}
 if(a.ascent.active())return {SpeedReference::Destination,norm(a.ascent.v),400.,false};
 if(a.descent.active)return {SpeedReference::Destination,a.descent.orbital?norm(a.descent.v):std::hypot(a.descent.speed,a.descent.horizontal),400.,false};
 if(a.descent.landed||a.descent.failed)return {SpeedReference::Surface,0.,200.,false};
 if(a.transfer.active){if(!a.execution.departed)return {SpeedReference::Orbit,f.speed(),10.,false,!a.execution.homeward};return {SpeedReference::Transfer,norm(a.execution.trajectory.velocity),10.,false};}
 if(a.transfer.arrived){if(a.execution.parking.valid)return {SpeedReference::Orbit,norm(a.execution.parking.v),10.,false};return {SpeedReference::Transfer,norm(a.execution.trajectory.velocity),10.,false,a.execution.captured};}
 if(f.docked||f.rendezvous)return {SpeedReference::Docking,f.relativeSpeed(),2.,false};
 if(marineRecovery_.aboard())return {SpeedReference::Water,marineRecovery_.speed,20.,false};
 if(f.landed||!f.launched)return {SpeedReference::Surface,0.,200.,false};
 if(f.runwayLaunch==space::Flight::RunwayRoll)return {SpeedReference::Surface,f.airSpeed(),500.,false};
 if(f.shuttleTaxi||f.shuttleRollout)return {SpeedReference::Surface,f.airSpeed(),200.,false};
 if(!f.orbit&&f.altitude()<100000.)return {SpeedReference::Air,f.airSpeed(),500.,false};
 return {SpeedReference::Orbit,f.speed(),10.,false};
}
void Game::input(float dt){
 namespace planet=eleeveon::engine::planet;namespace region=eleeveon::engine::region;namespace ag=planet::aviation_global;
 auto& journey=terrainSurvey_.flightPreview;
 // Free flight uses the ordinary aircraft controller at every airport. The
 // legacy connected journey remains available only as an isolated preview.
 if(scene3d_.remoteFlight()){
  auto geo=scene3d_.civilGeo();double epoch=((world_.state.day-1)*1440.+world_.state.minute)*60.;Rectangle bounds{25,62.5f,float(GetScreenWidth()-50),float(GetScreenHeight()-125)};
  auto m=GetMousePosition();bool click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);float w=float(GetScreenWidth());auto mini=minimapBounds();
  if(surveyGPSOpen_&&globalGPS_.searching){globalGPS_.searchInput();return;}
  if(IsKeyPressed(KEY_TAB)||(click&&(hit(m,w-144-eleeveon::mobile::controlInset(GetScreenWidth(),GetScreenHeight()),8,65,33)||CheckCollisionPointRec(m,mini)))){surveyGPSOpen_=!surveyGPSOpen_;if(surveyGPSOpen_)globalGPS_.open(geo);else globalGPS_.close();return;}
  if(surveyGPSOpen_){if(IsKeyPressed(KEY_ESCAPE)){surveyGPSOpen_=false;globalGPS_.close();}else globalGPS_.input(bounds,geo);return;}
  if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_M)||(click&&hit(m,w-72-eleeveon::mobile::controlInset(GetScreenWidth(),GetScreenHeight()),8,64,33))){if(panel_==Panel::None)open(Panel::Menu);else panel_=Panel::None;return;}
  if(IsKeyPressed(KEY_Q)||(click&&(!eleeveon::mobile::compactHud()&&hit(m,w-216,8,65,33)))){if(panel_==Panel::Quick)panel_=Panel::None;else open(Panel::Quick);return;}
  if(panel_!=Panel::None)return;
  if(IsKeyPressed(KEY_F11)||(click&&(!eleeveon::mobile::compactHud()&&hit(m,w-144,47,65,30)))){ToggleFullscreen();return;}
  if(IsKeyPressed(KEY_N)||(click&&(!eleeveon::mobile::compactHud()&&hit(m,w-72,47,64,30)))){musicEnabled_=!musicEnabled_;return;}
  if(click&&(!eleeveon::mobile::active&&hit(m,mini.x,mini.y-32,30,28))){minimapSize_=std::max(0,minimapSize_-1);return;}
  if(click&&(!eleeveon::mobile::active&&hit(m,mini.x+34,mini.y-32,30,28))){minimapSize_=std::min(4,minimapSize_+1);return;}
  if(click&&(!eleeveon::mobile::active&&hit(m,mini.x+70,mini.y-32,std::max(30.f,mini.width-70),28))){draggingMap_=true;mapDragOffset_={m.x-mini.x,m.y-mini.y};}
  if(draggingMap_){if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)){preferences_.mapX=std::clamp((m.x-mapDragOffset_.x-12)/std::max(1.f,w-mini.width-24),0.f,1.f);preferences_.mapY=std::clamp((m.y-mapDragOffset_.y-116)/std::max(1.f,GetScreenHeight()-mini.height-220),0.f,1.f);}else{draggingMap_=false;preferences_.save("labadi-player.cfg");}return;}
  if(speedometer_.input(speedometerAvailable()))return;
  if(IsKeyPressed(KEY_F2))navigation_.headingUp=!navigation_.headingUp;
  if(IsKeyPressed(KEY_F3))navigation_.automatic=!navigation_.automatic;
  if(CheckCollisionPointRec(m,mini))navigation_.zoom(GetMouseWheelMove());
  scene3d_.input(dt,CheckCollisionPointRec(m,mini));planet::Geo exit;
  bool disembarked=scene3d_.stepRegional(atlas_,cruisePosition_,dt,epoch,exit);world_.advanceMinutes(scene3d_.civilMinutes());
  if(disembarked){auto& survey=terrainSurvey_.survey;terrainSurvey_.leave();terrainSurvey_.civilArrival=true;survey.location=exit;survey.active=true;survey.region=std::clamp(planet::geography(exit).continent-1,0,5);survey.heading=scene3d_.civilHeading();survey.pitch=0;survey.status="Aircraft parked - E to reboard";survey.cache.request(planet::stream::address(eleeveon::engine::global::unit(exit)).key);survey.cache.pump(survey.planet);auto contact=survey.cache.sample(survey.planet,exit);if(contact.ready&&contact.solid&&!contact.authored)survey.location.alt=contact.altitude;terrainSurvey_.distant.request(planet::stream::address(eleeveon::engine::global::unit(exit)).key);}
  return;
 }
 if(terrainSurvey_.civilArrival&&terrainSurvey_.survey.active){
  using namespace eleeveon::engine;auto& sv=terrainSurvey_.survey;auto& gp=terrainSurvey_.groundPlay;auto geo=sv.location;auto m=GetMousePosition();bool click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);float w=float(GetScreenWidth());auto mini=minimapBounds();Rectangle bounds{25,62.5f,w-50,float(GetScreenHeight()-125)};
  if(surveyGPSOpen_){if(globalGPS_.searching){globalGPS_.searchInput();return;}if(IsKeyPressed(KEY_TAB)||IsKeyPressed(KEY_ESCAPE)){surveyGPSOpen_=false;globalGPS_.close();}else globalGPS_.input(bounds,geo);return;}
  auto gps=[&](){panel_=Panel::None;surveyGPSOpen_=true;globalGPS_.open(geo);globalGPS_.chart.span=3500.;globalGPS_.dirty=true;};
  if(panel_!=Panel::None){
   if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_M)||IsKeyPressed(KEY_Q)||IsKeyPressed(KEY_X)){panel_=Panel::None;return;}
   if(panel_==Panel::Help){if(IsKeyPressed(KEY_RIGHT))++scroll_;if(IsKeyPressed(KEY_LEFT))scroll_=std::max(0,scroll_-1);return;}
   int digit=0;for(int i=1;i<=7;++i)if(IsKeyPressed(KEY_ONE+i-1))digit=i;
   if(click){float scale=std::min(w/1024.f,float(GetScreenHeight())/640.f);m.x=(m.x-(w-1024*scale)/2)/scale;m.y=(m.y-(GetScreenHeight()-640*scale)/2)/scale;if(hit(m,777,82,113,38)){panel_=Panel::None;return;}if(hit(m,146,145,700,7*42))digit=int((m.y-145)/42)+1;}
   if(panel_==Panel::QuickVehicles){if(digit==7)open(Panel::Quick);else if(digit>=1&&digit<=6){if(gp.spawn(sv,digit-1,[&](planet::Geo q,const VehicleDesign& d){return !scene3d_.remoteParked()||global::distance(q,scene3d_.civilGeo())>7.+d.length*.5;}))panel_=Panel::None;else world_.newMessage("Vehicle unavailable: stop and exit or find clear ground.");}return;}
   if(panel_==Panel::Quick||panel_==Panel::Menu){if(digit==1)open(Panel::QuickVehicles);else if(digit==2)gps();else if(digit==3)open(Panel::Help);else if(digit==4)panel_=Panel::None;return;}
   panel_=Panel::None;return;
  }
  if(IsKeyPressed(KEY_TAB)||(click&&(hit(m,w-144-eleeveon::mobile::controlInset(GetScreenWidth(),GetScreenHeight()),8,65,33)||CheckCollisionPointRec(m,mini)))){gps();return;}
  if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_M)||(click&&hit(m,w-72-eleeveon::mobile::controlInset(GetScreenWidth(),GetScreenHeight()),8,64,33))){open(Panel::Menu);return;}
  if(IsKeyPressed(KEY_Q)||(click&&(!eleeveon::mobile::compactHud()&&hit(m,w-216,8,65,33)))){open(Panel::Quick);return;}
  if(IsKeyPressed(KEY_F11)||(click&&(!eleeveon::mobile::compactHud()&&hit(m,w-144,47,65,30)))){ToggleFullscreen();return;}
  if(IsKeyPressed(KEY_N)||(click&&(!eleeveon::mobile::compactHud()&&hit(m,w-72,47,64,30)))){musicEnabled_=!musicEnabled_;return;}
  if(click&&(!eleeveon::mobile::active&&hit(m,mini.x,mini.y-32,30,28))){minimapSize_=std::max(0,minimapSize_-1);return;}
  if(click&&(!eleeveon::mobile::active&&hit(m,mini.x+34,mini.y-32,30,28))){minimapSize_=std::min(4,minimapSize_+1);return;}
  if(click&&(!eleeveon::mobile::active&&hit(m,mini.x+70,mini.y-32,std::max(30.f,mini.width-70),28))){draggingMap_=true;mapDragOffset_={m.x-mini.x,m.y-mini.y};}
  if(draggingMap_){if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)){preferences_.mapX=std::clamp((m.x-mapDragOffset_.x-12)/std::max(1.f,w-mini.width-24),0.f,1.f);preferences_.mapY=std::clamp((m.y-mapDragOffset_.y-116)/std::max(1.f,GetScreenHeight()-mini.height-220),0.f,1.f);}else{draggingMap_=false;preferences_.save("labadi-player.cfg");}return;}
  if(speedometer_.input(speedometerAvailable()))return;
  if(IsKeyPressed(KEY_F2))navigation_.headingUp=!navigation_.headingUp;
  if(IsKeyPressed(KEY_F3))navigation_.automatic=!navigation_.automatic;
  if(CheckCollisionPointRec(m,mini))navigation_.zoom(GetMouseWheelMove());else gp.zoom=std::clamp(gp.zoom*std::pow(1.1,-GetMouseWheelMove()),.6,2.5);
  if(!gp.driving){bool debug=IsKeyDown(KEY_LEFT_ALT)&&IsKeyPressed(KEY_F10);bool board=IsKeyPressed(KEY_E);bool carNear=gp.parked&&global::distance(geo,gp.parkedAt)<6.;if((debug||(board&&!carNear))&&scene3d_.boardRegional(geo,debug)){terrainSurvey_.leave();surveyGPSOpen_=false;return;}}
  terrainSurvey_.worldEpoch=((world_.state.day-1)*1440.+world_.state.minute)*60.;
  terrainSurvey_.input(dt,[&](planet::Geo q,const VehicleDesign& d){return !scene3d_.remoteParked()||global::distance(q,scene3d_.civilGeo())>7.+d.length*.5;});world_.tick(dt);return;
 }
 if(terrainSurvey_.survey.active&&!terrainSurvey_.flightPreview.active&&!terrainSurvey_.cabinPreview&&!surveyGPSOpen_){
  bool debug=IsKeyDown(KEY_LEFT_ALT)&&IsKeyPressed(KEY_F10);bool board=IsKeyPressed(KEY_E);
  if((debug||board)&&scene3d_.boardRegional(terrainSurvey_.survey.location,debug)){terrainSurvey_.leave();surveyGPSOpen_=false;return;}
 }

 if(journey.connected&&journey.active&&IsKeyDown(KEY_LEFT_CONTROL)&&IsKeyPressed(KEY_ESCAPE)&&(journey.flight.state==ag::State::TerrainConflict||journey.flight.state==ag::State::ForcedContact||journey.arrival.phase==ag::RunwayArrival::Phase::EmergencyStopped||journey.departure.phase==ag::RunwayDeparture::Phase::Rejected||journey.arrival.phase==ag::RunwayArrival::Phase::Rejected)){terrainSurvey_.leave();surveyGPSOpen_=false;world_.newMessage("Failed journey abandoned. Restored Averon checkpoint, not a successful arrival.");return;}
 if(journey.connected&&journey.active&&!journey.connectedPlanning&&journey.arrival.phase==ag::RunwayArrival::Phase::Parked&&journey.flight.route.to==0&&IsKeyPressed(KEY_E)){
  planet::Geo q;if(ag::authoredRampExit(journey.flight,q)){auto p=planet::geoToAtlas(planet::Planet{},q);Vector2 target{float(region::metresToAtlas(p.x)),float(region::metresToAtlas(p.z))};if(atlas_.walkable(target,7.f)&&std::abs(scene3d_.ground(atlas_,target,true)-q.alt)<1.){cruisePosition_=target;scene3d_.resetForDisembarkation();scene3d_.updatePhysics(atlas_,cruisePosition_,true,0.f);journey.active=false;terrainSurvey_.choosing=false;terrainSurvey_.survey.end();surveyGPSOpen_=false;world_.newMessage("Arrived in Averon. E at the intercontinental stand to choose your next flight.");return;}}journey.safetyNotice="Averon exit obstructed - remain aboard";return;
 }
 const bool gateClear=atlasReady_&&!parkedSpacecraft_&&!aerospace_.active&&!terminalTow_.active()&&!inlandTransport_.active()&&!terminalServiceOpen_;
 const bool atMain=!terrainSurvey_.active()&&world_.state.story==Story::Cruise;
 auto gate=(journey.connected&&journey.arrival.phase==ag::RunwayArrival::Phase::Parked&&journey.flight.route.to==0)?journey.flight:ag::gateAircraft(0,journey.gateType);
 bool showGate=gateClear&&atMain&&!scene3d_.flying();
 scene3d_.setIntercontinentalGate(showGate,gate);
 if(showGate&&!coverOpen_&&!mapOpen_&&panel_==Panel::None&&!scene3d_.driving()&&!underground_.active()&&IsKeyPressed(KEY_E)){
  auto geo=planet::atlasToGeo(planet::Planet{},region::atlasToMetres(cruisePosition_.x),region::atlasToMetres(cruisePosition_.y),scene3d_.ground(atlas_,cruisePosition_,true));
  if(eleeveon::engine::global::distance(geo,gate.location)<10&&std::abs(geo.alt-gate.location.alt)<3){journey.close();scene3d_.setIntercontinentalGate(false,gate);auto parked=planet::geoToAtlas(planet::Planet{},gate.location);scene3d_.boardCivil(atlas_,cruisePosition_,parked.x,parked.z,planet::pi-gate.heading);world_.newMessage("Aircraft boarded. Y engine | O brake | T time pace | Tab GPS");return;}
 }
 if(terrainSurvey_.active()){
  if(!journey.active&&(terrainSurvey_.survey.active||terrainSurvey_.marineSurvey.vehicle.active)){const bool marine=terrainSurvey_.marineSurvey.vehicle.active;auto geo=marine?terrainSurvey_.marineSurvey.vehicle.location:terrainSurvey_.survey.location;Rectangle bounds{25,62.5f,float(GetScreenWidth()-50),float(GetScreenHeight()-125)};
   if(surveyGPSOpen_&&globalGPS_.searching){globalGPS_.searchInput();return;}
   if(IsKeyPressed(KEY_TAB)){surveyGPSOpen_=!surveyGPSOpen_;if(surveyGPSOpen_)globalGPS_.open(geo);else{globalGPS_.close();eleeveon::engine::planet::chart::applyWaypoint(globalGPS_.target,mapView_);}return;}
   if(surveyGPSOpen_){if(IsKeyPressed(KEY_ESCAPE)){surveyGPSOpen_=false;globalGPS_.close();eleeveon::engine::planet::chart::applyWaypoint(globalGPS_.target,mapView_);}else globalGPS_.input(bounds,geo);return;}}
  terrainSurvey_.worldEpoch=((world_.state.day-1)*1440.+world_.state.minute)*60.;terrainSurvey_.input(dt);world_.advanceMinutes(journey.journeyClock.takeMinutes());return;
 }
 if(mapOpen_&&globalGPS_.active&&globalGPS_.searching){globalGPS_.searchInput();eleeveon::engine::planet::chart::applyWaypoint(globalGPS_.target,mapView_);return;}
 if(!journey.connected&&!coverOpen_&&!aerospace_.active&&!mapOpen_&&panel_==Panel::None&&atlasReady_&&world_.state.story==Story::Cruise&&!scene3d_.driving()&&!underground_.active()&&!terminalServiceOpen_&&!terminalTow_.active()&&!inlandTransport_.active()&&IsKeyDown(KEY_LEFT_CONTROL)&&IsKeyDown(KEY_LEFT_SHIFT)&&IsKeyPressed(KEY_G)){terrainSurvey_.open();return;}
 const bool speedPointer=speedometer_.input(speedometerAvailable());
 if(terminalServiceOpen_){if(aerospace_.active&&!aerospaceMapOnly_)updateParkedRecovery(dt);inputTerminalService();return;}
 if(panel_==Panel::AudioSettings){
  constexpr int n=eleeveon::engine::AudioPreferences::count;
  float z=std::min(GetScreenWidth()/1024.f,GetScreenHeight()/640.f);Vector2 m=GetMousePosition();m.x=(m.x-(GetScreenWidth()-1024*z)/2)/z;m.y=(m.y-(GetScreenHeight()-640*z)/2)/z;
  bool click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
  if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_F4)||(click&&hit(m,775,84,116,35))){audioPreferences_.save("labadi-audio.cfg");panel_=Panel::None;return;}
  if(IsKeyPressed(KEY_UP))selected_=(selected_+n+2)%(n+3);
  if(IsKeyPressed(KEY_DOWN))selected_=(selected_+1)%(n+3);
  if(click&&hit(m,146,140,730,16*21))selected_=std::clamp(int((m.y-140)/21),0,n+2);
  int delta=int(IsKeyPressed(KEY_RIGHT))-int(IsKeyPressed(KEY_LEFT));
  if(selected_<n){audioPreferences_.adjust(selected_,delta*.05f);if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)&&hit(m,470,140+selected_*21,300,21))audioPreferences_.levels[selected_]=std::clamp((m.x-470)/300.f,0.f,1.f);}
  else if(delta||click&&hit(m,146,140+n*21,730,63)||IsKeyPressed(KEY_ENTER)){if(selected_==n)audioPreferences_.muted=!audioPreferences_.muted;else if(selected_==n+1)audioPreferences_.subtitles=!audioPreferences_.subtitles;else audioPreferences_.language=(audioPreferences_.language+(delta<0?2:1))%3;}
  if(IsKeyPressed(KEY_BACKSPACE))audioPreferences_=eleeveon::engine::AudioPreferences{};
  return;
 }
 if(IsKeyPressed(KEY_F4)&&(!coverOpen_||montageDone_)){open(Panel::AudioSettings);return;}
 if(aerospace_.active){
  auto& a=aerospace_;using Shell=eleeveon::engine::space::FlightShell;using namespace eleeveon::engine;
  if(aerospaceMapOnly_){
   if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){auto m=GetMousePosition();for(int i=eleeveon::mobile::compactHud()?1:0;i<3;++i)if(CheckCollisionPointRec(m,a.shell.button(i))){aerospaceMapOnly_=false;a.active=false;a.chart=false;mapOpen_=i==1;if(i==0)open(Panel::Quick);if(i==2)open(Panel::Menu);return;}}
   if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_TAB)){aerospaceMapOnly_=false;a.active=false;a.chart=false;mapOpen_=true;return;}
   if(IsKeyPressed(KEY_F2))a.mapLevel=(a.mapLevel+1)%3;
   a.universe.update(a.mapLevel,a.days,a.target,a.flight,a.transfer,a.execution);return;
  }
  if(upperHandling_.assembled()&&parkedSpacecraft_){
   if(towerAccess_.moving()){towerAccess_.update(dt);scene3d_.setTowerAccess(towerAccess_);return;}
   scene3d_.updateRecoveryWorld(atlas_,flightMapPosition(),dt,world_.state.minute);
   if(IsKeyPressed(KEY_L)){
    bool clear=scene3d_.terminalTowClear(float(upperHandling_.stackX),float(upperHandling_.stackZ));
    if(upperHandling_.relaunch(a.flight,terminalService_,boosterService_,towerAccess_,clear)){
     parkedSpacecraft_=false;upperHandling_={};towerAccess_={};marineRecovery_={};terminalTow_={};inlandTransport_={};terminalService_.clearMission();boosterService_.clearMission();scene3d_.clearRecoveryCrew();
     a.surfaceLaunch=true;a.recoveryExitReady=false;a.attitudeReady=false;a.warp=1;a.boosterClockBacklog=0;a.nav={};a.nextForecast=0;a.cameraMode=0;a.cabin={};a.transfer={};a.execution={};a.descent={};a.ascent={};a.surface={};a.astronaut=space::Astronaut{};a.fuelTender.cancel();a.stationInterior={};a.lunarService={};a.chart=false;a.help=false;mapOpen_=false;
     world_.newMessage("Recovered Starship launched with serviced propellant.");
    }else world_.newMessage("Launch hold - crew or pad clearance incomplete.");
   }return;
  }
  const bool parked=space::parkedInteraction(a.flight.returning,a.flight.landed,a.flight.failed,a.transfer.active||a.transfer.arrived);
  if(parked)updateParkedRecovery(dt);
  if(!a.active)return;
  if(towerAccess_.moving()){a.chart=false;a.help=false;a.shell.popup=0;mapOpen_=false;return;}
  if(marineRecovery_.aboard())a.trackBooster=false;
  const bool local=flightLocalMap();
  if(local&&a.chart){a.chart=false;mapOpen_=true;}
  if(!local&&mapOpen_){mapOpen_=false;a.chart=true;}
  const bool canReturn=!parked&&!a.fuelTender.active()&&!a.picker&&!a.suitPicker&&!a.stationInterior.active&&!a.astronaut.outside&&!a.surface.active&&!a.descent.active&&!a.ascent.active()&&!a.transfer.active&&!a.flight.docked&&(a.flight.orbit||a.transfer.arrived)&&!a.flight.returning&&!a.flight.failed;
  const Shell::Context context{local,parked,a.recoveryExitReady,canReturn,parked&&space::TerminalService::supported(a.flight),parked&&a.flight.activeRecoveryMode()==space::RecoveryMode::CapsuleOcean};
  const bool showMini=!mapOpen_&&!a.chart&&!a.help&&!a.cabin.active&&!a.stationInterior.active&&!a.surface.active&&!a.transfer.active&&!a.transfer.arrived&&!a.picker&&!a.suitPicker&&!a.destinationPicker;
  auto toggleMap=[&](){a.help=false;if(local){mapOpen_=!mapOpen_;a.chart=false;if(mapOpen_)mapView_.underground=false;}else{a.chart=!a.chart;mapOpen_=false;}};
  const auto action=speedPointer?Shell::None:a.shell.input(context,showMini);
  if(action!=Shell::None){switch(action){
   case Shell::Map:toggleMap();break;
   case Shell::Full:ToggleFullscreen();break;
   case Shell::Sound:open(Panel::AudioSettings);break;
   case Shell::Return:if(canReturn)a.requestReturn();break;
   case Shell::Camera:a.cameraMode=space::nextOrbitalCamera(a.cameraMode);if(parked)a.cabin.active=false;break;
   case Shell::HideMap:a.shell.mini=!a.shell.mini;break;
   case Shell::Help:mapOpen_=false;a.chart=false;openSpaceHelp();break;
   case Shell::Service:if(parked&&space::TerminalService::supported(a.flight)){a.help=false;a.chart=false;mapOpen_=false;terminalServiceOpen_=true;}break;
   case Shell::Exit:if(parked&&a.recoveryExitReady)exitSpacecraft();break;
   default:break;
  }return;}
  if(a.shell.popup)return;
  // Help is always accessible, even in a station, cabin or vehicle picker.
  if(IsKeyPressed(KEY_F1)){if(a.help)a.help=false;else{mapOpen_=false;a.chart=false;openSpaceHelp();}return;}
  if(a.help){
   const float bottom=float(GetScreenHeight()-76),right=float(GetScreenWidth());auto m=GetMousePosition();bool click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
   if(IsKeyPressed(KEY_ESCAPE)||(click&&hit(m,right-134,bottom,114,32)))a.help=false;
   else if(!parked&&(IsKeyPressed(KEY_LEFT)||GetMouseWheelMove()>0||(click&&hit(m,24,bottom,112,32))))a.helpPage=spaceControlPage(a.helpPage,-1);
   else if(!parked&&(IsKeyPressed(KEY_RIGHT)||GetMouseWheelMove()<0||(click&&hit(m,146,bottom,112,32))))a.helpPage=spaceControlPage(a.helpPage,1);
   return;
  }
  if(IsKeyPressed(KEY_TAB)){toggleMap();return;}
  if(mapOpen_){a.advanceTrackedSurfaceMap(dt);scene3d_.setBoosterWorld(space::boosterWorldPose(a.flight));inputFlightSurfaceMap(dt);return;}
  if(a.chart){
   if(IsKeyPressed(KEY_ESCAPE)){a.chart=false;return;}
   if(a.picker||a.suitPicker||a.stationInterior.active||a.surface.active||a.astronaut.outside||a.descent.active||a.ascent.active()||a.destinationPicker){if(IsKeyPressed(KEY_F2))a.mapLevel=(a.mapLevel+1)%3;a.universe.update(a.mapLevel,a.days,a.target,a.flight,a.transfer,a.execution);return;}
  }
  if(parked&&IsKeyPressed(KEY_ESCAPE)){a.chart=false;a.shell.popup=0;return;}
  a.update(dt,speedPointer);
  const auto boosterPose=space::boosterWorldPose(a.flight);scene3d_.setBoosterWorld(boosterPose);
  if(a.trackBooster&&boosterPose.local&&atlasReady_)scene3d_.updateRecoveryWorld(atlas_,trackedFlightMapPosition(),dt,world_.state.minute);
  if(parked&&a.recoveryExitReady&&!a.hud.editing&&!a.chart&&a.pressed(KEY_E)){exitSpacecraft();return;}
  if(!a.active){mapOpen_=false;a.shell.popup=0;return;}
  if(atlasReady_&&a.flight.returning&&!a.flight.failed&&!a.transfer.active&&!a.transfer.arrived&&(!parked||marineRecovery_.aboard())){
   auto q=space::surfaceFlightPosition(a.flight.planet,a.flight.p,a.flight.time);
   if(region::inTarget({q.x,q.z})&&q.y<space::recoveryWorldHeight){Vector2 focus=flightMapPosition();scene3d_.updateRecoveryWorld(atlas_,focus,dt,world_.state.minute);}
  }
  if(flightLocalMap()&&a.chart){a.chart=false;mapOpen_=true;mapView_.underground=false;}
  return;
 }
 if(!coverOpen_&&panel_==Panel::None&&!mapOpen_&&atlasReady_&&world_.state.story==Story::Cruise&&!scene3d_.driving()&&!underground_.active()&&parkedSpacecraft_&&upperHandling_.assembled()&&IsKeyPressed(KEY_E)&&!IsKeyDown(KEY_LEFT_SHIFT)&&!IsKeyDown(KEY_RIGHT_SHIFT)){
  using namespace eleeveon::engine;auto& a=aerospace_;space::TowerAccess access;
  if(upperHandling_.prepareCrew(a.flight,terminalService_,boosterService_,access,[&](double x,double z){return atlas_.walkable({float(region::metresToAtlas(x)),float(region::metresToAtlas(z))},12.f);})&&std::hypot(region::atlasToMetres(cruisePosition_.x)-access.exit.x,region::atlasToMetres(cruisePosition_.y)-access.exit.z)<3.){
   towerAccess_=access;towerAccess_.beginBoard();scene3d_.setTowerAccess(towerAccess_);a.active=true;a.chart=false;a.help=false;a.trackBooster=false;a.cabin.active=false;a.shell.popup=0;a.cameraMode=0;return;
  }
  if(terminalServiceNearby()){world_.newMessage("Walk to the launch crew lift, 13 m south of the stack, then press E.");return;}
 }
 if(!coverOpen_&&panel_==Panel::None&&!mapOpen_&&boosterServiceNearby()&&IsKeyPressed(KEY_E)&&(IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT))){boosterServiceOpen_=terminalServiceOpen_=true;return;}
 if(!coverOpen_&&panel_==Panel::None&&!mapOpen_&&terminalServiceNearby()&&eleeveon::engine::space::TerminalService::supported(aerospace_.flight)&&IsKeyPressed(KEY_E)&&(IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT))){terminalServiceOpen_=true;return;}
 if(!coverOpen_&&panel_==Panel::None&&!mapOpen_&&atlasReady_&&world_.state.story==Story::Cruise&&!scene3d_.driving()&&parkedSpacecraft_&&IsKeyPressed(KEY_E)){
  const auto p=flightMapPosition();if(std::hypot(cruisePosition_.x-p.x,cruisePosition_.y-p.y)<=150.f){if(upperHandling_.engaged()){terminalServiceOpen_=true;return;}if(terminalService_.busy()){world_.newMessage("Wait for the service team to complete work before reboarding.");return;}if(aerospace_.flight.crewCaptured){auto q=towerAccess_.exit;if(std::hypot(cruisePosition_.x-float(region::metresToAtlas(q.x)),cruisePosition_.y-float(region::metresToAtlas(q.z)))>25.f){world_.newMessage("Walk to the tower lift entrance to reboard.");return;}if(terminalService_.busy()||!towerAccess_.beginBoard())return;scene3d_.setTowerAccess(towerAccess_);}if(terminalTow_.phase!=eleeveon::engine::space::TerminalTow::Phase::Idle){terminalServiceOpen_=true;return;}aerospace_.active=true;aerospace_.chart=false;aerospace_.help=false;aerospace_.trackBooster=false;aerospace_.cabin.active=false;aerospace_.shell.popup=0;aerospace_.cameraMode=0;return;}
 }
 if(!coverOpen_&&panel_==Panel::None&&!mapOpen_&&atlasReady_&&world_.state.story==Story::Cruise&&!scene3d_.driving()&&std::hypot(cruisePosition_.x-31000.f,cruisePosition_.y-16000.f)<180.f&&IsKeyPressed(KEY_E)){if(parkedSpacecraft_&&upperHandling_.engaged()){world_.newMessage("Recovered Starship assembly retained; use its service interface.");return;}if(terminalTow_.active()||inlandTransport_.active()||boosterService_.busy()||upperHandling_.active()){world_.newMessage("Wait for the active transport to finish.");return;}parkedSpacecraft_=false;towerAccess_={};marineRecovery_={};terminalTow_={};inlandTransport_={};upperHandling_={};terminalService_.clearMission();boosterService_.clearMission();boosterServiceOpen_=false;terminalServiceOpen_=false;scene3d_.clearRecoveryCrew();aerospace_.open(true);return;}
 if(!coverOpen_&&panel_==Panel::None&&!mapOpen_&&!scene3d_.driving()&&!underground_.active()&&IsKeyDown(KEY_LEFT_ALT)&&IsKeyPressed(KEY_F8)){if(terminalTow_.active()||inlandTransport_.active()||boosterService_.busy()||upperHandling_.engaged())return;parkedSpacecraft_=false;towerAccess_={};marineRecovery_={};terminalTow_={};inlandTransport_={};upperHandling_={};terminalService_.clearMission();boosterService_.clearMission();boosterServiceOpen_=false;terminalServiceOpen_=false;scene3d_.clearRecoveryCrew();aerospace_.open();return;}
 scene3d_.setDrivingScale(preferences_.drive);scene3d_.setFlightTurnScale(preferences_.fly);
 scene3d_.setLightingMode(preferences_.lighting);scene3d_.setSensitivity(preferences_.values[1],preferences_.values[2]);mapView_.labelDensity=int(preferences_.values[3]);
 if(panel_==Panel::PlayerSettings){
  if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_F11)){if(!preferences_.save("labadi-player.cfg"))std::fprintf(stderr,"Player settings save failed\n");panel_=Panel::None;return;}
  if(IsKeyPressed(KEY_UP))selected_=(selected_+7)%8;
  if(IsKeyPressed(KEY_DOWN))selected_=(selected_+1)%8;
  if(IsKeyPressed(KEY_BACKSPACE)){preferences_=eleeveon::engine::PlayerPreferences{};preferences_.save("labadi-player.cfg");}
  if(IsKeyPressed(KEY_LEFT))preferences_.adjust(selected_,-1);
  if(IsKeyPressed(KEY_RIGHT))preferences_.adjust(selected_,1);
  return;
 }
 if(IsKeyPressed(KEY_F11)&&!coverOpen_){open(Panel::PlayerSettings);return;}


 if(panel_==Panel::Help){
  if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_F1)){panel_=Panel::None;return;}
  if(IsKeyPressed(KEY_LEFT))scroll_=eleeveon::engine::controlPage(scroll_,-1);
  if(IsKeyPressed(KEY_RIGHT))scroll_=eleeveon::engine::controlPage(scroll_,1);
  if(GetMouseWheelMove()!=0)scroll_=eleeveon::engine::controlPage(scroll_,GetMouseWheelMove()>0?-1:1);
  if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){float z=std::min(GetScreenWidth()/1024.f,GetScreenHeight()/640.f);Vector2 m=GetMousePosition();m.x=(m.x-(GetScreenWidth()-1024*z)/2)/z;m.y=(m.y-(GetScreenHeight()-640*z)/2)/z;if(hit(m,775,84,116,35))panel_=Panel::None;else if(hit(m,146,500,150,40))scroll_=eleeveon::engine::controlPage(scroll_,-1);else if(hit(m,700,500,180,40))scroll_=eleeveon::engine::controlPage(scroll_,1);}
  return;
 }
 if(IsKeyPressed(KEY_F1)&&(!coverOpen_||montageDone_)){open(Panel::Help);return;}
 if(coverOpen_){
  if(presentation_.phase()!=eleeveon::engine::Presentation::Phase::Title){
   if(!eleeveon::mobile::active&&IsKeyPressed(KEY_F11))ToggleFullscreen();
   if(GetKeyPressed()!=0||IsMouseButtonPressed(MOUSE_BUTTON_LEFT))presentation_.skip();
   else presentation_.step(dt);
   return;
  }
  cinematicTime_+=dt;
  if(!montageDone_){if(!atlasReady_||cinematicTime_>=20.f||GetKeyPressed()!=0||IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){montageDone_=true;cinematicTime_=0;}return;}
  if(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_SPACE)){coverOpen_=false;return;}
  if(!eleeveon::mobile::active&&IsKeyPressed(KEY_F11)){ToggleFullscreen();return;}
  if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
   const int w=GetScreenWidth(),h=GetScreenHeight();
   Vector2 m=GetMousePosition();
   const float coverW=coverLoaded_ ? std::min(float(h)*0.67f,float(w)*0.59f):0.f;
   const float rightX=coverLoaded_ ? std::max(coverW+24.f,float(w)*0.59f):float(w)*.22f;
   const float centerX=(rightX+w)/2.f;
   if(eleeveon::mobile::compactHud()){auto b=mobileTitleButtons(centerX,float(w),float(h));if(CheckCollisionPointRec(m,b.play))coverOpen_=false;else if(CheckCollisionPointRec(m,b.audio))open(Panel::AudioSettings);else if(CheckCollisionPointRec(m,b.help))open(Panel::Help);return;}
   if(hit(m,centerX-125.f,float(h)*.56f+100,250.f,35.f)){open(Panel::AudioSettings);return;}
   if(hit(m,centerX-125.f,float(h)-48.f-eleeveon::mobile::controlInset(w,h),250.f,35.f)){open(Panel::Help);return;}
   if(hit(m,centerX-125.f,float(h)*.56f,250.f,60.f)){coverOpen_=false;return;}
  }
  return;
 }
 if(!eleeveon::mobile::active&&IsKeyPressed(KEY_F11)){ToggleFullscreen();return;}
 if(IsKeyPressed(KEY_O)&&!scene3d_.flying()){coverOpen_=true;panel_=Panel::None;mapOpen_=false;return;}
 if(IsKeyPressed(KEY_Q)){mapOpen_=false;if(panel_==Panel::Quick||panel_==Panel::QuickVehicles||panel_==Panel::QuickBoats||panel_==Panel::QuickUnderground||panel_==Panel::QuickPlaces)panel_=Panel::None;else open(Panel::Quick);return;}
 if(IsKeyPressed(KEY_TAB)){mapOpen_=!mapOpen_;panel_=Panel::None;return;}
 if(IsKeyPressed(KEY_N)){musicEnabled_=!musicEnabled_;return;}
 if(!mapOpen_&&IsKeyPressed(KEY_MINUS))volume_=std::max(0.f,volume_-.1f);
 if(!mapOpen_&&IsKeyPressed(KEY_EQUAL))volume_=std::min(1.f,volume_+.1f);
 if(mapOpen_){
  if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){auto m=GetMousePosition();float w=float(GetScreenWidth());if((!eleeveon::mobile::compactHud()&&hit(m,w-216,8,65,33))){mapOpen_=false;open(Panel::Quick);return;}if(hit(m,w-144-eleeveon::mobile::controlInset(GetScreenWidth(),GetScreenHeight()),8,65,33)){mapOpen_=false;return;}if(hit(m,w-72-eleeveon::mobile::controlInset(GetScreenWidth(),GetScreenHeight()),8,64,33)){mapOpen_=false;open(Panel::Menu);return;}}
  if(IsKeyPressed(KEY_F2)&&world_.state.story==Story::Cruise&&atlasReady_){mapOpen_=false;aerospaceMapOnly_=true;aerospace_.active=true;aerospace_.picker=false;aerospace_.chart=true;aerospace_.help=false;aerospace_.mapLevel=2;return;}
  if(IsKeyPressed(KEY_ESCAPE)){mapOpen_=false;return;}
  if(world_.state.story==Story::Cruise&&atlasReady_){
   {using namespace eleeveon::engine;auto pos=underground_.active()?Vector2{underground_.position().x,underground_.position().z}:cruisePosition_;auto geo=planet::atlasToGeo(planet::Planet{},region::atlasToMetres(pos.x),region::atlasToMetres(pos.y));
    if(IsKeyPressed(KEY_G)){if(globalGPS_.active){planet::chart::streetHandoff(globalGPS_.chart,mapView_);planet::chart::applyWaypoint(globalGPS_.target,mapView_);globalGPS_.close();}else{globalGPS_.open(geo);if(mapView_.initialized)planet::chart::chartFromStreet(globalGPS_.chart,mapView_);}return;}
    if(globalGPS_.active){if(IsKeyPressed(KEY_ENTER)&&planet::chart::streetHandoff(globalGPS_.chart,mapView_)){planet::chart::applyWaypoint(globalGPS_.target,mapView_);globalGPS_.close();return;}globalGPS_.input({25,62.5f,float(GetScreenWidth()-50),float(GetScreenHeight()-125)},geo);planet::chart::applyWaypoint(globalGPS_.target,mapView_);return;}
    if(IsKeyPressed(KEY_F)){globalGPS_.open(geo);globalGPS_.beginSearch();return;}}
   if(!mapView_.initialized||IsKeyPressed(KEY_R))mapView_.reset(Atlas::Width,Atlas::Height);
   if(IsKeyPressed(KEY_BACKSPACE)){mapView_.marked=false;globalGPS_.target.clear();globalGPS_.persist();}
   if(IsKeyPressed(KEY_U))mapView_.underground=!mapView_.underground;
   float w=float(GetScreenWidth()),h=float(GetScreenHeight());
   Rectangle panel{25,62.5f,w-50,h-125};
   if(IsKeyPressed(KEY_HOME)){auto pos=underground_.active()?Vector2{underground_.position().x,underground_.position().z}:cruisePosition_;mapView_.x=pos.x;mapView_.y=pos.y;}
   if(IsKeyPressed(KEY_EQUAL))mapView_.scroll(1);if(IsKeyPressed(KEY_MINUS))mapView_.scroll(-1);
   const auto oldMarker=mapView_;
   mapControls_.input(mapView_,panel,dt,Atlas::Width,Atlas::Height,true);
   if(mapView_.marked&&(!oldMarker.marked||mapView_.markerX!=oldMarker.markerX||mapView_.markerY!=oldMarker.markerY)){globalGPS_.target.set(eleeveon::engine::planet::chart::fromAtlas(mapView_.markerX,mapView_.markerY));globalGPS_.persist();}
  }else if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))mapOpen_=false;
  return;
 }
 if(panel_==Panel::WriteNote){
  int key=GetCharPressed();while(key>0){if(key>=32&&key<=126&&textInput_.size()<165)textInput_+=char(key);key=GetCharPressed();}
  if(IsKeyPressed(KEY_BACKSPACE)&&!textInput_.empty())textInput_.pop_back();
  if(IsKeyPressed(KEY_ENTER)){world_.addNote(textInput_);textInput_.clear();panel_=Panel::Notebook;}
  if(IsKeyPressed(KEY_ESCAPE)){textInput_.clear();panel_=Panel::Notebook;}return;
 }
 if(IsKeyPressed(KEY_ESCAPE)){if(panel_!=Panel::None)panel_=Panel::None;else open(Panel::Menu);return;}
 // Global shortcuts work even when a menu is currently open.
 if(IsKeyPressed(KEY_M)){open(Panel::Menu);return;}
 if(IsKeyPressed(KEY_T)&&!scene3d_.flying()){open(Panel::Travel);return;}
 if(IsKeyPressed(KEY_J)&&!scene3d_.flying()){open(Panel::Notebook);return;}
 if(IsKeyPressed(KEY_C)){open(Panel::Calendar);return;}
 if(IsKeyPressed(KEY_I)){open(Panel::Investigation);return;}
 if(IsKeyPressed(KEY_P)&&!IsKeyDown(KEY_LEFT_CONTROL)){open(Panel::Settings);return;}
 if(IsKeyPressed(KEY_H)&&!scene3d_.driving()){open(Panel::Help);return;}
 if(IsKeyPressed(KEY_F5)){bool ok=world_.save();saveCruiseLocation();ok=scene3d_.savePopulation()&&ok;world_.newMessage(ok?"Saved!":"Save failed; check folder write permissions.");return;}
 if(IsKeyPressed(KEY_F9)){if(terminalTow_.active()||inlandTransport_.active()||boosterService_.busy()||upperHandling_.engaged()){world_.newMessage("Wait for ground transport to finish before loading a save.");return;}parkedSpacecraft_=false;towerAccess_={};marineRecovery_={};terminalTow_={};inlandTransport_={};upperHandling_={};terminalService_.clearMission();boosterService_.clearMission();boosterServiceOpen_=false;terminalServiceOpen_=false;scene3d_.clearRecoveryCrew();bool ok=world_.load();loadCruiseLocation();if(ok)scene3d_.loadPopulation();scene3d_.resetPhysics();world_.newMessage(ok?"Loaded successfully.":"Could not load a save.");return;}
 if(panel_==Panel::None&&!mapOpen_&&!speedPointer){
  auto mini=minimapBounds();auto m=GetMousePosition();
  if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&(!eleeveon::mobile::active&&hit(m,mini.x+70,mini.y-32,std::max(30.f,mini.width-70),28))){draggingMap_=true;mapDragOffset_={m.x-mini.x,m.y-mini.y};}
  if(draggingMap_){if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)){preferences_.mapX=std::clamp((m.x-mapDragOffset_.x-12)/std::max(1.f,GetScreenWidth()-mini.width-24),0.f,1.f);preferences_.mapY=std::clamp((m.y-mapDragOffset_.y-116)/std::max(1.f,GetScreenHeight()-mini.height-220),0.f,1.f);}else{draggingMap_=false;preferences_.save("labadi-player.cfg");}return;}
 }else draggingMap_=false;
 if(!speedPointer&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
  Vector2 m=GetMousePosition();
  if(panel_!=Panel::None){const float scale=std::min(float(GetScreenWidth())/1024.f,float(GetScreenHeight())/640.f);m.x=(m.x-(GetScreenWidth()-1024*scale)/2)/scale;m.y=(m.y-(GetScreenHeight()-640*scale)/2)/scale;}

  if(panel_==Panel::None){
   float w=float(GetScreenWidth()), h=float(GetScreenHeight());
   // The persistent mini-map doubles as a button for the expanded map.
   const auto mini=minimapBounds();
   if((!eleeveon::mobile::active&&hit(m,mini.x,mini.y-32,30,28))){minimapSize_=std::max(0,minimapSize_-1);return;}
   if((!eleeveon::mobile::active&&hit(m,mini.x+34,mini.y-32,30,28))){minimapSize_=std::min(4,minimapSize_+1);return;}
   if(hit(m,mini.x,mini.y,mini.width,mini.height)){mapOpen_=true;return;}
   if((!eleeveon::mobile::compactHud()&&hit(m,w-216,8,65,33))){open(Panel::Quick);return;}
   if(hit(m,w-144-eleeveon::mobile::controlInset(GetScreenWidth(),GetScreenHeight()),8,65,33)){mapOpen_=true;return;}
   if(hit(m,w-72-eleeveon::mobile::controlInset(GetScreenWidth(),GetScreenHeight()),8,64,33)){open(Panel::Menu);return;}
   if((!eleeveon::mobile::compactHud()&&hit(m,w-144,47,65,30))){ToggleFullscreen();return;}
   if((!eleeveon::mobile::compactHud()&&hit(m,w-72,47,64,30))){musicEnabled_=!musicEnabled_;return;}
   if(hit(m,std::max(12.f,(w-340.f)/2),float(GetScreenHeight())-51,std::min(340.f,w-24.f),43)){interact();return;}
  }else{
   if(hit(m,777,82,113,38)){panel_=Panel::None;return;}
   const int row=int((m.y-145)/42)+1;
   switch(panel_){
    case Panel::Quick:case Panel::QuickBoats:case Panel::QuickVehicles:case Panel::QuickUnderground:case Panel::QuickPlaces:if(hit(m,146,145,700,7*42))select(row);break;
    case Panel::Menu:if(hit(m,146,145,700,(eleeveon::mobile::compactHud()?(eleeveon::mobile::active?8:9):7)*42))select(row);break;
    case Panel::Story:if(hit(m,146,145,700,4*42))select(row);break;
    case Panel::Travel:if(hit(m,146,145,700,4*42))select(row);break;
    case Panel::Notebook:if(hit(m,146,145,700,37))select(1);break;
    case Panel::Investigation:
     if(hit(m,146,192,700,4*42))select(1+int((m.y-192)/42));
     else if(hit(m,146,364,700,37))select(5+std::min(3,std::max(0,int((m.x-146)/175))));
     break;
    case Panel::Settings:
     if(hit(m,146,192,700,37))select(1+std::min(2,std::max(0,int((m.x-146)/233))));
     else if(hit(m,146,327,700,37))select(4+std::min(3,std::max(0,int((m.x-146)/175))));
     else if(hit(m,146,450,700,37))open(Panel::AudioSettings);
     break;
    default:break;
   }
   return;
  }
 }
 if(panel_!=Panel::None){
  if(panel_==Panel::QuickPlaces){int last=std::max(0,int(atlas_.places().size())-6);if(IsKeyPressed(KEY_UP))scroll_=std::max(0,scroll_-6);if(IsKeyPressed(KEY_DOWN))scroll_=std::min(last,scroll_+6);}else if(IsKeyPressed(KEY_UP))scroll_=std::max(0,scroll_-1);
  if(panel_!=Panel::QuickPlaces&&IsKeyPressed(KEY_DOWN))scroll_=std::min(60,scroll_+1);
  for(int k=KEY_ONE;k<=KEY_NINE;k++)if(IsKeyPressed(k)){select(k-KEY_ONE+1);return;}
  if(panel_==Panel::Investigation){if(IsKeyPressed(KEY_LEFT))selected_=std::max(0,selected_-1);if(IsKeyPressed(KEY_RIGHT))selected_=std::min(7,selected_+1);}
  return;
 }
 if(IsKeyPressed(KEY_F2))navigation_.headingUp=!navigation_.headingUp;
 if(IsKeyPressed(KEY_F3))navigation_.automatic=!navigation_.automatic;
 auto mb=minimapBounds();
 bool overMap=CheckCollisionPointRec(GetMousePosition(),mb);
 if(overMap)navigation_.zoom(GetMouseWheelMove());
 scene3d_.input(dt,overMap);
 if(IsKeyPressed(KEY_R)&&!scene3d_.flying()&&world_.state.story==Story::Cruise&&atlasReady_){
  recoverPlayer();return;
 }
 scene3d_.updateRecoveryCrew(dt);
 bool vehicleHandled=scene3d_.drive(atlas_,cruisePosition_,world_.state.story==Story::Cruise&&atlasReady_,dt,world_.state.minute,world_.state.day);
 world_.advanceMinutes(scene3d_.civilMinutes());if(scene3d_.remoteFlight())return;
 Vec2 movement{};movement.x=float(IsKeyDown(KEY_D)||IsKeyDown(KEY_RIGHT))-float(IsKeyDown(KEY_A)||IsKeyDown(KEY_LEFT));
 movement.y=float(IsKeyDown(KEY_S)||IsKeyDown(KEY_DOWN))-float(IsKeyDown(KEY_W)||IsKeyDown(KEY_UP));
 float lateralOnly=movement.y==0.f?.55f:1.f;
 if(scene3d_.active()) movement=scene3d_.movement(movement);
 if(!vehicleHandled&&(movement.x||movement.y)){
  mapBearing_=std::atan2(movement.x,-movement.y)*57.2957795f;
  motion_+=dt*9;
  facing_=std::abs(movement.x)>std::abs(movement.y)?(movement.x<0?1:2):(movement.y<0?3:0);
  if(world_.state.story==Story::Cruise&&atlasReady_){
   float length=std::hypot(movement.x,movement.y);
   float speed=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT)?64.f:41.f;
   if(scene3d_.active()&&IsKeyDown(KEY_LEFT_CONTROL))speed=19.f;
   speed*=lateralOnly*((IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT))?preferences_.run:preferences_.values[0]);
   if(scene3d_.active() && !scene3d_.onDryTunnel(atlas_,cruisePosition_) && ((!eleeveon::engine::onFerryDock({cruisePosition_.x,cruisePosition_.y}) && !atlas_.onLandOrBridge(cruisePosition_) && eleeveon::engine::openWater({cruisePosition_.x,cruisePosition_.y},eleeveon::engine::worldCoasts())) || eleeveon::engine::inlandWater(cruisePosition_.x,cruisePosition_.y).depth>1.25f))speed*=eleeveon::engine::swimSpeedFactor;
   eleeveon::engine::substeps(dt, .025f, [&](float step){
   Vector2 destination{cruisePosition_.x+movement.x/length*step*speed,cruisePosition_.y+movement.y/length*step*speed};
   // Slide along solid building footprints rather than pass through them.
   // Check each axis independently to preserve smooth movement against walls.
   if((scene3d_.active()||atlas_.walkable(destination))&&scene3d_.allowsMove(atlas_,cruisePosition_,destination))cruisePosition_=destination;
   else if((scene3d_.active()||atlas_.walkable({destination.x,cruisePosition_.y}))&&scene3d_.allowsMove(atlas_,cruisePosition_,{destination.x,cruisePosition_.y}))cruisePosition_.x=destination.x;
   else if((scene3d_.active()||atlas_.walkable({cruisePosition_.x,destination.y}))&&scene3d_.allowsMove(atlas_,cruisePosition_,{cruisePosition_.x,destination.y}))cruisePosition_.y=destination.y;
   });
  }else world_.move(movement,dt);
 }
 // Apply current even when the swimmer is not pressing movement keys.
 if(!vehicleHandled && scene3d_.active() && world_.state.story==Story::Cruise && atlasReady_ && !scene3d_.onDryTunnel(atlas_,cruisePosition_) && ((!eleeveon::engine::onFerryDock({cruisePosition_.x,cruisePosition_.y}) && !atlas_.onLandOrBridge(cruisePosition_) && eleeveon::engine::openWater({cruisePosition_.x,cruisePosition_.y},eleeveon::engine::worldCoasts())) || eleeveon::engine::inlandWater(cruisePosition_.x,cruisePosition_.y).depth>1.25f)){
  auto current=eleeveon::engine::coastalCurrent({cruisePosition_.x,cruisePosition_.y},float(GetTime())); auto river=eleeveon::engine::inlandWater(cruisePosition_.x,cruisePosition_.y); if(river.depth>1.25f)current={river.currentX,river.currentZ};
  eleeveon::engine::substeps(dt,.025f,[&](float step){
   Vector2 q{cruisePosition_.x+current.x*step*10.f,cruisePosition_.y+current.z*step*10.f};
   if((eleeveon::engine::openWater({q.x,q.y},eleeveon::engine::worldCoasts()) || eleeveon::engine::inlandWater(q.x,q.y).depth>1.25f) && scene3d_.allowsMove(atlas_,cruisePosition_,q))cruisePosition_=q;
  });
 }
 bool global=world_.state.story==Story::Cruise&&atlasReady_;
 scene3d_.updatePhysics(atlas_,global?cruisePosition_:Vector2{world_.state.position.x,world_.state.position.y},global,dt);
 if(!vehicleHandled&&IsKeyPressed(KEY_E))interact();
 if(IsKeyPressed(KEY_B))world_.purchaseCar();
 if(IsKeyPressed(KEY_K))world_.advanceMinutes(60);
 if(IsKeyPressed(KEY_F))world_.makeAppointment("kwame");
 if(IsKeyPressed(KEY_V))world_.work();
}
void Game::interact(){
 if(world_.state.story==Story::Cruise&&atlasReady_){
  for(auto i:atlas_.nearbyBuildings(cruisePosition_,0)){const auto& b=atlas_.buildings()[i];
   if(eleeveon::engine::publicServiceStyle(b.visual) && std::abs(cruisePosition_.x-b.position.x)<b.width/2 && std::abs(cruisePosition_.y-b.position.y)<b.depth/2){world_.newMessage(eleeveon::engine::serviceMessage(b.visual));return;}
  }
  const AtlasPlace* nearest=nullptr;float dist=220.f;
  for(const auto&p:atlas_.places()){
   float d=std::hypot(cruisePosition_.x-p.position.x,cruisePosition_.y-p.position.y);
   if(d<dist){nearest=&p;dist=d;}
  }
  if(nearest)world_.newMessage(nearest->name+" | "+nearest->kind+" | Infrastructure prototype");
  else world_.newMessage("Continue exploring; look for towns, roads, or the main bridge.");
  return;
 }
 auto near=world_.nearbyInteractions();if(near.empty()){world_.newMessage("Move closer to a person, place, or landmark.");return;}
 currentInteraction_=near.front();
 world_.interactWith(currentInteraction_);
}
void Game::select(int digit){
 auto& s=world_.state;
 switch(panel_){
 case Panel::Quick:
  if(digit==1)open(Panel::QuickVehicles);else if(digit==2)open(Panel::QuickUnderground);else if(digit==3)open(Panel::QuickPlaces);else if(digit==4){mapOpen_=true;panel_=Panel::None;}else if(digit==5)open(Panel::PlayerSettings);else if(digit==6)open(Panel::QuickBoats);else if(digit==7)recoverPlayer();break;
 case Panel::QuickBoats:
  if(digit==7){open(Panel::Quick);break;}
  if(digit>=1&&digit<=6&&s.story==Story::Cruise&&atlasReady_&&!underground_.active()&&scene3d_.quickBoat(cruisePosition_,digit-1))panel_=Panel::None;
  else world_.newMessage("Boat unavailable: Cruise on foot required.");break;
 case Panel::QuickVehicles:
  if(digit==7){open(Panel::Quick);break;}
  if(digit>=1&&digit<=6&&s.story==Story::Cruise&&atlasReady_&&!underground_.active()&&scene3d_.quickVehicle(atlas_,cruisePosition_,digit-1))panel_=Panel::None;
  else world_.newMessage("Vehicle unavailable: use Cruise on foot near a clear road.");break;
 case Panel::QuickUnderground:
  if(digit==6){open(Panel::Quick);break;}
  if(digit==1){mapView_.underground=true;mapOpen_=true;panel_=Panel::None;}break;
 case Panel::QuickPlaces:
  if(digit==7){open(Panel::Quick);break;}
  if(digit>=1&&digit<=6&&s.story==Story::Cruise&&atlasReady_&&!scene3d_.driving()&&scroll_+digit-1<int(atlas_.places().size())){const auto& place=atlas_.places()[scroll_+digit-1];Vector2 target=place.position;
  // Quick Places is already restricted to players on foot. A campus visit
  // can therefore use its verified pedestrian approach instead of a road.
  for(int g:{1,2})if(place.name==eleeveon::engine::campus::name(g)){if(auto b=eleeveon::engine::campus::nearestEntrance(atlas_,g,target)){cruisePosition_=eleeveon::engine::campus::entrance(*b);underground_.route=-1;scene3d_.resetPhysics();globalGPS_.target.set(eleeveon::engine::planet::chart::fromAtlas(cruisePosition_.x,cruisePosition_.y),place.name);globalGPS_.persist();eleeveon::engine::planet::chart::applyWaypoint(globalGPS_.target,mapView_);world_.newMessage("Arrived at "+place.name+" entrance");panel_=Panel::None;return;}}
  if(scene3d_.recoverToRoad(atlas_,target,place.kind=="campus"?500.f:1e30f)){cruisePosition_=target;underground_.route=-1;panel_=Panel::None;}else{world_.newMessage("No safe road arrival near "+place.name);panel_=Panel::None;}}break;
 case Panel::Menu:
  if(digit>=1&&digit<=4){world_.chooseStory(Story(digit-1));panel_=Panel::None;}
  else if(digit==5){coverOpen_=true;panel_=Panel::None;mapOpen_=false;}
  else if(digit==6){panel_=Panel::Help;selected_=0;scroll_=0;}else if(digit==7)recoverPlayer();else if(digit==8&&eleeveon::mobile::compactHud())open(Panel::Quick);else if(digit==9&&eleeveon::mobile::compactHud()&&!eleeveon::mobile::active)open(Panel::AudioSettings);
  break;
 case Panel::Story: if(digit>=1&&digit<=4){world_.chooseStory(Story(digit-1));panel_=Panel::None;}break;
 case Panel::Travel: if(digit>=1&&digit<=int(World::areas().size())){world_.travel(digit-1);panel_=Panel::None;}break;
 case Panel::Settings:
  if(digit>=1&&digit<=3)world_.chooseContent(Content(digit-1));
  else if(digit>=4&&digit<=7)world_.chooseLearning(Learning(digit-4));
  break;
 case Panel::Notebook:if(digit==1){panel_=Panel::WriteNote;textInput_.clear();}break;
 case Panel::Investigation:{
  // number 1-4 selects character; 5-8 cycles classification for selected character
  if(digit>=1&&digit<=4)selected_=digit-1;
  if(digit>=5&&digit<=8){const auto& cs=s.characters;if(selected_<int(cs.size()))world_.chooseJudgment(cs[selected_].id,Judgment(digit-5));}
  break;
 }
 default:break;
 }
}
void Game::drawPerson(const Character& c)const{
 if(c.homeArea!=world_.state.area)return;
 float x=c.pos.x,y=c.pos.y;
 DrawEllipse(int(x),int(y+13),14,6,{25,47,37,60});
 DrawRectangleRounded({x-10,y-9,20,27},.24f,5,{191,(unsigned char)(108+int(c.seed*70)),92,255});
 DrawCircle(int(x),int(y-17),10,{(unsigned char)(111+int(c.seed*70)),73,52,255});
 text(c.name,int(x)-MeasureText(c.name.c_str(),13)/2,int(y-42),13,INK);
}
void Game::drawScene()const{
 if(scene3d_.active()){scene3d_.draw(world_,atlas_,environment_,cruisePosition_,atlasReady_);return;}
 if(world_.state.story==Story::Cruise&&atlasReady_){
  Camera2D camera{};camera.offset={GetScreenWidth()/2.f,GetScreenHeight()/2.f};
  camera.target=cruisePosition_;camera.zoom=1.0f;
  BeginMode2D(camera);
  Rectangle visible{cruisePosition_.x-GetScreenWidth()/2.f-90,cruisePosition_.y-GetScreenHeight()/2.f-90,float(GetScreenWidth()+180),float(GetScreenHeight()+180)};
  atlas_.draw(visible,true);
  float bob=std::sin(motion_)*2;
  DrawEllipse(int(cruisePosition_.x),int(cruisePosition_.y+14),17,6,{0,0,0,85});
  if(sprites_.has("resident1"))sprites_.character("resident1",{cruisePosition_.x,cruisePosition_.y+bob},facing_,int(motion_)%4,66.f);
  else {DrawRectangleRounded({cruisePosition_.x-11,cruisePosition_.y-11+bob,22,31},.25f,4,{51,95,195,255});DrawCircle(int(cruisePosition_.x),int(cruisePosition_.y-20+bob),11,{177,119,83,255});}
  EndMode2D();return;
 }
 const auto&p=world_.state.position;
 Camera2D camera{};camera.offset={GetScreenWidth()/2.f,GetScreenHeight()/2.f};
 camera.target={p.x,p.y};camera.rotation=0;camera.zoom=1.0f;
 BeginMode2D(camera);
 Rectangle visible{p.x-GetScreenWidth()/2.f-100,p.y-GetScreenHeight()/2.f-100,float(GetScreenWidth()+200),float(GetScreenHeight()+200)};
 environment_.draw(world_.state.area,visible,float(eleeveon::engine::lightingMinute(preferences_.lighting,world_.state.minute)));
 // Existing interactive places remain part of the shared World state.
 for(const auto &place:world_.currentArea().places){
  float x=place.pos.x,y=place.pos.y;
  if(x<visible.x-80||x>visible.x+visible.width+80||y<visible.y-80||y>visible.y+visible.height+80)continue;
  Color wall=place.kind==1||place.kind==8?Color{75,123,83,255}:Color{201,162,114,255};
  DrawRectangleRounded({x-42,y-35,84,60},.15f,4,wall);
  DrawTriangle({x-54,y-35},{x+54,y-35},{x,y-67},{129,81,66,255});
  DrawRectangle(int(x+7),int(y-5),18,30,{77,81,77,255});
  if(distance(world_.state.position,{x,y})<170)text(place.name,int(x-MeasureText(place.name.c_str(),16)/2),int(y+34),16,BLACK);
 }
 for(const auto &c:world_.state.characters){
  if(c.homeArea!=world_.state.area)continue;
  DrawEllipse(int(c.pos.x),int(c.pos.y+13),12,5,{20,36,32,90});
  if(sprites_.has("resident2"))sprites_.character("resident2",{c.pos.x,c.pos.y},0,int(GetTime()*2+c.seed*4)%4,58.f);
  else {DrawRectangleRounded({c.pos.x-10,c.pos.y-8,20,28},.2f,4,{178,105,82,255});DrawCircle(int(c.pos.x),int(c.pos.y-17),10,{166,117,85,255});}
  if(distance(world_.state.position,c.pos)<115)text(c.name,int(c.pos.x-MeasureText(c.name.c_str(),14)/2),int(c.pos.y-43),14,BLACK);
 }
 float bob=std::sin(motion_)*2;
 DrawEllipse(int(p.x),int(p.y+13),17,6,{0,0,0,75});
 if(sprites_.has("resident1"))sprites_.character("resident1",{p.x,p.y+bob},facing_,int(motion_)%4,66.f);
 else {DrawRectangleRounded({p.x-11,p.y-9+bob,22,30},.25f,4,{51,95,195,255});DrawCircle(int(p.x),int(p.y-18+bob),11,{177,119,83,255});}
 EndMode2D();
}
Rectangle Game::minimapBounds()const{
 float w=float(GetScreenWidth()),h=float(GetScreenHeight());
 if(eleeveon::mobile::active){float width=std::clamp(h*.22f,76.f,132.f);return {w-width-12.f-eleeveon::mobile::controlInset(int(w),int(h)),48.f,width,width*.735f};}
 float base=eleeveon::mobile::compactHud()?std::min(166.f,std::max(128.f,w*.16f)):std::min(216.f,std::max(150.f,w*.22f));
 float width=std::min(base*(1.f+.3f*minimapSize_),std::min(w*.48f,std::max(1.f,(h-220.f)/.735f)));
 return {12.f+preferences_.mapX*std::max(0.f,w-width-24.f),116.f+preferences_.mapY*std::max(0.f,h-width*.735f-220.f),width,width*.735f};
}
void Game::drawHud()const{
 const int w=GetScreenWidth(),h=GetScreenHeight();
 const bool regionalGround=terrainSurvey_.civilArrival&&terrainSurvey_.survey.active;
 if(eleeveon::mobile::active){text("Drag world to look",12,12,14,WHITE);}
 else if(eleeveon::mobile::compactHud()){text("F7 camera | RMB orbit | Ctrl+F12 HUD",12,12,13,WHITE);}
 else if(regionalGround){const char* cameraNames[]={"First person","Third person","Overhead"};text(TextFormat(eleeveon::mobile::hint("%s | F6 follow | F7 camera | RMB orbit","%s | Follow camera | Camera | Drag to look"),cameraNames[terrainSurvey_.groundPlay.camera]),12,12,16,WHITE);}else text(scene3d_.label(),12,12,16,WHITE);
 // Persistent region mini-map: always visible during normal exploration.
 // Uses the same data-driven map as the full overview; the red marker is you.
 const Rectangle mini=minimapBounds();
 DrawRectangleRounded({mini.x-3,mini.y-3,mini.width+6,mini.height+6},.06f,4,{15,26,30,212});
 if(regionalGround){auto& sv=terrainSurvey_.survey;Scene3D::drawRegionalMiniAt(mini,navigation_.rotation,navigation_.coverage,sv.location,terrainSurvey_.groundPlay.heading(sv),true);Scene3D::drawRegionalGroundTrack(mini,globalGPS_.target,navigation_.rotation,navigation_.coverage,sv.location);}
 else if(scene3d_.remoteFlight())scene3d_.drawRegionalMini(mini,navigation_.rotation,navigation_.coverage);
 else if(world_.state.story==Story::Cruise&&atlasReady_)atlas_.drawMinimap(mini,cruisePosition_,navigation_.rotation,navigation_.arrow(),navigation_.coverage,mapView_,scene3d_.flying()?&scene3d_.flightNavigation():nullptr);
 else environment_.drawMinimap(world_.state.area,mini,{world_.state.position.x,world_.state.position.y},navigation_.rotation,navigation_.arrow(),navigation_.coverage);
 if(scene3d_.flying())scene3d_.drawCivilMiniTrack(mini,globalGPS_.target,navigation_.rotation,navigation_.coverage);
 const auto button=[&](int x,int y,int bw,int bh,const char*label){
  bool over=hit(GetMousePosition(),float(x),float(y),float(bw),float(bh));
  DrawRectangleRounded({float(x),float(y),float(bw),float(bh)},.25f,4,over?Color{41,67,70,215}:Color{26,44,48,135});
  text(label,x+8,y+9,14,WHITE);
 };
 if(!eleeveon::mobile::active){button(int(mini.x),int(mini.y)-32,30,28,"-");button(int(mini.x)+34,int(mini.y)-32,30,28,"+");
 DrawRectangleRounded({mini.x+70,mini.y-32,std::max(30.f,mini.width-70),28},.2f,4,{26,44,48,215});
 text(TextFormat("%s | %.1fx | Drag",navigation_.headingUp?"HDG":"N-UP",navigation_.coverage),int(mini.x)+74,int(mini.y)-24,12,WHITE);
 }
 if(!eleeveon::mobile::compactHud()){button(w-216,8,65,33,"QUICK");button(w-144,47,65,30,"FULL");button(w-72,47,64,30,musicEnabled_?"SOUND":"MUTE");}
 button(w-144-eleeveon::mobile::controlInset(GetScreenWidth(),GetScreenHeight()),8,65,33,"MAP");button(w-72-eleeveon::mobile::controlInset(GetScreenWidth(),GetScreenHeight()),8,64,33,"MENU");
 if(GetTime()<messageUntil_){
  int length=std::min(w-40,MeasureText(lastMessage_.c_str(),17)+30);
  DrawRectangleRounded({12.f,float(h-94-eleeveon::mobile::controlInset(w,h)),float(length),34},.22f,5,{20,43,46,198});
  text(lastMessage_,23,h-85-eleeveon::mobile::controlInset(w,h),17,WHITE);
 }
 const auto near=world_.nearbyInteractions();
 if(!near.empty()&&world_.state.story!=Story::Cruise){
  std::string label=near.front();if(auto*c=world_.character(label))label=c->name;
  else for(const auto&pl:world_.currentArea().places)if(pl.id==label)label=pl.name;
  button(int(std::max(12.f,(w-340.f)/2)),h-51-eleeveon::mobile::controlInset(w,h),std::min(340,w-24),43,(std::string(eleeveon::mobile::hint("E / CLICK  Interact: ","Use: "))+label).c_str());
 }
}
void Game::drawPanel()const{
 if(panel_==Panel::None)return;
 const float zoom=std::min(float(GetScreenWidth())/1024.f,float(GetScreenHeight())/640.f);
 Camera2D ui{};ui.zoom=zoom;ui.offset={(GetScreenWidth()-1024*zoom)/2.f,(GetScreenHeight()-640*zoom)/2.f};ui.target={0,0};
 BeginMode2D(ui);
 if(eleeveon::mobile::active){DrawRectangle(int(-ui.offset.x/zoom),int(-ui.offset.y/zoom),int(GetScreenWidth()/zoom)+2,int(GetScreenHeight()/zoom)+2,{11,19,26,235});}else DrawRectangle(0,0,1024,640,{11,19,26,185});
 DrawRectangleRounded({118,75,788,480},.035f,8,{244,241,228,255});
 DrawRectangle(118,75,788,51,{40,85,104,255});
 std::string heading;
 switch(panel_){case Panel::PlayerSettings:heading="PLAYER PREFERENCES";break;case Panel::Quick:heading="QUICK ACCESS";break;case Panel::QuickBoats:heading="TEST WATERCRAFT";break;case Panel::QuickVehicles:heading="TEST VEHICLES";break;case Panel::QuickUnderground:heading="UNDERGROUND ACCESS";break;case Panel::QuickPlaces:heading="TEST TRAVEL";break;case Panel::AudioSettings:heading="AUDIO SETTINGS";break;case Panel::Help:heading="CONTROLS & INTRODUCTION";break;case Panel::Menu:heading=terrainSurvey_.civilArrival?"REGIONAL GAMEPLAY MENU":"CHOOSE YOUR GAMEPLAY PATH";break;case Panel::Travel:heading="TRAVEL BETWEEN THE LANDS";break;case Panel::Notebook:heading="PERSONAL NOTEBOOK";break;case Panel::Calendar:heading="CALENDAR & COMMITMENTS";break;case Panel::Investigation:heading="YOUR TRUST & SUSPECT BOARD";break;case Panel::Story:heading="STORIES";break;case Panel::Settings:heading="GAMEPLAY PREFERENCES";break;case Panel::WriteNote:heading="WRITE A PERSONAL NOTE";break;default:heading="ZEVOTU";}
 text(heading,142,91,21,WHITE);
 DrawRectangleRounded({775,84,116,35},.22f,5,{59,104,120,255});
 text("X  CLOSE",791,94,15,WHITE);
 int x=146,y=150;const auto&s=world_.state;
 auto row=[&](const std::string& str){text(str,x,y,19,INK);y+=42;};
 if(terrainSurvey_.civilArrival&&(panel_==Panel::Quick||panel_==Panel::Menu)){for(const char* label:{"1. Vehicles","2. World map / GPS","3. Help and controls","4. Resume exploration"}){choice(label,x,y);y+=42;}text("Regional ground play | Explore, drive or reboard your aircraft",x,465,16,INK);EndMode2D();return;}
 switch(panel_){
 case Panel::Quick:
  for(const char* label:{"1. Vehicles","2. Tunnel map","3. Destinations","4. World map","5. Settings","6. Watercraft","7. Recover to road"}){choice(label,x,y);y+=42;}text("Development shortcuts: Cruise mode only for travel and vehicles",x,465,16,INK);break;
 case Panel::QuickBoats:
  for(const char* label:{"1. Canoe","2. Motorboat","3. Ferry","4. Cargo","5. Tug","6. Yacht","7. Back"}){choice(label,x,y);y+=42;}text("Cruise test launch in shipping channel",x,465,16,INK);break;
 case Panel::QuickVehicles:
  for(const char* label:{"1. Sedan","2. SUV","3. Trotro","4. Bus","5. Truck","6. Motorcycle","7. Back"}){choice(label,x,y);y+=42;}text(terrainSurvey_.civilArrival?"On foot; clear ground required. Test vehicles are free.":"On foot only; clear road required. Test vehicles are free.",x,465,16,INK);break;
 case Panel::QuickUnderground:
  for(const char* label:{"1. Show tunnel map","6. Back"}){choice(label,x,y);y+=42;}break;
 case Panel::QuickPlaces:
  for(int i=0;i<6;++i){if(scroll_+i<int(atlas_.places().size()))choice(std::to_string(i+1)+". "+atlas_.places()[scroll_+i].name,x,y);y+=42;}choice("7. Back",x,y);text("Up / Down: browse destinations | On foot only",x,465,16,INK);break;
 case Panel::PlayerSettings:
  for(int i=0;i<4;++i){int yy=150+i*39;text(eleeveon::engine::PlayerPreferences::names[i],146,yy,19,i==selected_?UI_BLUE:INK);text(i==3?std::string(preferences_.values[i]==0?"Minimal":preferences_.values[i]==1?"Adaptive":"Detailed"):std::to_string(int(preferences_.values[i]*100))+"%",650,yy,19);}
  text("Time of day",146,306,19,selected_==4?UI_BLUE:INK);text(preferences_.lightingName(),650,306,19);
  for(int i=5;i<8;++i){float v=i==5?preferences_.run:i==6?preferences_.drive:preferences_.fly;text(i==5?"Running speed":i==6?"Driving speed limit":"Aircraft turn sensitivity",146,150+i*39,19,selected_==i?UI_BLUE:INK);text(std::to_string(int(v*100))+"%",650,150+i*39,19);}
  text(eleeveon::mobile::hint("Arrows: adjust | Backspace: defaults | Esc: save","Arrows: adjust | Backspace: defaults | Back: save"),146,480,16);break;
 case Panel::AudioSettings:
  for(int i=0;i<eleeveon::engine::AudioPreferences::count;++i){int yy=140+i*21;text(eleeveon::engine::AudioPreferences::names[i],146,yy,16,i==selected_?UI_BLUE:INK);DrawRectangle(470,yy+3,300,13,LIGHTGRAY);DrawRectangle(470,yy+3,int(300*audioPreferences_.levels[i]),13,UI_BLUE);text(std::to_string(int(audioPreferences_.levels[i]*100))+"%",790,yy,16);}
  {constexpr int n=eleeveon::engine::AudioPreferences::count;const char* langs[]={"Bilingual","English","French"};text(std::string("Mute all: ")+(audioPreferences_.muted?"On":"Off"),146,140+n*21,16,selected_==n?UI_BLUE:INK);text(std::string("Mission subtitles: ")+(audioPreferences_.subtitles?"On":"Off"),146,140+(n+1)*21,16,selected_==n+1?UI_BLUE:INK);text(std::string("Airport language: ")+langs[audioPreferences_.language],146,140+(n+2)*21,16,selected_==n+2?UI_BLUE:INK);}
  text(eleeveon::mobile::hint("Arrows / click: adjust | Backspace: defaults | Esc: save","Arrows / click: adjust | Backspace: defaults | Back: save"),146,500,16);break;
 case Panel::Help:
 {const auto& page=eleeveon::engine::controlPages[scroll_%eleeveon::engine::controlPageCount];text(page[0],146,150,23,UI_BLUE);for(int i=1;i<8;++i)text(page[i],146,190+(i-1)*40,19,INK);choice("< Previous",146,505);choice("Next >",700,505);text(std::to_string(scroll_%eleeveon::engine::controlPageCount+1)+" / "+std::to_string(eleeveon::engine::controlPageCount),480,510,18,INK);}break;
 case Panel::Menu:case Panel::Story:
 choice("1. Good Boy | Torman - investigate the relocation",x,y);y+=42;
 choice("2. Adventure | Bruku - mountain observations",x,y);y+=42;
 choice("3. Bad Boy | Outlaw - suspicious transport offers",x,y);y+=42;
 choice("4. Cruise | Independent everyday life",x,y);y+=42;
 if(panel_==Panel::Menu){
  choice("5. Return to Zevotu cover",x,y);y+=42;
  choice("6. Help and controls",x,y);y+=42;
  choice("7. Recover to road",x,y);y+=42;
  if(eleeveon::mobile::compactHud()){choice("8. Quick access",x,y);y+=42;if(!eleeveon::mobile::active){choice("9. Audio settings (F4)",x,y);y+=42;}}
 }
 y+=7;lineText("Returning to cover will not restart your game.",x,y,675,15);break;
 case Panel::Travel:
 for(int i=0;i<int(World::areas().size());i++){
 choice(std::to_string(i+1)+". "+World::areas()[i].name+(s.area==i?" (you are here)":" - 8 coins"),x,y);y+=42;}
 y+=6;lineText("Travel moves world time forward 45 minutes. All four areas are accessible in this prototype.",x,y,670);break;
 case Panel::Notebook:
 choice("1. Write a note (then type, Enter saves)",x,y);y+=42;
 for(int i=int(s.notebook.size())-1-scroll_;i>=0&&y<515;i--){const auto &e=s.notebook[i];text("["+e.kind+"] "+e.title,x,y,17,UI_BLUE);y+=24;lineText(e.body,x+8,y,690,15);y+=52;}
 break;
 case Panel::Calendar:{
 row("Game day "+std::to_string(s.day)+" | Use F near Kwame to schedule football");
 if(s.appointments.empty())row("No commitments yet. Meet Kwame at Community Park.");
 for(int i=0;i<int(s.appointments.size())&&y<500;i++){const auto&a=s.appointments[i];int d=a.dueMinute/1440+1;row(a.title+" | Day "+std::to_string(d)+" 16:00");row(a.resolved?(a.attended?"   Attended":"   Missed"):"   Upcoming");}
 break;}
 case Panel::Investigation:{
 row("Choose person 1-4, then judgment 5-8. These are YOUR beliefs.");
 for(int i=0;i<4;i++){auto &c=s.characters[i];auto it=s.judgments.find(c.id);auto j=it==s.judgments.end()?Judgment::Unknown:it->second;
 choice(std::to_string(i+1)+". "+c.name+" | "+judgmentName(j)+(selected_==i?"  < SELECTED":""),x,y);y+=42;}
 y+=4;{const char* judgments[]={"5. Unknown","6. Trusted","7. Suspected","8. Excluded"};
 for(int i=0;i<4;i++){choice(judgments[i],x+175*i,y,170,15);}y+=42;}
 row("Found evidence: "+std::to_string(std::count_if(s.evidence.begin(),s.evidence.end(),[](const Evidence&e){return e.discovered;})));break;}
 case Panel::Settings:
 row("CONTENT PROFILE - not parental control:");
 {const char* opts[]={"1. Safer","2. General","3. Mature"};for(int i=0;i<3;i++)choice(opts[i],x+233*i,y,225,17);y+=42;}
 row("Selected: "+std::string(contentName(s.content)));
 y+=9;row("LEARNING FOCUS:");
 {const char* opts[]={"4. None","5. Mathematics","6. Computing","7. Languages"};for(int i=0;i<4;i++)choice(opts[i],x+175*i,y,170,15);y+=42;}
 row("Selected: "+std::string(learningName(s.learning)));
 y+=4;lineText("Subjects use prototype interactions at the market, mines, and terminal.",x,y,700,15);choice(eleeveon::mobile::hint("Audio settings (F4)","Audio settings (Audio)"),146,450);break;
 case Panel::WriteNote:row("Type your note (max 165 characters). Enter to save:");DrawRectangle(x,y,700,85,WHITE);lineText(textInput_+"_",x+12,y+12,670,18);break;
 default:break;
 }
 EndMode2D();
}
void Game::drawCover()const{
 const float w=float(GetScreenWidth()),h=float(GetScreenHeight());
 ClearBackground({14,17,23,255});
 if(presentation_.phase()!=eleeveon::engine::Presentation::Phase::Title){
  const bool studio=presentation_.phase()==eleeveon::engine::Presentation::Phase::Studio;
  const float p=presentation_.progress(), a=presentation_.opacity();
  const Color gold=Fade({226,170,90,255},a);
  const float cx=w*.5f, cy=h*.43f, r=std::min(w,h)*.09f;
  for(int i=0;i<3;++i)DrawCircleLines(int(cx),int(cy),r*(1.f+i*.22f)+p*12.f,Fade(gold,.35f));
  DrawLineEx({cx-r,cy},{cx+r,cy},2.f,gold);
  DrawLineEx({cx,cy-r},{cx,cy+r},2.f,gold);
  const char* name=studio?"ELEEVEON WORLDS":"ELEEVEON ENGINE";
  const int fs=int(std::min(42.f,w*.055f));
  DrawText(name,int(cx-MeasureText(name,fs)*.5f),int(cy+r+36),fs,Fade(RAYWHITE,a));
  DrawRectangle(int(cx-w*.12f),int(h*.78f),int(w*.24f*p),2,gold);
  DrawText(eleeveon::mobile::hint("PRESS ANY KEY TO SKIP","TAP TO SKIP"),16,int(h-28),12,Fade(RAYWHITE,.45f));
  return;
 }
 if(atlasReady_&&!montageDone_){scene3d_.draw(world_,atlas_,environment_,cruisePosition_,true,cinematicTime_);auto shot=eleeveon::engine::cinematicShot(cinematicTime_);DrawRectangle(0,0,int(w),int(h),Fade(BLACK,1-shot.fade));}
 if(!montageDone_&&atlasReady_){DrawRectangle(0,0,int(w),int(h*.09f),BLACK);DrawRectangle(0,int(h*.91f),int(w),int(h*.09f),BLACK);DrawText("ANY KEY TO SKIP",16,int(h-26),12,RAYWHITE);return;}
 float coverW=0.f;
 if(coverLoaded_){
  // Cinematic, dimmed backdrop fills any aspect ratio; complete poster stays visible.
  const float scale=std::max(w/float(cover_.width),h/float(cover_.height));
  const float srcW=w/scale,srcH=h/scale;
  if(!atlasReady_)DrawTexturePro(cover_,{(cover_.width-srcW)/2.f,(cover_.height-srcH)/2.f,srcW,srcH},{0,0,w,h},{0,0},0,WHITE);
  DrawRectangle(0,0,int(w),int(h),{8,14,22,150});
  coverW=std::min(h*.67f,w*.59f);
  const float posterScale=std::min(coverW/cover_.width,h/cover_.height);
  const float pulse= .97f+.02f*std::sin(cinematicTime_*.8f);
  const float pw=cover_.width*posterScale*pulse,ph=cover_.height*posterScale*pulse;
  DrawTexturePro(cover_,{0,0,float(cover_.width),float(cover_.height)},{(coverW-pw)*.5f,(h-ph)*.5f,pw,ph},{0,0},0,WHITE);
 }
 if(!coverLoaded_){
  DrawText("ZEVOTU",int(w*.12f),int(h*.25f),int(std::min(72.f,w*.10f)),RAYWHITE);
  DrawText("COVER IMAGE MISSING",int(w*.12f),int(h*.43f),24,{247,172,87,255});
  DrawText("Extract assets/ui/cover.jpg from the complete ZIP",int(w*.12f),int(h*.49f),18,RAYWHITE);
 }
 const float rightX=coverLoaded_?std::max(coverW+24.f,w*.59f):w*.22f;
 const float centerX=(rightX+w)/2.f;
 const float buttonY=h*.56f;
 const int titleSize=int(std::min(48.f,(w-rightX)*.15f));
 if(eleeveon::mobile::compactHud()){
  auto b=mobileTitleButtons(centerX,w,h);DrawText("ZEVOTU",int(centerX-MeasureText("ZEVOTU",titleSize)/2),int(h*.27f),titleSize,RAYWHITE);
  auto control=[](Rectangle r,const char* label,Color background,Color foreground){DrawRectangleRounded(r,.2f,6,background);const int fs=std::clamp(int(r.height*.46f),14,22);DrawText(label,int(r.x+(r.width-MeasureText(label,fs))/2),int(r.y+(r.height-fs)/2),fs,foreground);};
  control(b.play,"PLAY",{226,158,48,255},DARK);control(b.audio,"AUDIO SETTINGS",{40,85,104,255},RAYWHITE);control(b.help,"HELP",{40,85,104,255},RAYWHITE);return;
 }

 DrawText("ZEVOTU",int(centerX-MeasureText("ZEVOTU",titleSize)/2),int(h*.35f),titleSize,RAYWHITE);
 DrawRectangleRounded({centerX-125.f,buttonY,250.f,60.f},.22f,8,{226,static_cast<unsigned char>(138+15*std::sin(GetTime()*2.0)),48,255});
 DrawText("PLAY",int(centerX-MeasureText("PLAY",32)/2),int(buttonY+14),32,{17,22,27,255});
 const char* playHint=eleeveon::mobile::hint("ENTER / CLICK TO EXPLORE","TAP PLAY TO EXPLORE");
 DrawText(playHint,int(centerX-MeasureText(playHint,16)/2),int(buttonY+77),16,RAYWHITE);
 DrawRectangleRounded({centerX-125.f,buttonY+100,250.f,35.f},.15f,6,{40,85,104,255});
 DrawText("AUDIO SETTINGS",int(centerX-MeasureText("AUDIO SETTINGS",18)/2),int(buttonY+108),18,RAYWHITE);
 const char* coverHint=eleeveon::mobile::hint("F1 CONTROLS | F4 AUDIO | F11 FULLSCREEN","HELP | AUDIO");
 DrawText(coverHint,int(centerX-MeasureText(coverHint,15)/2),int(h-40-eleeveon::mobile::controlInset(int(w),int(h))),15,{219,220,213,255});
}
void Game::saveCruiseLocation()const{
 std::FILE* f=std::fopen("labadi-cruise-v11.position","w");
 if(f){std::fprintf(f,"LABADI_CRUISE_11 %.3f %.3f\n",cruisePosition_.x,cruisePosition_.y);std::fclose(f);}
}
void Game::loadCruiseLocation(){
 std::FILE* f=std::fopen("labadi-cruise-v11.position","r");
 if(!f)return;
 char tag[64]{};float x=0,y=0;
 if(std::fscanf(f,"%63s %f %f",tag,&x,&y)==3&&std::string(tag)=="LABADI_CRUISE_11"&&atlasReady_){
  Vector2 candidate{x,y};
  if(!eleeveon::engine::validSavedPosition({x,y}))candidate={12780.f,13500.f};
  if(!atlas_.walkable(candidate,15.f)){scene3d_.resetPhysics();if(!scene3d_.recoverToRoad(atlas_,candidate))candidate={12780.f,13500.f};}
  cruisePosition_=candidate;
 }
 std::fclose(f);
}
void Game::draw() {
 if(scene3d_.remoteFlight()){
  double epoch=((world_.state.day-1)*1440.+world_.state.minute)*60.;auto geo=scene3d_.civilGeo();
  if(surveyGPSOpen_){ClearBackground({13,28,33,255});globalGPS_.draw({25,62.5f,float(GetScreenWidth()-50),float(GetScreenHeight()-125)},geo,epoch,false,scene3d_.civilHeading(),scene3d_.civilRunwayPath(globalGPS_.target));DrawText(eleeveon::mobile::hint("ZEVOTU GLOBAL GPS | F: search | Tab / Esc: resume flight","ZEVOTU GLOBAL GPS | Find: search | Back: resume flight"),25,20,18,RAYWHITE);}
  else{scene3d_.drawRegional(epoch);drawHud();globalGPS_.guidance(geo,false,GetScreenHeight()-155,scene3d_.civilRunwayPath(globalGPS_.target));if(panel_==Panel::None)scene3d_.drawCivilArrival(globalGPS_.target,GetScreenHeight()-155);if(speedometerAvailable())speedometer_.draw(speedometerReading());if(panel_!=Panel::None){DrawRectangle(0,0,GetScreenWidth(),GetScreenHeight(),Fade(BLACK,.65f));int x=std::max(12,GetScreenWidth()/2-220),y=GetScreenHeight()/2-100;DrawRectangle(x,y,440,200,{26,44,48,245});DrawText("FLIGHT PAUSED",x+20,y+18,22,RAYWHITE);DrawText(eleeveon::mobile::hint("Esc / M: resume | Tab: GPS | F7: camera","Tap Back to resume | Map for GPS"),x+20,y+60,15,WHITE);DrawText(eleeveon::mobile::hint("T: time pace | J: level / heading hold","Use flight controls and Actions to change pace"),x+20,y+90,15,WHITE);DrawText("Ground-only travel and vehicle actions disabled in flight",x+20,y+125,14,LIGHTGRAY);}}return;
 }

 if(terrainSurvey_.civilArrival&&terrainSurvey_.survey.active){
  using namespace eleeveon::engine;const auto& sv=terrainSurvey_.survey;const auto& gp=terrainSurvey_.groundPlay;double epoch=((world_.state.day-1)*1440.+world_.state.minute)*60.;
  if(surveyGPSOpen_){ClearBackground({13,28,33,255});globalGPS_.draw({25,62.5f,float(GetScreenWidth()-50),float(GetScreenHeight()-125)},sv.location,epoch,false,gp.heading(sv));DrawText(eleeveon::mobile::hint("ZEVOTU GLOBAL GPS | F: search | Tab / Esc: resume exploration","ZEVOTU GLOBAL GPS | Find: search | Back: resume exploration"),25,20,18,RAYWHITE);}
  else{terrainSurvey_.draw(epoch,[&](eleeveon::engine::planet::Geo observer){scene3d_.drawParkedRegional(observer,epoch);});drawHud();auto site=planet::infrastructure::nearby(sv.location,1000);DrawRectangle(12,38,440,82,Fade(BLACK,.75f));DrawText(TextFormat("%s | %s",site?site->name:planet::continents[sv.region].name,gp.driving?"DRIVING":"ON FOOT"),20,44,18,RAYWHITE);DrawText(gp.driving?eleeveon::mobile::hint("W/S or arrows drive | Space brake | E exit","Direction controls | Brake | Use to exit"):eleeveon::mobile::hint("WASD / arrows walk | Shift run | Q vehicles","Direction controls | Run | Menu: vehicles"),20,69,15,RAYWHITE);DrawText(gp.driving?sv.status:gp.parked&&global::distance(sv.location,gp.parkedAt)<6?"E: reboard road vehicle":scene3d_.remoteParked()&&global::distance(sv.location,scene3d_.civilGeo())<12?"E: reboard parked aircraft":eleeveon::mobile::hint("Explore freely | Tab GPS | Alt+F10 airport aircraft","Explore freely | Map | Aircraft at airport"),20,92,14,GOLD);globalGPS_.guidance(sv.location,false,GetScreenHeight()-155);if(speedometerAvailable())speedometer_.draw(speedometerReading());drawPanel();}return;
 }
 if(terrainSurvey_.active()){double epoch=((world_.state.day-1)*1440.+world_.state.minute)*60.;if(surveyGPSOpen_&&(terrainSurvey_.survey.active||terrainSurvey_.marineSurvey.vehicle.active)){const bool marine=terrainSurvey_.marineSurvey.vehicle.active;ClearBackground({13,28,33,255});globalGPS_.draw({25,62.5f,float(GetScreenWidth()-50),float(GetScreenHeight()-125)},(marine?terrainSurvey_.marineSurvey.vehicle.location:terrainSurvey_.survey.location),marine?terrainSurvey_.marineSurvey.vehicle.absoluteTime():epoch,marine&&terrainSurvey_.marineSurvey.vehicle.depth>1.5,marine?terrainSurvey_.marineSurvey.vehicle.heading:terrainSurvey_.survey.heading);DrawText(eleeveon::mobile::hint("SURVEY GPS | F: search | Tab/Esc: resume survey","SURVEY GPS | Find: search | Tab/Esc: resume survey"),25,20,18,RAYWHITE);}else{terrainSurvey_.draw(epoch,[&](eleeveon::engine::planet::Geo observer){scene3d_.drawParkedRegional(observer,epoch);});if(terrainSurvey_.survey.active&&!terrainSurvey_.flightPreview.active)globalGPS_.guidance(terrainSurvey_.survey.location,false,GetScreenHeight()-60);else if(terrainSurvey_.marineSurvey.vehicle.active)globalGPS_.guidance(terrainSurvey_.marineSurvey.vehicle.location,terrainSurvey_.marineSurvey.vehicle.depth>1.5,GetScreenHeight()-60);}return;}
 if(aerospace_.active){
  auto& a=aerospace_;using namespace eleeveon::engine;using Shell=space::FlightShell;
  a.worldDay=world_.state.day;a.worldMinute=lightingMinute(preferences_.lighting,world_.state.minute);
  const bool local=flightLocalMap();const bool parked=space::parkedInteraction(a.flight.returning,a.flight.landed,a.flight.failed,a.transfer.active||a.transfer.arrived);
  if(aerospaceMapOnly_){ClearBackground({5,9,22,255});a.universe.draw(a.mapLevel,a.days,a.target,a.flight,a.transfer,a.execution,a.nav,((world_.state.day-1)*1440.+world_.state.minute)*60.);DrawText("TAB / ESC: return to Zevotu map",20,GetScreenHeight()-35,16,WHITE);for(int i=eleeveon::mobile::compactHud()?1:0;i<3;++i){auto r=a.shell.button(i);DrawRectangleRounded(r,.2f,4,{26,44,48,210});DrawText(i==0?"QUICK":i==1?"MAP":"MENU",int(r.x)+8,16,14,WHITE);}drawPanel();return;}
  if(mapOpen_&&local)drawFlightSurfaceMap();
  else if(a.chart){ClearBackground({5,9,22,255});a.universe.draw(a.mapLevel,a.days,a.target,a.flight,a.transfer,a.execution,a.nav,((world_.state.day-1)*1440.+world_.state.minute)*60.);}
  else if(a.help){ClearBackground({8,15,27,255});const auto& page=controlPages[a.helpPage];int fs=std::max(12,std::min(20,GetScreenWidth()/48));DrawText(page[0],24,24,fs+4,SKYBLUE);for(int i=1;i<8;++i)DrawText(page[i],24,64+(i-1)*(fs+12),fs,WHITE);DrawText(parked?eleeveon::mobile::hint("F1 / Esc close","Back to close"):eleeveon::mobile::hint("Left / Right or wheel: browse space controls | F1 / Esc close","Left / Right or wheel: browse space controls | Back to close"),24,GetScreenHeight()-30,fs,WHITE);float y=float(GetScreenHeight()-76);auto b=[&](float x,float width,const char* label){Rectangle r{x,y,width,32};DrawRectangleRounded(r,.2f,4,{32,65,86,235});DrawText(label,int(x)+8,int(y)+8,14,WHITE);};if(!parked){b(24,112,"Previous");b(146,112,"Next");}b(float(GetScreenWidth()-134),114,"Close help");}
  else if(a.trackBooster&&a.flight.separated&&!a.picker&&!a.suitPicker&&!a.destinationPicker&&!a.cabin.active&&!a.stationInterior.active&&!a.surface.active&&!a.astronaut.outside){
   auto q=space::boosterWorldPose(a.flight);
   if(q.local&&atlasReady_){scene3d_.draw(world_,atlas_,environment_,trackedFlightMapPosition(),true,-1.f,&a.flight,a.cameraYaw,a.cameraPitch,a.globeZoom,a.cameraMode,true);a.drawBoosterTelemetry();}else a.drawBoosterOrbital();a.drawControls();
  }
  else {if((a.surfaceLaunch||a.flight.returning)&&!a.trackBooster&&!a.cabin.active&&!a.picker&&!a.chart&&!a.help&&!a.suitPicker&&!a.astronaut.outside&&!a.stationInterior.active&&!a.flight.failed&&!a.transfer.active&&!a.transfer.arrived&&eleeveon::engine::space::surfaceFlightVisible(eleeveon::engine::space::surfaceFlightPosition(a.flight.planet,a.flight.p,a.flight.time),a.flight.returning,a.flight.orbit)&&atlasReady_){scene3d_.draw(world_,atlas_,environment_,flightMapPosition(),true,-1.f,&a.flight,a.cameraYaw,a.cameraPitch,a.globeZoom,a.cameraMode);a.hud.draw(a.flight);a.drawControls();}else a.draw(); }
  if(upperHandling_.assembled()&&parkedSpacecraft_){DrawRectangle(12,GetScreenHeight()-125,GetScreenWidth()-24,52,Fade(BLACK,.8f));DrawText(towerAccess_.moving()?towerAccess_.status():"Crew aboard | L: request launch clearance",24,GetScreenHeight()-112,18,SKYBLUE);return;}
  if(!mapOpen_&&panel_==Panel::None)a.drawTravelStatus();
  const bool showMini=!mapOpen_&&!a.chart&&!a.help&&!a.cabin.active&&!a.stationInterior.active&&!a.surface.active&&!a.transfer.active&&!a.transfer.arrived&&!a.picker&&!a.suitPicker&&!a.destinationPicker;
  if(local&&showMini&&a.shell.mini){auto r=a.shell.miniBounds(true);auto view=mapView_;view.marked=false;view.underground=false;DrawRectangleRounded({r.x-3,r.y-20,r.width+6,r.height+23},.06f,4,{15,26,30,212});DrawText("ZEVOTU SURFACE",int(r.x+4),int(r.y-16),12,WHITE);atlas_.drawMinimap(r,trackedFlightMapPosition(),0.f,float((marineRecovery_.aboard()?marineRecovery_.heading:a.flight.groundHeading)*180/planet::pi),1.f,view);}
  const bool canReturn=!parked&&!a.fuelTender.active()&&!a.picker&&!a.suitPicker&&!a.stationInterior.active&&!a.astronaut.outside&&!a.surface.active&&!a.descent.active&&!a.ascent.active()&&!a.transfer.active&&!a.flight.docked&&(a.flight.orbit||a.transfer.arrived)&&!a.flight.returning&&!a.flight.failed;
  a.shell.draw(a.flight,musicEnabled_,showMini,{local,parked,a.recoveryExitReady,canReturn,parked&&space::TerminalService::supported(a.flight),parked&&a.flight.activeRecoveryMode()==space::RecoveryMode::CapsuleOcean});
  if(speedometerAvailable())speedometer_.draw(speedometerReading());
  drawPanel();drawTerminalService();return;
 }

 if(coverOpen_){drawCover();drawPanel();return;}
 if(!mapOpen_){drawScene();
 drawSkyCycle(world_.state.day, eleeveon::engine::lightingMinute(preferences_.lighting,world_.state.minute), world_.state.story==Story::Bruku?1:0);
 drawHud();if(world_.state.story==Story::Cruise&&atlasReady_&&panel_==Panel::None){using namespace eleeveon::engine;globalGPS_.guidance(planet::chart::fromAtlas(cruisePosition_.x,cruisePosition_.y),underground_.active(),GetScreenHeight()-155,scene3d_.civilRunwayPath(globalGPS_.target));scene3d_.drawCivilArrival(globalGPS_.target,GetScreenHeight()-155);}if((terminalTow_.active()||inlandTransport_.active())&&world_.state.story==Story::Cruise){const char* tow=inlandTransport_.active()?TextFormat("%s | %.0f m remaining",inlandTransport_.status(),eleeveon::engine::space::inlandLength-inlandTransport_.distance):TextFormat("%s | %.0f m remaining",terminalTow_.status(),eleeveon::engine::space::towLength-terminalTow_.distance);int tw=MeasureText(tow,14);DrawRectangle(std::max(0,GetScreenWidth()-tw-24),GetScreenHeight()-125,tw+18,25,Fade(BLACK,.75f));DrawText(tow,std::max(0,GetScreenWidth()-tw-15),GetScreenHeight()-119,14,SKYBLUE);}
 if(atlasReady_&&world_.state.story==Story::Cruise&&!scene3d_.driving()&&!parkedSpacecraft_&&!aerospace_.active){using namespace eleeveon::engine;namespace ag=planet::aviation_global;const auto& j=terrainSurvey_.flightPreview;auto f=j.connected&&j.arrival.phase==ag::RunwayArrival::Phase::Parked&&j.flight.route.to==0?j.flight:ag::gateAircraft(0,j.gateType);auto g=planet::atlasToGeo(planet::Planet{},region::atlasToMetres(cruisePosition_.x),region::atlasToMetres(cruisePosition_.y),scene3d_.ground(atlas_,cruisePosition_,true));if(eleeveon::engine::global::distance(g,f.location)<14)DrawText(eleeveon::mobile::hint("E board aircraft | T in flight: time pace","Use to board aircraft | Travel pace in flight"),20,GetScreenHeight()-85,16,GOLD);}
 if(atlasReady_&&world_.state.story==Story::Cruise&&!scene3d_.driving()&&std::hypot(cruisePosition_.x-31000.f,cruisePosition_.y-16000.f)<180.f)DrawText(eleeveon::mobile::hint("SPACE CENTRE: E - board spacecraft","SPACE CENTRE: Tap Use to board spacecraft"),20,GetScreenHeight()-85,18,RAYWHITE);
 if(boosterServiceNearby())DrawText(eleeveon::mobile::hint("Shift+E - first-stage recovery service","Recovery service"),20,GetScreenHeight()-116,16,SKYBLUE);
 if(parkedSpacecraft_&&upperHandling_.assembled()&&!scene3d_.driving()&&world_.state.story==Story::Cruise){auto& h=upperHandling_;if(std::hypot(eleeveon::engine::region::atlasToMetres(cruisePosition_.x)-h.x,eleeveon::engine::region::atlasToMetres(cruisePosition_.y)-h.z)<40.)DrawText(eleeveon::mobile::hint("Launch crew lift: 13 m south of stack | E to board","Launch crew lift: 13 m south of stack | Tap Use to board"),20,GetScreenHeight()-110,16,GOLD);}
 if(parkedSpacecraft_&&!scene3d_.driving()&&world_.state.story==Story::Cruise){auto p=flightMapPosition();if(std::hypot(cruisePosition_.x-p.x,cruisePosition_.y-p.y)<=150.f)DrawText(terminalTow_.phase!=eleeveon::engine::space::TerminalTow::Phase::Idle?eleeveon::mobile::hint("E / Shift+E - ground transport services","Use / service actions"):eleeveon::engine::space::TerminalService::supported(aerospace_.flight)?eleeveon::mobile::hint("E - board | Shift+E - ground services","Use to board | Service actions"):eleeveon::mobile::hint("RECOVERED SPACECRAFT: E - board again","RECOVERED SPACECRAFT: Use to board again"),20,GetScreenHeight()-85,18,RAYWHITE);}
 }
 if(mapOpen_){
  int w=GetScreenWidth(),h=GetScreenHeight();
  DrawRectangle(0,0,w,h,eleeveon::mobile::compactHud()?Color{13,28,33,255}:Color{13,28,33,205});
  float mw=float(w-50),mh=float(h-125);
  if(world_.state.story==Story::Cruise&&atlasReady_){
   Rectangle bounds{(w-mw)/2,(h-mh)/2,mw,mh};
   if(globalGPS_.active){using namespace eleeveon::engine;auto pos=underground_.active()?Vector2{underground_.position().x,underground_.position().z}:cruisePosition_;auto geo=planet::atlasToGeo(planet::Planet{},region::atlasToMetres(pos.x),region::atlasToMetres(pos.y),scene3d_.ground(atlas_,pos,true));globalGPS_.draw(bounds,geo,((world_.state.day-1)*1440.+world_.state.minute)*60.,underground_.active(),underground_.active()?std::numeric_limits<double>::quiet_NaN():(scene3d_.active()?scene3d_.navigationBearing():mapBearing_)*planet::deg,scene3d_.civilRunwayPath(globalGPS_.target));text(eleeveon::mobile::hint("ZEVOTU GLOBAL GPS | F: search | G: street","ZEVOTU GLOBAL GPS | Find: search | Street view"),32,16,18,WHITE);text("Enter: street detail when viewing developed region | Geographic route",32,44,15,WHITE);}
   else{atlas_.drawMap(bounds,(underground_.active()?Vector2{underground_.position().x,underground_.position().z}:cruisePosition_),mapView_,scene3d_.flying()?&scene3d_.flightNavigation():nullptr);mapControls_.draw(mapView_,bounds);
   drawNavigationFix(bounds,cruisePosition_,scene3d_.ground(atlas_,cruisePosition_,true),((world_.state.day-1)*1440.+world_.state.minute)*60.,underground_.active());
   text(eleeveon::mobile::hint("ZEVOTU GPS MAP | F: search | G: global | F2: orbital","ZEVOTU GPS MAP | Find: search | Globe view | Orbital view"),32,16,18,WHITE);
   text(mapView_.underground?"UNDERGROUND | U: surface | Drive through road portals":"SURFACE | U: underground | Green: lowlands | Brown: buildings",32,44,15,WHITE);}
  }else{
   environment_.drawMap(world_.state.area,{(w-mw)/2,(h-mh)/2,mw,mh},{world_.state.position.x,world_.state.position.y});
   text("MAP - "+world_.currentArea().name,32,16,22,WHITE);
  }
  text(world_.state.story==Story::Cruise&&atlasReady_?(globalGPS_.active?eleeveon::mobile::hint("Drag: pan | RMB: rotate | Wheel: zoom | F: search | R: north","Drag: pan | Two-finger twist | Pinch: zoom | Find: search | R: north"):eleeveon::mobile::hint("Left drag: pan | Right drag / Shift+wheel: rotate | Middle click: pin | Home: centre | TAB: close","Drag: pan | Two-finger twist: rotate | Select destination | Home: centre | Back: close")):"Red marker: you | TAB / CLICK to close",32,h-31,14,WHITE);
  for(int i=eleeveon::mobile::compactHud()?1:0;i<3;++i){Rectangle r{float(w-216+i*72),8,65,33};DrawRectangleRounded(r,.2f,4,{26,44,48,230});DrawText(i==0?"QUICK":i==1?"MAP":"MENU",int(r.x)+8,16,14,WHITE);}
 }
 if(speedometerAvailable()&&(!eleeveon::mobile::compactHud()||(!mapOpen_&&panel_==Panel::None)))speedometer_.draw(speedometerReading());
 drawPanel();
}
}
