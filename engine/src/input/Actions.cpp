#include "eleeveon/input/Actions.hpp"
#include "eleeveon/config/Configuration.hpp"
#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>
#include <sstream>
#include <locale>
#include <tuple>
namespace eleeveon::input {
Actions::Actions(std::vector<Binding> bindings):bindings_(std::move(bindings)){std::set<std::tuple<std::string,std::string,std::string>> seen;for(auto& b:bindings_){if(!config::validId(b.device)||!config::validId(b.control)||!config::validId(b.action)||!std::isfinite(b.scale)||std::abs(b.scale)>1||b.scale==0||!seen.emplace(b.device,b.control,b.action).second)throw std::invalid_argument("invalid input binding");actions_.try_emplace(b.action);}}
void Actions::set(const std::string& device,const std::string& control,double value){if(!std::isfinite(value)||std::abs(value)>1)throw std::invalid_argument("input not normalized");for(auto& b:bindings_)if(b.device==device&&b.control==control){raw_[{device,control}]=value;return;}}
void Actions::clearDevice(const std::string& device){for(auto i=raw_.begin();i!=raw_.end();)if(i->first.first==device)i=raw_.erase(i);else ++i;}
void Actions::sample(){std::map<std::string,double> values;for(auto& b:bindings_){auto it=raw_.find({b.device,b.control});if(it!=raw_.end())values[b.action]+=it->second*b.scale;}for(auto& kv:actions_){auto& a=kv.second;double v=std::clamp(values[kv.first],-1.,1.);bool was=std::abs(a.value)>.1,now=std::abs(v)>.1;a={v,!was&&now,was&&!now};}}
Action Actions::get(const std::string& id)const{return actions_.at(id);}
Actions loadActions(const std::filesystem::path& dir,const std::string& id){auto d=config::load(dir,id,{{"bindings",{config::Type::List,true}}});std::vector<Binding> bindings;for(auto& s:d.get<config::Strings>("bindings")){std::istringstream in(s);in.imbue(std::locale::classic());Binding b;std::string scale;if(!std::getline(in,b.device,':')||!std::getline(in,b.control,':')||!std::getline(in,b.action,':')||!std::getline(in,scale)||scale.find(':')!=std::string::npos)throw std::runtime_error("invalid binding format");std::istringstream n(scale);n.imbue(std::locale::classic());if(!(n>>b.scale)||n.peek()!=std::char_traits<char>::eof())throw std::runtime_error("invalid binding scale");bindings.push_back(b);}return Actions(std::move(bindings));}
}
