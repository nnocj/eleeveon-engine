#pragma once
#include <cstdint>
#include <functional>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#include "eleeveon/config/Configuration.hpp"
namespace eleeveon::simulation {
// Deterministic, single-threaded multirate scheduler. Registration order is execution order.
// Tasks receive elapsed simulated seconds since their previous scheduled invocation.
class Scheduler {
    struct Task {std::string id;unsigned period;std::function<void(double)> run;};
    unsigned hz_;std::uint64_t ticks_=0;bool running_=false,faulted_=false;
    std::vector<Task> tasks_;std::set<std::string> ids_;
public:
    explicit Scheduler(unsigned hz):hz_(hz){if(hz==0||hz>1000)throw std::invalid_argument("invalid tick frequency");}
    void add(std::string id,unsigned period,std::function<void(double)> task){if(running_||ticks_||faulted_||!config::validId(id)||!period||!task||ids_.count(id))throw std::invalid_argument("invalid scheduler task");tasks_.push_back({id,period,std::move(task)});try{ids_.insert(id);}catch(...){tasks_.pop_back();throw;}}
    void step(){if(running_||faulted_||ticks_==std::numeric_limits<std::uint64_t>::max())throw std::logic_error("scheduler unavailable");running_=true;try{auto next=ticks_+1;for(auto& t:tasks_)if(next%t.period==0)t.run(static_cast<double>(t.period)/hz_);ticks_=next;running_=false;}catch(...){running_=false;faulted_=true;throw;}}
    std::uint64_t ticks()const{return ticks_;}
    double seconds()const{return static_cast<double>(ticks_)/hz_;}
    bool faulted()const{return faulted_;}
};
}
