#pragma once
#include "Aerospace.hpp"
#include <vector>
namespace eleeveon::engine::space {
struct Navigation {
 std::vector<Vec> trail, predicted; double last=-1; bool impact=false;
 void sample(const Flight& f){if(!f.launched||f.time==last)return;if(last>=0&&f.time-last<1)return;last=f.time;if(trail.size()>=1024){for(size_t i=1;i<512;++i)trail[i]=trail[i*2];trail.resize(512);}trail.push_back(f.p);}
 void forecast(const Flight& f){predicted.clear();impact=false;if(!f.launched||f.failed||f.landed)return;Flight copy=f; double step=.02;for(int i=0;i<30000;++i){copy.step(step);if(i%100==0)predicted.push_back(copy.p);if(copy.failed||copy.landed){impact=copy.failed;break;}}}
};
}
