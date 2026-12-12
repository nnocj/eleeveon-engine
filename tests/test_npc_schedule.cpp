#include "eleeveon/engine/NPCSchedule.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){for(unsigned i=0;i<1000;++i){auto n=npcIdentity(i,100);assert(n.home<n.workplace);assert(npcActivity(n,60)==Activity::Rest);assert(npcActivity(n,600)==Activity::Work);assert(npcActivity(n,1080)==Activity::Return);assert(npcDestination(n,Activity::Return)==n.home);assert(npcDestination(n,Activity::Work)==n.workplace);assert(npcActivity(n,-1)==npcActivity(n,1439));}}
