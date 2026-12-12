#include "eleeveon/engine/MobileWorldLoading.hpp"
#include <cassert>
#include <iostream>
int main(){using namespace eleeveon::mobile;
 static_assert(worldLoadStage(0).percent==0);
 static_assert(worldLoadStage(7).percent==100);
 for(int i=1;i<=7;++i)if(worldLoadStage(i).percent<=worldLoadStage(i-1).percent)return 1;
 for(auto h:{360,480,720,1080}){int x=safeEdge(h*2,h);if(x<=0||2*x>=h||x!=safeEdge(h,h*2))return 2;}
 std::cout<<"Mobile load milestones and safe edge policy passed\n";
}
