#include "SceneRenderInternal.hpp"
#include <algorithm>
#include "eleeveon/engine/LocalLighting.hpp"
#include <cmath>
#include "eleeveon/engine/BuildingGeometry.hpp"
#include "eleeveon/engine/InteriorLayout.hpp"
#include "eleeveon/engine/BuildingServices.hpp"
namespace labadi {
void block(Vector2 p,float w,float d,float h,Color c,float base){DrawCube(point(p,base+h/2),w*S,h,d*S,c);}
void architecture(Vector2 p,float w,float d,float h,int floors,const std::string& style,float base,float foundation,bool detail,const LightFunction& light,bool enterable){
 using namespace eleeveon::engine; w*=S;d*=S;
 auto design=designBuilding(w,d,h,floors,style,detail); if(design.boxes.empty())return;
 if(enterable){design.boxes.erase(std::remove_if(design.boxes.begin(),design.boxes.end(),[](auto b){return b.part==BuildingPart::Wall||b.part==BuildingPart::Door||b.part==BuildingPart::Trim;}),design.boxes.end());auto walls=interiorWalls(w,d,h);design.boxes.insert(design.boxes.end(),walls.begin(),walls.end());design.boxes.push_back({0,-.06f,0,w,.12f,d,BuildingPart::Foundation});design.boxes.push_back({0,h-.1f,0,w,.2f,d,BuildingPart::Roof});}
 auto at=[&](float x,float y,float z){return Vector3{p.x*S+x,base+y,p.y*S+z};};
 auto interiorLight=[&](Color c,Vector3 v){
   Color shaded=light(c,v);
   if(!enterable || !detail || !renderQuality().contactShadows)return shaded;
   const auto lamp=at(0,h-.35f,0);
   float strength=.85f*pointLight(v.x-lamp.x,v.y-lamp.y,v.z-lamp.z,std::max(7.f,h+3.f));
   return Color{(unsigned char)addLightChannel(shaded.r,c.r,strength),
     (unsigned char)addLightChannel(shaded.g,c.g,strength*.88f),
     (unsigned char)addLightChannel(shaded.b,c.b,strength*.65f),c.a};
 };
 Color wall=style=="factory"||style=="warehouse"?Color{170,177,179,255}:style=="school"?Color{230,211,157,255}:style=="village_house"?Color{184,133,92,255}:Color{211,194,166,255};
 if(style=="office"||style=="office_tower")wall={160,181,192,255};else if(style=="hospital"||style=="clinic")wall={225,229,222,255};else if(style=="hotel"||style=="beach_resort")wall={222,208,181,255};else if(style=="apartment"||style=="apartment_block")wall={192,178,157,255};
 Color roof=style=="warehouse"?Color{108,120,128,255}:Color{139,77,57,255};
 if(foundation>0)DrawCube(at(0,-foundation/2,0),w,foundation,d,light({123,118,108,255},at(0,-foundation/2,0)));
 for(auto b:design.boxes){Color c=wall;switch(b.part){case BuildingPart::Roof:c=roof;break;case BuildingPart::Glass:c={70,112,139,255};break;case BuildingPart::Door:c={89,65,48,255};break;case BuildingPart::Frame:c={55,62,66,255};break;case BuildingPart::Canopy:c=roof;break;case BuildingPart::Railing:c={65,73,79,255};break;case BuildingPart::Balcony:case BuildingPart::Column:case BuildingPart::Parapet:case BuildingPart::Trim:c={170,158,139,255};break;default:break;}auto v=at(b.x,b.y,b.z);auto m=SurfaceMaterial::Plaster;switch(b.part){case BuildingPart::Roof:m=SurfaceMaterial::Roof;break;case BuildingPart::Glass:m=SurfaceMaterial::Glass;break;case BuildingPart::Door:m=SurfaceMaterial::Wood;break;case BuildingPart::Foundation:m=SurfaceMaterial::Concrete;break;default:if(style=="factory"||style=="warehouse")m=SurfaceMaterial::Metal;break;} if(detail)drawSurfaceCube(v,b.w,b.h,b.d,b.part==BuildingPart::Roof||b.part==BuildingPart::Glass?light(c,v):interiorLight(c,v),m);else DrawCube(v,b.w,b.h,b.d,light(c,v));}
 if(enterable&&detail){for(auto f:fixtures(w,d,h,style)){auto b=f.box;auto v=at(b.x,b.y,b.z);Color c=f.solid?(style=="school"?Color{145,105,67,255}:Color{155,130,95,255}):Color{255,240,190,255};DrawCube(v,b.w,b.h,b.d,f.solid?interiorLight(c,v):c);}}
 if(design.roofRise>0){auto a=at(-w/2,h,-d/2),b=at(w/2,h,-d/2),c=at(w/2,h,d/2),e=at(-w/2,h,d/2),r=at(0,h+design.roofRise,-d/2),t=at(0,h+design.roofRise,d/2);auto tri=[&](Vector3 x,Vector3 y,Vector3 z,Color col){auto shade=light(col,{(x.x+y.x+z.x)/3,(x.y+y.y+z.y)/3,(x.z+y.z+z.z)/3});DrawTriangle3D(x,y,z,shade);DrawTriangle3D(z,y,x,shade);};tri(a,b,r,wall);tri(e,t,c,wall);tri(a,r,t,roof);tri(a,t,e,roof);tri(b,c,t,roof);tri(b,t,r,roof);}
}
std::pair<float,float> buildingSite(const Terrain& t,const AtlasBuilding& b){float lo=t.height(xy(b.position)),hi=lo;for(float x:{-1.f,1.f})for(float z:{-1.f,1.f}){float y=t.height({b.position.x+x*b.width/2,b.position.y+z*b.depth/2});lo=std::min(lo,y);hi=std::max(hi,y);}return {lo,hi};}
bool accessible(const AtlasBuilding& b,float relief){return eleeveon::engine::publicInterior(b.visual,b.width*S,b.depth*S,b.heightMeters,relief);}

}
