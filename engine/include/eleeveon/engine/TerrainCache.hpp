#pragma once
#include <cstddef>
#include <list>
#include <unordered_map>
#include <utility>
#include <functional>
namespace eleeveon::engine {
// Bounded LRU cache; references remain valid until their entry is evicted.
template<class Value> class TerrainCache {
 using Entry=std::pair<std::size_t,Value>;
 std::size_t capacity_; std::size_t bytes_=0, budget_=static_cast<std::size_t>(-1);
 std::function<std::size_t(const Value&)> weigh_=[](const Value&){return sizeof(Value);}; std::list<Entry> entries_;
 std::unordered_map<std::size_t,typename std::list<Entry>::iterator> index_;
 void evict(){bytes_-=weigh_(entries_.back().second);index_.erase(entries_.back().first);entries_.pop_back();}
 void trim(){while(entries_.size()>1 && (entries_.size()>capacity_ || bytes_>budget_))evict();}
public:
 explicit TerrainCache(std::size_t capacity):capacity_(capacity?capacity:1){}
 TerrainCache(const TerrainCache&)=delete; TerrainCache& operator=(const TerrainCache&)=delete;
 template<class Factory> const Value& get(std::size_t key,Factory factory){
  auto it=index_.find(key);if(it!=index_.end()){entries_.splice(entries_.begin(),entries_,it->second);return it->second->second;}
  entries_.emplace_front(key,factory());index_[key]=entries_.begin();
  bytes_+=weigh_(entries_.front().second);trim();return entries_.front().second;
 }
 const Value* find(std::size_t key){auto it=index_.find(key);if(it==index_.end())return nullptr;entries_.splice(entries_.begin(),entries_,it->second);return &it->second->second;}
 void setCapacity(std::size_t capacity){capacity_=capacity?capacity:1;trim();}
 void setByteBudget(std::size_t budget){budget_=budget;trim();}
 void setWeight(std::function<std::size_t(const Value&)> weight){weigh_=std::move(weight);bytes_=0;for(const auto& e:entries_)bytes_+=weigh_(e.second);trim();}
 std::size_t bytes()const{return bytes_;}
 std::size_t size()const{return entries_.size();}
};
}
