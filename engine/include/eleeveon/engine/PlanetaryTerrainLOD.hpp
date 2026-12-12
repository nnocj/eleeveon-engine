#pragma once
#include "PlanetaryTerrainStream.hpp"
namespace eleeveon::engine::planet::stream {
// Render-only hierarchical tiles. Collision remains exclusively on the full
// resolution Cache. All bounds are dyadic subdivisions of the same cube.
inline constexpr int farLevel=9,farCells=8,farStride=farCells+1;
inline constexpr size_t farCapacity=192;
struct LodKey {int face=0,x=0,y=0,depth=farLevel;bool operator==(LodKey k)const{return face==k.face&&x==k.x&&y==k.y&&depth==k.depth;}};
inline LodKey ancestor(Key k,int depth){int shift=level-depth;return {k.face,k.x>>shift,k.y>>shift,depth};}
inline bool contains(LodKey a,Key b){return a==ancestor(b,a.depth);}
inline bool overlaps(LodKey a,LodKey b){if(a.face!=b.face)return false;if(a.depth>b.depth)std::swap(a,b);int shift=b.depth-a.depth;return a.x==(b.x>>shift)&&a.y==(b.y>>shift);}
inline Vec lodDirection(LodKey k,int i,int j){double n=double(1<<k.depth)*farCells;return direction(k.face,2.*(k.x*farCells+i)/n-1.,2.*(k.y*farCells+j)/n-1.);}
struct LodTile {LodKey key;std::array<Vertex,farStride*farStride> vertices;};
inline LodTile generateLod(Planet p,LodKey k){LodTile t{};t.key=k;for(int j=0;j<=farCells;++j)for(int i=0;i<=farCells;++i){auto d=lodDirection(k,i,j);auto a=geography(geographic(p,d*p.radius));t.vertices[j*farStride+i]={d*(p.radius+std::max(a.elevation,a.waterElevation)),geographyColour(a),false,a.authored};}return t;}
inline std::vector<Key> nearKeys(Key center){std::vector<Key> keys{center};for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){if(!x&&!y)continue;auto k=adjacent(center,x,y);if(std::find(keys.begin(),keys.end(),k)==keys.end())keys.push_back(k);}return keys;}
inline void splitLod(LodKey k,const std::vector<Key>& near,std::vector<LodKey>& out){bool refine=false;for(auto n:near)if(contains(k,n)){refine=true;break;}if(!refine){out.push_back(k);return;}if(k.depth==level)return;for(int y=0;y<2;++y)for(int x=0;x<2;++x)splitLod({k.face,k.x*2+x,k.y*2+y,k.depth+1},near,out);}
inline std::vector<LodKey> coverage(Key center){auto near=nearKeys(center);auto root=ancestor(center,farLevel);std::vector<LodKey> roots;auto add=[&](LodKey k){if(std::find(roots.begin(),roots.end(),k)==roots.end())roots.push_back(k);};
 // Project the coarse neighbourhood over cube seams using its own level.
 double side=double(1<<farLevel);for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){auto d=direction(root.face,2.*(root.x+x+.5)/side-1.,2.*(root.y+y+.5)/side-1.);add(ancestor(address(d).key,farLevel));}for(auto n:near)add(ancestor(n,farLevel));
 std::vector<LodKey> out;out.reserve(farCapacity);for(auto k:roots)splitLod(k,near,out);
 // Prioritise the nearest high resolution scenery. Stable order on ties.
 std::stable_sort(out.begin(),out.end(),[](LodKey a,LodKey b){return a.depth>b.depth;});return out;
}
class DistantCache {
 std::vector<LodTile> tiles_;std::vector<LodKey> desired_;Key center_{};bool initialized_=false;
public:
 DistantCache(){tiles_.reserve(farCapacity);desired_.reserve(farCapacity);}
 void clear(){tiles_.clear();desired_.clear();initialized_=false;}
 void request(Key center){if(initialized_&&center==center_)return;initialized_=true;center_=center;desired_=coverage(center);if(desired_.size()>farCapacity)desired_.resize(farCapacity);tiles_.erase(std::remove_if(tiles_.begin(),tiles_.end(),[&](const LodTile& t){return std::find(desired_.begin(),desired_.end(),t.key)==desired_.end();}),tiles_.end());}
 unsigned pump(Planet p,unsigned budget=1){unsigned built=0;for(auto k:desired_){if(built>=budget)break;if(std::none_of(tiles_.begin(),tiles_.end(),[&](const LodTile& t){return t.key==k;})){tiles_.push_back(generateLod(p,k));++built;}}return built;}
 const std::vector<LodTile>& tiles()const{return tiles_;}
 const std::vector<LodKey>& desired()const{return desired_;}
 bool ready()const{return initialized_&&tiles_.size()==desired_.size();}
};
// Skirt depth based on actual sample spacing; render-only, never collision.
inline double skirtDepth(Planet p,LodKey k){return std::clamp(2.*p.radius/(double(1<<k.depth)*farCells)*.2,2.,1200.);}
}
