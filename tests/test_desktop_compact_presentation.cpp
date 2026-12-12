#include "eleeveon/engine/MobilePresentation.hpp"
#include "eleeveon/engine/AdaptiveQuality.hpp"
#include "eleeveon/engine/SpeedometerModel.hpp"
#include <iostream>
#include <cstring>
int main(){using namespace eleeveon::mobile;using namespace eleeveon::engine;
 if(!compactHud() || controlInset(1280,720)!=(active?safeEdge(1280,720):0))return 1;
 if(std::strcmp(hint("desktop","touch"),active?"touch":"desktop"))return 2;
 toggleDesktopCompact();if(compactHud()!=active)return 3;
 toggleDesktopCompact();if(!compactHud())return 4;
 AdaptiveQuality q;q.level=-1;q.ceiling=1;
 for(int i=0;i<360;++i)q.sample(1./30.,30);
 if(q.level!=0)return 5;
 for(int i=0;i<180;++i)q.sample(1./15.,30);
 if(q.level!=-1)return 6;
 SpeedometerLayout compact{.5f,0.f,true,true};compact.move(50,40,100,100);if(compact.x!=.5f||compact.y<.39f||compact.y>.41f)return 7;
 std::cout<<(active?"Touch":"Desktop")<<" presentation policy passed\n";
}
