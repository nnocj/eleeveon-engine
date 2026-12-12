#pragma once
#include "eleeveon/engine/UrbanDistricts.hpp"
#include <cmath>
namespace eleeveon::engine {
// Candidate footprints only: Atlas applies authored-building, land and road clearance.
inline std::vector<UrbanLot> regionalSettlement(const std::string& name,float x,float y){
 enum class Profile { Port, Resort, Fishing, Farm, Forest, Industrial, Heritage };
 Profile p; int radius=3; float spacing=105;
 if(name=="Port City"||name=="Old Harbour"||name=="Torman Logistics Reserve"){p=Profile::Port;radius=4;spacing=150;}
 else if(name=="Labadi Beach"||name=="Resort Island"||name=="Densora Coastal Resort")p=Profile::Resort;
 else if(name=="Fishing Island"||name=="Fishing Harbour"||name=="Eastern Islet"){p=Profile::Fishing;radius=2;spacing=80;}
 else if(name=="Golden Shea Farm"||name=="Golden Plains"||name=="Eastern Agricultural Reserve"){p=Profile::Farm;spacing=180;}
 else if(name=="Forest Village"||name=="Bruku Mountain"){p=Profile::Forest;radius=2;spacing=120;}
 else if(name=="New Site Mines"||name=="Torman Industrial City"){p=Profile::Industrial;radius=4;spacing=160;}
 else if(name=="Heritage Island"||name=="Torman Heritage")p=Profile::Heritage;
 else return {};
 std::vector<UrbanLot> out;
 for(int r=-radius;r<=radius;++r)for(int c=-radius;c<=radius;++c){
  if(r==0||c==0)continue;
  int n=(r+radius)*(2*radius+1)+c+radius;
  UrbanLot b{"regional_"+name+"_"+std::to_string(n),"house","residential",x+c*spacing,y+r*spacing,32,30,1};
  switch(p){
   case Profile::Port: b.visual=n%4==0?"office":"warehouse";b.kind="industrial";b.width=86;b.depth=62;b.floors=2;break;
   case Profile::Industrial: b.visual=n%3==0?"factory":"warehouse";b.kind="industrial";b.width=95;b.depth=75;b.floors=2;break;
   case Profile::Resort: b.visual=n%3==0?"hotel":n%3==1?"beach_resort":"bungalow";b.kind="commercial";b.width=52;b.depth=48;b.floors=n%3==0?5:2;break;
   case Profile::Fishing: b.visual=n%5==0?"market":n%4==0?"warehouse":"village_house";b.kind=n%5==0?"commercial":n%4==0?"industrial":"residential";break;
   case Profile::Farm: b.visual=n%3==0?"warehouse":"village_house";b.kind=n%3==0?"industrial":"residential";b.width=44;b.depth=38;break;
   case Profile::Forest: b.visual=n%5==0?"school":"village_house";b.kind=n%5==0?"landmark":"residential";break;
   case Profile::Heritage: b.visual=n%5==0?"market":n%3==0?"compound_house":"village_house";b.kind=n%5==0?"commercial":"residential";break;
  }
  out.push_back(b);
 }
 return out;
}
inline std::vector<UrbanLot> plannedSettlement(const std::string& name,float x,float y){auto lots=urbanDistrict(name,x,y);if(lots.empty())return regionalSettlement(name,x,y);return lots;}
}
