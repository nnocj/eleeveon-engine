#pragma once
#include "CelestialScale.hpp"
#include <algorithm>
namespace eleeveon::engine::space {
inline double transferApparentRadius(int body,double progress){if(!validBody(body))return 0; progress=std::clamp(progress,0.,1.);double distance=celestial[body].radius*3.+(1.-progress)*(1.-progress)*(body==7?celestial[7].orbit:std::abs(celestial[body].orbit-celestial[2].orbit));return std::atan2(celestial[body].radius,distance);}
}
