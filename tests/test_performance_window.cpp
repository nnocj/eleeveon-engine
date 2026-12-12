#include "eleeveon/engine/PerformanceWindow.hpp"
#include <cassert>
int main(){eleeveon::engine::PerformanceWindow w;for(int i=0;i<512;++i)w.sample(20);assert(w.fps()==50);assert(w.percentile(.95)==20);w.sample(100);assert(w.hitches==1);for(int i=0;i<512;++i)w.sample(10);assert(w.hitches==0);assert(w.fps()==100);w.sample(-1);assert(w.count==512);eleeveon::engine::PhaseWindow p;p.sample({10,2,20,1});p.sample({30,4,10,3});assert(p.count==2&&p.mean(0)==20&&p.mean(2)==15&&p.peak[0]==30&&p.peak[3]==3);p.reset();assert(p.count==0&&p.mean(0)==0&&p.peak[0]==0);}
