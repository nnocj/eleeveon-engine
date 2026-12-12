#include "labadi/SpriteLibrary.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
namespace labadi {
namespace {
struct Asset {const char* key;const char* path;};
const Asset resources[]={
  {"water", "assets/objects/terrain/water/deep_ocean.png"},
  {"sea_shallow", "assets/objects/terrain/water/shallow_sea.png"},
  {"grass", "assets/objects/terrain/ground/lush_grass.png"},
  {"short_grass", "assets/objects/terrain/ground/short_grass.png"},
  {"savannah", "assets/objects/terrain/ground/savannah.png"},
  {"forest", "assets/objects/terrain/ground/forest_floor.png"},
  {"dry_grass", "assets/objects/terrain/ground/dry_grass.png"},
  {"sand", "assets/objects/terrain/coast/beach_sand.png"},
  {"rocky", "assets/objects/terrain/ground/rocky_ground.png"},
  {"farm", "assets/objects/terrain/agriculture/ploughed_field.png"},
  {"wetland", "assets/objects/terrain/ground/wetland_mud.png"},
  {"road_two", "assets/objects/roads/tiles/two_lane.png"},
  {"road_dual", "assets/objects/roads/tiles/dual_carriageway.png"},
  {"road_motorway", "assets/objects/roads/tiles/motorway_six_lane.png"},
  {"road_gravel", "assets/objects/roads/tiles/gravel_road.png"},
  {"house", "assets/objects/buildings/residential/compound_house.png"},
  {"bungalow", "assets/objects/buildings/residential/bungalow.png"},
  {"villa", "assets/objects/buildings/residential/high_end_villa.png"},
  {"apartment", "assets/objects/buildings/residential/apartment_block.png"},
  {"shops", "assets/objects/buildings/commercial/row_shops.png"},
  {"market", "assets/objects/buildings/commercial/open_market.png"},
  {"tower", "assets/objects/buildings/commercial/office_tower.png"},
  {"supermarket", "assets/objects/buildings/commercial/supermarket.png"},
  {"school", "assets/objects/buildings/education/basic_school.png"},
  {"clinic", "assets/objects/buildings/health/clinic.png"},
  {"hospital", "assets/objects/buildings/health/district_hospital.png"},
  {"police", "assets/objects/buildings/civic/police_station.png"},
  {"factory", "assets/objects/buildings/industrial/factory.png"},
  {"warehouse", "assets/objects/buildings/industrial/warehouse.png"},
  {"station", "assets/objects/buildings/transport/train_station.png"},
  {"terminal", "assets/objects/buildings/transport/bus_terminal.png"},
  {"resort", "assets/objects/buildings/special/beach_resort.png"},
  {"village_house", "assets/objects/buildings/rural/village_house.png"},
  {"farm_shed", "assets/objects/buildings/rural/farm_shed.png"},
  {"palm", "assets/objects/nature/trees/coconut_palm.png"},
  {"oilpalm", "assets/objects/nature/trees/oil_palm.png"},
  {"mango", "assets/objects/nature/trees/mango_tree.png"},
  {"neem", "assets/objects/nature/trees/neem_tree.png"},
  {"acacia", "assets/objects/nature/trees/acacia_tree.png"},
  {"shea", "assets/objects/nature/trees/shea_tree.png"},
  {"baobab", "assets/objects/nature/trees/baobab_tree.png"},
  {"rainforest", "assets/objects/nature/trees/rainforest_tree.png"},
  {"mangrove", "assets/objects/nature/trees/mangrove_tree.png"},
  {"shrub", "assets/objects/nature/bushes/green_bush.png"},
  {"hibiscus", "assets/objects/nature/flowers/hibiscus_red.png"},
  {"rock", "assets/objects/nature/rocks/large_boulder.png"},
  {"ferns", "assets/objects/nature/plants/ferns.png"},
  {"sedan", "assets/objects/vehicles/cars/sedan_red.png"},
  {"suv", "assets/objects/vehicles/cars/suv_green.png"},
  {"taxi", "assets/objects/vehicles/public_transport/city_taxi.png"},
  {"trotro", "assets/objects/vehicles/public_transport/trotro_blue.png"},
  {"bus", "assets/objects/vehicles/public_transport/city_bus.png"},
  {"truck", "assets/objects/vehicles/freight/box_truck.png"},
  {"motorbike", "assets/objects/vehicles/two_wheelers/motorbike_red.png"},
  {"boat", "assets/objects/vehicles/watercraft/fishing_boat.png"},
  {"ferry", "assets/objects/vehicles/watercraft/passenger_ferry.png"},
  {"resident1", "assets/objects/people/residents/resident_01/spritesheet.png"},
  {"resident2", "assets/objects/people/residents/resident_02/spritesheet.png"},
  {"resident3", "assets/objects/people/residents/resident_03/spritesheet.png"},
  {"resident4", "assets/objects/people/residents/resident_04/spritesheet.png"},
  {"resident5", "assets/objects/people/residents/resident_05/spritesheet.png"},
  {"resident6", "assets/objects/people/residents/resident_06/spritesheet.png"},
  {"vendor", "assets/objects/people/workers/market_vendor_02/spritesheet.png"},
  {"visitor", "assets/objects/people/visitors/visitor_01/spritesheet.png"},
  {"elephant", "assets/objects/animals/savannah/elephant/elephant_walk.png"},
  {"goat", "assets/objects/animals/domestic/goat/goat_walk.png"},
  {"dog", "assets/objects/animals/domestic/dog/dog_walk.png"},
};
}
void SpriteLibrary::load(){
 unload();
 for(const auto& a:resources){
  if(!FileExists(a.path)){missing_.push_back(a.path);continue;}
  Texture2D t=LoadTexture(a.path);
  if(t.id){SetTextureFilter(t,TEXTURE_FILTER_BILINEAR);textures_.emplace(a.key,t);}
  else missing_.push_back(a.path);
 }
 std::printf("ZEVOTU ASSETS: %zu textures loaded; %zu missing.\n",textures_.size(),missing_.size());
 for(const auto& s:missing_)std::fprintf(stderr,"ZEVOTU ASSET MISSING: %s\n",s.c_str());
}
void SpriteLibrary::unload(){for(auto& item:textures_)UnloadTexture(item.second);textures_.clear();missing_.clear();}
bool SpriteLibrary::has(const std::string&id) const {return textures_.find(id)!=textures_.end();}
void SpriteLibrary::center(const std::string&id,Vector2 at,float width,float height,float angle,Color tint) const {
 auto it=textures_.find(id);if(it==textures_.end())return;
 auto t=it->second;
 DrawTexturePro(t,{0,0,float(t.width),float(t.height)},{at.x,at.y,width,height},{width/2.f,height/2.f},angle,tint);
}
void SpriteLibrary::rect(const std::string&id,Rectangle dest,Color tint)const{
 auto it=textures_.find(id);if(it==textures_.end())return;
 auto t=it->second;DrawTexturePro(t,{0,0,float(t.width),float(t.height)},dest,{0,0},0,tint);
}
void SpriteLibrary::character(const std::string&id,Vector2 at,int direction,int frame,float size)const{
 auto it=textures_.find(id);if(it==textures_.end())return;
 auto t=it->second;if(t.width<4||t.height<4)return;
 float cw=float(t.width)/4.f,ch=float(t.height)/4.f;
 DrawTexturePro(t,{float(frame%4)*cw,float(std::clamp(direction,0,3))*ch,cw,ch},{at.x,at.y,size,size},{size/2,size*.75f},0,WHITE);
}
void SpriteLibrary::animal(const std::string&id,Vector2 at,int frame,float size)const{
 auto it=textures_.find(id);if(it==textures_.end())return;
 auto t=it->second;
 float cw=float(t.width)/4.f;
 DrawTexturePro(t,{float(frame%4)*cw,0,cw,float(t.height)},{at.x,at.y,size,size},{size/2,size*.75f},0,WHITE);
}
}
