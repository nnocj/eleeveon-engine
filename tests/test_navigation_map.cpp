#include "eleeveon/engine/NavigationMap.hpp"
#include <cassert>
#include <cmath>
using eleeveon::engine::NavigationMap;
int main(){NavigationMap m; m.step(90,0,.016f);assert(std::abs(m.arrow())<.01f);m.headingUp=false;for(int i=0;i<120;i++)m.step(90,0,.016f);assert(std::abs(m.arrow()-90)<.01f);for(int i=0;i<120;i++)m.step(90,50,.016f);assert(m.coverage>2.49f);m.automatic=false;m.zoom(2);for(int i=0;i<120;i++)m.step(90,50,.016f);assert(m.coverage<.70f);m.zoom(100);assert(std::abs(m.manual-.08f)<.0001f);NavigationMap n;n.step(179,0,.016f);n.step(-179,0,.016f);assert(std::abs(n.heading)>170);}
