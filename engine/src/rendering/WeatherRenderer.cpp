#include "eleeveon/engine/PlanetaryView.hpp"
#include "SceneRenderInternal.hpp"
#include "labadi/Climate.hpp"
#include "eleeveon/engine/Atmosphere.hpp"
#include "eleeveon/engine/WeatherSystem.hpp"
#include <cmath>
namespace labadi {
void renderSky(const Camera3D& cam,const ClimateSnapshot& climate,int minute,const AmbientFunction& lit){
 if(cam.projection==CAMERA_PERSPECTIVE){
  auto sun=eleeveon::engine::sunDirection(minute);
  auto celestial=[&](float sign,float radius,Color color){Vector3 v{cam.position.x+sun.x*sign*750,cam.position.y+sun.y*sign*750,cam.position.z+sun.z*sign*750};if(sun.y*sign>0)DrawSphere(v,radius,color);};
  celestial(1,13,{255,231,160,255});celestial(-1,8,{220,229,241,255});
  for(int i=0;i<12;++i){float a=i*2.39996f+float(GetTime())*.002f;float r=180.f+(i%4)*95.f;Vector3 v{cam.position.x+std::cos(a)*r,650.f+(i%3)*130.f,cam.position.z+std::sin(a)*r};Color cloud=lit({224,229,235,255});if(eleeveon::engine::planet::cloudVisibility(cam.position.y,v.y)>.05 && (climate.weather!=Weather::Clear||i%3==0)){cloud.a=static_cast<unsigned char>(255*eleeveon::engine::planet::cloudVisibility(cam.position.y,v.y));DrawSphere(v,12,cloud);v.x+=14;DrawSphere(v,10,cloud);}}
 }
}
void renderWaves(const Camera3D& cam,const Terrain& terrain,float time,const eleeveon::engine::WeatherEffects& weather,const AmbientFunction& lit){
 {for(int i=-renderQuality().waveRadius;i<=renderQuality().waveRadius;++i)for(int j=-renderQuality().waveRadius;j<=renderQuality().waveRadius;++j){float x=std::floor(cam.position.x/8)*8+i*8,z=std::floor(cam.position.z/8)*8+j*8;if(terrain.height({x/S,z/S})>-.2f)continue;float y=-.85f+eleeveon::engine::waveHeight(x,z,time,weather.wind);DrawLine3D({x,y,z},{x+2,y,z+.5f},lit({100,160,185,255}));}}
}
void renderRain(float time,const eleeveon::engine::WeatherEffects& weather){
 if(weather.rain>0){int w=GetScreenWidth(),h=GetScreenHeight();if(w>0&&h>0)for(int i=0;i<int(renderQuality().rainLimit*weather.rain);++i){float x=std::fmod(i*137.f+time*90*weather.wind,float(w));float y=std::fmod(i*83.f+time*620,float(h));DrawLine(int(x),int(y),int(x-5*weather.wind),int(y+14),Color{190,210,230,100});}}
}
}
