#include "eleeveon/simulation/Simulation.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <cmath>
using namespace eleeveon::simulation;
void check(bool v,const char* reason){if(!v)throw std::runtime_error(reason);}
template<class F> void reject(F f){bool caught=false;try{f();}catch(const std::exception&){caught=true;}check(caught,"expected rejection");}
struct Scratch{std::filesystem::path p=std::filesystem::temp_directory_path()/("eleeveon-config-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Scratch(){if(!std::filesystem::create_directory(p))throw std::runtime_error("scratch unavailable");}~Scratch(){std::error_code ec;std::filesystem::remove_all(p,ec);}void put(const std::string& id,const std::string& data){std::ofstream f(p/(id+".cfg"));f<<data;if(!f)throw std::runtime_error("write failed");}};
int main(int argc,char** argv){try{
 check(argc==2,"profile root argument");auto p=loadProfile(argv[1],"clock-demo");auto z=loadProfile(argv[1],"zevotu");check(p.tickHz==60&&p.universe.empty()&&z.universe=="zevotu","profile inheritance");validateBackend(p);reject([&]{validateBackend(z);});reject([&]{loadProfile(argv[1],"base");});reject([&]{loadProfile(argv[1],"../base");});
 auto r=coreRegistry();reject([&]{r.resolve(z);});r.add({"worlds-legacy",{"clock"},false,true,{},{},{}});check(r.resolve(z)==std::vector<std::string>({"clock","worlds-legacy"}),"world dependency");
 Scratch t;using namespace eleeveon::config;Schema schema={{"a",{Type::Integer,true}},{"b",{Type::Boolean,true}},{"c",{Type::Real,true}},{"d",{Type::Text,true}},{"e",{Type::List,true}}};
 t.put("base","a=3\nb=true\nc=1.25\nd=hello world\ne=x,y\n");t.put("child","extends=base\na=5\ne=z\n");auto d=load(t.p,"child",schema);check(d.get<long long>("a")==5&&d.get<bool>("b")&&d.get<double>("c")==1.25&&d.get<std::string>("d")=="hello world"&&d.get<Strings>("e")==Strings{"z"},"typed values and override");
 for(auto bad:{"a=0\na=1","f=1","a=1.2","b=yes","c=nan","e=x,x","e=x,","extends=../base","a=999999999999999999999999","d=","c=1x"}){t.put("bad","extends=base\n"+std::string(bad)+"\n");reject([&]{load(t.p,"bad",schema);});}
 t.put("cycle-a","extends=cycle-b\n");t.put("cycle-b","extends=cycle-a\n");reject([&]{load(t.p,"cycle-a",schema);});t.put("missing","a=2\n");reject([&]{load(t.p,"missing",schema);});t.put("large",std::string(65537,'x'));reject([&]{load(t.p,"large",schema);});
 t.put("pbase","schema_version=1\nname=Example\nscope=standalone\nbackend=fixed-step\nmode=headless\ntick_hz=20\nmodules=clock\n");for(auto bad:{"tick_hz=0","tick_hz=1001","schema_version=2","scope=universe","scope=city","universe=earth","mode=invalid","modules=","modules=../a"}){t.put("bad","extends=pbase\n"+std::string(bad));reject([&]{loadProfile(t.p,"bad");});}
 std::vector<std::string> events;double elapsed=0;auto rr=coreRegistry();rr.add({"first",{"clock"},true,false,[&]{events.push_back("start1");},[&]{events.push_back("stop1");},[&](double dt){elapsed+=dt;}});rr.add({"second",{"first","clock"},true,false,[&]{events.push_back("start2");},[&]{events.push_back("stop2");},{}});
 p.modules={"second","first"};p.tickHz=20;check(rr.resolve(p)==Strings({"clock","first","second"}),"dependency order/dedup");{Session s(rr,p);reject([&]{s.step();});s.start();reject([&]{s.start();});for(int i=0;i<40;i++)s.step();check(s.ticks()==40&&s.seconds()==2&&std::abs(elapsed-2)<1e-10,"fixed clock");s.stop();s.stop();reject([&]{s.step();});}check(events==Strings({"start1","start2","stop2","stop1"}),"lifecycle");
 rr.add({"broken",{"first"},true,false,[]{throw std::runtime_error("start failed");},{},{}});p.modules={"broken"};events.clear();{Session s(rr,p);reject([&]{s.start();});}check(events==Strings({"start1","stop1"}),"rollback");
 rr.add({"a",{"b"},true,false,{},{},{}});rr.add({"b",{"a"},true,false,{},{},{}});p.modules={"a"};reject([&]{rr.resolve(p);});p.modules={"not-registered"};reject([&]{rr.resolve(p);});p.modules={"first"};p.mode=Mode::Graphical;reject([&]{rr.resolve(p);});reject([&]{rr.add({"clock",{},true,true,{},{},{}});});
 std::cout<<"PASS: typed inheritance, invalid input, profile contracts, module DAG, lifecycle, rollback and standalone clock\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
