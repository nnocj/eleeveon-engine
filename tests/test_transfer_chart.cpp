#include "eleeveon/engine/TransferChart.hpp"
#include <cassert>
#include <cmath>
using namespace eleeveon::engine::space;
int main(){for(double end:{2.,20.}){Transfer t;t.startRadius=10;t.endRadius=end;t.duration=100;for(int i=0;i<=100;++i){t.elapsed=i;auto p=transferChartPoint(t,i/100.);assert(std::abs(std::hypot(p.x,p.y)*std::max(10.,end)-t.radius())<1e-8);}assert(transferChartPoint(t,0).x>0);assert(transferChartPoint(t,1).x<0);}assert(transferChartPoint(Transfer{},.5).x==0);}
