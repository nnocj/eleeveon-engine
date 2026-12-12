#include "eleeveon/graphics/Draw.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace eleeveon::graphics;
void check(bool b){if(!b)throw std::runtime_error("draw test failed");}
int main(){auto s=screenProjection(100,50);check(s[0]==.02&&s[5]==-.04&&s[12]==-1&&s[13]==1);auto v=lookAt({0,0,5},{0,0,0},{0,1,0});check(v[14]==-5);auto p=perspective(eleeveon::math::pi/2,1,1,100);check(std::abs(p[0]-1)<1e-12&&p[11]==-1);check(multiply(identity(),p)==p);DrawList l;l.rectangle(0,0,10,10,{255,0,0,255},s);l.rectangle(10,0,10,10,{0,255,0,255},s);check(l.batches().size()==1&&l.batches()[0].vertices.size()==12&&!l.batches()[0].depth);l.box({0,0,0},{1,1,1},{255,255,255,255},p);check(l.batches().size()==2&&l.batches()[1].vertices.size()==36&&l.batches()[1].depth);l.line({0,0,0},{1,0,0},{},p);check(l.batches().size()==3);l.clear();check(l.batches().empty()&&l.retainedVertexBytes()>0&&l.retainedVertexBytes()<=8*1024*1024);l.rectangle(0,0,10,10,{255,0,0,255},s);check(l.batches().size()==1&&l.batches()[0].vertices.size()==6&&l.batches()[0].vertices[0].r==1);l.clear();check(l.batches().empty());bool invalid=false;try{perspective(0,1,1,2);}catch(...){invalid=true;}check(invalid);invalid=false;try{l.rectangle(0,0,-1,1,{},s);}catch(...){invalid=true;}check(invalid);std::cout<<"native draw tests passed\n";}
