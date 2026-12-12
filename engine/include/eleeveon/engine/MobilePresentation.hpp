#pragma once
#include <algorithm>
#include "eleeveon/engine/MobileWorldLoading.hpp"
#include "eleeveon/input/TiltSteering.hpp"
#ifdef __ANDROID__
namespace eleeveon::android { float tiltAxis(); }
#endif
namespace eleeveon::mobile {
#if defined(__ANDROID__) || defined(ELEEVEON_TOUCH_TEST)
inline constexpr bool active=true;
#else
inline constexpr bool active=false;
#endif
// Presentation is independent of input: desktop never enables touch adapters.
inline bool desktopCompact=true;
inline bool compactHud(){return active||desktopCompact;}
inline void toggleDesktopCompact(){if(!active)desktopCompact=!desktopCompact;}
inline float tiltDirection=1.f;
inline float tiltSteer(float touch,bool held){
#ifdef __ANDROID__
 return input::steer(touch,held,android::tiltAxis()*tiltDirection);
#else
 (void)held;return touch;
#endif
}
inline constexpr const char* hint(const char* desktop,const char* touch){return active?touch:desktop;}
inline int controlInset(int w,int h){return active?safeEdge(w,h):0;}
inline float buttonSize(int w,int h){return std::max(32.f,std::min(64.f,std::min(w/16.f,h/8.5f)));}
inline bool orbitArea(float x,float y,int w,int h){return x>=w*.22f&&x<w*.78f&&y>=h*.15f&&y<h*.68f;}
}
