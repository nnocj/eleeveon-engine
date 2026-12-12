#pragma once
#include "ModularAssets.hpp"
#include <algorithm>
#include <array>
namespace eleeveon::architecture {
enum class Form { Rectangular,L,U,Courtyard,Stepped,Terraced,Round,Cross,Twin,Angled };
enum class Roof { Flat,Gable,Hip,Shed };
struct Archetype { const char* id; Form form; float width,depth; unsigned floors; Roof roof; bool balcony,canopy; };
inline constexpr std::array<Archetype,100> catalog={{
 {"residential.bungalow",Form::Rectangular,10.f,9.f,1,Roof::Flat,true,true},
 {"residential.courtyard_house",Form::Courtyard,13.f,12.f,2,Roof::Gable,false,false},
 {"residential.duplex",Form::U,16.f,15.f,3,Roof::Hip,false,false},
 {"residential.villa",Form::Courtyard,19.f,18.f,4,Roof::Shed,true,false},
 {"residential.terrace_house",Form::Stepped,22.f,9.f,5,Roof::Flat,false,true},
 {"residential.townhouse",Form::Terraced,10.f,12.f,1,Roof::Gable,false,false},
 {"residential.apartment",Form::Round,13.f,15.f,2,Roof::Hip,true,false},
 {"residential.tower_house",Form::Stepped,16.f,18.f,12,Roof::Shed,false,false},
 {"residential.hillside_house",Form::Twin,19.f,9.f,4,Roof::Flat,false,true},
 {"residential.coastal_house",Form::Angled,22.f,12.f,5,Roof::Gable,true,false},
 {"residential.garden_house",Form::Rectangular,10.f,15.f,1,Roof::Hip,false,false},
 {"residential.compound_house",Form::L,13.f,18.f,2,Roof::Shed,false,false},
 {"residential.ranch_house",Form::U,16.f,9.f,3,Roof::Flat,true,true},
 {"residential.atrium_house",Form::Courtyard,19.f,12.f,4,Roof::Gable,false,false},
 {"residential.split_level",Form::Stepped,22.f,15.f,5,Roof::Hip,false,false},
 {"residential.chalet",Form::Terraced,10.f,18.f,1,Roof::Shed,true,false},
 {"residential.row_house",Form::Round,13.f,9.f,2,Roof::Flat,false,true},
 {"residential.penthouse",Form::Cross,16.f,12.f,3,Roof::Gable,false,false},
 {"residential.mansion",Form::Twin,19.f,15.f,4,Roof::Hip,true,false},
 {"residential.studio_house",Form::Angled,22.f,18.f,5,Roof::Shed,false,false},
 {"residential.veranda_house",Form::Rectangular,10.f,9.f,1,Roof::Flat,false,true},
 {"residential.dome_house",Form::Round,13.f,12.f,2,Roof::Gable,true,false},
 {"commercial.corner_shop",Form::Courtyard,12.f,10.f,1,Roof::Gable,true,true},
 {"commercial.arcade",Form::Stepped,15.f,13.f,2,Roof::Hip,false,false},
 {"commercial.mall",Form::Terraced,18.f,16.f,3,Roof::Shed,false,false},
 {"commercial.office_tower",Form::Stepped,21.f,19.f,12,Roof::Flat,true,false},
 {"commercial.bank",Form::Cross,24.f,10.f,5,Roof::Gable,false,true},
 {"commercial.hotel",Form::Twin,12.f,13.f,1,Roof::Hip,false,false},
 {"commercial.restaurant",Form::Angled,15.f,16.f,2,Roof::Shed,true,false},
 {"commercial.market",Form::Rectangular,18.f,19.f,3,Roof::Flat,false,false},
 {"commercial.supermarket",Form::L,21.f,10.f,4,Roof::Gable,false,true},
 {"commercial.showroom",Form::U,24.f,13.f,5,Roof::Hip,true,false},
 {"commercial.mixed_use",Form::Courtyard,12.f,16.f,1,Roof::Shed,false,false},
 {"commercial.business_centre",Form::Stepped,15.f,19.f,2,Roof::Flat,false,false},
 {"commercial.cinema",Form::Terraced,18.f,10.f,3,Roof::Gable,true,true},
 {"commercial.retail_pavilion",Form::Round,21.f,13.f,4,Roof::Hip,false,false},
 {"commercial.food_hall",Form::Cross,24.f,16.f,5,Roof::Shed,false,false},
 {"industrial.warehouse",Form::Round,14.f,11.f,1,Roof::Hip,true,true},
 {"industrial.factory",Form::Cross,17.f,14.f,2,Roof::Shed,false,false},
 {"industrial.workshop",Form::Twin,20.f,17.f,3,Roof::Flat,false,false},
 {"industrial.refinery",Form::Angled,23.f,20.f,1,Roof::Gable,true,false},
 {"industrial.assembly_plant",Form::Rectangular,26.f,11.f,2,Roof::Hip,false,true},
 {"industrial.cold_store",Form::L,14.f,14.f,3,Roof::Shed,false,false},
 {"industrial.textile_mill",Form::U,17.f,17.f,1,Roof::Flat,true,false},
 {"industrial.power_station",Form::Courtyard,20.f,20.f,2,Roof::Gable,false,false},
 {"industrial.recycling_centre",Form::Stepped,23.f,11.f,3,Roof::Hip,false,true},
 {"industrial.logistics_hub",Form::Terraced,26.f,14.f,1,Roof::Shed,true,false},
 {"education.primary_school",Form::Angled,16.f,12.f,1,Roof::Shed,true,true},
 {"education.secondary_school",Form::Rectangular,19.f,15.f,2,Roof::Flat,false,false},
 {"education.university",Form::L,22.f,18.f,3,Roof::Gable,false,false},
 {"education.library",Form::U,25.f,21.f,1,Roof::Hip,true,false},
 {"education.technical_institute",Form::Courtyard,28.f,12.f,2,Roof::Shed,false,true},
 {"education.lecture_hall",Form::Stepped,16.f,15.f,3,Roof::Flat,false,false},
 {"education.laboratory_school",Form::Terraced,19.f,18.f,1,Roof::Gable,true,false},
 {"education.kindergarten",Form::Round,22.f,21.f,2,Roof::Hip,false,false},
 {"health.clinic",Form::U,18.f,13.f,1,Roof::Flat,true,true},
 {"health.hospital",Form::Courtyard,21.f,16.f,2,Roof::Gable,false,false},
 {"health.pharmacy",Form::Stepped,24.f,19.f,3,Roof::Hip,false,false},
 {"health.medical_centre",Form::Terraced,27.f,22.f,1,Roof::Shed,true,false},
 {"health.rehabilitation_centre",Form::Round,30.f,13.f,2,Roof::Flat,false,true},
 {"health.emergency_centre",Form::Cross,18.f,16.f,3,Roof::Gable,false,false},
 {"civic.town_hall",Form::Terraced,20.f,14.f,1,Roof::Gable,true,true},
 {"civic.courthouse",Form::Round,23.f,17.f,2,Roof::Hip,false,false},
 {"civic.police_station",Form::Cross,26.f,20.f,3,Roof::Shed,false,false},
 {"civic.fire_station",Form::Twin,29.f,23.f,1,Roof::Flat,true,false},
 {"civic.ministry",Form::Angled,32.f,14.f,2,Roof::Gable,false,true},
 {"civic.post_office",Form::Rectangular,20.f,17.f,3,Roof::Hip,false,false},
 {"civic.community_office",Form::L,23.f,20.f,1,Roof::Shed,true,false},
 {"civic.civic_centre",Form::U,26.f,23.f,2,Roof::Flat,false,false},
 {"culture.church",Form::Twin,22.f,15.f,1,Roof::Hip,true,true},
 {"culture.mosque",Form::Angled,25.f,18.f,2,Roof::Shed,false,false},
 {"culture.museum",Form::Rectangular,28.f,21.f,3,Roof::Flat,false,false},
 {"culture.theatre",Form::L,31.f,24.f,1,Roof::Gable,true,false},
 {"culture.gallery",Form::U,34.f,15.f,2,Roof::Hip,false,true},
 {"culture.cultural_centre",Form::Courtyard,22.f,18.f,3,Roof::Shed,false,false},
 {"culture.concert_hall",Form::Stepped,25.f,21.f,1,Roof::Flat,true,false},
 {"transport.airport_terminal",Form::L,24.f,16.f,1,Roof::Shed,true,true},
 {"transport.railway_station",Form::U,27.f,19.f,2,Roof::Flat,false,false},
 {"transport.ferry_terminal",Form::Courtyard,30.f,22.f,3,Roof::Gable,false,false},
 {"transport.bus_terminal",Form::Stepped,33.f,25.f,1,Roof::Hip,true,false},
 {"transport.hangar",Form::Terraced,36.f,16.f,2,Roof::Shed,false,true},
 {"transport.parking_structure",Form::Round,24.f,19.f,3,Roof::Flat,false,false},
 {"transport.metro_station",Form::Cross,27.f,22.f,1,Roof::Gable,true,false},
 {"transport.port_terminal",Form::Twin,30.f,25.f,2,Roof::Hip,false,false},
 {"science.observatory",Form::Stepped,26.f,17.f,1,Roof::Flat,true,true},
 {"science.mission_control",Form::Terraced,29.f,20.f,2,Roof::Gable,false,false},
 {"science.rocket_assembly",Form::Round,32.f,23.f,3,Roof::Hip,false,false},
 {"science.research_lab",Form::Cross,35.f,26.f,1,Roof::Shed,true,false},
 {"science.tracking_station",Form::Twin,38.f,17.f,2,Roof::Flat,false,true},
 {"science.planetarium",Form::Round,26.f,20.f,3,Roof::Gable,false,false},
 {"recreation.sports_centre",Form::Cross,28.f,18.f,1,Roof::Gable,true,true},
 {"recreation.resort",Form::Twin,31.f,21.f,2,Roof::Hip,false,false},
 {"recreation.clubhouse",Form::Angled,34.f,24.f,3,Roof::Shed,false,false},
 {"recreation.aquatic_centre",Form::Rectangular,37.f,27.f,1,Roof::Flat,true,false},
 {"recreation.gym",Form::L,40.f,18.f,2,Roof::Gable,false,true},
 {"recreation.visitor_centre",Form::U,28.f,21.f,3,Roof::Hip,false,false},
 {"agriculture.farmhouse",Form::Rectangular,30.f,19.f,1,Roof::Hip,true,true},
 {"agriculture.barn",Form::L,33.f,22.f,2,Roof::Shed,false,false},
 {"agriculture.greenhouse",Form::U,36.f,25.f,3,Roof::Flat,false,false},
 {"agriculture.grain_store",Form::Courtyard,39.f,28.f,1,Roof::Gable,true,false},
}};
struct Volume { float x,z,width,depth,height,yaw; };
inline std::vector<Volume> volumes(const Archetype& a,float w,float d,float h){
 if(!std::isfinite(w)||!std::isfinite(d)||!std::isfinite(h)||w<=0||d<=0||h<=0)throw std::invalid_argument("invalid building size");
 std::vector<Volume> v; auto add=[&](float x,float z,float sx,float sz,float sy,float yaw=0){v.push_back({x*w,z*d,sx*w,sz*d,sy*h,yaw});};
 switch(a.form){
 case Form::Rectangular:add(0,0,1,1,1);break;
 case Form::L:add(-.25f,0,.5f,1,1);add(.25f,-.25f,.5f,.5f,.8f);break;
 case Form::U:case Form::Courtyard:add(0,-.35f,1,.3f,1);for(float s:{-1.f,1.f})add(s*.35f,.15f,.3f,.7f,.85f);if(a.form==Form::Courtyard)add(0,.35f,.4f,.3f,.65f);break;
 case Form::Stepped:add(0,0,1,1,.35f);add(0,0,.72f,.72f,.7f);add(0,0,.45f,.45f,1);break;
 case Form::Terraced:for(int i=0;i<3;++i)add(0,(i-1)/3.f,1-i*.15f,1.f/3,(i+1)/3.f);break;
 case Form::Round:for(int i=0;i<9;++i){float z=(i-4)/9.f;add(0,z,std::sqrt(1-4*z*z),1.f/9,1);}break;
 case Form::Cross:add(0,0,.4f,1,1);for(float s:{-1.f,1.f})add(s*.35f,0,.3f,.4f,.8f);break;
 case Form::Twin:add(-.28f,0,.44f,1,1);add(.28f,0,.44f,1,.8f);add(0,0,.12f,.5f,.3f);break;
 case Form::Angled:add(0,0,.5f,.6f,1);add(-.27f,-.2f,.35f,.5f,.8f,-25);add(.27f,-.2f,.35f,.5f,.8f,25);break;
 }return v;
}
inline modular::Registry registry(){auto r=modular::starterRegistry();for(const auto& a:catalog){modular::Properties p;p.width=a.width;p.depth=a.depth;p.height=a.floors*3.2f;p.floors=a.floors;p.material="plaster";r.add(modular::Asset{a.id,"architecture.parametric",modular::Kind::Building,1,p,{modular::Kind::Window,modular::Kind::Door,modular::Kind::Roof,modular::Kind::Fence}});}return r;}
}
