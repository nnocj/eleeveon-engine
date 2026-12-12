#include "eleeveon/engine/StageRecovery.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){eleeveon::engine::planet::Planet p; StageRecovery b; b.state=StageRecovery::Braking;b.tower=true;b.site={p.radius,0,0};b.p={p.radius+25.1,0,0};b.v={-0.2,0,2*eleeveon::engine::planet::pi*b.p.x/p.rotationPeriod};b.arms=1;b.fuel=30000;b.capacity=180000;b.dry=12000;b.flow=900;b.exhaust=3300;b.step(p,.001);assert(b.state==StageRecovery::Captured);auto old=b.p;b.step(p,1);assert(eleeveon::engine::planet::norm(b.p-old)>1);assert(eleeveon::engine::planet::norm(b.currentSite(p)-b.p)<26);assert(std::abs(eleeveon::engine::planet::norm(b.p)-p.radius-25)<.01);}
