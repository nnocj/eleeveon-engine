#pragma once
#include "eleeveon/physics/PointMass.hpp"
#include "eleeveon/platform/Platform.hpp"
#include <vector>
#include <cstdint>
namespace eleeveon::simulation {
struct MechanicalSnapshot {unsigned hz=60;std::uint64_t tick=0;physics::PointMass body{1,0,0};};
std::string encodeSnapshot(const MechanicalSnapshot& s);
MechanicalSnapshot decodeSnapshot(const std::string& bytes);
struct MechanicalRecording {MechanicalSnapshot initial;std::vector<double> forces;};
std::string encodeRecording(const MechanicalRecording& r);
MechanicalRecording decodeRecording(const std::string& bytes);
class MechanicalSession {
    MechanicalSnapshot state_;
    platform::HostLifecycle lifecycle_;
    bool recording_=false;
    MechanicalRecording record_;
public:
    static constexpr std::size_t maxRecordedTicks=100000;
    explicit MechanicalSession(MechanicalSnapshot state);
    const MechanicalSnapshot& snapshot()const{return state_;}
    double seconds()const{return static_cast<double>(state_.tick)/state_.hz;}
    void pause(){lifecycle_.suspend();}
    void resume(){lifecycle_.resume();}
    void stop(){lifecycle_.stop();}
    bool advance(double forceN);
    void beginRecording();
    MechanicalRecording endRecording();
    void checkpoint(const platform::Storage& storage,const std::string& id)const;
    static MechanicalSession restore(const platform::Storage& storage,const std::string& id);
};
MechanicalSnapshot replay(const MechanicalRecording& r);
}
