#include "eleeveon/engine/LandmarkSites.hpp"
#include <cassert>
#include <set>
#include <string>
using namespace eleeveon::engine;
int main(){std::set<std::string> names;for(auto s:landmarkSites){assert(names.insert(s.name).second);assert(s.p.x>0&&s.p.x<40000&&s.p.z>0&&s.p.z<40000);}assert(lighthouseBeam(10)==0);assert(lighthouseBeam(5)==180);}
