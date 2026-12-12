#include "eleeveon/engine/Controls.hpp"
#include <cassert>
int main(){using namespace eleeveon::engine;assert(controlPage(0,-1)==controlPageCount-1);assert(controlPage(controlPageCount-1,1)==0);for(auto p:controlPages)for(auto s:p)assert(*s);}
