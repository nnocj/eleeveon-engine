#pragma once
#include <cmath>
namespace eleeveon::engine {
enum class EnvironmentalLOD { Detailed, Simplified, Hidden };
inline EnvironmentalLOD environmentalLOD(float dx,float dz,float nearDistance=100,float farDistance=260){
 float d=dx*dx+dz*dz;
 if(!std::isfinite(d)||d>farDistance*farDistance)return EnvironmentalLOD::Hidden;
 return d>nearDistance*nearDistance?EnvironmentalLOD::Simplified:EnvironmentalLOD::Detailed;
}
}
