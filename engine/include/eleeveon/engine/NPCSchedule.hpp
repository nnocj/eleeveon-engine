#pragma once
#include <algorithm>
#include <string>
namespace eleeveon::engine {
enum class Occupation { Student, Teacher, Trader, Driver, Engineer, Resident, Police, Farmer };
enum class Activity { Rest, Commute, Work, Lunch, Return, Leisure };
struct NPCIdentity { unsigned id; std::string name; Occupation occupation; int offset; float home, workplace; };
inline NPCIdentity npcIdentity(unsigned id,float length){static const char* names[]={"Kwame","Ama","Kofi","Abena","Yaw","Akosua","Kojo","Efua"}; return {id,std::string(names[id%8])+" "+std::to_string(id),static_cast<Occupation>((id/8+id)%8),int(id%61)-30,length*(.15f+.05f*(id%4)),length*(.65f+.05f*(id%4))};}
inline Activity npcActivity(const NPCIdentity& n,int minute){int m=((minute-n.offset)%1440+1440)%1440; if(m<360||m>=1320)return Activity::Rest;if(m<480)return Activity::Commute;if(m<720)return Activity::Work;if(m<780)return Activity::Lunch;if(m<1020)return Activity::Work;if(m<1140)return Activity::Return;return Activity::Leisure;}
inline float npcDestination(const NPCIdentity& n,Activity a){switch(a){case Activity::Rest:case Activity::Return:return n.home;case Activity::Lunch:case Activity::Leisure:return (n.home+n.workplace)*.5f;default:return n.workplace;}}
}
