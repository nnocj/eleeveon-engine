#pragma once
#include <algorithm>
namespace eleeveon::engine::space {
enum class TerminalServicePhase {Idle,Inspection,Maintenance,Refuelling,Ready,SupplyRequired,Interrupted};
// Apron staging on the west side of the parked winged spacecraft, away from
// the runway and terminal building. Metres, relative to actual parked site.
struct TerminalSupportPose {double x,z;};
inline TerminalSupportPose terminalVan(double elapsed){return {-15.,36.-24.*std::clamp(elapsed/8.,0.,1.)};}
inline TerminalSupportPose terminalCrew(double elapsed,int index){double u=std::clamp((elapsed-8.)/4.,0.,1.);return {-12.5-.5*u,12.+(index?1.5:-1.5)-(index?8.5:15.5)*u};}
inline TerminalSupportPose terminalTanker(double approach=1.){return {-15.,-20.+10.*std::clamp(approach,0.,1.)};}
}
