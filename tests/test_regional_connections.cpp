#include "eleeveon/engine/RegionalConnections.hpp"
#include <cassert>
#include <fstream>
#include <sstream>
#include <iostream>
using namespace eleeveon::engine;
int main(){Terrain t(worldCoasts());std::ifstream f("assets/world/atlas/roads.csv");assert(f);std::string line;std::getline(f,line);std::vector<Point2> nodes;while(std::getline(f,line)){std::stringstream ss(line);std::string field,kind,level;for(int i=0;i<5;++i){std::getline(ss,field,',');if(i==1)kind=field;if(i==4)level=field;}if(level!="0"||kind=="rail_tunnel")continue;while(std::getline(ss,field,'|')){auto p=field.find(':');if(p!=std::string::npos)nodes.push_back({std::stof(field.substr(0,p)),std::stof(field.substr(p+1))});}}std::vector<std::vector<RegionalStreet>> districts;for(auto s:developmentSites)districts.push_back(regionalStreets(t,s));auto r=regionalConnections(t,nodes,districts);for(auto c:r)std::cout<<c.id<<" "<<c.a.x<<":"<<c.a.z<<" -> "<<c.b.x<<":"<<c.b.z<<" bridge="<<c.bridge<<"\n";assert(r.size()==4);}
