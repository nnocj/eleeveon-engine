#include "eleeveon/engine/DestinationAscent.hpp"
#include <iostream>
using namespace eleeveon::engine::space;
int main(){Flight f;f.reset();f.stage=1;f.dry=3600;f.fuel=15000;DestinationOrbit o;o.establish(7,{1,0,0},0);DestinationAscent a;if(!a.begin(7,f,o))return 1;for(int i=0;i<200000&&a.active();++i)a.step(.05,o);std::cout<<a.status<<" "<<a.altitude()<<" "<<a.fuel<<"\n";return a.phase==DestinationAscent::Complete?0:2;}
