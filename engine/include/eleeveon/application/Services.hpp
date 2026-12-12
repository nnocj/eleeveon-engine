#pragma once
#include "eleeveon/platform/Platform.hpp"
#include <filesystem>
#include <map>
#include <string>

namespace eleeveon::application {
using Settings = std::map<std::string,std::string>;
enum class LogLevel { Info, Warning, Error };
// Host supplies a trusted, writable user-data directory, separate from managed assets.
// One writer per application directory; no cross-process locking or power-loss durability.
class Services {
    std::filesystem::path root_;
    platform::HostLifecycle lifecycle_;
public:
    static constexpr std::size_t maxSettingsBytes=64*1024;
    static constexpr std::size_t maxLogBytes=256*1024;
    Services(const std::filesystem::path& userData, const std::string& applicationId);
    const std::filesystem::path& root() const noexcept { return root_; }
    Settings loadSettings() const;
    void saveSettings(const Settings& settings) const;
    platform::Storage storage() const;
    // Diagnostics must never prevent an application from running.
    bool log(LogLevel level, const std::string& message) const noexcept;
    platform::Lifecycle state() const noexcept { return lifecycle_.state(); }
    void suspend();
    void resume();
    void stop() noexcept;
};
}
