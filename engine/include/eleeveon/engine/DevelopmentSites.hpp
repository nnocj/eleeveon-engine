#pragma once
#include "WorldCoasts.hpp"
#include "RegionalPlan.hpp"
#include <array>
#include <vector>
namespace eleeveon::engine {
struct DevelopmentSite { const char* id; Point2 centre; float widthMetres, depthMetres; };
// Survey envelopes, not legal parcels or completed settlements. Coordinates in atlas units.
inline constexpr std::array<DevelopmentSite,4> developmentSites{{
 {"east-metropolitan",{48400,13200},900,1450},
 {"north-secondary",{17400,47500},1800,750},
 {"east-coastal",{47000,35000},800,650},
 {"north-west-residential",{9500,47500},650,650}
}};
struct SurveyCell {Point2 centre; float elevation, grade, shoreDistanceMetres; bool suitable;};
inline std::vector<SurveyCell> surveyDevelopment(const Terrain& terrain,const DevelopmentSite& site,float spacing=50){
 std::vector<SurveyCell> out;
 if(!std::isfinite(spacing)||spacing<10||spacing>200||site.widthMetres<=0||site.depthMetres<=0||site.widthMetres>5000||site.depthMetres>5000)return out;
 const float step=spacing/Terrain::scale;
 for(float z=-site.depthMetres/2+spacing/2;z<site.depthMetres/2;z+=spacing)for(float x=-site.widthMetres/2+spacing/2;x<site.widthMetres/2;x+=spacing){
 Point2 p{site.centre.x+x/Terrain::scale,site.centre.z+z/Terrain::scale};
 float h=terrain.naturalHeight(p), shore=0;
 for(const auto& coast:worldCoasts())if(inside(p,coast)){shore=1e9f;for(size_t i=0;i<coast.size();++i)shore=std::min(shore,segmentDistance(p,coast[i],coast[(i+1)%coast.size()])*Terrain::scale);break;}
 float gx=(terrain.naturalHeight({p.x+step/2,p.z})-terrain.naturalHeight({p.x-step/2,p.z}))/spacing;
 float gz=(terrain.naturalHeight({p.x,p.z+step/2})-terrain.naturalHeight({p.x,p.z-step/2}))/spacing;
 float grade=std::hypot(gx,gz);
 out.push_back({p,h,grade,shore,h>2&&shore>=spacing&&grade<=.08f&&region::inTarget({p.x*Terrain::scale,p.z*Terrain::scale})});
 }return out;
}
}
