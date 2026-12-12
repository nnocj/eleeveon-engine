#include "eleeveon/engine/NPCDialogue.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){NPCDialogue d;auto a=npcIdentity(100,100),b=npcIdentity(101,100);assert(d.respond(a,DialogueChoice::Introduce).find(a.name)!=std::string::npos);d.respond(a,DialogueChoice::Introduce);assert(d.relationship(a.id).encounters==2);for(int i=0;i<30;++i)d.respond(a,DialogueChoice::Friendly);assert(d.relationship(a.id).trust==100);for(int i=0;i<30;++i)d.respond(a,DialogueChoice::Rude);assert(d.relationship(a.id).trust==-100);assert(d.relationship(b.id).trust==0);assert(d.respond(b,DialogueChoice::AskWork).find(occupationName(b.occupation))!=std::string::npos);}
