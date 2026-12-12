#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
namespace eleeveon::modular {
enum class Kind { Building, Window, Door, Roof, Fence, Vegetation, Road, Furniture, Utility, Vehicle, Natural };
struct Color { std::uint8_t r=255,g=255,b=255,a=255; };
struct Material { std::string id; Color tint; float roughness=0.8f, metallic=0; };
struct Properties { Color tint; float width=1,height=1,depth=1; unsigned floors=1; std::string material; bool collision=true, enterable=false; };
struct Overrides { std::optional<Color> tint; std::optional<float> width,height,depth; std::optional<unsigned> floors; std::optional<std::string> material; std::optional<bool> collision,enterable; };
inline void apply(Properties& p,const Overrides& o) {
#define ZPROP(x) if(o.x) p.x=*o.x
 ZPROP(tint); ZPROP(width); ZPROP(height); ZPROP(depth); ZPROP(floors); ZPROP(material); ZPROP(collision); ZPROP(enterable);
#undef ZPROP
}
inline std::uint64_t stableId(const std::string& s) { std::uint64_t h=14695981039346656037ull; for(unsigned char c:s){h^=c;h*=1099511628211ull;} return h; }
inline std::uint64_t mix(std::uint64_t x) { x+=0x9e3779b97f4a7c15ull; x=(x^(x>>30))*0xbf58476d1ce4e5b9ull; x=(x^(x>>27))*0x94d049bb133111ebull; return x^(x>>31); }
inline double variation(std::uint64_t seed,std::uint64_t channel) { return (mix(seed^mix(channel))>>11)*0x1.0p-53; }
struct Asset { std::string id,geometry; Kind kind; unsigned version=1; Properties defaults; std::vector<Kind> allowedComponents; };
struct Preset { std::string id; Kind kind; Overrides properties; };
struct Instance { std::uint64_t id; std::string asset; unsigned version; Properties properties; };
struct RuntimeState { bool doorOpen=false, lightsOn=false; float damage=0; };
class Registry {
 std::map<std::string,Material> materials_; std::map<std::string,Asset> assets_; std::map<std::string,Preset> presets_;
 static bool unit(float x){return std::isfinite(x)&&x>=0&&x<=1;}
 void validate(const Properties& p) const { for(float x:{p.width,p.height,p.depth}) if(!std::isfinite(x)||x<=0||x>100000) throw std::invalid_argument("invalid dimensions"); if(!p.floors||p.floors>300||(!p.material.empty()&&!materials_.count(p.material))) throw std::invalid_argument("invalid properties"); }
 public:
 void add(Material m){if(m.id.empty()||!unit(m.roughness)||!unit(m.metallic)||materials_.count(m.id))throw std::invalid_argument("invalid material"); auto id=m.id;materials_.emplace(id,std::move(m));}
 void add(Asset a){validate(a.defaults);if(a.id.empty()||a.geometry.empty()||!a.version||assets_.count(a.id))throw std::invalid_argument("invalid asset");auto id=a.id;assets_.emplace(id,std::move(a));}
 void add(Preset p){if(p.id.empty()||presets_.count(p.id))throw std::invalid_argument("invalid preset");auto id=p.id;presets_.emplace(id,std::move(p));}
 const Asset& asset(const std::string& id)const{return assets_.at(id);}
 bool compatible(const std::string& parent,const std::string& child)const{const auto& a=asset(parent);for(auto k:a.allowedComponents)if(k==asset(child).kind)return true;return false;}
 Instance instantiate(const std::string& id,const std::string& locationKey,const std::vector<std::string>& layers={},const Overrides& local={})const{if(locationKey.empty())throw std::invalid_argument("empty instance key");const auto& a=asset(id);auto p=a.defaults;for(const auto& key:layers){const auto& preset=presets_.at(key);if(preset.kind!=a.kind)throw std::invalid_argument("preset kind mismatch");apply(p,preset.properties);}apply(p,local);validate(p);return {stableId(locationKey),id,a.version,p};}
 std::size_t size()const{return assets_.size();}
};
inline Registry starterRegistry(){Registry r; r.add(Material{"plaster",{230,220,200,255},.85f,0});r.add(Material{"glass",{120,170,190,255},.15f,0});r.add(Material{"steel",{150,155,160,255},.35f,.9f});r.add(Material{"wood",{140,100,65,255},.8f,0}); Properties p;p.width=12;p.height=4;p.depth=9;p.material="plaster";p.enterable=true;r.add(Asset{"building.prototype","building.shell",Kind::Building,1,p,{Kind::Window,Kind::Door,Kind::Roof,Kind::Fence}}); Properties w;w.material="glass";r.add(Asset{"window.prototype","window.frame",Kind::Window,1,w,{}});Overrides o;o.tint=Color{220,235,245,255};r.add(Preset{"coastal",Kind::Building,o});return r;}
}
