#pragma once
#include <cstdlib>
#include <string_view>
namespace eleeveon::worlds::backend {
// Private child/launcher protocol. Never restart inside a live graphics context.
inline constexpr int toRaylib=71, toNative=72;
inline bool canSwitch(){const char* value=std::getenv("ELEEVEON_DUAL_LAUNCHER");return value && std::string_view(value)=="1";}
}
