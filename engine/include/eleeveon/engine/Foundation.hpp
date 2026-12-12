#pragma once
#include <filesystem>
#include <map>
#include <vector>
#include <functional>
#include <string>
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <limits>
namespace eleeveon::engine {
struct AssetRecord { std::filesystem::path path; std::uintmax_t bytes; };
class AssetRegistry {
 std::map<std::string,AssetRecord> records_;
public:
 bool scan(const std::filesystem::path& root){
  std::map<std::string,AssetRecord> next; std::error_code ec;
  std::filesystem::recursive_directory_iterator it(root,ec),end;
  while(!ec&&it!=end){if(!it->is_symlink(ec)&&it->is_regular_file(ec)){auto size=it->file_size(ec);if(!ec)next.emplace(it->path().lexically_relative(root).generic_string(),AssetRecord{it->path(),size});}if(!ec)it.increment(ec);}
  if(ec)return false; records_.swap(next);return true;
 }
 const AssetRecord* find(const std::string& id)const{auto i=records_.find(id);return i==records_.end()?nullptr:&i->second;}
 std::size_t count()const{return records_.size();}
};
class ResourceBudget {
 std::uint64_t limit_,used_=0;
public:
 explicit ResourceBudget(std::uint64_t limit):limit_(limit){}
 bool reserve(std::uint64_t bytes){if(bytes>limit_-used_)return false;used_+=bytes;return true;}
 bool release(std::uint64_t bytes){if(bytes>used_)return false;used_-=bytes;return true;}
 std::uint64_t used()const{return used_;}
};
struct Event { std::string topic,value; };
class EventBus {
 using Handler=std::function<void(const Event&)>;
 std::map<std::uint64_t,Handler> handlers_; std::uint64_t next_=1;
public:
 std::uint64_t subscribe(Handler h){if(!h)throw std::invalid_argument("empty handler");auto id=next_++;handlers_.emplace(id,std::move(h));return id;}
 void unsubscribe(std::uint64_t id){handlers_.erase(id);}
 void publish(const Event& event){std::vector<std::uint64_t> ids;for(auto& p:handlers_)ids.push_back(p.first);for(auto id:ids){auto it=handlers_.find(id);if(it!=handlers_.end()){auto handler=it->second;handler(event);}}}
};
class SceneLifecycle {
 std::string current_; EventBus& bus_;
public:
 explicit SceneLifecycle(EventBus& bus):bus_(bus){}
 const std::string& current()const{return current_;}
 bool transition(const std::string& next){if(next.empty()||next==current_)return false;auto previous=current_;current_=next;bus_.publish({"scene.exit",previous});bus_.publish({"scene.enter",current_});return true;}
};
struct WorldDimensions { double widthKm,lengthKm; double areaKm2()const{return widthKm*lengthKm;} };
}
