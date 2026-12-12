#include "eleeveon/engine/RoadTunnel.hpp"
#include <cassert>
#include <random>
using namespace eleeveon::engine;
int main(){Terrain t({Coast{{0,0},{10000,0},{10000,10000},{0,10000}}}); RoadSurface r;r.width=60;r.subsea=true;r.sections=roadSections({{100,100},{9000,100},{9000,9000},{100,9000}});for(auto s:r.sections)r.heights.push_back(-20.f+s.distance*.0001f);auto indexed=r;indexed.buildBlocks();assert(indexed.blocks.size()>1);std::mt19937 rng(42);std::uniform_real_distribution<float> pos(0,9500),offset(-40,40);for(int i=0;i<3000;++i){Point2 p{pos(rng),pos(rng)};if(i%2==0){auto q=r.sections[rng()%r.sections.size()].center;p={q.x+offset(rng),q.z+offset(rng)};}float feet=-25+offset(rng)*.2f;assert(tunnelCeiling(r,t,p,feet)==tunnelCeiling(indexed,t,p,feet));for(size_t j=4;j<r.sections.size();j+=4){auto q=r.sections[j].center;if(std::abs(q.x-p.x)>=12||std::abs(q.z-p.z)>=12)continue;bool found=false;indexed.visitSegments(p,p,12,[&](size_t k){if(k==j)found=true;});assert(found);}}}
