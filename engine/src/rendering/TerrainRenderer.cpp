#include "eleeveon/engine/TerrainPalette.hpp"
#include "eleeveon/engine/InlandTransportRoute.hpp"
#include "eleeveon/engine/CoastTriangulation.hpp"
#include "labadi/RoadNetwork.hpp"
#include "eleeveon/engine/RoadDiagnostics.hpp"
#include "eleeveon/engine/Atmosphere.hpp"
#include "SceneRenderInternal.hpp"
#include "labadi/Scene3D.hpp"
#include "eleeveon/engine/TerrainBatch.hpp"
#include "eleeveon/engine/TerrainCache.hpp"
#include "eleeveon/engine/MobilePerformance.hpp"
#include <algorithm>
#include <array>
#include "rlgl.h"
#include <cmath>
#include <unordered_map>
#include <cstdint>
#include <future>
#include <chrono>
#include <optional>
#include <cstdlib>
#include "eleeveon/engine/DiskTerrainCache.hpp"
#include "eleeveon/engine/RoadEngineering.hpp"
#include "eleeveon/engine/NetworkProfiles.hpp"
#include "eleeveon/engine/SubseaRoad.hpp"
namespace labadi {
Point2 xy(Vector2 p){return {p.x,p.y};}
Vector3 surface(const Terrain& t,Vector2 p,float offset=0){auto v=t.point(xy(p),offset);return {v.x,v.y,v.z};}
Vector2 mid(Vector2 a,Vector2 b){return {(a.x+b.x)/2,(a.y+b.y)/2};}
struct TerrainFace {Vector3 a,b,c,center,normal;Color color;};
void terrainTriangle(std::vector<TerrainFace>& faces,const Terrain& t,Vector2 a,Vector2 b,Vector2 c,int depth){
 if(depth){auto ab=mid(a,b),bc=mid(b,c),ca=mid(c,a);terrainTriangle(faces,t,a,ab,ca,depth-1);terrainTriangle(faces,t,ab,b,bc,depth-1);terrainTriangle(faces,t,ca,bc,c,depth-1);terrainTriangle(faces,t,ab,bc,ca,depth-1);return;}
 auto p=surface(t,a),q=surface(t,b),r=surface(t,c);float h=(p.y+q.y+r.y)/3;
 float slope=std::hypot(q.y-p.y,r.y-p.y);auto rgb=eleeveon::engine::terrainPalette(h,slope,(a.x+b.x+c.x)/3,(a.y+b.y+c.y)/3);
 Color col{rgb.r,rgb.g,rgb.b,255};
 float ux=q.x-p.x,uy=q.y-p.y,uz=q.z-p.z,vx=r.x-p.x,vy=r.y-p.y,vz=r.z-p.z;
 Vector3 n{uy*vz-uz*vy,uz*vx-ux*vz,ux*vy-uy*vx};if(n.y<0)n={-n.x,-n.y,-n.z};
 float len=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);if(len>1e-6f)n={n.x/len,n.y/len,n.z/len};else n={0,1,0};
 faces.push_back({p,q,r,{(p.x+q.x+r.x)/3,(p.y+q.y+r.y)/3,(p.z+q.z+r.z)/3},n,col});
}
float roadWidth(const AtlasRoad& road){return road.id==eleeveon::engine::space::inlandTransportRoadId?float(eleeveon::engine::space::inlandWidth/eleeveon::engine::region::metresPerAtlasUnit):labadi::roads::widthFor(road.kind);}
eleeveon::engine::RoadSurface roadSurface(const Terrain& t,const AtlasRoad& road){std::vector<Point2> path;for(auto p:road.path)path.push_back(xy(p));auto r=eleeveon::engine::RoadSurface{};if(road.level==0){r.sections=eleeveon::engine::roadSections(path);r.width=roadWidth(road);r.heights.reserve(r.sections.size());for(const auto& section:r.sections)r.heights.push_back(t.height(section.center)+.08f);}else r=eleeveon::engine::makeRoadSurface(t,path,roadWidth(road),road.level>0); if(road.kind=="road_tunnel")eleeveon::engine::subseaProfile(r); else eleeveon::engine::balanceGrade(r,road.kind=="motorway"?.05f:road.kind=="gravel"?.12f:.08f); return r;}
Vector3 point(Vector2 p,float h){return {p.x*S,h,p.y*S};}
const Terrain& naturalTerrain(const Atlas& atlas){
 static const Terrain terrain=[&]{
 std::vector<eleeveon::engine::Coast> coasts;for(const auto& island:atlas.islands()){eleeveon::engine::Coast c;for(auto v:island)c.push_back(xy(v));coasts.push_back(std::move(c));}return Terrain(std::move(coasts));
 }();return terrain;
}
const std::vector<eleeveon::engine::RoadSurface>& roadProfiles(const Atlas& atlas,const std::function<void(int)>& progress){static const auto profiles=[&]{using namespace eleeveon::engine;std::vector<RoadSurface> result;std::vector<int> levels;std::vector<float> grades;for(auto& r:atlas.roads()){if(r.id==space::inlandTransportRoadId)continue;result.push_back(r.kind=="rail_tunnel"?RoadSurface{}:roadSurface(naturalTerrain(atlas),r));result.back().serviceOnly=r.id=="aerospace-terminal-service";levels.push_back(r.level);grades.push_back(r.kind=="motorway"?.05f:r.kind=="gravel"?.12f:.08f);}if(progress)progress(2);if(!solveRoadProfiles(result,levels,grades,{},16,[&]{if(progress)progress(3);})) TraceLog(LOG_WARNING,"Road profile constraints did not converge");// Preserve the existing road-network solve; the new independent deck has its own checked grade profile.
 for(size_t i=0;i<atlas.roads().size();++i)if(atlas.roads()[i].id==space::inlandTransportRoadId){result.insert(result.begin()+i,space::inlandRoadSurface());levels.insert(levels.begin()+i,atlas.roads()[i].level);grades.insert(grades.begin()+i,.08f);}
 if(progress)progress(4);for(auto& r:result)r.buildBlocks();auto report=inspectRoadProfiles(result,levels,grades);TraceLog(LOG_INFO,"Road diagnostics: invalid=%d steep=%d low clearance=%d unconnected ends=%d max grade=%.3f",int(report.invalid),int(report.steep),int(report.lowClearance),int(report.disconnectedEnds),double(report.maxGrade));return result;}();return profiles;}
