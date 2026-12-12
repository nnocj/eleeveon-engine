#pragma once
#include <map>
#include <algorithm>
#include <string>
#include <cstdint>
#include <vector>
namespace eleeveon::engine {
// Frame-based residency policy. The caller owns and releases actual GPU handles.
class Residency {
 struct Entry { std::uint64_t last; };
 std::map<std::string,Entry> entries;
 std::uint64_t frame=0;
public:
 void touch(const std::string& key){entries[key]={frame};}
 void advance(){++frame;}
 std::vector<std::string> expired(std::uint64_t idleFrames) const {
  std::vector<std::string> out;
  for(const auto& p:entries)if(frame-p.second.last>=idleFrames)out.push_back(p.first);
  return out;
 }
 // Evict least recently used inactive entries; never evict assets used in the last frame.
 std::vector<std::string> excess(std::size_t limit) const {
  std::vector<std::pair<std::uint64_t,std::string>> candidates;
  if(entries.size()<=limit)return {};
  for(const auto& p:entries)if(frame-p.second.last>1)candidates.emplace_back(p.second.last,p.first);
  std::sort(candidates.begin(),candidates.end());
  std::vector<std::string> out;
  for(std::size_t i=0;i<std::min(candidates.size(),entries.size()-limit);++i)out.push_back(candidates[i].second);
  return out;
 }
 void erase(const std::string& key){entries.erase(key);}
 void clear(){entries.clear();frame=0;}
 std::size_t count()const{return entries.size();}
};
}
