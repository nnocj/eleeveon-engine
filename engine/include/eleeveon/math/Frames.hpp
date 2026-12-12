#pragma once
#include "eleeveon/math/Math.hpp"
#include "eleeveon/config/Configuration.hpp"
#include <map>
#include <string>
namespace eleeveon::math {
// Static Cartesian frame tree. Separate from entity containment and config inheritance.
class Frames {
    struct Node {std::string parent;Transform local;};
    std::map<std::string,Node> nodes_;
    std::pair<std::string,Transform> root(const std::string& id) const {
        Transform t;auto current=id;
        for(;;){const auto& n=nodes_.at(current);if(n.parent.empty())return {current,t};t=n.local*t;current=n.parent;}
    }
public:
    void addRoot(const std::string& id){if(!config::validId(id)||!nodes_.emplace(id,Node{}).second)throw std::invalid_argument("invalid or duplicate frame ID");}
    void add(const std::string& id,const std::string& parent,Transform local){if(!config::validId(id)||!nodes_.count(parent)||!local.translation.finite())throw std::invalid_argument("invalid frame");local.rotation=local.rotation.normalized();if(!nodes_.emplace(id,Node{parent,local}).second)throw std::invalid_argument("duplicate frame");}
    Transform between(const std::string& from,const std::string& to) const {auto a=root(from),b=root(to);if(a.first!=b.first)throw std::invalid_argument("unconnected frame roots");return b.second.inverse()*a.second;}
};
}
