#include "eleeveon/simulation/Simulation.hpp"
#include <algorithm>
#include <set>
#include <stdexcept>
namespace eleeveon::simulation {
namespace { [[noreturn]] void fail(const std::string& message){throw std::runtime_error(message);} }
Profile loadProfile(const std::filesystem::path& directory,const std::string& id){
    using config::Type;const config::Schema schema={{"schema_version",{Type::Integer,true}},{"name",{Type::Text,true}},{"scope",{Type::Text,true}},{"backend",{Type::Text,true}},{"mode",{Type::Text,true}},{"tick_hz",{Type::Integer,true}},{"universe",{Type::Text,false}},{"modules",{Type::List,true}}};
    auto d=config::load(directory,id,schema);if(d.get<long long>("schema_version")!=1)fail("unsupported profile schema version");
    auto scope=d.get<std::string>("scope"),mode=d.get<std::string>("mode"),backend=d.get<std::string>("backend");
    if(scope!="standalone"&&scope!="universe")fail("scope must be standalone or universe");
    if(mode!="headless"&&mode!="graphical")fail("mode must be headless or graphical");
    if(!config::validId(backend))fail("invalid backend ID");
    auto hz=d.get<long long>("tick_hz");if(hz<1||hz>1000)fail("tick_hz must be 1..1000");
    std::string universe=d.has("universe")?d.get<std::string>("universe"):"";
    if((scope=="universe"&&!config::validId(universe))||(scope=="standalone"&&!universe.empty()))fail("scope/universe mismatch");
    auto modules=d.get<config::Strings>("modules");if(modules.empty())fail("profile must request at least one module");
    for(const auto& m:modules)if(!config::validId(m))fail("invalid module ID: "+m);
    return {id,d.get<std::string>("name"),scope,backend,universe,mode=="headless"?Mode::Headless:Mode::Graphical,static_cast<unsigned>(hz),std::move(modules)};
}
void Registry::add(Module m){if(!config::validId(m.id)||(!m.headless&&!m.graphical))fail("invalid module registration");auto id=m.id;if(!modules_.emplace(id,std::move(m)).second)fail("duplicate module: "+id);}
const Module& Registry::at(const std::string& id) const{auto it=modules_.find(id);if(it==modules_.end())fail("unknown module: "+id);return it->second;}
std::vector<std::string> Registry::resolve(const Profile& p) const{
    std::vector<std::string> order;std::set<std::string> visiting,done;
    std::function<void(const std::string&)> visit=[&](const std::string& id){if(done.count(id))return;if(!visiting.insert(id).second)fail("module dependency cycle: "+id);auto& m=at(id);
        if((p.mode==Mode::Headless&&!m.headless)||(p.mode==Mode::Graphical&&!m.graphical))fail("module incompatible with mode: "+id);
        for(const auto& dep:m.dependencies)visit(dep);
        visiting.erase(id);done.insert(id);order.push_back(id);};
    for(const auto& id:p.modules)visit(id);
    return order;
}
Session::Session(const Registry& registry,const Profile& p):tickHz_(p.tickHz){if(tickHz_<1||tickHz_>1000)fail("invalid tick rate");for(const auto& id:registry.resolve(p))active_.push_back(registry.at(id));}
Session::~Session(){stop();}
void Session::start(){if(started_)fail("session already started");std::size_t count=0;try{for(auto& m:active_){if(m.start)m.start();++count;}}catch(...){while(count){auto& m=active_[--count];try{if(m.stop)m.stop();}catch(...){}}throw;}ticks_=0;started_=true;}
void Session::step(){if(!started_)fail("session not started");for(auto& m:active_)if(m.step)m.step(1.0/tickHz_);++ticks_;}
void Session::stop() noexcept{if(!started_)return;for(auto i=active_.rbegin();i!=active_.rend();++i){try{if(i->stop)i->stop();}catch(...){}}started_=false;}
Registry coreRegistry(){Registry r;r.add({"clock",{},true,true,{},{},{}});return r;}
void validateBackend(const Profile& p){if(p.backend!="fixed-step"||p.mode!=Mode::Headless||p.scope!="standalone")fail("engine runner supports standalone fixed-step headless profiles only");}
}
