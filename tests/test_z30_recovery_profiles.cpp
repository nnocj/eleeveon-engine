#include "eleeveon/engine/SpaceVehicles.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){assert(recoveryProfiles.size()==vehicles.size());assert(recoveryProfiles[1].crew==RecoveryMode::RunwayGlide);assert(recoveryProfiles[7].crew==RecoveryMode::RunwayPowered);assert(recoveryProfiles[4].booster==RecoveryMode::TowerCapture);for(auto p:recoveryProfiles){assert(p.dragArea>0&&p.touchdownLimit>0);assert(recoveryName(p.crew)[0]);}}
