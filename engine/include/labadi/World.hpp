#pragma once
#include "Types.hpp"
#include <string>
#include <vector>

namespace labadi {
struct Place {std::string id,name,subtitle; Vec2 pos; float radius=62; int kind=0;};
struct Area {std::string name,region; std::vector<Place> places;};
class World {
public:
 WorldState state;
 World();
 static const std::vector<Area>& areas();
 const Area& currentArea()const;
 void tick(float seconds);
 void move(Vec2 direction,float seconds);
 bool travel(int destination);
 bool work();
 bool purchaseCar();
 void interactWith(const std::string& id);
 std::vector<std::string> nearbyInteractions()const;
 Character* character(const std::string& id);
 const Character* character(const std::string& id)const;
 bool chooseJudgment(const std::string& id,Judgment j);
 void chooseStory(Story s);
 void chooseContent(Content c);
 void chooseLearning(Learning l);
 void makeAppointment(const std::string& id);
 void addNote(std::string text);
 void advanceMinutes(int n);
 void newMessage(const std::string& t);
 const std::string& message()const{return message_;}
 const std::vector<std::string>& recentEvents()const{return recentEvents_;}
 bool save(const std::string& path="labadi-v03.save")const;
 bool load(const std::string& path="labadi-v03.save");
private:
 std::string message_="Welcome to Labadi. Explore, talk, and make your own choices.";
 std::vector<std::string> recentEvents_;
 float clockAccumulator_=0;
 void updateCharacters();
 void resolveAppointments();
 void discover(const std::string& id);
 void journal(const std::string& kind,const std::string& title,const std::string& body);
};
}
