#include "eleeveon/simulation/MechanicalSession.hpp"
#include <sstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <cmath>
#include <stdexcept>
namespace eleeveon::simulation {
namespace {
void validate(const MechanicalSnapshot& s){if(s.hz<1||s.hz>1000||!std::isfinite(s.body.massKg)||s.body.massKg<=0||!std::isfinite(s.body.positionM)||!std::isfinite(s.body.velocityMps))throw std::invalid_argument("invalid mechanical snapshot");}
void write(std::ostream& o,const MechanicalSnapshot& s){validate(s);o<<s.hz<<' '<<s.tick<<' '<<s.body.massKg<<' '<<s.body.positionM<<' '<<s.body.velocityMps<<'\n';}
std::uint64_t uintToken(std::istream& in){std::string t;if(!(in>>t)||t.empty()||t.size()>20||t.find_first_not_of("0123456789")!=std::string::npos)throw std::runtime_error("invalid unsigned value");return std::stoull(t);}
MechanicalSnapshot read(std::istream& i){MechanicalSnapshot s;auto hz=uintToken(i);if(hz>1000)throw std::runtime_error("invalid frequency");s.hz=static_cast<unsigned>(hz);s.tick=uintToken(i);if(!(i>>s.body.massKg>>s.body.positionM>>s.body.velocityMps))throw std::runtime_error("truncated snapshot");validate(s);return s;}
void format(std::ostream& o){o.imbue(std::locale::classic());o<<std::setprecision(std::numeric_limits<double>::max_digits10);}
void header(std::istream& i,const char* type){i.imbue(std::locale::classic());std::string tag;unsigned version=0;if(!(i>>tag>>version)||tag!=type||version!=1)throw std::runtime_error("unsupported save format");}
void end(std::istream& i){i>>std::ws;if(!i.eof())throw std::runtime_error("trailing save content");}
void validateForce(double f){if(!std::isfinite(f))throw std::invalid_argument("nonfinite force");}
}
std::string encodeSnapshot(const MechanicalSnapshot& s){std::ostringstream o;format(o);o<<"eleeveon-mechanical-checkpoint 1\n";write(o,s);return o.str();}
MechanicalSnapshot decodeSnapshot(const std::string& bytes){if(bytes.size()>1024)throw std::length_error("snapshot too large");std::istringstream i(bytes);header(i,"eleeveon-mechanical-checkpoint");auto s=read(i);end(i);return s;}
std::string encodeRecording(const MechanicalRecording& r){if(r.forces.size()>MechanicalSession::maxRecordedTicks)throw std::length_error("recording too long");std::ostringstream o;format(o);o<<"eleeveon-mechanical-recording 1\n";write(o,r.initial);o<<r.forces.size()<<'\n';for(double f:r.forces){validateForce(f);o<<f<<'\n';}return o.str();}
MechanicalRecording decodeRecording(const std::string& bytes){if(bytes.size()>platform::Storage::maxBytes)throw std::length_error("recording too large");std::istringstream i(bytes);header(i,"eleeveon-mechanical-recording");MechanicalRecording r;r.initial=read(i);auto n=uintToken(i);if(n>MechanicalSession::maxRecordedTicks)throw std::length_error("recording too long");r.forces.reserve(static_cast<std::size_t>(n));while(n--){double f;if(!(i>>f))throw std::runtime_error("truncated recording");validateForce(f);r.forces.push_back(f);}end(i);return r;}
MechanicalSession::MechanicalSession(MechanicalSnapshot s):state_(s){validate(s);}
bool MechanicalSession::advance(double f){if(!lifecycle_.canAdvance())return false;validateForce(f);if(state_.tick==std::numeric_limits<std::uint64_t>::max())throw std::overflow_error("tick overflow");if(recording_&&record_.forces.size()>=maxRecordedTicks)throw std::length_error("recording limit reached");auto next=state_;next.body.step(f,1.0/next.hz);++next.tick;if(recording_)record_.forces.push_back(f);state_=next;return true;}
void MechanicalSession::beginRecording(){if(recording_||!lifecycle_.canAdvance())throw std::logic_error("cannot start recording");record_={state_,{}};recording_=true;}
MechanicalRecording MechanicalSession::endRecording(){if(!recording_)throw std::logic_error("not recording");recording_=false;return std::move(record_);}
void MechanicalSession::checkpoint(const platform::Storage& store,const std::string& id)const{store.saveNew(id,encodeSnapshot(state_));}
MechanicalSession MechanicalSession::restore(const platform::Storage& store,const std::string& id){return MechanicalSession(decodeSnapshot(store.load(id)));}
MechanicalSnapshot replay(const MechanicalRecording& r){if(r.forces.size()>MechanicalSession::maxRecordedTicks)throw std::length_error("recording limit reached");MechanicalSession s(r.initial);for(auto f:r.forces)s.advance(f);return s.snapshot();}
}
