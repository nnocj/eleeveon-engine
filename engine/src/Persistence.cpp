#include "labadi/World.hpp"
#include "eleeveon/engine/SaveVersion.hpp"
#include <fstream>
#include <iomanip>
#include <cmath>
#include <limits>

namespace labadi {
namespace {
void putString(std::ostream& o,const std::string& s){o<<std::quoted(s)<<' ';}
bool getString(std::istream& i,std::string& s){return bool(i>>std::quoted(s)) && s.size()<=4096;}
template<typename T> bool count(std::istream &i,T& n,int max){if(!(i>>n))return false;return n>=0&&n<=max;}
void writeState(std::ostream& o,const WorldState& s){
 o<<"LABADI_V03 2\n"<<int(s.story)<<' '<<int(s.content)<<' '<<int(s.learning)<<' '<<s.area<<' '<<s.day<<' '<<s.minute<<' '<<s.position.x<<' '<<s.position.y<<' '<<s.money<<' '<<s.ownsCar<<' '<<s.workCount<<' '<<s.mathScore<<' '<<s.computeScore<<' '<<s.languageScore<<'\n';
 const auto&p=s.personality;o<<p.curiosity<<' '<<p.empathy<<' '<<p.boldness<<' '<<p.reliability<<'\n';
 o<<s.progress.torman<<' '<<s.progress.bruku<<' '<<s.progress.outlaw<<'\n';
 o<<s.characters.size()<<'\n';
 for(const auto&c:s.characters){putString(o,c.id);putString(o,c.name);putString(o,c.role);o<<c.homeArea<<' '<<c.home.x<<' '<<c.home.y<<' '<<c.pos.x<<' '<<c.pos.y<<' '<<c.seed<<' '<<c.workStart<<' '<<c.workEnd<<' '<<c.familiarity<<' '<<c.trust<<' '<<c.introduced<<' '<<c.knowledge.size()<<' ';for(auto &k:c.knowledge)putString(o,k);o<<c.memories.size()<<' ';for(auto &m:c.memories)putString(o,m);o<<'\n';}
 o<<s.notebook.size()<<'\n';for(auto &e:s.notebook){putString(o,e.kind);putString(o,e.title);putString(o,e.body);o<<e.minute<<'\n';}
 o<<s.appointments.size()<<'\n';for(auto &a:s.appointments){putString(o,a.id);putString(o,a.title);putString(o,a.personId);o<<a.dueMinute<<' '<<a.resolved<<' '<<a.attended<<'\n';}
 o<<s.evidence.size()<<'\n';for(auto &e:s.evidence){putString(o,e.id);putString(o,e.title);putString(o,e.description);o<<e.discovered<<'\n';}
 o<<s.judgments.size()<<'\n';for(auto &j:s.judgments){putString(o,j.first);o<<int(j.second)<<'\n';}
 o<<s.flags.size()<<'\n';for(auto &f:s.flags){putString(o,f);o<<'\n';}
}
bool readState(std::istream& i,WorldState& s){
 int version=0,a,b,c; if(!eleeveon::engine::readSaveVersion(i,version))return false;
 if(!(i>>a>>b>>c>>s.area>>s.day>>s.minute>>s.position.x>>s.position.y>>s.money>>s.ownsCar>>s.workCount>>s.mathScore>>s.computeScore>>s.languageScore))return false;
 if(a<0||a>3||b<0||b>2||c<0||c>3||s.area<0||s.area>=int(World::areas().size())||s.day<1||s.day>100000||s.minute<0||s.minute>=1440||s.money<0||s.money>100000000||!std::isfinite(s.position.x)||!std::isfinite(s.position.y)||s.position.x<0||s.position.x>1024||s.position.y<0||s.position.y>576)return false;
 s.story=Story(a);s.content=Content(b);s.learning=Learning(c);
 auto&p=s.personality;if(!(i>>p.curiosity>>p.empathy>>p.boldness>>p.reliability))return false;
 if(!(i>>s.progress.torman>>s.progress.bruku>>s.progress.outlaw))return false;
 int n=0;if(!count(i,n,200))return false;
 for(int k=0;k<n;k++){Character c;int kn=0,mn=0;if(!getString(i,c.id)||!getString(i,c.name)||!getString(i,c.role))return false;
 if(!(i>>c.homeArea>>c.home.x>>c.home.y>>c.pos.x>>c.pos.y>>c.seed>>c.workStart>>c.workEnd>>c.familiarity>>c.trust>>c.introduced))return false;
 if(c.homeArea<0||c.homeArea>=int(World::areas().size())||!count(i,kn,50))return false;
 for(int j=0;j<kn;j++){std::string v;if(!getString(i,v))return false;c.knowledge.insert(v);}
 if(!count(i,mn,200))return false;for(int j=0;j<mn;j++){std::string v;if(!getString(i,v))return false;c.memories.push_back(v);}s.characters.push_back(c);}
 if(!count(i,n,200))return false;for(int k=0;k<n;k++){Entry e;if(!getString(i,e.kind)||!getString(i,e.title)||!getString(i,e.body)||!(i>>e.minute))return false;s.notebook.push_back(e);}
 if(!count(i,n,100))return false;for(int k=0;k<n;k++){Appointment a;if(!getString(i,a.id)||!getString(i,a.title)||!getString(i,a.personId)||!(i>>a.dueMinute>>a.resolved>>a.attended))return false;s.appointments.push_back(a);}
 if(!count(i,n,200))return false;for(int k=0;k<n;k++){Evidence e;if(!getString(i,e.id)||!getString(i,e.title)||!getString(i,e.description)||!(i>>e.discovered))return false;s.evidence.push_back(e);}
 if(!count(i,n,200))return false;for(int k=0;k<n;k++){std::string key;int v;if(!getString(i,key)||!(i>>v)||v<0||v>3)return false;s.judgments[key]=Judgment(v);}
 if(!count(i,n,200))return false;for(int k=0;k<n;k++){std::string f;if(!getString(i,f))return false;s.flags.insert(f);}
 for(int v:{p.curiosity,p.empathy,p.boldness,p.reliability})if(v<0||v>100)return false;
 return true;
}
}
bool World::save(const std::string& path)const{
 // Use a temporary file; do not overwrite an existing good save until writing succeeds.
 std::ofstream out(path+".tmp",std::ios::trunc);if(!out)return false;
 writeState(out,state);out.flush();if(!out.good())return false;out.close();
 if(out.fail())return false;
 return eleeveon::engine::publishSave(path);
}
bool World::load(const std::string& path){
 std::ifstream in(path);if(!in)return false;
 WorldState candidate;if(!readState(in,candidate))return false;
 state=std::move(candidate);updateCharacters();newMessage("Zevotu world loaded.");return true;
}
}
