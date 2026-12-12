#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <stdexcept>
namespace eleeveon::engine {
enum class PlantKind { Palm, Savanna, Forest, Shrub, Grass, Shea, Mangrove, Tropical, Alpine, DryShrub, Flower, Maize, Cassava, Cocoa };
struct PlantPoint {float x,y,z;};
struct PlantBranch {PlantPoint a,b;float radius;};
struct PlantCrown {PlantPoint center;float radius;};
struct Plant {PlantKind kind;float height;std::vector<PlantBranch> branches;std::vector<PlantCrown> crowns;};
inline unsigned plantHash(unsigned n){n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);}
inline float plantRandom(unsigned n){return (plantHash(n)&65535u)/65535.f;}
inline PlantKind plantKind(float coast,float elevation,unsigned seed){float r=plantRandom(seed);if(r<.16f)return PlantKind::Grass;if(r<.30f)return PlantKind::Shrub;if(coast<180&&elevation<1.5f)return PlantKind::Mangrove;if(coast<350)return PlantKind::Palm;if(elevation>35)return PlantKind::Alpine;if(r>.82f)return PlantKind::Tropical;if(r>.65f)return PlantKind::Forest;if(r>.48f)return PlantKind::Shea;return PlantKind::Savanna;}
inline Plant basePlant(PlantKind k,unsigned seed){float h=(.8f+.4f*plantRandom(seed))*(k==PlantKind::Palm?8:k==PlantKind::Forest?10:k==PlantKind::Savanna?6:k==PlantKind::Shrub?1.3f:.55f);Plant p{k,h,{},{}};if(k==PlantKind::Grass||k==PlantKind::Shrub){for(unsigned i=0;i<5;++i){float a=i*2.39996f;p.branches.push_back({{0,0,0},{std::cos(a)*h*.4f,h*(.6f+.4f*plantRandom(seed+i)),std::sin(a)*h*.4f},h*.035f});}if(k==PlantKind::Shrub)p.crowns.push_back({{0,h*.65f,0},h*.55f});return p;}float bend=(plantRandom(seed+1)-.5f)*h*.2f;PlantPoint top{bend,h,0};p.branches.push_back({{0,0,0},top,h*.035f});for(unsigned i=0;i<(k==PlantKind::Palm?8u:5u);++i){float a=i*2.39996f;float r=h*(k==PlantKind::Savanna?.43f:.27f);PlantPoint tip{bend+std::cos(a)*r,h*(k==PlantKind::Palm?.83f:.88f+.13f*plantRandom(seed+i+2)),std::sin(a)*r};p.branches.push_back({{bend*.8f,h*(k==PlantKind::Palm?1.f:.68f),0},tip,h*.014f});p.crowns.push_back({tip,h*(k==PlantKind::Palm?.075f:.24f)});}return p;}
struct PlantOptions {float scale=1, age=1, spread=1, orientation=0, density=1;};
inline Plant makePlant(PlantKind k,unsigned seed,PlantOptions o={}){
 for(float v:{o.scale,o.age,o.spread,o.density})if(!std::isfinite(v)||v<=0||v>4)throw std::invalid_argument("invalid plant options");
 if(!std::isfinite(o.orientation))throw std::invalid_argument("invalid orientation");
 PlantKind base=k;float size=1,wide=1;
 switch(k){case PlantKind::Shea:base=PlantKind::Savanna;size=1.25f;wide=1.2f;break;case PlantKind::Mangrove:base=PlantKind::Forest;size=.55f;wide=1.25f;break;case PlantKind::Tropical:base=PlantKind::Forest;size=1.45f;break;case PlantKind::Alpine:base=PlantKind::Forest;size=.65f;wide=.55f;break;case PlantKind::DryShrub:base=PlantKind::Shrub;size=.65f;break;case PlantKind::Flower:base=PlantKind::Grass;size=.65f;break;case PlantKind::Maize:base=PlantKind::Grass;size=3;wide=.55f;break;case PlantKind::Cassava:base=PlantKind::Shrub;size=1.3f;break;case PlantKind::Cocoa:base=PlantKind::Forest;size=.45f;break;default:break;}
 auto p=basePlant(base,seed);p.kind=k;
 if(k==PlantKind::Mangrove)for(int i=0;i<6;++i){float a=i*1.0472f;p.branches.push_back({{0,p.height*.24f,0},{std::cos(a)*p.height*.22f,0,std::sin(a)*p.height*.22f},p.height*.018f});}
 if(k==PlantKind::Flower)for(auto b:p.branches)p.crowns.push_back({b.b,.075f});
 if(k==PlantKind::Alpine){p.crowns.clear();for(int i=0;i<4;++i)p.crowns.push_back({{0,p.height*(.42f+i*.17f),0},p.height*(.25f-i*.045f)});}
 float h=size*o.scale*o.age,w=h*wide*o.spread,a=o.orientation+plantRandom(seed+71)*6.2831853f;
 auto transform=[&](PlantPoint& q){float x=q.x*w,z=q.z*w;q={x*std::cos(a)-z*std::sin(a),q.y*h,x*std::sin(a)+z*std::cos(a)};};
 p.height*=h;for(auto& b:p.branches){transform(b.a);transform(b.b);b.radius*=h;}for(auto& c:p.crowns){transform(c.center);c.radius*=w;}
 if(o.density<1&&p.crowns.size()>1)p.crowns.resize(std::max<size_t>(1,size_t(p.crowns.size()*o.density)));
 return p;
}
}
