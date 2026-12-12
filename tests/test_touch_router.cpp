#include "eleeveon/input/TouchRouter.hpp"
#include "eleeveon/engine/MapViewport.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>
using namespace eleeveon::input;
int main(){
 TouchRouter r;std::vector<TouchButton> b={{{0,0,50,50},65,"Move"},{{50,0,50,50},66,"Use"},{{100,0,50,50},TouchRouter::camera,"Look"},{{150,0,50,50},67,"C",'C'}};
 r.update({{10,10,10},{20,60,10}},b,0);assert(r.down(65)&&r.down(66)&&r.pressed(65)&&r.pressed(66)&&!r.pointerDown());
 r.update({{20,60,10},{10,210,100}},b,0);assert(r.down(65)&&!r.pressed(65)&&!r.pointerDown());
 r.update({{20,60,10}},b,0);assert(!r.down(65)&&r.down(66));
 r.update({{20,60,10}},b,1);assert(!r.down(66)&&!r.pointerDown());
 r.update({},b,1);r.update({{10,210,100},{20,220,100}},b,1);assert(r.pointerPressed()&&r.worldContact(10)&&r.worldContact(20));
 r.update({{10,225,90},{20,220,100}},b,1);assert(r.pointerDown()&&!r.pointerPressed()&&r.dx()==15&&r.dy()==-10);
 r.update({{20,220,100}},b,1);assert(r.pointerReleased()&&!r.pointerDown());
 r.update({},b,1);r.update({{10,110,10},{20,10,10}},b,1);assert(r.cameraDown()&&r.down(65)&&!r.pointerDown());
 r.update({{10,125,25},{20,10,10}},b,1);assert(r.dx()==15&&r.dy()==15);
 r.update({},b,1);assert(!r.cameraDown()&&!r.down(65));
 r.update({{10,160,10}},b,1);assert(r.popChar()=='C'&&r.popChar()==0);r.update({{10,160,10}},b,1);assert(r.popChar()==0&&!r.pressed(67));
 eleeveon::engine::MapTwist twist;twist.step(1,2,{0,0},{20,0});assert(twist.zoomRatio==1);twist.step(2,1,{40,0},{0,0});assert(std::abs(twist.zoomRatio-2)<.001);twist.step(1,3,{0,0},{80,0});assert(twist.zoomRatio==1);twist.clear();assert(twist.zoomRatio==1);
 // Invisible world orbit surface permits simultaneous movement and camera drag.
 r.update({},b,1);b.push_back({{200,100,180,180},TouchRouter::camera,""});
 r.update({{11,20,20},{22,260,170}},b,2);assert(r.down(65)&&r.cameraDown()&&!r.pointerPressed());
 r.update({{11,20,20},{22,320,180}},b,2);assert(r.dx()==60&&r.dy()==10);
 r.update({{11,20,20},{22,320,180}},b,3);assert(!r.cameraDown()&&!r.down(65));
 std::cout<<"Touch routing and pinch tracking passed\n";
}
