#include "eleeveon/engine/LaunchEffects.hpp"
#include <cassert>
int main(){using namespace eleeveon::engine::space;auto ground=launchEffects(1,100,900,3300,1,2,24);auto vacuum=launchEffects(1,100,900,3300,0,200000,24);assert(ground.thrust==2970000);assert(ground.dust>0&&ground.smoke==1);assert(vacuum.dust==0&&vacuum.smoke==0&&vacuum.expansion>ground.expansion);assert(launchEffects(1,0,900,3300,1,0,24).particles==0);assert(launchEffects(2,100,900,3300,1,0,1000).particles==48);}
