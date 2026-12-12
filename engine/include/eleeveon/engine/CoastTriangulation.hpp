#pragma once
#include "Terrain.hpp"
#include <array>
#include <numeric>
namespace eleeveon::engine {
using CoastTriangle=std::array<size_t,3>;
inline double coastCross(Point2 a,Point2 b,Point2 c){return (double(b.x)-a.x)*(double(c.z)-a.z)-(double(b.z)-a.z)*(double(c.x)-a.x);}
// Ear clipping for simple polygons of either winding. Invalid or degenerate input fails closed.
inline std::vector<CoastTriangle> triangulateCoast(const Coast& p){
 if(p.size()<3)return {};
 double area=0;for(size_t i=0;i<p.size();++i){auto a=p[i],b=p[(i+1)%p.size()];if(!std::isfinite(a.x)||!std::isfinite(a.z)||(a.x==b.x&&a.z==b.z))return {};area+=double(a.x)*b.z-double(a.z)*b.x;}
 if(std::abs(area)<1e-8)return {};
 auto intersects=[&](Point2 a,Point2 b,Point2 c,Point2 d){auto on=[](Point2 a,Point2 b,Point2 q){return std::abs(coastCross(a,b,q))<1e-8&&q.x>=std::min(a.x,b.x)&&q.x<=std::max(a.x,b.x)&&q.z>=std::min(a.z,b.z)&&q.z<=std::max(a.z,b.z);};double x=coastCross(a,b,c),y=coastCross(a,b,d),z=coastCross(c,d,a),w=coastCross(c,d,b);return ((x>0)!=(y>0)&&(z>0)!=(w>0))||on(a,b,c)||on(a,b,d)||on(c,d,a)||on(c,d,b);};
 for(size_t i=0;i<p.size();++i)for(size_t j=i+1;j<p.size();++j){if(j==i+1||(i==0&&j+1==p.size()))continue;if(intersects(p[i],p[(i+1)%p.size()],p[j],p[(j+1)%p.size()]))return {};}
 double sign=area>0?1:-1;std::vector<size_t> ids(p.size());std::iota(ids.begin(),ids.end(),0);std::vector<CoastTriangle> out;
 while(ids.size()>3){bool found=false;for(size_t i=0;i<ids.size();++i){size_t a=ids[(i+ids.size()-1)%ids.size()],b=ids[i],c=ids[(i+1)%ids.size()];if(sign*coastCross(p[a],p[b],p[c])<=1e-8)continue;bool blocked=false;for(auto q:ids){if(q==a||q==b||q==c)continue;if(sign*coastCross(p[a],p[b],p[q])>=-1e-8&&sign*coastCross(p[b],p[c],p[q])>=-1e-8&&sign*coastCross(p[c],p[a],p[q])>=-1e-8){blocked=true;break;}}if(blocked)continue;out.push_back({a,b,c});ids.erase(ids.begin()+i);found=true;break;}if(!found)return {};}
 if(sign*coastCross(p[ids[0]],p[ids[1]],p[ids[2]])<=1e-8)return {};out.push_back({ids[0],ids[1],ids[2]});return out;
}
}
