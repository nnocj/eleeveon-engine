#include "eleeveon/engine/SimulationBudget.hpp"
#include <cassert>
#include <limits>
using namespace eleeveon::engine;
int main(){assert(trafficStride(0,0)==1);assert(trafficStride(451,0)==4);assert(trafficStride(1201,0)==8);for(unsigned stride:{1u,4u,8u})for(unsigned i=0;i<100;++i){unsigned n=0;for(unsigned t=0;t<stride;++t)n+=scheduledTraffic(i,t,stride);assert(n==1);}assert(detailedTraffic(450,0));assert(!detailedTraffic(451,0));assert(!detailedTraffic(400,400));for(unsigned i=0;i<100;++i){int count=0;for(unsigned t=0;t<4;++t)count+=trafficBatch(i,t);assert(count==1);}assert(trafficFrameTime(-1)==0);assert(trafficFrameTime(1)==.1f);assert(trafficFrameTime(std::numeric_limits<float>::quiet_NaN())==0);}
