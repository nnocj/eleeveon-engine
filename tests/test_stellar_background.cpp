#include "StellarBackground.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){auto& s=backgroundStars();assert(&s==&backgroundStars());for(auto a:s){assert(a.x>=0&&a.x<1&&a.y>=0&&a.y<1);assert(a.brightness>=.15&&a.brightness<=1);assert(a.temperature>=3000&&a.temperature<=12000);}assert(skyBudget(0,100)==0);assert(skyBudget(640,480)<skyBudget(1920,1080));assert(skyBudget(99999,99999)==512);}
