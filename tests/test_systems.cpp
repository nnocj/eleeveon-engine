#include "labadi/GameplaySystems.hpp"
#include "labadi/RoadNetwork.hpp"
#include "labadi/Physics.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace labadi;
int main(){
 auto result=movement::step({0,0},{3,4},100,1.f/60.f);assert(std::abs(result.x-1.f)<.01f);
 assert(interactions::withinRange({0,0},{3,4},5));
 Character person;person.home={12,20};person.workStart=8;person.workEnd=17;
 assert(ai::workingNow(person,9*60));assert(!ai::workingNow(person,20*60));
 auto a=ai::scheduledPosition(person,1,540),b=ai::scheduledPosition(person,1,540);assert(a.x==b.x&&a.y==b.y);
 std::vector<inventory::Item> bag;assert(inventory::add(bag,"key",2));assert(inventory::consume(bag,"key",1));assert(!inventory::consume(bag,"key",2));
 int coins=25;assert(economy::spend(coins,20));assert(coins==5);assert(!economy::spend(coins,20));
 assert(physics::circleBox({20,20},8,{{24,24},8,8}));
 std::vector<physics::Box> walls={{{20,20},8,8}};auto stop=physics::slide({0,0},{20,20},7,walls);assert(!physics::circleBox(stop,7,walls.front()));
 std::vector<Vec2> corners={{0,0},{100,0},{100,100}};auto smooth=roads::roundedPath(corners);assert(smooth.size()>3);assert(smooth.front().x==0&&smooth.back().y==100);
 roads::Road road{"a","arterial",0,{{0,0},{300,0}}};assert(roads::pathNearBox(road,{140,25},60,60,10));
 assert(!roads::pathNearBox(road,{140,400},60,60,10));
 auto d=roads::diagnose({road,{"b","residential",0,{{300,0},{400,50}}}});assert(d.connectedEnds>=2);
 std::cout<<"PASS: reusable gameplay, collision, smooth paths, road connections\n";
}
