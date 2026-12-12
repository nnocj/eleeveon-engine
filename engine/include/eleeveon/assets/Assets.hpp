#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <vector>
#include <cstdint>
namespace eleeveon::assets {
// Logical IDs use slash-separated relative paths, independent of host paths.
bool validPath(const std::string& id);
class Resolver {
 std::vector<std::filesystem::path> roots_;
public:
 explicit Resolver(std::vector<std::filesystem::path> roots);
 std::optional<std::filesystem::path> resolve(const std::string& id) const;
 std::vector<std::uint8_t> read(const std::string& id, std::size_t maxBytes=64u*1024u*1024u) const;
};
}
