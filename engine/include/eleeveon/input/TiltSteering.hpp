#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::input {
// Landscape accelerometer axis; neutral position is calibrated when enabled.
class TiltSteering {
 float neutral_=0,filtered_=0; bool calibrated_=false;
public:
 void reset(){neutral_=filtered_=0;calibrated_=false;}
 float sample(float axis){
  if(!std::isfinite(axis))return 0;
  axis=std::clamp(axis,-19.62f,19.62f);
  if(!calibrated_){neutral_=filtered_=axis;calibrated_=true;return 0;}
  filtered_+=(axis-filtered_)*.18f;
  float delta=filtered_-neutral_, magnitude=std::abs(delta);
  return std::copysign(std::clamp((magnitude-.50f)/3.6f,0.f,1.f),delta);
 }
};
// Explicit buttons always override tilt, even when both buttons are held.
inline float steer(float touch,bool buttonHeld,float tilt){return buttonHeld?touch:std::clamp(tilt,-1.f,1.f);}
}
