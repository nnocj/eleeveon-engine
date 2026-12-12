#include "eleeveon/engine/SceneState.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){
 for(int mask=0;mask<8;++mask){auto s=resolveScene(mask&1,mask&2,mask&4);assert(advancesWorld(s)==(mask==0));assert(s==((mask&1)?SceneState::Title:(mask&4)?SceneState::Map:(mask&2)?SceneState::Overlay:SceneState::Gameplay));}
 EventBus bus; SceneLifecycle life(bus); int enters=0;bus.subscribe([&](const Event&e){if(e.topic=="scene.enter")++enters;});
 assert(life.transition(sceneName(SceneState::Title)));assert(!life.transition(sceneName(SceneState::Title)));assert(life.transition(sceneName(SceneState::Gameplay)));assert(life.transition(sceneName(SceneState::Map)));assert(enters==3);
}
