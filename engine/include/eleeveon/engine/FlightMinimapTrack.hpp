#pragma once
#include <algorithm>
#include <cmath>
namespace eleeveon::engine {
// Direct GPS track in display pixels, relative to the player at map centre.
// Clip along the bearing rather than independently clamping x and y.
struct FlightMinimapTrack {
 double x=0,y=0,dx=0,dy=0; bool valid=false,offscreen=false;
 static FlightMinimapTrack project(double metres,double bearing,double rotation,double pixelsPerMetre,double halfWidth,double top,double bottom){
  FlightMinimapTrack p;
  if(!std::isfinite(metres)||!std::isfinite(bearing)||!std::isfinite(rotation)||!std::isfinite(pixelsPerMetre)||metres<0||pixelsPerMetre<=0||halfWidth<=0||top<=0||bottom<=0)return p;
  const double angle=bearing+rotation;
  p.dx=std::sin(angle);p.dy=-std::cos(angle);
  const double horizontal=std::abs(p.dx)>1e-12?halfWidth/std::abs(p.dx):1e100;
  const double vertical=std::abs(p.dy)>1e-12?(p.dy<0?top:bottom)/std::abs(p.dy):1e100;
  const double edge=std::min(horizontal,vertical),distance=metres*pixelsPerMetre;
  p.offscreen=distance>edge;const double drawn=std::min(distance,edge);
  p.x=p.dx*drawn;p.y=p.dy*drawn;p.valid=true;return p;
 }
};
}
