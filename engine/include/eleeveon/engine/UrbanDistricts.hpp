#pragma once
#include <string>
#include <algorithm>
#include <cstdlib>
#include <vector>
namespace eleeveon::engine {
struct UrbanLot { std::string id, visual, kind; float x,y,width,depth; int floors; };
inline std::vector<UrbanLot> urbanDistrict(const std::string& name,float x,float y){
 const bool old=name=="Old Site CBD", east=name=="New Site City";
 if(!old&&!east)return {};
 std::vector<UrbanLot> lots;
 for(int row=-5;row<=5;++row)for(int col=-5;col<=5;++col){
  if(row==0||col==0)continue;
  int ring=std::max(std::abs(row),std::abs(col));
  int n=(row+5)*11+col+5;
  UrbanLot b{(old?"old_cbd_":"new_city_")+std::to_string(n),"apartment","residential",x+col*145.f,y+row*145.f,58,62,4+n%5};
  if(ring<=2){b.visual="office_tower";b.kind="commercial";b.floors=18+n%19;b.width=72;b.depth=70;}
  else if(ring==3){b.visual=n%3==0?"hotel":n%3==1?"office":"mall";b.kind="commercial";b.floors=5+n%8;}
  else if(n%7==0){b.visual="school";b.kind="landmark";b.floors=3;}
  else if(n%11==0){b.visual="hospital";b.kind="landmark";b.floors=5;}
  else if(n%4==0){b.visual="shops";b.kind="commercial";b.floors=2;}
  if(east&&ring>=4&&col>0&&n%3==0){b.visual="warehouse";b.kind="industrial";b.floors=2;}
  lots.push_back(b);
 }
 return lots;
}
}
