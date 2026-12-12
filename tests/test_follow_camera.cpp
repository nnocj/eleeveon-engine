#include "eleeveon/engine/FollowCamera.hpp"
#include <cassert>
#include <cmath>
using namespace eleeveon::engine;
int main(){FollowCamera c;float yaw=0;c.step(0,0,.016f,true,yaw);for(int i=1;i<=180;i++)c.step(i*.1f,0,.016f,true,yaw);assert(std::abs(std::remainder(c.heading-1.5707963f,6.2831853f))<.01f);assert(std::abs(std::remainder(yaw+1.5707963f,6.2831853f))<.01f);c.manual();float old=yaw;c.step(18,.1f,.016f,true,yaw);assert(yaw==old);c.reset();c.step(500,500,.016f,true,yaw);assert(c.motion==0);assert(std::abs(smoothAngle(3.13f,-3.13f,10,.1f)-3.13f)<.03f);}
