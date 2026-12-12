#include "labadi/World.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace labadi {
void World::interactWith(const std::string& id){
 if(auto *c=character(id)){
  if(c->homeArea!=state.area||distance(c->pos,state.position)>100){newMessage("Move closer to speak with "+c->name+".");return;}
  c->introduced=true;c->familiarity++;state.personality.curiosity=std::min(100,state.personality.curiosity+1);
  if(id=="naa") {state.flags.insert("heard_naa");state.progress.torman=std::max(state.progress.torman,1);c->memories.push_back("Discussed the old gourd gardens.");newMessage("Elder Naa: Torman was here long before the port. Find our old garden.");}
  else if(id=="kojo") {c->memories.push_back("Discussed a possible witness in New Site.");newMessage("Kojo: Someone says the former clerk now lives in New Site. I cannot confirm it.");}
  else if(id=="mensah") {
    c->memories.push_back("Player asked about old compensation records.");
    if(state.flags.count("heard_naa")&&state.evidence[1].discovered){discover("witness");state.progress.torman=std::max(state.progress.torman,3);c->trust+=2;newMessage("Mensah: Some ledger pages were removed. I kept copies; verify everything.");}
    else newMessage("Mensah: I will not discuss rumours. Bring a documented lead.");
  }
  else if(id=="yawo") {if(state.story==Story::Bruku){discover("bruku");state.progress.bruku=1;newMessage("Yawo: Alex's drone showed a route that did not match the ridge ahead.");}else newMessage("Yawo: The highlands are beautiful. Watch your footing.");}
  else if(id=="esi") {newMessage("Esi: Being wealthy doesn't mean everyone in my family shares the same beliefs.");}
  else if(id=="ama") {newMessage("Ama: These apartments are expensive, but many of us earn a living here.");}
  else if(id=="kwame") {newMessage("Kwame: Football starts at 4 PM. Press A nearby to make an appointment.");}
  else if(id=="akua") {newMessage("Akua: A workshop needs regular hands. Press W to work anywhere in this area.");}
  return;
 }
 if(id=="calabash"&&state.area==0){discover("gourds");state.progress.torman=std::max(state.progress.torman,1);}
 else if(id=="archive"&&state.area==0){if(!state.flags.count("heard_naa"))newMessage("The archive keeper wants you to speak with Elder Naa first.");else {discover("archive");state.progress.torman=std::max(state.progress.torman,2);}}
 else if(id=="dealer"&&state.area==0){newMessage("Dealership: used car 350 coins. Press B nearby to buy.");}
 else if(id=="football"&&state.area==3){newMessage("The community pitch is ready. Meet Kwame and plan a match.");}
 else if(id=="club"&&state.area==1){if(state.story==Story::Outlaw){discover("outlaw");state.progress.outlaw=1;newMessage("A well-paid transport offer seems suspicious. Your Outlaw story begins.");}else newMessage("The beach club hosts gatherings, food and nightlife.");}
 else if(id=="ridge"&&state.area==2){if(state.story==Story::Bruku){discover("bruku");state.progress.bruku=1;}else newMessage("A mountain trail stretches into the remote highlands.");}
 else if(id=="market"&&state.area==0){if(state.learning==Learning::Mathematics){state.mathScore++;newMessage("Market maths: two items at 12 coins each cost 24 coins. Practice +1.");}else newMessage("Traders sell crafts and goods. Some calabash traditions survive.");}
 else if(id=="mines"&&state.area==2){if(state.learning==Learning::Computing){state.computeScore++;newMessage("Computing: sensor data needs validation before controlling machinery. Practice +1.");}else newMessage("The mining industry provides jobs and raises environmental questions.");}
 else if(id=="station"&&state.area==2){if(state.learning==Learning::Languages){state.languageScore++;newMessage("French practice: bonjour = hello; merci = thank you. Practice +1.");}else newMessage("Transport connects Old Site and New Site every day.");}
 else if(id=="apartments"&&state.area==1)newMessage("Ocean apartments: luxurious residences overlooking the beach.");
 else if(id=="job"&&state.area==1)newMessage("The cafe offers casual shifts. Press W to earn 25 coins.");
 else if(id=="fieldjob"&&state.area==3)newMessage("Workshop shifts available. Press W to earn 25 coins.");
 else newMessage("Nothing special here yet. The world is still growing.");
}

std::vector<std::string> World::nearbyInteractions()const{
 std::vector<std::string> out;
 for(const auto &c:state.characters)if(c.homeArea==state.area&&distance(c.pos,state.position)<78)out.push_back(c.id);
 for(const auto &p:currentArea().places)if(distance(p.pos,state.position)<p.radius+38)out.push_back(p.id);
 return out;
}
}