const Terrain& terrainFor(const Atlas& atlas){
 static const Terrain adjusted=[&]{auto t=naturalTerrain(atlas);t.adjust=[&atlas](Point2 p,float h){
 if(eleeveon::engine::airportPavement(p.x*Terrain::scale,p.z*Terrain::scale))return 3.f;
 struct Segment {Point2 a,b;float ha,hb,width; bool subsea;};
 struct Index {std::vector<Segment> segments;std::unordered_map<std::uint64_t,std::vector<size_t>> cells;};
 auto key=[](int x,int z){return (std::uint64_t(std::uint32_t(x))<<32)|std::uint32_t(z);};
 constexpr float cell=256.f;
 static const Index index=[&]{Index out;const auto& profiles=roadProfiles(atlas);
 for(size_t k=0;k<profiles.size();++k){if(atlas.roads()[k].level!=0)continue;const auto& r=profiles[k];
 for(size_t i=1;i<r.sections.size();++i){auto a=r.sections[i-1].center,b=r.sections[i].center;float pad=r.width*.5f+120.f;size_t id=out.segments.size();out.segments.push_back({a,b,r.heights[i-1],r.heights[i],r.width,r.subsea});
 for(int x=int(std::floor((std::min(a.x,b.x)-pad)/cell));x<=int(std::floor((std::max(a.x,b.x)+pad)/cell));++x)for(int z=int(std::floor((std::min(a.z,b.z)-pad)/cell));z<=int(std::floor((std::max(a.z,b.z)+pad)/cell));++z)out.cells[key(x,z)].push_back(id);}}return out;}();
 float best=0,target=h, pavement=std::numeric_limits<float>::infinity();auto found=index.cells.find(key(int(std::floor(p.x/cell)),int(std::floor(p.z/cell))));if(found==index.cells.end())return h;
 for(auto id:found->second){const auto& r=index.segments[id];auto a=r.a,b=r.b;float dx=b.x-a.x,dz=b.z-a.z,l=dx*dx+dz*dz;if(l<1)continue;float u=std::clamp(((p.x-a.x)*dx+(p.z-a.z)*dz)/l,0.f,1.f);float d=std::hypot(p.x-a.x-u*dx,p.z-a.z-u*dz);float elevation=r.ha+u*(r.hb-r.ha)-.08f;if(r.subsea && eleeveon::engine::preserveSubseaCover(h,elevation))continue;float half=r.width*.5f+(r.subsea?5.f:0.f);float w=eleeveon::engine::roadEarthworkWeight(d,half,elevation-h);if(d<=half+4.f)pavement=std::min(pavement,elevation-.20f);if(w>best){best=w;target=elevation;}}return std::isfinite(pavement)?pavement:h+(target-h)*best;};return t;}();return adjusted;
}
void Scene3D::prepareWorldData(const Atlas& atlas,Vector2 focus,int stage,const std::function<void(int)>& progress){
 if(stage==1){(void)roadProfiles(atlas,progress);return;}
 const auto& terrain=terrainFor(atlas);
 (void)terrain.height({1000.f,1000.f}); // force road index, outside airport pavement
 (void)terrain.height(xy(focus));
}
namespace {
using Faces=std::vector<TerrainFace>;
struct TerrainWork { size_t id; std::future<Faces> future; };
std::optional<TerrainWork> pendingTerrain;
}
void stopTerrainStreaming(){if(pendingTerrain){pendingTerrain->future.wait();pendingTerrain.reset();}}
void renderTerrain(const Atlas& atlas,const Terrain& terrain,const LightFunction& localLit,int minute,float daylight,const eleeveon::engine::ViewCulling& view){
 struct Batch {Vector2 a,b,c;eleeveon::engine::TerrainBounds bounds;};
 // Conservative vertical bounds encompass natural hills and road earthworks.
 static const auto batches=[&]{std::vector<Batch> result;
 auto split=[&](auto&& self,Vector2 a,Vector2 b,Vector2 c,int depth)->void{
 if(depth){auto ab=mid(a,b),bc=mid(b,c),ca=mid(c,a);self(self,a,ab,ca,depth-1);self(self,ab,b,bc,depth-1);self(self,ca,bc,c,depth-1);self(self,ab,bc,ca,depth-1);return;}
 eleeveon::engine::TerrainBounds bounds{{std::min({a.x,b.x,c.x})*S,-100.f,std::min({a.y,b.y,c.y})*S},{std::max({a.x,b.x,c.x})*S,200.f,std::max({a.y,b.y,c.y})*S}};
 result.push_back({a,b,c,bounds});};
 for(const auto& island:atlas.islands()){eleeveon::engine::Coast coast;for(auto v:island)coast.push_back(xy(v));for(auto t:eleeveon::engine::triangulateCoast(coast))split(split,island[t[0]],island[t[1]],island[t[2]],3);}return result;}();
 static eleeveon::engine::TerrainCache<Faces> cache(256);
 // Coarse patches are tiny and immutable; retain them to avoid sequential LRU thrashing.
 static std::vector<Faces> coarse(batches.size());
 static const bool weighted=[&]{auto weight=[](const Faces& f){return sizeof(Faces)+f.capacity()*sizeof(TerrainFace);};cache.setWeight(weight);return true;}();(void)weighted;
 const bool economy=renderQuality().actorRange<100;
 #ifdef __ANDROID__
 const auto& budget=eleeveon::engine::mobileBudget();
 cache.setByteBudget(std::min<std::size_t>(economy?8:24,budget.terrainMiB)*1024u*1024u);
 cache.setCapacity(std::min<std::size_t>(economy?96:256,budget.terrainEntries));
#else
 cache.setByteBudget((economy?8u:24u)*1024u*1024u);
 cache.setCapacity(economy?96:256);
#endif
 // Versioned derived cache, fingerprint all atlas input files.
 static const auto disk=[&]{const char* local=std::getenv("LOCALAPPDATA");if(!local)return std::optional<eleeveon::engine::DiskTerrainCache<TerrainFace>>{};uint64_t h=14695981039346656037ull; bool valid=true;
 for(const char* name:{"assets/world/atlas/roads.csv","assets/world/atlas/places.csv","assets/world/atlas/buildings.csv"}){std::ifstream f(name,std::ios::binary);if(!f){valid=false;break;}char c;while(f.get(c)){h^=static_cast<unsigned char>(c);h*=1099511628211ull;}}
 return valid ? std::optional<eleeveon::engine::DiskTerrainCache<TerrainFace>>(std::filesystem::path(local)/"Labadi"/"terrain-v17-covered-bore"/std::to_string(h)):std::nullopt;}();
 // Initialize immutable road data on the main thread before any worker uses it.
 static const bool prepared=[&]{if(!batches.empty())terrain.height(xy(batches.front().a));return true;}(); (void)prepared;
 if(pendingTerrain && pendingTerrain->future.wait_for(std::chrono::seconds(0))==std::future_status::ready){
  try {auto result=pendingTerrain->future.get();cache.get(pendingTerrain->id,[&]{return std::move(result);});}catch(...){/* coarse fallback remains available */}
  pendingTerrain.reset();
 }
 bool scheduled=false;
 // Choose the closest missing visible detail patch, rather than atlas order.
 size_t next=batches.size();float best=std::numeric_limits<float>::infinity();
 const float nearRange=
#ifdef __ANDROID__
 economy?110.f:renderQuality().actorRange<160?200.f:300.f;
#else
 economy?180.f:renderQuality().actorRange<160?300.f:450.f;
#endif
 if(!pendingTerrain)for(size_t i=0;i<batches.size();++i){const auto& b=batches[i].bounds;float d=b.horizontalDistanceSquared(view.origin);if(d<best && d<nearRange*nearRange && b.visible(view)&&!cache.find(i)){next=i;best=d;}}

 // Collect a bounded CPU-side batch across terrain patches; all GL calls stay on this thread.
 struct LitFace {Vector3 a,b,c;Color color;};
 std::array<LitFace,128> submission{};size_t used=0;
 auto flush=[&]{if(!used)return;rlCheckRenderBatchLimit(int(used*6));rlBegin(RL_TRIANGLES);
 for(size_t j=0;j<used;++j){const auto& f=submission[j];rlColor4ub(f.color.r,f.color.g,f.color.b,f.color.a);
 for(auto v:{f.a,f.b,f.c,f.a,f.c,f.b})rlVertex3f(v.x,v.y,v.z);}
 rlEnd();used=0;};
 auto sun=eleeveon::engine::sunDirection(minute);
 for(size_t i=0;i<batches.size();++i){const auto& batch=batches[i];if(!batch.bounds.visible(view))continue;const bool near=batch.bounds.horizontalDistanceSquared(view.origin)<nearRange*nearRange;const Faces* ready=near?cache.find(i):nullptr;
 if(i==next&&!ready&&!pendingTerrain&&!scheduled){scheduled=true;try{pendingTerrain.emplace(TerrainWork{i,std::async(std::launch::async,[&terrain,batch,i]{Faces f;if(disk && disk->load(i,f))return f;f.reserve(64);terrainTriangle(f,terrain,batch.a,batch.b,batch.c,3);if(disk)disk->store(i,f);return f;})});}catch(...){}}
 if(!ready&&coarse[i].empty()){coarse[i].reserve(4);terrainTriangle(coarse[i],terrain,batch.a,batch.b,batch.c,1);}
 const auto& faces=ready?*ready:coarse[i];// Copy vertices before cache eviction can invalidate a reference.
 for(const auto& f:faces){auto c=localLit(f.color,f.center);
 float dot=std::clamp(f.normal.x*sun.x+f.normal.y*sun.y+f.normal.z*sun.z,0.f,1.f);
 float shade=1-.32f*std::clamp(daylight,0.f,1.f)*(1-dot);
 submission[used++]={f.a,f.b,f.c,{static_cast<unsigned char>(c.r*shade),static_cast<unsigned char>(c.g*shade),static_cast<unsigned char>(c.b*shade),c.a}};
 if(used==submission.size())flush();
 }}flush();
}

}
