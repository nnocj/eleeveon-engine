#pragma once
#include <filesystem>
#include <map>
#include <string>
#include <vector>
namespace eleeveon::input {
// Abstract control IDs, not OS keycodes. Each host adapter supplies normalized values [-1,1].
struct Binding {std::string device,control,action;double scale=1;};
struct Action {double value=0;bool pressed=false,released=false;};
class Actions {
    std::vector<Binding> bindings_;
    std::map<std::pair<std::string,std::string>,double> raw_;
    std::map<std::string,Action> actions_;
public:
    explicit Actions(std::vector<Binding> bindings);
    void set(const std::string& device,const std::string& control,double value);
    void clearDevice(const std::string& device);
    void clear()noexcept{raw_.clear();}
    void sample(); // once per host input frame; edge flags valid until next sample
    Action get(const std::string& action)const;
};
Actions loadActions(const std::filesystem::path& directory,const std::string& id);
}
