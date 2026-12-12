#include "eleeveon/environment/Environment.hpp"
#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>
namespace eleeveon::environment {
namespace {
using config::Type; using config::Schema; using config::Document; using math::pi;
constexpr double rad=pi/180.;
[[noreturn]] void fail(const std::string& id,const std::string& why){throw std::runtime_error(id+": "+why);}
template<class T> std::optional<T> opt(const Document& d,const char* key){if(d.has(key))return d.get<T>(key);return {};}
const Schema schema={{"name",{Type::Text,true}},{"kind",{Type::Text,true}},{"parent",{Type::Text}},{"code",{Type::Text}},{"legacy-id",{Type::Integer}},{"radius-m",{Type::Real}},{"mass-kg",{Type::Real}},{"rotation-s",{Type::Real}},{"tilt-deg",{Type::Real}},{"solid",{Type::Boolean}},{"orbit-m",{Type::Real}},{"phase-rad",{Type::Real}},{"inclination-deg",{Type::Real}},{"eccentricity",{Type::Real}},{"latitude-deg",{Type::Real}},{"longitude-deg",{Type::Real}},{"altitude-m",{Type::Real}},{"east-radius-deg",{Type::Real}},{"north-radius-deg",{Type::Real}},{"inhabited",{Type::Boolean}},{"runway-length-m",{Type::Real}},{"runway-width-m",{Type::Real}},{"offset-x-m",{Type::Real}},{"offset-y-m",{Type::Real}},{"offset-z-m",{Type::Real}},{"width-m",{Type::Real}},{"height-m",{Type::Real}},{"depth-m",{Type::Real}},{"gravity-mps2",{Type::Real}},{"pressure-pa",{Type::Real}},{"temperature-k",{Type::Real}}};
bool any(const Document& d,std::initializer_list<const char*> keys){for(auto k:keys)if(d.has(k))return true;return false;}
double required(const Document& d,const char* k){if(!d.has(k))fail(d.id,std::string("missing ")+k);return d.get<double>(k);}
double value(const Document& d,const char* k,double fallback=0){return opt<double>(d,k).value_or(fallback);}
void positive(const std::string& id,double x){if(!(x>0)||!std::isfinite(x))fail(id,"expected positive finite quantity");}
void checkGeo(Geo g){if(!std::isfinite(g.latitude)||!std::isfinite(g.longitude)||!std::isfinite(g.altitude)||std::abs(g.latitude)>pi/2||std::abs(g.longitude)>pi)throw std::invalid_argument("invalid geographic coordinate");}
bool localKind(const std::string& k){return k=="continent"||k=="region"||k=="settlement"||k=="location"||k=="building"||k=="room"||k=="environment";}
bool celestial(const std::string& k){return k=="star"||k=="planet"||k=="moon";}
Node parse(const Document& d){Node n;n.id=d.id;n.name=d.get<std::string>("name");n.kind=d.get<std::string>("kind");n.parent=opt<std::string>(d,"parent").value_or("");n.code=opt<std::string>(d,"code").value_or("");n.legacyId=opt<long long>(d,"legacy-id");
 if(!localKind(n.kind)&&!celestial(n.kind)&&n.kind!="universe"&&n.kind!="galaxy"&&n.kind!="system")fail(n.id,"unknown kind");
 if(celestial(n.kind)){Body b{required(d,"radius-m"),required(d,"mass-kg"),value(d,"rotation-s"),value(d,"tilt-deg")*rad,opt<bool>(d,"solid").value_or(n.kind!="star")};positive(n.id,b.radius);positive(n.id,b.mass);if(b.rotationSeconds<0||std::abs(b.tilt)>pi)fail(n.id,"invalid rotation");n.body=b;}
 else if(any(d,{"radius-m","mass-kg","rotation-s","tilt-deg","solid"}))fail(n.id,"body properties on non-body");
 if(n.kind=="planet"||n.kind=="moon"){Orbit o{required(d,"orbit-m"),required(d,"phase-rad"),value(d,"inclination-deg")*rad,value(d,"eccentricity")};positive(n.id,o.semiMajor);if(o.eccentricity<0||o.eccentricity>=1||std::abs(o.inclination)>pi)fail(n.id,"unsupported orbit");n.orbit=o;}
 else if(any(d,{"orbit-m","phase-rad","inclination-deg","eccentricity"}))fail(n.id,"orbit on non-orbiting node");
 if(any(d,{"latitude-deg","longitude-deg","altitude-m"})){if(!localKind(n.kind))fail(n.id,"invalid geographic anchor");n.geo=Geo{required(d,"latitude-deg")*rad,required(d,"longitude-deg")*rad,value(d,"altitude-m")};checkGeo(*n.geo);}
 if(any(d,{"offset-x-m","offset-y-m","offset-z-m"})){if(!localKind(n.kind)||n.geo)fail(n.id,"invalid local offset");n.offset=Vec3{value(d,"offset-x-m"),value(d,"offset-y-m"),value(d,"offset-z-m")};}
 if(any(d,{"width-m","height-m","depth-m"})){if(!localKind(n.kind))fail(n.id,"invalid dimensions");n.size=Vec3{required(d,"width-m"),required(d,"height-m"),required(d,"depth-m")};positive(n.id,n.size->x);positive(n.id,n.size->y);positive(n.id,n.size->z);}
 if(n.kind=="continent"){if(!n.geo)fail(n.id,"continent needs geographic center");n.eastRadius=required(d,"east-radius-deg")*rad;n.northRadius=required(d,"north-radius-deg")*rad;if(*n.eastRadius<=0||*n.eastRadius>=pi/2||*n.northRadius<=0||*n.northRadius>=pi/2)fail(n.id,"invalid continent radii");}
 else if(any(d,{"east-radius-deg","north-radius-deg"}))fail(n.id,"continent radii on other node");
 n.inhabited=opt<bool>(d,"inhabited");n.runwayLength=opt<double>(d,"runway-length-m");n.runwayWidth=opt<double>(d,"runway-width-m");if(n.runwayLength||n.runwayWidth){if(n.kind!="location"||!n.geo||!n.runwayLength||!n.runwayWidth)fail(n.id,"runway needs location, anchor and both dimensions");positive(n.id,*n.runwayLength);positive(n.id,*n.runwayWidth);}
 n.conditions={opt<double>(d,"gravity-mps2"),opt<double>(d,"pressure-pa"),opt<double>(d,"temperature-k")};for(auto c:{n.conditions.gravity,n.conditions.pressure,n.conditions.temperature})if(c&&*c<0)fail(n.id,"negative condition");if(n.conditions.temperature&&*n.conditions.temperature==0)fail(n.id,"temperature must exceed absolute zero");return n;
}
bool allowed(const Node& n,const Node* p){auto k=n.kind;if(!p)return k=="universe"||k=="system"||(localKind(k)&&k!="continent"&&!n.geo);auto a=p->kind;
 if(k=="galaxy")return a=="universe";
 if(k=="system")return a=="universe"||a=="galaxy";
 if(k=="star")return a=="system";
 if(k=="planet")return a=="star";
 if(k=="moon")return a=="planet";
 if(k=="continent")return a=="planet"||a=="moon";
 if(localKind(k))return a=="planet"||a=="moon"||localKind(a);
 return false;
}
Vec3 unit(Geo g){return {std::cos(g.latitude)*std::cos(g.longitude),std::sin(g.latitude),std::cos(g.latitude)*std::sin(g.longitude)};}
}
Catalog Catalog::load(const std::filesystem::path& dir,const std::string& manifest){Catalog c;auto d=config::load(dir,manifest,{{"nodes",{Type::List,true}},{"gravitational-constant",{Type::Real}},{"schema-version",{Type::Integer,true}}});if(d.get<long long>("schema-version")!=1)fail(manifest,"unsupported schema version");c.gravitationalConstant_=value(d,"gravitational-constant",6.67430e-11);positive(manifest,c.gravitationalConstant_);auto ids=d.get<config::Strings>("nodes");if(ids.empty()||ids.size()>10000)fail(manifest,"invalid node count");for(auto& id:ids)c.nodes_.emplace(id,parse(config::load(dir,id,schema)));
 for(auto& kv:c.nodes_){auto& n=kv.second;const Node* p=nullptr;if(!n.parent.empty()){auto it=c.nodes_.find(n.parent);if(it==c.nodes_.end())fail(n.id,"missing parent");p=&it->second;}if(!allowed(n,p))fail(n.id,"invalid parent kind");std::set<std::string> seen;for(auto* x=&n;x;){if(!seen.insert(x->id).second)fail(n.id,"containment cycle");x=x->parent.empty()?nullptr:&c.nodes_.at(x->parent);}if(n.geo){auto b=c.containingBody(n.id);if(!b||!b->body->solid||n.geo->altitude<=-b->body->radius)fail(n.id,"anchor requires solid body and valid altitude");}if(n.offset&&!p)fail(n.id,"root cannot have local offset");if(n.orbit){if(n.orbit->semiMajor*(1-n.orbit->eccentricity)<=p->body->radius+n.body->radius)fail(n.id,"orbit intersects parent");double mu=c.gravitationalConstant_*p->body->mass,period=2*pi*std::sqrt(n.orbit->semiMajor/mu)*n.orbit->semiMajor;if(!std::isfinite(period)||period<=0)fail(n.id,"unrepresentable orbital period");}}
 return c;
}
std::vector<std::string> Catalog::children(const std::string& id) const{at(id);std::vector<std::string> out;for(auto& kv:nodes_)if(kv.second.parent==id)out.push_back(kv.first);return out;}
const Node* Catalog::containingBody(const std::string& id) const{for(auto* n=&at(id);n;n=n->parent.empty()?nullptr:&at(n->parent))if(n->body)return n;return nullptr;}
std::optional<Geo> Catalog::geographicAnchor(const std::string& id) const{for(auto* n=&at(id);n;n=n->parent.empty()?nullptr:&at(n->parent))if(n->geo)return n->geo;return {};}
Placement Catalog::placement(const std::string& id) const {auto& n=at(id);if(n.geo){auto b=containingBody(id);return {b->id,localFrame(*b->body,*n.geo)};}if(n.body||n.parent.empty())return {n.id,{}};if(!localKind(n.kind))fail(id,"no local placement for astronomical grouping");auto p=placement(n.parent);if(n.offset)p.transform=p.transform*math::Transform{*n.offset,{}};return p;}
Conditions Catalog::conditions(const std::string& id) const{Conditions out;auto b=containingBody(id);for(auto* n=&at(id);n;n=n->parent.empty()?nullptr:&at(n->parent)){if(!out.gravity&&n->conditions.gravity)out.gravity=n->conditions.gravity;if(!out.pressure&&n->conditions.pressure)out.pressure=n->conditions.pressure;if(!out.temperature&&n->conditions.temperature)out.temperature=n->conditions.temperature;if(n==b)break;}if(!out.gravity&&b){double r=b->body->radius+geographicAnchor(id).value_or(Geo{}).altitude;out.gravity=gravitationalConstant_*b->body->mass/(r*r);}return out;}
double Catalog::orbitalPeriod(const std::string& id)const{auto& n=at(id);if(!n.orbit)fail(id,"not orbiting");double a=n.orbit->semiMajor,mu=gravitationalConstant_*at(n.parent).body->mass;return 2*pi*std::sqrt(a/mu)*a;}
Vec3 Catalog::orbitalPosition(const std::string& id,double seconds)const{if(!std::isfinite(seconds))fail(id,"invalid time");auto& n=at(id);if(n.kind=="star")return {};if(!n.orbit)fail(id,"not a celestial orbit");auto o=*n.orbit;double period=orbitalPeriod(id),m=std::remainder(o.phase+std::remainder(seconds,period)*2*pi/period,2*pi),lo=-pi,hi=pi;for(int i=0;i<64;++i){double mid=(lo+hi)/2;if(mid-o.eccentricity*std::sin(mid)<m)lo=mid;else hi=mid;}double E=(lo+hi)/2,x=o.semiMajor*(std::cos(E)-o.eccentricity),z=o.semiMajor*std::sqrt(1-o.eccentricity*o.eccentricity)*std::sin(E);return orbitalPosition(n.parent,seconds)+Vec3{x,z*std::sin(o.inclination),z*std::cos(o.inclination)};}
Vec3 cartesian(const Body& b,Geo g){checkGeo(g);positive("body",b.radius);positive("radial distance",b.radius+g.altitude);return unit(g)*(b.radius+g.altitude);}
Geo geographic(const Body& b,Vec3 p){positive("body",b.radius);positive("radial distance",p.norm());return {std::atan2(p.y,std::hypot(p.x,p.z)),std::atan2(p.z,p.x),p.norm()-b.radius};}
double surfaceDistance(const Body& b,Geo a,Geo g){checkGeo(a);checkGeo(g);positive("body",b.radius);auto u=unit(a),v=unit(g);return b.radius*std::atan2(u.cross(v).norm(),u.dot(v));}
math::Transform localFrame(const Body& b,Geo g){auto p=cartesian(b,g);auto yaw=math::Quaternion::axisAngle({0,1,0},-g.longitude-pi/2);auto pitch=math::Quaternion::axisAngle({1,0,0},g.latitude-pi/2);return {p,(yaw*pitch).normalized()};}
Vec3 toInertial(const Body& b,Vec3 p,double seconds){if(!p.finite()||!std::isfinite(seconds)||b.rotationSeconds<0||!std::isfinite(b.rotationSeconds))throw std::invalid_argument("invalid rotation input");if(b.rotationSeconds==0)return p;return math::Quaternion::axisAngle({0,1,0},-std::remainder(seconds,b.rotationSeconds)*2*pi/b.rotationSeconds).rotate(p);}
std::optional<std::string> Catalog::continentAt(const std::string& id,Geo g)const{auto& n=at(id);if(!n.body)fail(id,"not a body");checkGeo(g);auto p=unit(g);double best=1;std::optional<std::string> out;for(auto& kv:nodes_){auto& c=kv.second;if(c.parent!=id||c.kind!="continent")continue;auto f=localFrame(*n.body,*c.geo);double front=p.dot(f.direction({0,1,0}));if(front<=0)continue;double x=p.dot(f.direction({1,0,0}))/(front*std::tan(*c.eastRadius)),y=p.dot(f.direction({0,0,1}))/(front*std::tan(*c.northRadius));double score=std::hypot(x,y);if(score<best){best=score;out=c.id;}}return out;}
}
