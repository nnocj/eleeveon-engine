#pragma once
#include "eleeveon/worlds/NativeRegional.hpp"
namespace eleeveon::worlds::native {
// Tour arrival points are geographic, not a separate map. Each is a safe starting
// position on the streamed globe. Existing authored natural sites retain names.
enum class TourKind {Forest, Desert, Highland, Glacier, Spring, Geyser, Mine, Farm, Volcano, Shore};
struct TourSite {const char* name;const char* tags;p::Geo centre;int continent;TourKind kind;};
inline p::Geo averonChartPoint(double u,double v){auto f=p::continentalFrames()[0];return p::geographic(p::Planet{},p::stream::normalized(f.center+f.east*(u*f.eastScale)+f.north*(v*f.northScale))*p::Planet{}.radius);}
inline const std::array<TourSite,13>& tours(){static const auto a=[] {using K=TourKind;using namespace p;return std::array<TourSite,13>{{
 {"Averon Rainforest","Averon Labadi forest wilderness tropical",{-8*deg,24*deg,0},1,K::Forest},
 {"Averon Drylands Desert","Averon Labadi desert sand wilderness",{-12*deg,38*deg,0},1,K::Desert},
 {"Averon Highland Trail","Averon Labadi mountains wilderness hiking",{10*deg,40*deg,0},1,K::Highland},
 {nature::sites[0].name,"Norlith forest cedar",nature::sites[0].centre,2,K::Forest},
 {nature::sites[1].name,"Iskarya polar glacier ice",nature::sites[1].centre,6,K::Glacier},
 {nature::sites[2].name,"Theryn geothermal hot spring",nature::sites[2].centre,5,K::Spring},
 {nature::sites[3].name,"Theryn geothermal geyser",nature::sites[3].centre,5,K::Geyser},
 {nature::sites[4].name,"Velora iron ridge mine",nature::sites[4].centre,3,K::Mine},
 {nature::sites[5].name,"Sorevia grain farm coastal",nature::sites[5].centre,4,K::Farm},
 {geology::volcanoes[0].lookoutName,"Theryn Varo volcano mountain",geology::lookout(geology::volcanoes[0]),5,K::Volcano},
 {geology::volcanoes[1].lookoutName,"Theryn Kera volcano mountain",geology::lookout(geology::volcanoes[1]),5,K::Volcano},
 {"Averon Lake Shore","Averon freshwater lake shore wilderness",averonChartPoint(.09,.14194),1,K::Shore},
 {"Averon Riverbank","Averon river valley water wilderness",averonChartPoint(.09*std::sin(-1.5)+.035*std::sin(-3.9)-(.0009+.0014*.9/1.6)-.00008,-.3),1,K::Shore}
 }};}();return a;}
inline int tourRegion(int continent){if(continent==1)return 6;for(int i=0;i<int(p::infrastructure::sites.size());++i)if(p::infrastructure::sites[i].continent==continent)return i+1;return -1;}
inline p::Geo tourEntrance(const TourSite& t){return p::geology::offset(t.centre,0,-(t.kind==TourKind::Forest?80.:t.kind==TourKind::Glacier?100.:(t.kind==TourKind::Volcano||t.kind==TourKind::Shore)?0.:45.));}
inline const TourSite* nearbyTour(p::Geo g){for(auto& t:tours())if(std::abs(t.centre.lat-g.lat)<.001&&engine::global::distance(t.centre,g)<(t.kind==TourKind::Volcano?600.:1600.))return &t;return nullptr;}
}
