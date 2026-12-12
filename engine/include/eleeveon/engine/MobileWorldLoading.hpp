#pragma once
#include <algorithm>
namespace eleeveon::mobile {
// Percentages are completed-work milestones, not an ETA or simulated byte count.
struct WorldLoadStage { int percent; const char* label; };
inline constexpr WorldLoadStage worldLoadStage(int stage){
 switch(stage){
 case 1:return {10,"Sampling road elevations"};
 case 2:return {25,"Indexing junctions and crossings"};
 case 3:return {40,"Solving road grades and clearance"};
 case 4:return {55,"Validating road network"};
 case 5:return {70,"Preparing terrain and collision index"};
 case 6:return {90,"Preparing first playable frame"};
 case 7:return {100,"Ready"};
 default:return {0,"Starting Zevotu"};
 }
}
// Reserve an edge band for transient system bars and gesture navigation, without
// shrinking the actual rendered world. Relative sizing also works on older phones.
inline constexpr int safeEdge(int width,int height){
 const int shortSide=std::max(0,std::min(width,height));
 return std::min(shortSide/7,std::max(16,shortSide*8/100));
}
}
