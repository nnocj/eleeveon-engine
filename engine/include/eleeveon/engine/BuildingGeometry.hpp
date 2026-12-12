#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
namespace eleeveon::engine {
enum class BuildingPart { Wall, Roof, Glass, Door, Trim, Foundation, Frame, Canopy, Balcony, Railing, Column, Parapet };
struct BuildingBox { float x,y,z,w,h,d; BuildingPart part; };
struct BuildingDesign { std::vector<BuildingBox> boxes; float roofRise=0; };
struct BuildingModules { float windowSpacing=2.4f, windowWidthRatio=.48f, windowHeightRatio=.38f, doorWidth=1.5f, doorHeight=2.4f; bool frames=true, canopy=false, balconies=false, veranda=false, parapet=false; };
inline BuildingModules buildingModules(const std::string& style){ BuildingModules m; if(style=="office"||style=="office_tower"){m.windowWidthRatio=.76f;m.windowHeightRatio=.62f;} if(style=="shops"||style=="market"){m.canopy=true;m.doorWidth=2.2f;} if(style=="warehouse"||style=="factory"){m.windowSpacing=4.f;m.windowHeightRatio=.25f;m.doorWidth=3.f;} if(style=="apartment"||style=="apartment_block"||style=="hotel"||style=="beach_resort"||style=="duplex"||style=="two_storey_house")m.balconies=true; if(style=="house"||style=="village_house"||style=="bungalow"||style=="compound_house"||style=="school"||style=="high_end_villa"||style=="hospital"||style=="clinic")m.veranda=true; if(style=="office"||style=="office_tower"||style=="mall"||style=="hospital"||style=="apartment"||style=="apartment_block")m.parapet=true; return m; }
// Local scene units; origin is the centre of the footprint at ground level.
inline BuildingDesign designBuilding(float w,float d,float h,int floors,const std::string& style,bool detail=true,const BuildingModules* custom=nullptr){
 BuildingDesign out; if(!std::isfinite(w)||!std::isfinite(d)||!std::isfinite(h)||w<=0||d<=0||h<=0)return out;
 floors=std::clamp(floors,1,24); const bool pitched=style=="house"||style=="village_house"||style=="school"||style=="market"||style=="warehouse";
 auto add=[&](float x,float y,float z,float a,float b,float c,BuildingPart p){out.boxes.push_back({x,y,z,a,b,c,p});};
 add(0,h/2,0,w,h,d,BuildingPart::Wall);
 float trim=std::min(.18f,h*.05f); if(pitched)out.roofRise=std::min({w*.23f,h*.35f,3.f}); else add(0,h-trim/2,0,w,trim,d,BuildingPart::Roof);
 if(!detail)return out;
 auto m=custom?*custom:buildingModules(style); float spacing=std::isfinite(m.windowSpacing)?std::clamp(m.windowSpacing,.5f,20.f):2.4f;
 float fh=h/floors; int nx=std::clamp(int(w/spacing),1,8),nz=std::clamp(int(d/spacing),1,8);
 float doorW=std::min(w*.28f,std::clamp(m.doorWidth,.2f,10.f)),doorH=std::min(fh*.8f,std::clamp(m.doorHeight,.2f,10.f));
 add(0,doorH/2,d/2+.035f,doorW,doorH,.07f,BuildingPart::Door);
 for(int f=0;f<floors;++f){float y=(f+.58f)*fh,wh=fh*std::clamp(m.windowHeightRatio,.1f,.75f);
 for(int i=0;i<nx;++i){float x=(i+.5f)*w/nx-w/2,ww=w/nx*std::clamp(m.windowWidthRatio,.1f,.85f);for(int s:{-1,1}){if(s==1&&f==0&&std::abs(x)<(doorW+ww)/2)continue;add(x,y,s*(d/2+.025f),ww,wh,.05f,BuildingPart::Glass);}}
 for(int i=0;i<nz;++i){float z=(i+.5f)*d/nz-d/2;for(int s:{-1,1})add(s*(w/2+.025f),y,z,.05f,wh,d/nz*std::clamp(m.windowWidthRatio,.1f,.85f),BuildingPart::Glass);}
 if(f>0)add(0,f*fh,0,w+.04f,trim,d+.04f,BuildingPart::Trim);
 }
 if(m.frames){auto panes=out.boxes;for(auto b:panes)if(b.part==BuildingPart::Glass){float t=std::min({.08f,b.h*.15f,std::max(b.w,b.d)*.12f});bool front=b.d<b.w; if(front){for(int side:{-1,1})add(b.x+side*(b.w-t)/2,b.y,b.z,b.w>t?t:b.w,b.h,.09f,BuildingPart::Frame);add(b.x,b.y-b.h/2+t/2,b.z,b.w,t,.09f,BuildingPart::Frame);}else{for(int side:{-1,1})add(b.x,b.y,b.z+side*(b.d-t)/2,.09f,b.h,t,BuildingPart::Frame);add(b.x,b.y-b.h/2+t/2,b.z,.09f,t,b.d,BuildingPart::Frame);}}}
 if(m.canopy)add(0,std::min(h-.06f,doorH+.15f),d/2+.45f,std::min(w,doorW+1.f),std::min(.12f,h*.1f),.9f,BuildingPart::Canopy);
 if(m.balconies && floors>1){float bw=w*.72f, depth=std::min(1.4f,d*.18f), slab=std::min(.18f,fh*.08f), rail=std::min(.95f,fh*.32f);for(int f=1;f<floors;++f){float y=f*fh;add(0,y-slab/2,d/2+depth/2,bw,slab,depth,BuildingPart::Balcony);add(0,y+rail/2,d/2+depth,bw,rail,.06f,BuildingPart::Railing);for(int side:{-1,1})add(side*bw/2,y+rail/2,d/2+depth/2,.06f,rail,depth,BuildingPart::Railing);}}
 if(m.veranda){float depth=std::min(1.6f,d*.2f), width=w*.8f, top=std::min(fh*.85f,h*.85f), thickness=std::min(.15f,top*.1f), col=std::min(.22f,width*.08f);add(0,top,d/2+depth/2,width,thickness,depth,BuildingPart::Canopy);for(int side:{-1,1})add(side*(width-col)/2,top/2,d/2+depth-col/2,col,top,col,BuildingPart::Column);}
 if(m.parapet&&!pitched){float ph=std::min(.6f,h*.06f), t=std::min({.15f,w*.1f,d*.1f});for(int side:{-1,1}){add(0,h-ph/2,side*(d-t)/2,w,ph,t,BuildingPart::Parapet);add(side*(w-t)/2,h-ph/2,0,t,ph,d,BuildingPart::Parapet);}}
 return out;
}
}
