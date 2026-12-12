#include "eleeveon/engine/TransferVisualScale.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){for(int i=0;i<8;++i){if(i==2)continue;assert(transferApparentRadius(i,0)<transferApparentRadius(i,.9));assert(transferApparentRadius(i,.9)<transferApparentRadius(i,1));assert(transferApparentRadius(i,1)<.4);}assert(transferApparentRadius(-1,1)==0);}
