#pragma once
#include "NPCDialogue.hpp"
#include <cmath>
#include <fstream>
#include <filesystem>
#include <limits>
namespace eleeveon::engine {
struct PopulationRecord { float distance=0; NPCRelationship relationship{}; };
using PopulationRecords=std::unordered_map<unsigned,PopulationRecord>;
inline float populationAdvance(float position,float target,float dt){float step=1.4f*std::clamp(dt,0.f,2.f);return position+std::clamp(target-position,-step,step);}
inline bool readPopulation(const std::string& path,PopulationRecords& out){std::ifstream f(path);std::string tag;size_t count=0;if(!(f>>tag>>count)||tag!="LABADI_POPULATION_1"||count>100000)return false;PopulationRecords next;for(size_t i=0;i<count;++i){unsigned id;PopulationRecord r;if(!(f>>id>>r.distance>>r.relationship.trust>>r.relationship.encounters)||!std::isfinite(r.distance)||r.distance<0||r.relationship.trust<-100||r.relationship.trust>100||!next.emplace(id,r).second)return false;}f>>std::ws;if(!f.eof())return false;out=std::move(next);return true;}
inline bool writePopulation(const std::string& path,const PopulationRecords& records){auto tmp=path+".tmp";std::ofstream f(tmp);f.precision(std::numeric_limits<float>::max_digits10);f<<"LABADI_POPULATION_1 "<<records.size()<<'\n';for(const auto& e:records)f<<e.first<<' '<<e.second.distance<<' '<<e.second.relationship.trust<<' '<<e.second.relationship.encounters<<'\n';f.close();if(!f)return false;std::error_code ec;std::filesystem::rename(tmp,path,ec);return !ec;}
}
