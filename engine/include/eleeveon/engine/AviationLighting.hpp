#pragma once
#include <cmath>
namespace eleeveon::engine {
struct AviationLights { bool navigation, beacon, strobe, landing, taxi, cabin; };
inline AviationLights aviationLights(double seconds,bool powered,bool airborne,bool runway,bool moving,bool dark){
 const auto phase=[](double t,double period){double p=std::fmod(t,period);return p<0?p+period:p;};
 const double s=phase(seconds,1.2);
 return {powered||dark,powered&&phase(seconds,.9)<.16,powered&&(airborne||runway)&&(s<.075||(s>.18&&s<.255)),powered&&(runway||airborne),powered&&!airborne&&!runway&&moving,dark};
}
}
