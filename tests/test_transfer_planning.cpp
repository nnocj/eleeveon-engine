#include "TransferPlanning.hpp"
#include <cassert>
using namespace eleeveon::engine::space;
int main(){Flight f; f.reset(); f.orbit=true; Transfer t; for(int i=0;i<bodyCount;++i){if(i==2)continue;t={};assert(t.begin(i,f));auto p=planTransfer(t,f,0);assert(p.valid&&p.wait>=0&&p.fuelRequired>=0);assert(std::abs(p.departure+p.arrival-t.deltaV)<1e-6);if(i!=7){double n1=std::sqrt(t.mu/std::pow(t.startRadius,3)),n2=std::sqrt(t.mu/std::pow(t.endRadius,3));assert(std::abs(std::remainder(initialLongitude[i]-initialLongitude[2]+(n2-n1)*p.wait+n2*t.duration-pi,2*pi))<1e-8);} }f.fuel=0;assert(!planTransfer(t,f,0).affordable);assert(!planTransfer(Transfer{},f,0).valid);}
