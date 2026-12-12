#pragma once
#include "InteriorLayout.hpp"
#include "RegionalPlan.hpp"
#include <limits>
namespace eleeveon::engine::campus {
inline int group(const std::string& id){if(id.rfind("m4_university_",0)==0)return 1;if(id.rfind("m4_teaching_hospital_",0)==0)return 2;return 0;}
inline const char* name(int g){return g==1?"Labadi National University":g==2?"Labadi Teaching Hospital":"";}
inline std::string shortName(const std::string& id){int g=group(id);if(!g)return {};auto index=id.back()-'0';if(g==1){switch(index){case 0:return "Lecture Block A";case 1:return "Administration";case 2:return "Academic Offices";case 3:return "Lecture Block B";case 4:return "Lecture Block C";case 5:return "Student Residence";}}else{switch(index){case 0:return "Outpatient Block";case 1:return "Clinical Block A";case 2:return "Clinical Block B";case 3:return "Clinical Block C";case 4:return "Clinical Block D";case 5:return "Clinical Block E";case 6:return "Administration";}}return "Campus building";}
// Entrance geometry uses the same positive-Z wall as InteriorLayout. Stand
// two physical metres outside it, not inside the building or on its centre.
template<class Building> auto entrance(const Building& b){auto p=b.position;p.y+=b.depth*.5f+float(region::metresToAtlas(2.));return p;}
template<class Atlas,class Point> const typename Atlas::Building* nearestEntrance(const Atlas& atlas,int g,Point from){const typename Atlas::Building* best=nullptr;float dist=std::numeric_limits<float>::infinity();for(const auto& b:atlas.buildings()){if(group(b.id)!=g)continue;auto e=entrance(b);if(!atlas.walkable(e,11.f))continue;float d=std::hypot(e.x-from.x,e.y-from.y);if(d<dist){dist=d;best=&b;}}return best;}
}
