#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine {
// Bound hitch recovery; do not replay input edges or accumulate unbounded debt.
inline float responsiveDelta(float raw,float configured){
 if(!std::isfinite(raw)||raw<=0)return 0;
 return std::min(raw,std::max(.25f,configured));
}
template<class F> void substeps(float dt,float limit,F f){
 if(!std::isfinite(dt)||dt<=0||!std::isfinite(limit)||limit<=0)return;
 int n=std::max(1,int(std::ceil(dt/limit)));
 for(int i=0;i<n;++i)f(dt/n);
}
}
