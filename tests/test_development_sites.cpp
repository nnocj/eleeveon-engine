#include "eleeveon/engine/DevelopmentSites.hpp"
#include <cassert>
#include <iostream>
using namespace eleeveon::engine;
int main(){Terrain t(worldCoasts());for(auto s:developmentSites){auto cells=surveyDevelopment(t,s);unsigned good=0;for(auto c:cells){assert(std::isfinite(c.grade));if(c.suitable){++good;assert(c.shoreDistanceMetres>=50);assert(c.grade<=.08f);}}std::cout<<s.id<<": "<<good<<"/"<<cells.size()<<" suitable cells\n";assert(good>50);assert(surveyDevelopment(t,s,0).empty());}}
