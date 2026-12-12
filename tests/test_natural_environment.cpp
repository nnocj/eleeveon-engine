#include "eleeveon/engine/NaturalEnvironment.hpp"
#include <cassert>
using namespace eleeveon::engine;
int main(){assert(habitat(30,.2f,0)==Habitat::Beach);assert(habitat(180,1,0)==Habitat::Wetland);assert(habitat(500,40,0)==Habitat::Rocky);assert(farmEligible(500,3,.02f));assert(!farmEligible(20,3,.02f));FarmPlot f{1,{100,200},Crop::Maize};auto rows=cropRows(f);assert(rows.size()==36);for(auto p:rows){assert(std::abs(p.x-100)<60);assert(std::abs(p.z-200)<60);}assert(coastDistance({5,5},{{{0,0},{10,0},{10,10},{0,10}}})==5);}
