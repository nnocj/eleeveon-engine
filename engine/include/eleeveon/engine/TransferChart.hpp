#pragma once
#include "Interplanetary.hpp"
#include <array>
namespace eleeveon::engine::space {
// Focus-centred ellipse, normalized to the larger orbital radius.
struct ChartPoint { double x=0,y=0; };
inline ChartPoint transferChartPoint(const Transfer& t,double fraction){
 if(!(t.startRadius>0&&t.endRadius>0))return {};
 double a=(t.startRadius+t.endRadius)/2, e=(t.endRadius-t.startRadius)/(2*a);
 double m=pi*std::clamp(fraction,0.,1.), E=m;
 for(int i=0;i<16;++i)E-=(E-e*std::sin(E)-m)/(1-e*std::cos(E));
 double scale=std::max(t.startRadius,t.endRadius);
 return {a*(std::cos(E)-e)/scale,a*std::sqrt(1-e*e)*std::sin(E)/scale};
}
}
