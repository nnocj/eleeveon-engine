#include "eleeveon/engine/AircraftVisual.hpp"
#include "eleeveon/engine/RecoveryFacilityVisual.hpp"
#include "eleeveon/engine/AviationLighting.hpp"
#include "eleeveon/engine/AirportPassengers.hpp"
#include "eleeveon/engine/AirportOperations.hpp"
#include "eleeveon/engine/WaterPhysics.hpp"
#include "SceneRenderInternal.hpp"
#include <algorithm>
#include "eleeveon/engine/SpatialGrid.hpp"
#include <cmath>
#include "rlgl.h"
#include "raymath.h"
#include "eleeveon/engine/InstanceBatch.hpp"
#include "eleeveon/engine/WorldShaders.hpp"
#include <map>
#include <vector>
#include "eleeveon/engine/AssetManager.hpp"
#include "eleeveon/engine/EnvironmentalLOD.hpp"
#include "eleeveon/engine/ViewCulling.hpp"
#include "eleeveon/engine/VegetationBounds.hpp"
#include "eleeveon/engine/WeatherSystem.hpp"
#include "eleeveon/engine/EnvironmentalObjects.hpp"
#include "eleeveon/engine/VegetationGeometry.hpp"
#include "eleeveon/engine/LivingLandscape.hpp"
#include "eleeveon/engine/FacilityLayout.hpp"
#include "eleeveon/engine/LocalLandscape.hpp"
#include "eleeveon/engine/NaturalEnvironment.hpp"
#include "eleeveon/engine/LandmarkSites.hpp"
#include "eleeveon/engine/HydroPower.hpp"
#include "eleeveon/engine/MaritimeTransit.hpp"
#include "eleeveon/engine/RoadEngineering.hpp"
#include "eleeveon/engine/TrafficAI.hpp"
namespace labadi {
#include "LandmarkRenderer.inl"
#include "FacilityRenderer.inl"
#include "AviationLights.inl"
#include "EngineeringRenderer.inl"
#include "MaritimeRenderer.inl"
namespace {
Shader treeShader{}; Mesh treeTrunk{},treeCrown{}; Material treeMaterial{}; bool treeAttempted=false,treeReady=false;
using TreeBatches=std::map<unsigned,std::vector<Matrix>>;
unsigned colorKey(Color c){return eleeveon::engine::batchColor(c.r,c.g,c.b);}
bool prepareTrees(){
 #ifdef __ANDROID__
 // ES2 instancing is extension-dependent; use the existing geometry path.
 if(!eleeveon::engine::world_shaders::instancedTrees(eleeveon::engine::world_shaders::Dialect::ES100))return false;
#endif
 if(treeAttempted)return treeReady; treeAttempted=true;
 const char* vs=R"GLSL(#version 330
in vec3 vertexPosition; in mat4 instanceTransform; uniform mat4 mvp;
void main(){gl_Position=mvp*instanceTransform*vec4(vertexPosition,1.0);}
)GLSL";
 const char* fs=R"GLSL(#version 330
uniform vec4 colDiffuse; out vec4 finalColor;
void main(){finalColor=colDiffuse;}
)GLSL";
 treeShader=LoadShaderFromMemory(vs,fs);
 if(!treeShader.id||treeShader.id==rlGetShaderIdDefault())return false;
 treeShader.locs[SHADER_LOC_MATRIX_MVP]=GetShaderLocation(treeShader,"mvp");
 treeShader.locs[SHADER_LOC_MATRIX_MODEL]=GetShaderLocationAttrib(treeShader,"instanceTransform");
 treeShader.locs[SHADER_LOC_COLOR_DIFFUSE]=GetShaderLocation(treeShader,"colDiffuse");
 if(treeShader.locs[SHADER_LOC_MATRIX_MODEL]<0||treeShader.locs[SHADER_LOC_MATRIX_MVP]<0||treeShader.locs[SHADER_LOC_COLOR_DIFFUSE]<0)return false;
 treeTrunk=GenMeshCylinder(1,1,5); treeCrown=GenMeshSphere(1,4,5); treeMaterial=LoadMaterialDefault(); treeMaterial.shader=treeShader;
 treeReady=treeTrunk.vaoId&&treeCrown.vaoId&&treeMaterial.maps;return treeReady;
}
void submitTrees(Mesh mesh,const TreeBatches& batches){
 for(const auto& entry:batches){auto k=entry.first;treeMaterial.maps[MATERIAL_MAP_DIFFUSE].color=Color{static_cast<unsigned char>(k>>16),static_cast<unsigned char>(k>>8),static_cast<unsigned char>(k),255};
 eleeveon::engine::instanceChunks(entry.second.size(),[&](std::size_t start,std::size_t n){DrawMeshInstanced(mesh,treeMaterial,entry.second.data()+start,static_cast<int>(n));});}
}
}
void releaseEnvironmentInstances(){if(treeTrunk.vertexCount)UnloadMesh(treeTrunk);if(treeCrown.vertexCount)UnloadMesh(treeCrown);if(treeMaterial.maps){treeMaterial.shader=Shader{rlGetShaderIdDefault(),rlGetShaderLocsDefault()};UnloadMaterial(treeMaterial);}if(treeShader.id&&treeShader.id!=rlGetShaderIdDefault())UnloadShader(treeShader);treeTrunk={};treeCrown={};treeMaterial={};treeShader={};treeAttempted=treeReady=false;}
void renderEnvironment(const Atlas& atlas,const Terrain& terrain,const Camera3D& cam,const LightFunction& localLit,float time,const eleeveon::engine::WeatherEffects& weather,bool shadowOnly,bool dark,bool recoveryApronOccupied){
 // Natural sites use the same terrain and infrastructure clearance as vegetation.
 using namespace eleeveon::engine;
 static const auto naturalCoasts=[&]{std::vector<Coast> out;for(const auto& island:atlas.islands()){Coast c;for(auto v:island)c.push_back(xy(v));out.push_back(c);}return out;}();
 const int sx=landscapeSector(cam.position.x),sz=landscapeSector(cam.position.z);
 const auto window=landscapeWindow(sx,sz,int(Atlas::Width),int(Atlas::Height));
 static int lastX=0,lastZ=0; static bool initialized=false;
 const bool refresh=!initialized||lastX!=sx||lastZ!=sz;
 struct NaturalSite {Point2 p; Habitat kind; unsigned seed;};
 static std::vector<NaturalSite> naturalSites;
 if(refresh)naturalSites=[&]{std::vector<NaturalSite> out;for(int z=firstLandscapeSample(window.z0,150);z<window.z1;z+=150)for(int x=firstLandscapeSample(window.x0,150);x<window.x1;x+=150){Point2 p{float(x),float(z)};if(airportPavement(p.x*S,p.z*S)||space::recoveryFacilityClearance(p.x*S,p.z*S,20.))continue;float coast=coastDistance(p,naturalCoasts);if(coast>1e8f)continue;float h=terrain.height(p),slope=std::max(std::abs(terrain.height({p.x+50,p.z})-h),std::abs(terrain.height({p.x,p.z+50})-h))/5;bool clear=true;for(const auto& r:atlas.roads())for(size_t i=1;i<r.path.size();++i)if(r.kind!="rail_tunnel"&&segmentDistance(p,xy(r.path[i-1]),xy(r.path[i]))<roadWidth(r)/2+110)clear=false;for(auto bi:atlas.nearbyBuildings({p.x,p.z},110.f))if(const auto& b=atlas.buildings()[bi];std::abs(p.x-b.position.x)<b.width/2+110&&std::abs(p.z-b.position.y)<b.depth/2+110)clear=false;if(!clear)continue;unsigned seed=plantHash(unsigned(x)*73856093u^unsigned(z)*19349663u);auto k=habitat(coast,h,slope);if(farmEligible(coast,h,slope)&&plantRandom(seed)<.12f)k=Habitat::Farm;if(k!=Habitat::Grassland)out.push_back({p,k,seed});}return out;}();
 static SpatialGrid naturalSitesGrid; if(refresh)naturalSitesGrid=[&]{SpatialGrid g;std::size_t i=0;for(const auto& site:naturalSites)g.insert(site.p.x*S,site.p.z*S,i++);return g;}();
 if(!shadowOnly)for(auto index:naturalSitesGrid.candidates(cam.position.x,cam.position.z,220.f)){const auto& site=naturalSites[index];auto p=site.p;if(std::hypot(p.x*S-cam.position.x,p.z*S-cam.position.z)>220)continue;auto at=[&](Point2 q,float lift=0.f){auto v=terrain.point(q,lift);return Vector3{v.x,v.y,v.z};};auto v=at(p);if(site.kind==Habitat::Rocky){DrawSphereEx({v.x,v.y+.4f,v.z},.7f+plantRandom(site.seed)*1.2f,5,5,localLit({120,112,101,255},v));}else if(site.kind==Habitat::Farm){FarmPlot f{site.seed,p,Crop(site.seed%3)};for(auto q:cropRows(f)){auto a=at(q,.04f);DrawCube(a,1.5f,.08f,1.5f,localLit({105,74,44,255},a));auto crop=makePlant(f.crop==Crop::Maize?PlantKind::Maize:f.crop==Crop::Cassava?PlantKind::Cassava:PlantKind::Cocoa,site.seed+unsigned(q.x)*31u+unsigned(q.z)); auto cp=[&](PlantPoint t){return Vector3{a.x+t.x,a.y+t.y,a.z+t.z};};for(auto b:crop.branches)DrawCylinderEx(cp(b.a),cp(b.b),b.radius,b.radius*.55f,4,localLit({65,125,44,255},a));for(auto c:crop.crowns)DrawSphereEx(cp(c.center),c.radius,4,4,localLit({65,125,44,255},a));}}else if(site.kind==Habitat::Wetland){for(int i=0;i<5;++i){auto a=at({p.x+i*8.f,p.z});DrawCylinderEx(a,{a.x,a.y+.7f,a.z},.035f,.015f,4,localLit({83,114,55,255},a));}}else if(site.kind==Habitat::Beach){auto a=at(p,.025f);DrawSphereEx(a,.18f,4,4,localLit({218,197,155,255},a));}}
 // Deterministic vegetation, kept clear of roads and building footprints.
 struct PlantSite {Vector3 position; eleeveon::engine::Plant plant; float radius;};
 static std::vector<PlantSite> plants; if(refresh)plants=[&]{using namespace eleeveon::engine;std::vector<PlantSite> out;for(int z=firstLandscapeSample(window.z0,180);z<window.z1;z+=180)for(int x=firstLandscapeSample(window.x0,180);x<window.x1;x+=180){unsigned seed=plantHash(unsigned(x)*73856093u ^ unsigned(z)*19349663u);Point2 p{float(x)+plantRandom(seed)*120-60,float(z)+plantRandom(seed+1)*120-60};if(airportPavement(p.x*S,p.z*S)||space::recoveryFacilityClearance(p.x*S,p.z*S,20.))continue;float coast=1e9f;for(const auto& c:naturalCoasts){if(!inside(p,c))continue;for(size_t i=0;i<c.size();++i)coast=std::min(coast,segmentDistance(p,c[i],c[(i+1)%c.size()]));}if(coast<35||coast>1e8f)continue;bool clear=true;for(const auto& road:atlas.roads()){if(road.kind=="rail_tunnel")continue;for(size_t i=1;i<road.path.size();++i)if(segmentDistance(p,xy(road.path[i-1]),xy(road.path[i]))<roadWidth(road)/2+45)clear=false;}for(auto bi:atlas.nearbyBuildings({p.x,p.z},45.f))if(const auto& b=atlas.buildings()[bi];std::abs(p.x-b.position.x)<b.width/2+45&&std::abs(p.z-b.position.y)<b.depth/2+45)clear=false;if(!clear)continue;for(const auto& site:naturalSites)if(site.kind==Habitat::Farm&&std::abs(p.x-site.p.x)<85&&std::abs(p.z-site.p.z)<85)clear=false;if(!clear)continue;float h=terrain.height(p);auto plant=makePlant(plantKind(coast,h,seed),seed);float radius=vegetationRadius(plant);out.push_back({{p.x*S,h,p.z*S},std::move(plant),radius});}return out;}();
 static SpatialGrid plantsGrid; if(refresh)plantsGrid=[&]{SpatialGrid g;std::size_t i=0;for(const auto& site:plants)g.insert(site.position.x,site.position.z,i++);return g;}();
 initialized=true;lastX=sx;lastZ=sz;
 const float vegetationRange=renderQuality().actorRange;
 auto cv=[](Vector3 v){return CullVec{v.x,v.y,v.z};};
 const ViewCulling plantView(cv(cam.position),cv(cam.target),cv(cam.up),cam.fovy,float(GetScreenWidth())/std::max(1,GetScreenHeight()),cam.projection==CAMERA_ORTHOGRAPHIC);
 TreeBatches trunks,crowns; const bool instanced=!shadowOnly&&renderQuality().surfaceTextures&&prepareTrees();
 for(auto index:plantsGrid.candidates(cam.position.x,cam.position.z,shadowOnly?145.f:vegetationRange)){const auto& site=plants[index];auto p=site.position;if(shadowOnly){if(std::hypot(p.x-cam.position.x,p.z-cam.position.z)<145&&site.plant.height>2){DrawCylinderEx(p,{p.x,p.y+site.plant.height,p.z},.15f,.1f,5,WHITE);DrawSphereEx({p.x,p.y+site.plant.height,p.z},site.plant.height*.28f,5,5,WHITE);}continue;}if(!plantView.visible(cv(p),site.radius+2.f))continue;auto lod=environmentalLOD(p.x-cam.position.x,p.z-cam.position.z,std::min(100.f,vegetationRange*.45f),vegetationRange);if(lod==EnvironmentalLOD::Hidden)continue;const char* names[]={"palm","savanna","forest","shrub","grass","shea","mangrove","tropical","alpine","dry_shrub","flower","maize","cassava","cocoa"};if(lod==EnvironmentalLOD::Detailed&&worldAssets().draw(std::string("assets/models/vegetation/")+names[int(site.plant.kind)]+".glb",p,site.plant.height,0,localLit(WHITE,p)))continue;auto at=[&](eleeveon::engine::PlantPoint q){return Vector3{p.x+q.x+eleeveon::engine::windOffset(p.x,p.z,q.y,time,weather.wind),p.y+q.y,p.z+q.z};};unsigned paletteSeed=plantHash(unsigned(p.x*10)*73856093u ^ unsigned(p.z*10)*19349663u);auto rgb=foliageColor(paletteSeed);auto green=localLit({rgb.r,rgb.g,rgb.b,255},p);if(lod==EnvironmentalLOD::Detailed && site.plant.height<2 && paletteSeed%3==0){auto fc=flowerColor(paletteSeed/3);for(int f=0;f<4;++f){float a=f*1.57f;Vector3 q{p.x+.35f*std::cos(a),p.y+.25f,p.z+.35f*std::sin(a)};DrawCylinderEx({q.x,p.y,q.z},q,.025f,.015f,4,green);DrawSphereEx(q,.10f,5,5,localLit({fc.r,fc.g,fc.b,255},q));}}auto wood=localLit({111,82,51,255},p);if(lod==EnvironmentalLOD::Simplified&&site.plant.height>2){if(instanced){float h=site.plant.height,r=h*.28f;trunks[colorKey(wood)].push_back(MatrixMultiply(MatrixScale(.15f,h,.15f),MatrixTranslate(p.x,p.y,p.z)));crowns[colorKey(green)].push_back(MatrixMultiply(MatrixScale(r,r,r),MatrixTranslate(p.x,p.y+h,p.z)));continue;}DrawCylinderEx(p,{p.x,p.y+site.plant.height,p.z},.12f,.18f,5,wood);DrawSphereEx({p.x,p.y+site.plant.height,p.z},site.plant.height*.28f,4,5,green);continue;}for(auto b:site.plant.branches)DrawCylinderEx(at(b.a),at(b.b),b.radius,b.radius*.55f,5,site.plant.height<2?green:wood);for(auto c:site.plant.crowns)DrawSphereEx(at(c.center),c.radius,5,6,green);}
 if(instanced&&(!trunks.empty()||!crowns.empty())){rlDrawRenderBatchActive();submitTrees(treeTrunk,trunks);submitTrees(treeCrown,crowns);}
 if(shadowOnly)return;
 // Fixed world-space flight circuits; bounded draw cost independent of map area.
 for(int flock=0;flock<3;++flock)for(int i=0;i<6;++i){auto f=circularFlight(1190.f+flock*300.f,1420.f,65.f,25.f+flock*8.f,time,8.f,i*.12f);Vector3 q{f.x,f.y,f.z};if(std::hypot(q.x-cam.position.x,q.z-cam.position.z)>240)continue;float flap=.35f*std::sin(time*9+i);DrawLine3D({q.x-.65f,q.y+flap,q.z},q,DARKGRAY);DrawLine3D(q,{q.x+.65f,q.y+flap,q.z},DARKGRAY);}
 for(int i=0;i<2;++i){auto op=airportOperation(time,i);auto f=op.pose;auto ground=terrain.point({f.x/S,f.z/S});Vector3 q{f.x,ground.y+f.altitude+1.2f,f.z};if(std::hypot(q.x-cam.position.x,q.z-cam.position.z)>900)continue;rlPushMatrix();rlTranslatef(q.x,q.y,q.z);rlRotatef(f.heading*57.2957795f,0,1,0);rlRotatef(-op.pitch*57.2957795f,1,0,0);aviation::exterior(aviation::Model::PrivateProp,std::hypot(q.x-cam.position.x,q.z-cam.position.z)<150,true,0.f,op.phase==AirportPhase::Parked?0.f:.65f,time,aviationLights(time+i*.31,op.phase!=AirportPhase::Parked,f.altitude>1,op.runwayReserved,op.phase!=AirportPhase::Parked,dark));rlPopMatrix();}
 renderLandmarks(terrain,cam,localLit,time);
 renderFacilities(terrain,cam,localLit,dark,recoveryApronOccupied);
 // Bounded landside pedestrian activity; no simulation or draw work at distance.
 if(std::hypot(cam.position.x-(runwayX-126.f),cam.position.z-runwayZ)<220.f){
 // Landside check-in kiosks and waiting benches, outside the solid terminal.
 for(int lane=0;lane<3;++lane){
 float x=runwayX-126.f-lane*2.4f;
 auto d=terrain.point({(x+.65f)/S,(runwayZ-3.8f)/S});
 DrawCube({d.x,d.y+.55f,d.z},.85f,1.1f,.55f,localLit(LIGHTGRAY,Vector3{float(d.x),float(d.y),float(d.z)}));
 DrawCube({d.x,d.y+1.15f,d.z},.45f,.28f,.12f,localLit(SKYBLUE,Vector3{float(d.x),float(d.y),float(d.z)}));
 auto w=terrain.point({(x+.65f)/S,(runwayZ+35.f)/S});
 DrawCube({w.x,w.y+.45f,w.z},.35f,.12f,1.2f,localLit(DARKGRAY,Vector3{float(w.x),float(w.y),float(w.z)}));
 }
 for(int i=0;i<airportPassengerCount;++i){
 auto person=airportPassenger(time,i);
 if(!person.visible)continue;
 if(std::hypot(cam.position.x-person.x,cam.position.z-person.z)>160.f)continue;
 auto p=terrain.point({person.x/S,person.z/S});
 Color shirt=i%3==0?BLUE:(i%3==1?MAROON:DARKGREEN);
 rlPushMatrix();rlTranslatef(p.x,p.y,p.z);rlRotatef(person.heading*57.2957795f,0,1,0);
 float stride=person.walking?.16f*std::sin(time*7.f+i):0.f;
 DrawCube({0,1.05f,0},.42f,.65f,.25f,localLit(shirt,Vector3{float(p.x),float(p.y),float(p.z)}));
 DrawSphereEx({0,1.53f,0},.16f,6,6,localLit({116,76,49,255},Vector3{float(p.x),float(p.y),float(p.z)}));
 DrawCube({-.11f,.36f,stride},.16f,.7f,.18f,localLit(DARKGRAY,Vector3{float(p.x),float(p.y),float(p.z)}));
 DrawCube({.11f,.36f,-stride},.16f,.7f,.18f,localLit(DARKGRAY,Vector3{float(p.x),float(p.y),float(p.z)}));
 rlPopMatrix();
 }
 }

 renderEngineering(terrain,cam,localLit,time,weather.rain);
 renderMaritime(terrain,cam,localLit,time);
 // Street furniture: stable roadside sites, with building and crossing clearance.
 struct StreetSite { Point2 p; StreetKind kind; float angle; };
 static const auto streetSites=[&]{std::vector<StreetSite> out;for(const auto& road:atlas.roads()){if(road.level!=0||road.kind=="motorway"||road.kind=="rail_tunnel"||road.kind=="gravel")continue;for(size_t i=1;i<road.path.size();++i){auto a=xy(road.path[i-1]),b=xy(road.path[i]);float len=std::hypot(b.x-a.x,b.z-a.z);for(float d=180;d<len-180;d+=260){for(int side:{-1,1}){auto q=roadsidePoint({a.x,a.z},{b.x,b.z},d/len,side*(roadWidth(road)/2+65));Point2 p{q.x,q.z};if(coastDistance(p,naturalCoasts)<40||coastDistance(p,naturalCoasts)>1e8f)continue;bool clear=true;for(const auto& r:atlas.roads())if(r.kind!="rail_tunnel")for(size_t j=1;j<r.path.size();++j)if(segmentDistance(p,xy(r.path[j-1]),xy(r.path[j]))<roadWidth(r)/2+35)clear=false;for(const auto& building:atlas.buildings())if(std::abs(p.x-building.position.x)<building.width/2+35&&std::abs(p.z-building.position.y)<building.depth/2+35)clear=false;for(const auto& old:out)if(std::hypot(p.x-old.p.x,p.z-old.p.z)<55)clear=false;if(!clear)continue;unsigned seed=plantHash(unsigned(p.x)*73856093u^unsigned(p.z)*19349663u);out.push_back({p,roadsideKind(seed),std::atan2(b.z-a.z,b.x-a.x)});}}}}return out;}();
 static const auto streetSitesGrid=[&]{SpatialGrid g;std::size_t i=0;for(const auto& site:streetSites)g.insert(site.p.x*S,site.p.z*S,i++);return g;}();
 for(auto index:streetSitesGrid.candidates(cam.position.x,cam.position.z,180.f)){const auto& site=streetSites[index];auto p=site.p;float x=p.x*S,z=p.z*S;if(std::hypot(x-cam.position.x,z-cam.position.z)>180)continue;float y=terrain.height(p);Color palette[]={{145,105,65,255},{125,130,135,255},{45,115,75,255},{55,110,155,255},{100,155,175,255},{55,57,58,255}};rlPushMatrix();rlTranslatef(x,y,z);rlRotatef(-site.angle*57.2957795f,0,1,0);for(const auto& box:cachedStreetGeometry(site.kind,std::hypot(x-cam.position.x,z-cam.position.z)>90.f))DrawCube({box.x,box.y,box.z},box.w,box.h,box.d,localLit(palette[box.material],{x,y+box.y,z}));rlPopMatrix();}
 // Signal pairs at same-level road crossings; opposing phases never green together.
 static const auto junctions=[&]{std::vector<Point2> out;for(size_t i=0;i<atlas.roads().size();++i)for(size_t j=i+1;j<atlas.roads().size();++j){auto& a=atlas.roads()[i];auto& b=atlas.roads()[j];if(a.level!=0||b.level!=0||a.kind=="gravel"||b.kind=="gravel")continue;for(size_t k=1;k<a.path.size();++k)for(size_t l=1;l<b.path.size();++l){Point2 p;if(eleeveon::engine::crossing(xy(a.path[k-1]),xy(a.path[k]),xy(b.path[l-1]),xy(b.path[l]),p)&&std::none_of(out.begin(),out.end(),[&](Point2 q){return std::hypot(p.x-q.x,p.z-q.z)<100;}))out.push_back(p);}}return out;}();
 static const auto junctionGrid=[&]{SpatialGrid g;std::size_t i=0;for(auto j:junctions)g.insert(j.x*S,j.z*S,i++);return g;}();
 const float signalRange=renderQuality().actorRange;
 int phase=eleeveon::engine::signalPhase(GetTime());for(auto index:junctionGrid.candidates(cam.position.x,cam.position.z,signalRange)){auto j=junctions[index];if(std::hypot(j.x*S-cam.position.x,j.z*S-cam.position.z)>signalRange)continue;for(int axis=0;axis<2;++axis){float x=j.x+(axis?90:-90),z=j.z+(axis?-90:90);float y=terrain.height({x,z});Vector3 p{x*S,y,z*S};DrawCube({p.x,y+2.5f,p.z},.18f,5,.18f,GRAY);DrawCube({p.x,y+5,p.z},.65f,1.8f,.65f,DARKGRAY);int active=axis?(phase==3?2:phase==4?1:0):(phase==0?2:phase==1?1:0);for(int k=0;k<3;++k)DrawSphere({p.x,y+5.55f-k*.55f,p.z+.38f},.22f,k==active?(k==0?RED:k==1?YELLOW:GREEN):DARKGRAY);}}
}

}
