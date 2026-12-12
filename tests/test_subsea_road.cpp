#include "eleeveon/engine/SubseaRoad.hpp"
#include "eleeveon/engine/RoadTunnel.hpp"
#include <cassert>
#include "eleeveon/engine/TrafficAI.hpp"
#include "eleeveon/engine/WorldCoasts.hpp"
using namespace eleeveon::engine;
int main(){assert(preserveSubseaCover(0,-13));assert(!preserveSubseaCover(3,1));assert(!preserveSubseaCover(0,-7.5f));Terrain actual(worldCoasts());auto authored=makeRoadSurface(actual,{{15000,13490},{15300,13750},{16000,14000},{20500,14000},{21200,13800},{21850,13470}},160,false);subseaProfile(authored);assert(actual.naturalHeight(authored.sections.front().center)>0);assert(actual.naturalHeight(authored.sections.back().center)>0);for(size_t i=1;i<authored.sections.size();++i)assert(std::abs(authored.heights[i]-authored.heights[i-1])/(Terrain::scale*(authored.sections[i].distance-authored.sections[i-1].distance))<.09f);Terrain t({});auto r=makeRoadSurface(t,{{0,0},{8000,0}},160,false);r.heights.front()=3;r.heights.back()=3;subseaProfile(r);assert(r.heights.front()==3&&r.heights.back()==3);assert(r.sample({4000,0})==-13);assert(dryRoadBore(r,{4000,0},-13));assert(!dryRoadBore(r,{4000,0},0));assert(!dryRoadBore(r,{4000,100},-13));assert(dryRoadBore(r,{4000,84},-13));assert(subseaFloor(r,{4000,84})==-13);assert(!dryRoadBore(r,{4000,86},-13));assert(!std::isfinite(subseaFloor(r,{4000,86})));for(size_t i=1;i<r.sections.size();++i)assert(std::abs(r.heights[i]-r.heights[i-1])/(Terrain::scale*(r.sections[i].distance-r.sections[i-1].distance))<.08f);assert(r.subsea);auto ordinary=r;ordinary.subsea=false;assert(!dryRoadBore(ordinary,{4000,0},-13));assert(coveredRoadSection(r,t,r.sections.size()/2)); TrafficAgent agent;agent.distance=trafficLength(r)-.3f;agent.vehicle.motion.speed=1.f;for(int i=0;i<100&&!agent.finished;++i)trafficAdvance(agent,r,.05f,1000);assert(agent.finished);assert(tunnelWallCrossing(r,t,{4000,0},{4000,100},-13,2));assert(std::abs(tunnelCeiling(r,t,{4000,0},-13)+7.5f)<.01f);
 RoadSurface first=makeRoadSurface(t,{{0,0},{1000,0}},160,false), second=makeRoadSurface(t,{{1000,0},{2000,0}},160,false);first.heights.assign(first.sections.size(),3);second.heights.assign(second.sections.size(),3);TrafficAgent car;car.distance=trafficLength(first);car.finished=true;trafficPose(car,first);std::vector<RoadSurface> network{first,second};std::vector<TrafficAgent> cars{car};assert(trafficTransfer(cars[0],network,cars));assert(cars[0].road==1&&!cars[0].finished&&cars[0].direction==1);network[1].heights.assign(second.sections.size(),10);assert(trafficConnection(car,network).score==-2);network[1]=second;TrafficAgent blocker;blocker.road=1;trafficPose(blocker,second);cars={car,blocker};assert(!trafficTransfer(cars[0],network,cars));

 // A blocked valid connection must not trigger a reversal.
 for(int i=0;i<80;++i)assert(!trafficRecover(cars[0],network,cars,.1f));
 assert(cars[0].finished&&cars[0].direction==1);
 network.resize(1);cars={car};
 for(int i=0;i<20;++i)assert(!trafficRecover(cars[0],network,cars,.1f));
 for(int i=0;i<30&&cars[0].finished;++i)trafficRecover(cars[0],network,cars,.1f);
 assert(!cars[0].finished&&cars[0].direction==-1&&cars[0].distance<trafficLength(first));
 // Short routes must preserve both connections without overlapping ramps.
 auto shortRoad=makeRoadSurface(t,{{0,0},{1000,0}},160,false);
 shortRoad.heights.front()=3;shortRoad.heights.back()=3;subseaProfile(shortRoad);
 assert(shortRoad.heights.front()==3&&shortRoad.heights.back()==3);
 for(size_t i=1;i<shortRoad.sections.size();++i)assert(std::abs(shortRoad.heights[i]-shortRoad.heights[i-1])/(Terrain::scale*(shortRoad.sections[i].distance-shortRoad.sections[i-1].distance))<=.076f);
}
