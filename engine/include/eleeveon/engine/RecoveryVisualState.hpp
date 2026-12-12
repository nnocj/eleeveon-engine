#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine::space {
struct RecoveryVisualState { double glow, canopy, descent, dust; };
inline RecoveryVisualState recoveryVisualState(double heat,double chuteAge,double altitude,double verticalSpeed,bool chute,bool landed,bool failed){
 if(failed)return {};
 double t=chute&&!landed?std::clamp(chuteAge/2.5,0.,1.):0.;
 return {landed?0.:std::clamp(heat/12000.,0.,1.),t*t*(3-2*t),std::max(0.,-verticalSpeed),landed?0.:std::clamp(1-altitude/18.,0.,1.)*std::clamp(-verticalSpeed/8.,0.,1.)};
}
}
