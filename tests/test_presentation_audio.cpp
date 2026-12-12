#include "eleeveon/engine/PresentationAudio.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){assert(introCue(true,0,false,true)==IntroCue::Studio);assert(introCue(true,3.2f,false,true)==IntroCue::Engine);assert(introCue(true,6,false,true)==IntroCue::Montage);assert(introCue(true,6,true,true)==IntroCue::Menu);assert(introCue(true,6,false,false)==IntroCue::Menu);assert(introCue(false,0,false,true)==IntroCue::Gameplay);assert(fadeGain(0,1,1)==1);assert(fadeGain(1,0,1)==0);assert(fadeGain(0,1,-1)==0);}
