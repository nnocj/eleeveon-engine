#include "Interplanetary.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){assert(celestial[2].gravity()>9.39&&celestial[2].gravity()<9.41);assert(celestial[4].radius>10*celestial[2].radius);assert(!celestial[4].solid);Flight f;f.reset();f.orbit=true;Transfer t;assert(t.begin(3,f));assert(t.duration/86400>295&&t.duration/86400<300);t={};assert(t.begin(7,f));assert(t.duration/86400>4&&t.duration/86400<6);}
