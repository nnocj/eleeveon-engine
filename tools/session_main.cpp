#include "eleeveon/simulation/MechanicalSession.hpp"
#include "eleeveon/config/Configuration.hpp"
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <cmath>
using namespace eleeveon;
unsigned count(const std::string& s){if(s.empty()||s.size()>6||s.find_first_not_of("0123456789")!=std::string::npos)throw std::invalid_argument("invalid steps");auto n=std::stoul(s);if(n>simulation::MechanicalSession::maxRecordedTicks)throw std::invalid_argument("too many steps");return static_cast<unsigned>(n);}
double real(const std::string& s){std::size_t n=0;double f=std::stod(s,&n);if(n!=s.size()||!std::isfinite(f))throw std::invalid_argument("invalid force");return f;}
void print(const simulation::MechanicalSnapshot& s){std::cout<<std::setprecision(12)<<"ticks="<<s.tick<<" position_m="<<s.body.positionM<<" velocity_mps="<<s.body.velocityMps<<'\n';}
int main(int argc,char** argv){try{if(argc<4)throw std::invalid_argument("Usage: eleeveon-session start STORAGE DIR PROFILE STEPS CHECKPOINT RECORDING | resume STORAGE CHECKPOINT STEPS FORCE NEW_CHECKPOINT | replay STORAGE RECORDING");std::string cmd=argv[1];platform::Storage store(argv[2]);if(cmd=="start"&&argc==8){using config::Type;auto d=config::load(argv[3],argv[4],{{"tick-hz",{Type::Integer,true}},{"mass-kg",{Type::Real,true}},{"position-m",{Type::Real,true}},{"velocity-mps",{Type::Real,true}},{"force-n",{Type::Real,true}}});auto hz=d.get<long long>("tick-hz");if(hz<1||hz>1000)throw std::invalid_argument("invalid tick rate");simulation::MechanicalSession s({static_cast<unsigned>(hz),0,{d.get<double>("mass-kg"),d.get<double>("position-m"),d.get<double>("velocity-mps")}});s.beginRecording();for(unsigned i=0,n=count(argv[5]);i<n;++i)s.advance(d.get<double>("force-n"));s.checkpoint(store,argv[6]);store.saveNew(argv[7],simulation::encodeRecording(s.endRecording()));print(s.snapshot());}
else if(cmd=="resume"&&argc==7){auto s=simulation::MechanicalSession::restore(store,argv[3]);for(unsigned i=0,n=count(argv[4]);i<n;++i)s.advance(real(argv[5]));s.checkpoint(store,argv[6]);print(s.snapshot());}
else if(cmd=="replay"&&argc==4)print(simulation::replay(simulation::decodeRecording(store.load(argv[3]))));else throw std::invalid_argument("invalid session arguments");return 0;}catch(const std::exception& e){std::cerr<<"Session: "<<e.what()<<'\n';return 1;}}
