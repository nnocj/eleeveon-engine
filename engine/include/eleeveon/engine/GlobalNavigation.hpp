#pragma once
#include "GlobalMapChart.hpp"
#include "NaturalLandscapes.hpp"
#include "TerrestrialEcology.hpp"
#include "MarineEnvironment.hpp"
#include "MapViewport.hpp"
#include "FacilityLayout.hpp"
#include "RecoveryDestination.hpp"
#include "InlandTransportRoute.hpp"
#include "UpperStageHandling.hpp"
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <cctype>
namespace eleeveon::engine::planet::chart {
inline bool validGeo(Geo g){return std::isfinite(g.lat)&&std::isfinite(g.lon)&&std::isfinite(g.alt)&&std::abs(g.lat)<=pi/2&&std::abs(g.lon)<=pi;}
inline Geo fromAtlas(double x,double y){return atlasToGeo(Planet{},region::atlasToMetres(x),region::atlasToMetres(y));}
inline bool toAtlas(Geo g,MapPoint& p){if(!validGeo(g)||global::distance({0,0,0},g)>region::sideMetres()*2)return false;auto a=geoToAtlas(Planet{},g);if(a.x<-.00001||a.z<-.00001||a.x>region::sideMetres()+.00001||a.z>region::sideMetres()+.00001)return false;p={float(region::metresToAtlas(std::clamp(a.x,0.,region::sideMetres()))),float(region::metresToAtlas(std::clamp(a.z,0.,region::sideMetres())))};return true;}
inline std::string folded(std::string s){for(auto& c:s)c=char(std::tolower(static_cast<unsigned char>(c)));return s;}
struct Destination {std::string name,kind;Geo location;bool local=false;};
struct Catalogue {
 std::vector<Destination> entries;
 void reset(){entries.clear();for(auto c:continents)entries.push_back({c.name,"Continent",{c.latitude,c.longitude,0},false});entries.push_back({"Developed region","Regional map",fromAtlas(region::sideAtlasUnits()/2,region::sideAtlasUnits()/2),true});}
 void addInfrastructure(){
 entries.push_back({"Booster Service Access","Aerospace servicing pedestrian perimeter",atlasToGeo(Planet{},space::boosterLandingSite.x-25.,space::boosterLandingSite.z),true});
 entries.push_back({"Aerospace Booster Recovery Complex","Aerospace recovery and servicing",atlasToGeo(Planet{},space::boosterLandingSite.x,space::boosterLandingSite.z),true});
 entries.push_back({"Starship Crew Capture Tower","Aerospace recovery",atlasToGeo(Planet{},space::crewCaptureTower.x,space::crewCaptureTower.z),true});
 entries.push_back({"Starship Launch Crew Lift","Launch stack crew access",atlasToGeo(Planet{},3100.,1613.),true});
 entries.push_back({"Starship Assembly Observation Point","Aerospace assembly safety perimeter",atlasToGeo(Planet{},3140.,1575.),true});
 entries.push_back({"Starship Launch-side Assembly Bay","Aerospace transport and assembly staging",atlasToGeo(Planet{},space::upperLaunchBayX,space::upperLaunchBayZ),true});
 entries.push_back({"Starship Local Staging Bay","Aerospace transport",atlasToGeo(Planet{},space::crewCaptureTower.x,space::upperBayZ),true});
 entries.push_back({"Starship Handling Access","Aerospace servicing pedestrian perimeter",atlasToGeo(Planet{},space::crewCaptureTower.x-25.,space::crewCaptureTower.z),true});
 entries.push_back({"East Coastal Spacecraft Receiving Bay","Aerospace transport",atlasToGeo(Planet{},space::inlandReceivingX,space::inlandReceivingZ),true});
 for(const auto& s:nature::sites)entries.push_back({s.name,s.category,nature::surface(s.centre),false});
 entries.push_back({"Iron Ore Collection Point","Mineral deposit work point",ecology::workPoint(ecology::Resource::Iron),false});entries.push_back({"Grain Harvest Point","Agriculture harvest point",ecology::workPoint(ecology::Resource::Grain),false});
 for(const auto& v:geology::volcanoes){auto q=v.vent;q.alt=geography(q).elevation;entries.push_back({v.name,"Volcano crater geological hazard",q,false});auto l=geology::lookout(v);l.alt=geography(l).elevation;entries.push_back({v.lookoutName,"Volcano research lookout",l,false});}
 for(size_t i=0;i<offshoreIslands.size();++i)entries.push_back({"Averon Offshore Island "+std::to_string(i+1),"Island",offshoreIslands[i].centre,false});
 for(const auto& o:marine::discoveries())entries.push_back({o.name,"Underwater discovery",o.where,false});
 auto arch=marine::rockArch();arch.alt+=13;entries.push_back({"Deep Ocean Rock Arch","Underwater cavern entrance",arch,false});
 entries.push_back({"Averon Island Research Harbour","Harbour",marine::harbourPier(),false});entries.push_back({"Averon Ferry Berth","Ferry",marine::harbourBerth(),false});
 for(size_t i=0;i<marine::ports.size();++i){auto p=marine::ports[i];entries.push_back({p.name,"Port",marine::portBerth(i),false});entries.push_back({std::string(p.name)+" approach","Maritime approach",marine::portApproach(i),false});}
 entries.push_back({"Averon Coastal Fishing Ground","Fishing ground",marine::fishingGround(),false});
 auto fall=marine::riverCascade();fall.alt=marine::sample(fall).surface;entries.push_back({"Averon Cascade Waterfall","Waterfall",fall,false});
 entries.push_back({"Averon Offshore Islands","Marine survey",offshoreIslands[0].centre,false});entries.push_back({"Averon Freshwater Lake Survey","Lake",marine::lakeStart,false});entries.push_back({"Averon Deep Ocean Survey","Submarine survey",marine::deepStart,false});entries.push_back({"Averon River Cascade","Rapids",marine::riverCascade(),false});entries.push_back({"Averon River Survey","River",marine::riverStart,false});entries.push_back({"Averon Intercontinental Boarding","Airport apron",atlasToGeo(Planet{},aerospaceStandX+10.56,aerospaceStandZ+5.25,aerospaceRunwayElevation),true});entries.push_back({"Averon Intercontinental Airport","Airport",atlasToGeo(Planet{},aerospaceStandX+10.56,aerospaceStandZ+5.25,aerospaceRunwayElevation),true});entries.push_back({"Averon Civil Airport","Airport",fromAtlas(region::metresToAtlas(eleeveon::engine::runwayX),region::metresToAtlas(eleeveon::engine::runwayCenter)),true});for(auto s:infrastructure::sites){entries.push_back({s.airport,"Airport",infrastructure::at(s,infrastructure::runwayX,0),false});entries.push_back({s.name,"Town",infrastructure::at(s,800,0),false});}}
 void add(std::string name,std::string kind,double x,double y){auto g=fromAtlas(x,y);MapPoint p;if(!name.empty()&&toAtlas(g,p)&&std::isfinite(x)&&std::isfinite(y)&&x>=0&&y>=0&&x<=region::sideAtlasUnits()&&y<=region::sideAtlasUnits())entries.push_back({std::move(name),std::move(kind),g,true});}
 std::vector<Destination> search(const std::string& query,size_t limit=8)const{std::vector<Destination> out;if(limit==0)return out;auto q=folded(query);for(int rank=0;rank<4;++rank)for(auto& e:entries){auto n=folded(e.name);bool match=rank==0?n==q:rank==1?n!=q&&n.find(q)==0:rank==2?n.find(q)!=0&&n.find(q)!=std::string::npos:n.find(q)==std::string::npos&&folded(e.kind).find(q)!=std::string::npos;if(match){out.push_back(e);if(out.size()>=limit)return out;}}return out;}
};
inline bool parseCoordinates(std::string s,Geo& result){for(char& c:s)if(c==',')c=' ';std::istringstream in(s);double lat,lon;std::string extra;if(!(in>>lat>>lon)||in>>extra||!std::isfinite(lat)||!std::isfinite(lon)||std::abs(lat)>90||std::abs(lon)>180)return false;result={lat*deg,lon*deg,0};return true;}
struct Waypoint {bool marked=false;Geo location{};std::string name="Waypoint";
 bool set(Geo g,std::string label="Waypoint"){if(!validGeo(g))return false;location=g;marked=true;name=label.empty()?"Waypoint":label.substr(0,96);return true;}
 void clear(){marked=false;location={};name="Waypoint";}
 bool write(std::ostream& out)const{out<<"ZEVOTU_GPS_1 "<<marked<<' '<<std::setprecision(17)<<location.lat<<' '<<location.lon<<' '<<location.alt<<' '<<std::quoted(name)<<'\n';return bool(out);}
 bool read(std::istream& in){std::string tag,label;int m;Geo g;if(!(in>>tag>>m>>g.lat>>g.lon>>g.alt>>std::quoted(label))||tag!="ZEVOTU_GPS_1"||(m!=0&&m!=1)||!validGeo(g)||label.size()>96)return false;if(m)set(g,label);else clear();return true;}
 bool save(const char* path)const{std::ofstream out(path);return write(out);}
 bool load(const char* path){std::ifstream in(path);return read(in);}
};
inline void applyWaypoint(const Waypoint& w,MapViewport& v){MapPoint p;v.marked=w.marked&&toAtlas(w.location,p);if(v.marked)v.mark(p.x,p.y,float(region::sideAtlasUnits()),float(region::sideAtlasUnits()));}
inline bool streetHandoff(const Chart& c,MapViewport& v){MapPoint p;if(c.span>6500||!toAtlas(c.center,p))return false;v.reset(float(region::sideAtlasUnits()),float(region::sideAtlasUnits()));v.x=p.x;v.y=p.y;v.setRotation(float(c.rotation/deg));v.zoom=std::clamp(float(region::sideMetres()/(2*c.span)),MapViewport::minZoom,MapViewport::maxZoom);return true;}
inline void chartFromStreet(Chart& c,const MapViewport& v){c.center=fromAtlas(v.x,v.y);c.rotation=v.rotation*deg;c.span=std::clamp(region::sideMetres()/(2*std::max(MapViewport::minZoom,v.zoom)),Chart::minSpan,c.maximum());}
}
