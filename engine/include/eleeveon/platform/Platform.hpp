#pragma once
#include <filesystem>
#include <string>
#include <cstdint>
namespace eleeveon::platform {
// Explicit user-data root, supplied by the host (never the read-only asset root).
// Local trusted directory, single writer. Immutable named slots avoid nonportable overwrite semantics.
class Storage {
    std::filesystem::path root_;
    std::filesystem::path slot(const std::string& id) const;
public:
    static constexpr std::size_t maxBytes=8*1024*1024;
    explicit Storage(std::filesystem::path root);
    void saveNew(const std::string& id,const std::string& bytes) const;
    std::string load(const std::string& id) const;
};
enum class Lifecycle { Active, Suspended, Stopped };
class HostLifecycle {
    Lifecycle state_=Lifecycle::Active;
public:
    Lifecycle state() const{return state_;}
    bool canAdvance()const{return state_==Lifecycle::Active;}
    void suspend();void resume();void stop()noexcept{state_=Lifecycle::Stopped;}
};
// Capabilities supplied by platform detection or explicitly by the host; zero is unknown.
struct Capabilities {unsigned ramMiB=0,logicalCpus=0;bool touch=false;};
struct DeviceProfile {std::string id;unsigned targetFps,textureLimit,terrainDetail;double viewScale;};
DeviceProfile chooseProfile(const std::filesystem::path& dir,const Capabilities& caps);
// Monotonic elapsed time only; not the simulation clock.
double monotonicSeconds() noexcept;
}
