#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
namespace eleeveon::engine {
struct PhaseWindow {
 std::array<double,4> total{}, peak{}; unsigned count=0;
 void sample(std::array<double,4> values){++count;for(unsigned i=0;i<4;++i){total[i]+=values[i];peak[i]=std::max(peak[i],values[i]);}}
 double mean(unsigned i) const {return count?total[i]/count:0;}
 void reset(){*this={};}
};
struct PerformanceWindow {
 std::array<double,512> frames{}; std::size_t count=0,next=0; double total=0; unsigned hitches=0;
 void sample(double ms){if(!std::isfinite(ms)||ms<=0)return; if(count==frames.size()){total-=frames[next];hitches-=frames[next]>50;}else ++count; frames[next]=ms;total+=ms;hitches+=ms>50;next=(next+1)%frames.size();}
 double fps()const{return total>0?1000*count/total:0;}
 double percentile(double p)const{if(!count)return 0;auto sorted=frames;std::sort(sorted.begin(),sorted.begin()+count);return sorted[std::max<std::size_t>(1,std::size_t(std::ceil(std::clamp(p,0.,1.)*count)))-1];}
};
}
