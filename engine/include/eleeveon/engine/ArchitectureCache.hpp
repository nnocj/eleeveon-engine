#pragma once
#include "ArchitectureDetail.hpp"
#include <list>
#include <tuple>
namespace eleeveon::architecture {
// Existing atlas collision is rectangular. Keep the same footprint until collision is modular.
inline const Archetype* atlasArchetype(const std::string& visual){
 for(const auto& a:catalog){std::string id=a.id;if(id.substr(id.find('.')+1)==visual)return &a;}
 return nullptr;
}
class MeshCache {
 using Key=std::tuple<std::string,float,float,float,unsigned,unsigned,bool>;
 struct Entry{Key key;std::vector<Triangle> mesh;};
 std::list<Entry> entries;
 std::size_t limit;
public:
 explicit MeshCache(std::size_t capacity=64):limit(std::max<std::size_t>(1,capacity)){}
 std::size_t size()const{return entries.size();}
 const std::vector<Triangle>& get(const Archetype& a,float w,float d,float h,unsigned floors,unsigned palette,bool detailed){
  Key key{a.id,w,d,h,floors,palette%4,detailed};
  for(auto i=entries.begin();i!=entries.end();++i)if(i->key==key){entries.splice(entries.begin(),entries,i);return entries.front().mesh;}
  modular::Properties p;p.width=w;p.depth=d;p.height=h;p.floors=floors;
  DetailStyle s;constexpr modular::Color walls[]={{220,211,190,255},{190,207,216,255},{231,224,210,255},{183,195,173,255}};s.wall=walls[palette%4];s.roofRise=std::min(1.2f,h*.15f);s.windowSpacing=detailed?3.f:6.f;s.balconies=false;s.canopies=false;
  auto safe=a;safe.form=Form::Rectangular;
  auto mesh=detailMesh(safe,p,s);
  entries.push_front({key,std::move(mesh)});if(entries.size()>limit)entries.pop_back();return entries.front().mesh;
 }
};
inline unsigned stablePalette(const std::string& id){unsigned h=2166136261u;for(unsigned char c:id)h=(h^c)*16777619u;return h%4;}
}
