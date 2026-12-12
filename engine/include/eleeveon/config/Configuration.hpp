#pragma once
#include <filesystem>
#include <map>
#include <string>
#include <variant>
#include <vector>
namespace eleeveon::config {
using Strings = std::vector<std::string>;
using Value = std::variant<bool, long long, double, std::string, Strings>;
enum class Type { Boolean, Integer, Real, Text, List };
struct Field { Type type; bool required = false; };
using Schema = std::map<std::string, Field>;
using Values = std::map<std::string, Value>;
struct Document {
    std::string id;
    Values values;
    template<class T> const T& get(const std::string& key) const { return std::get<T>(values.at(key)); }
    bool has(const std::string& key) const { return values.count(key) != 0; }
};
bool validId(const std::string& id);
// Trusted local content; IDs are single path segments, never arbitrary filenames.
// A derived document replaces whole values, including lists; no implicit array merge.
Document load(const std::filesystem::path& directory, const std::string& id, const Schema& schema);
}
