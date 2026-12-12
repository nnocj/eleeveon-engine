#include "eleeveon/worlds/NativeSpace.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <cstdint>
using namespace eleeveon::worlds::native;
void ck(bool b,const char* m){if(!b)throw std::runtime_error(m);}
std::string oldVersion(std::string bytes){auto p=bytes.substr(bytes.find('\n')+1); // v2 adds 13 numeric tokens
 for(int i=0;i<13;i++){if(p.back()==' ')p.pop_back();p.resize(p.find_last_of(' ')+1);}
 std::uint64_t h=14695981039346656037ull;for(unsigned char c:p){h^=c;h*=1099511628211ull;}return "ELEEVEON_SPACE 1 "+std::to_string(h)+"\n"+p;
}
int main(){try{
 SpaceSession blank,old;ck(old.restoreCheckpoint(oldVersion(blank.checkpoint())),"v1 compatibility");ck(old.checkpoint()==blank.checkpoint(),"v1 migration exact");ck(!blank.deployProbe(),"reject ground deployment");
 for(int b:{1,4,5,6,10,12,14}){SpaceSession s;ck(s.practiceOrbit(b),"training orbit");ck(!s.landMoon(),"crewed landing rejected");double fuel=s.flight().fuel,energy=s.execution().parking.energy();ck(s.deployProbe(),"probe release");ck(s.probeView(),"probe view");ck(!s.requestFuel()&&!s.recover()&&!s.landMoon(),"busy guards");SpaceControls c;c.pace=true;s.step(.02,c);s.step(.02,c);for(int i=0;i<50;i++)s.step(.1);auto snap=s.checkpoint();SpaceSession r;ck(r.restoreCheckpoint(snap)&&r.checkpoint()==snap,"active probe restore");s.step(.1);r.step(.1);ck(s.checkpoint()==r.checkpoint(),"restored integration deterministic");s=std::move(r);
 for(int i=0;i<120000&&s.probe().active();i++)s.step(.1);auto& q=s.probe();ck(!q.active(),"terminal telemetry");ck(q.phase==(b==1?sp::AtmosphericProbe::Touchdown:sp::AtmosphericProbe::SurveyLimit),"expected survey result");ck(q.peakPressure>=200000&&q.elapsed>0,"pressure and elapsed");ck(s.flight().fuel==fuel&&std::abs(s.execution().parking.energy()-energy)<std::abs(energy)*1e-7,"carrier unaffected");ck(s.deployProbe()&&!s.probeView()&&s.probe().phase==q.phase,"view toggle no redeployment");ck(r.restoreCheckpoint(s.checkpoint())&&r.checkpoint()==s.checkpoint(),"completed probe restore");std::cout<<sp::bodies[b].name<<": "<<q.pressure()<<" Pa, "<<q.elapsed<<" s, "<<q.phase<<'\n';}
 SpaceSession thin;ck(thin.practiceOrbit(3)&&!thin.deployProbe(),"unsupported world rejected");std::cout<<"PASS: seven atmospheric surveys, v1/v2 persistence, orbit and fuel invariants\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
