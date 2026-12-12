#pragma once
#include "InteriorLayout.hpp"
namespace eleeveon::engine {
struct Fixture { BuildingBox box; bool solid; };
inline std::vector<Fixture> fixtures(float w,float d,float h,const std::string& style){
 std::vector<Fixture> out; if(w<7||d<7||h<6)return out;
 auto add=[&](float x,float y,float z,float a,float b,float c,bool solid=true){out.push_back({{x,y,z,a,b,c,BuildingPart::Trim},solid});};
 // Keep the central entrance aisle clear; furniture stays along side walls.
 float x=w/2-1.1f; int rows=std::clamp(int((d-4)/3),1,8);
 for(int i=0;i<rows;++i){float z=-d/2+2+i*(d-4)/rows;
 if(style=="school"){for(int s:{-1,1})add(s*x, .65f,z,1.3f,1.3f,1.4f);}
 else {add(-x,1.25f,z,1.3f,2.5f,1.8f);add(x,.7f,z,1.3f,1.4f,1.8f);}}
 add(0,h-.35f,0,1.8f,.15f,.6f,false);return out;
}
inline const char* serviceMessage(const std::string& style){if(style=="hospital")return "Hospital reception: Medical services are not yet available.";if(style=="hotel")return "Hotel reception: Accommodation booking is not yet available.";if(style=="office")return "Office reception: Employment services are not yet available.";if(style=="mall")return "Shopping centre: Retail services are not yet available.";if(style=="school")return "School reception: Welcome. Lessons and enrolment services are planned.";if(style=="market")return "Market vendor: Welcome. Trading services are planned.";return "Shop attendant: Welcome. Shopping services are planned.";}
}
