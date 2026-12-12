#include "labadi/World.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace labadi;
int main(){
 World w;
 assert(w.state.characters.size()==8);
 assert(w.state.story==Story::Cruise);
 assert(w.state.money==60);
 assert(!w.travel(-1));
 assert(w.travel(2));assert(w.state.money==52);
 w.chooseStory(Story::Bruku);w.state.position={750,160};w.interactWith("ridge");assert(w.state.evidence[3].discovered);
 w.chooseLearning(Learning::Languages);w.state.position={330,440};w.interactWith("station");assert(w.state.languageScore==1);
 w.state.area=0;w.state.position={340,320};w.interactWith("naa");assert(w.state.progress.torman>=1);
 w.state.position={630,215};w.interactWith("archive");assert(w.state.evidence[1].discovered);
 w.state.area=2;w.state.position={460,310};w.interactWith("mensah");assert(w.state.evidence[2].discovered);
 assert(w.chooseJudgment("kojo",Judgment::Suspect));assert(!w.chooseJudgment("nobody",Judgment::Trusted));
 w.state.area=3;w.state.position={530,335};w.makeAppointment("kwame");assert(w.state.appointments.size()==1);
 w.advanceMinutes(24*60);assert(w.state.appointments[0].resolved);
 int before=w.state.money;w.work();assert(w.state.money==before+25);
 auto saved=w.save("labadi-test.save");assert(saved);
 World loaded;assert(loaded.load("labadi-test.save"));
 assert(loaded.state.evidence[2].discovered);assert(loaded.state.judgments.at("kojo")==Judgment::Suspect);
 assert(loaded.state.appointments.size()==1);
 assert(loaded.state.story==Story::Bruku);
 std::remove("labadi-test.save");
 {std::FILE*f=std::fopen("labadi-test.save","w");std::fputs("broken",f);std::fclose(f);}
 int money=loaded.state.money;assert(!loaded.load("labadi-test.save"));assert(loaded.state.money==money);
 std::remove("labadi-test.save");
 std::cout<<"PASS: world, travel, learning, mission clues, judgments, calendar, economy, save/load, corruption rejection\n";
}
