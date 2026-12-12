#include "labadi/AtlasData.hpp"
#include "eleeveon/engine/WorldCoasts.hpp"
#include "eleeveon/engine/InteriorLayout.hpp"
#include "eleeveon/engine/CampusNavigation.hpp"
#include "eleeveon/engine/GlobalNavigation.hpp"
#include "eleeveon/engine/BuildingServices.hpp"
#include <algorithm>
#include <iostream>
int main(int argc,char** argv){
 if(argc!=2)return 1;
 labadi::AtlasData<> atlas;if(!atlas.load(argv[1]))return 2;
 eleeveon::engine::Terrain terrain(eleeveon::engine::worldCoasts());
 for(auto campus:{"Labadi National University","Labadi Teaching Hospital"}){
  const bool uni=std::string(campus)=="Labadi National University";
  const auto place=std::find_if(atlas.places().begin(),atlas.places().end(),[&](const auto& p){return p.name==campus&&p.kind=="campus";});
  if(place==atlas.places().end())return 3;
  for(int i=0;i<(uni?6:7);++i){
   const auto id=std::string(uni?"m4_university_":"m4_teaching_hospital_")+std::to_string(i);
   const auto b=std::find_if(atlas.buildings().begin(),atlas.buildings().end(),[&](const auto& b){return b.id==id;});
   if(b==atlas.buildings().end()){std::cerr<<"Missing "<<id<<'\n';return 4;}
   if(std::hypot(b->position.x-place->position.x,b->position.y-place->position.y)>900.f)return 5;
   float lo=terrain.height({b->position.x,b->position.y}),hi=lo;
   for(float x:{-1.f,1.f})for(float z:{-1.f,1.f}){float h=terrain.height({b->position.x+x*b->width/2,b->position.y+z*b->depth/2});lo=std::min(lo,h);hi=std::max(hi,h);}
   if(!eleeveon::engine::publicInterior(b->visual,b->width*.1f,b->depth*.1f,b->heightMeters,hi-lo))return 6;
   using namespace eleeveon::engine;
   auto entrance=campus::entrance(*b);
   if(!atlas.walkable(entrance,11.f)){std::cerr<<id<<" blocked approach\n";return 8;}
   if(std::abs(terrain.height({entrance.x,entrance.y})-hi)>.65f){std::cerr<<id<<" approach height mismatch\n";return 9;}
   float w=b->width*.1f,d=b->depth*.1f;
   for(auto wall:interiorWalls(w,d,b->heightMeters))if(wallBlocks(wall,0,d/2+2,0,d/2-2,0)){std::cerr<<id<<" door blocked by wall\n";return 10;}
   for(auto f:fixtures(w,d,b->heightMeters,b->visual))if(f.solid&&wallBlocks(f.box,0,d/2+2,0,d/2-2,0))return 11;
   auto geo=planet::chart::fromAtlas(entrance.x,entrance.y);MapPoint back;
   if(!planet::chart::toAtlas(geo,back)||std::hypot(back.x-entrance.x,back.y-entrance.y)>.02f)return 12;
   planet::chart::Chart chart;chart.center=geo;chart.span=150;auto centre=chart.project(planet::chart::fromAtlas(b->position.x,b->position.y));if(!centre.valid||std::hypot(centre.x,centre.y)>.15||std::hypot(centre.x,centre.y)<.02)return 13;
   auto nearby=atlas.nearbyBuildings(b->position,0);if(std::find(nearby.begin(),nearby.end(),std::size_t(b-atlas.buildings().begin()))==nearby.end())return 7;
  }
  auto main=eleeveon::engine::campus::nearestEntrance(atlas,uni?1:2,place->position);if(!main)return 14;
  auto entry=eleeveon::engine::campus::entrance(*main);auto geo=eleeveon::engine::planet::chart::fromAtlas(entry.x,entry.y);
  std::cout<<campus<<": "<<(uni?6:7)<<" accepted footprints, walkable entrance approach and door geometry; main entrance "<<main->id<<" at "<<entry.x<<","<<entry.y<<" GPS "<<std::fixed<<std::setprecision(7)<<geo.lat/eleeveon::engine::planet::deg<<", "<<geo.lon/eleeveon::engine::planet::deg<<"\n";
  std::ostringstream text;text<<std::fixed<<std::setprecision(7)<<geo.lat/eleeveon::engine::planet::deg<<", "<<geo.lon/eleeveon::engine::planet::deg;eleeveon::engine::planet::Geo parsed;if(!eleeveon::engine::planet::chart::parseCoordinates(text.str(),parsed)||eleeveon::engine::global::distance(geo,parsed)>.02)return 15;
 }
}
