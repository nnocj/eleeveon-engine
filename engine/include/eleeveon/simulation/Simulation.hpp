#pragma once
#include "eleeveon/config/Configuration.hpp"
#include <functional>
#include <map>
#include <vector>
namespace eleeveon::simulation {
enum class Mode { Headless, Graphical };
struct Profile {
    std::string id, name, scope, backend, universe;
    Mode mode;
    unsigned tickHz;
    std::vector<std::string> modules;
};
Profile loadProfile(const std::filesystem::path& directory,const std::string& id);
struct Module {
    std::string id;
    std::vector<std::string> dependencies;
    bool headless, graphical;
    std::function<void()> start, stop;
    std::function<void(double)> step;
};
class Registry {
    std::map<std::string,Module> modules_;
public:
    void add(Module module);
    const Module& at(const std::string& id) const;
    std::vector<std::string> resolve(const Profile& profile) const;
};
class Session {
    std::vector<Module> active_;
    unsigned tickHz_;
    bool started_=false;
    unsigned long long ticks_=0;
public:
    Session(const Registry& registry,const Profile& profile);
    Session(const Session&)=delete;
    Session& operator=(const Session&)=delete;
    ~Session();
    void start();
    void step();
    void stop() noexcept;
    unsigned long long ticks() const {return ticks_;}
    double seconds() const {return static_cast<double>(ticks_)/tickHz_;}
};
Registry coreRegistry();
// Validate the standalone fixed-step runner backend.
void validateBackend(const Profile& profile);
}
