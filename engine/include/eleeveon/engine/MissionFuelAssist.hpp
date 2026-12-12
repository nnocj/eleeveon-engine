#pragma once
#include "TransferExecution.hpp"
namespace eleeveon::engine::space {
// Explicit assisted exploration service: orbital depot and pre-positioned lunar supplies.
// Never called during a burn or airborne ascent. No fuel is added by the physics integrator.
inline bool provisionLunarMission(Flight& f,const Transfer& t,int target){
 if(target!=7||t.active||t.arrived||!f.orbit||!f.launched||f.failed||f.docked||f.returning||f.landed||f.stage!=1 )return false;
 f.assistedRecovery=true; f.fuel=std::max(f.fuel,f.stageSpec(1).propellant);return true;
}
inline bool provisionLunarSurface(Flight& f,const Transfer& t,const TransferExecution& e,bool landed,bool aboard){
 if(!landed||!aboard||t.active||!t.arrived||t.destination!=7||!e.captured||!e.parking.valid||f.failed||!f.recoveryCapable())return false;
 // Ascent vehicle thrust limits make a full orbital tank inappropriate on the surface.
 f.fuel=std::max(f.fuel,15000.0*f.dry/3600.0);return true;
}
inline bool provisionLunarReturn(Flight& f,const Transfer& t,const TransferExecution& e){
 if(t.active||!t.arrived||t.destination!=7||!e.captured||!e.parking.valid||f.failed||!f.recoveryCapable())return false;
 f.fuel=std::max(f.fuel,f.stageSpec(1).propellant);return true;
}
inline bool provisionHomeRecovery(Flight& f){if(!f.orbit||!f.launched||f.failed||f.docked||f.returning||f.landed||f.stage!=1)return false;f.assistedRecovery=true;f.fuel=std::max(f.fuel, f.dry*.15);return true;}
}
