#include "eleeveon/engine/RoadEngineering.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){RoadSurface r;r.sections=roadSections({{0,0},{100,0},{200,0}},100);r.heights={0,10,0};limitGrade(r,.1f);assert(r.heights[0]==9&&r.heights[2]==9);RoadSurface q=r;q.heights={0,10,0};balanceGrade(q,.1f);assert(q.heights[1]<10 && q.heights[0]>0);assert(std::abs(q.heights[1]-q.heights[0])<=1.001f);q.width=20;assert(guardrailBlocks(q,{50,0},{50,20},q.sample({50,0})));Point2 p;assert(crossing({0,0},{10,10},{0,10},{10,0},p));assert(p.x==5&&p.z==5);assert(signalPhase(0)==0&&signalPhase(29)==1&&signalPhase(31)==2&&signalPhase(33)==3&&signalPhase(63)==2);}
