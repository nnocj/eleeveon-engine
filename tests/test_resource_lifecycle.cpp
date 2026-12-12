#include "eleeveon/engine/ResourceLifecycle.hpp"
#include <cassert>
int main(){eleeveon::engine::Residency r;r.touch("a");r.touch("b");r.advance();r.touch("b");r.advance();auto x=r.expired(2);assert(x.size()==1&&x[0]=="a");r.erase("a");assert(r.count()==1);r.advance();assert(r.expired(2).size()==1);r.clear();assert(r.count()==0);r.touch("old");r.advance();r.touch("middle");r.advance();r.touch("new");r.advance();auto ev=r.excess(1);assert(ev.size()==2&&ev[0]=="old"&&ev[1]=="middle");assert(r.excess(3).empty());r.erase("old");r.erase("middle");assert(r.excess(0).empty());}
