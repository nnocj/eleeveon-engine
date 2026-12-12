#include "labadi/World.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace labadi {
void World::resolveAppointments(){
 int now=(state.day-1)*1440+state.minute;
 for(auto &a:state.appointments){
  if(a.resolved||now<a.dueMinute)continue;
  a.resolved=true;
  a.attended=(state.area==3 && distance(state.position,{530,335})<160 && now-a.dueMinute<=60);
  auto *c=character(a.personId);
  if(c){c->trust+=a.attended?3:-2;c->memories.push_back(a.attended?"Player attended our football promise.":"Player missed our football promise.");}
  state.personality.reliability=std::clamp(state.personality.reliability+(a.attended?2:-2),0,100);
  journal("Calendar",a.title,a.attended?"You attended the appointment.":"You missed the appointment.");
  newMessage(a.attended?"You kept your football commitment!":"Your football commitment passed without you.");
 }
}

void World::makeAppointment(const std::string& id){
 if(id!="kwame"){newMessage("This NPC has no available appointment yet.");return;}
 auto* kwame=character("kwame");
 if(state.area!=3 || !kwame || distance(state.position,kwame->pos)>120){newMessage("Meet Kwame at Community Park to schedule football.");return;}
 int now=(state.day-1)*1440+state.minute;
 int due=(state.day-1)*1440+16*60;
 if(due<=now)due+=1440;
 for(const auto &a:state.appointments)if(a.id=="football"&&!a.resolved){newMessage("You already promised to attend the next match.");return;}
 state.appointments.push_back({"football","Community football - 4 PM","kwame",due,false,false});
 journal("Calendar","Football promise","Meet Kwame at Community Park, football pitch, 4:00 PM.");
 newMessage("Appointment added. Attend Community Park at 4 PM (game time).");
}

void World::journal(const std::string& kind,const std::string& title,const std::string& body){
 state.notebook.push_back({kind,title,body,(state.day-1)*1440+state.minute});
 if(state.notebook.size()>200)state.notebook.erase(state.notebook.begin());
}

void World::addNote(std::string text){if(text.empty())return;if(text.size()>180)text.resize(180);journal("Personal","Your note",text);newMessage("Personal note recorded.");}
}
