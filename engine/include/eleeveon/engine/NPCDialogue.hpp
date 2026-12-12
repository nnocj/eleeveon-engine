#pragma once
#include "NPCSchedule.hpp"
#include <unordered_map>
namespace eleeveon::engine {
struct NPCRelationship { int trust=0; unsigned encounters=0; };
enum class DialogueChoice { Introduce, AskWork, Friendly, Rude };
inline const char* occupationName(Occupation o){switch(o){case Occupation::Student:return "student";case Occupation::Teacher:return "teacher";case Occupation::Trader:return "trader";case Occupation::Driver:return "driver";case Occupation::Engineer:return "engineer";case Occupation::Resident:return "resident";case Occupation::Police:return "police officer";case Occupation::Farmer:return "farmer";}return "resident";}
class NPCDialogue {
 std::unordered_map<unsigned,NPCRelationship> records_;
public:
 void restore(unsigned id,NPCRelationship r){records_[id]=r;}
 void clear(){records_.clear();}
 NPCRelationship relationship(unsigned id) const {auto i=records_.find(id);return i==records_.end()?NPCRelationship{}:i->second;}
 std::string respond(const NPCIdentity& n,DialogueChoice c){auto& r=records_[n.id];switch(c){case DialogueChoice::Introduce:++r.encounters;return r.encounters==1?"Hello. I am "+n.name+".":"We have met before. Good to see you again.";case DialogueChoice::AskWork:return std::string("I am a ")+occupationName(n.occupation)+".";case DialogueChoice::Friendly:r.trust=std::min(100,r.trust+5);return "Thank you for being kind.";case DialogueChoice::Rude:r.trust=std::max(-100,r.trust-10);return "I would rather you spoke respectfully.";}return {};}
};
}
