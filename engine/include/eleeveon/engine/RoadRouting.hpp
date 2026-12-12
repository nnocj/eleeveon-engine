#pragma once
#include <vector>
#include <cmath>
#include <limits>
#include <algorithm>
namespace eleeveon::engine {
struct RoutePoint {float x,y;};
struct RouteRoad {int level,forward,backward; std::vector<RoutePoint> path;};
inline float routeDistance(RoutePoint a,RoutePoint b){return std::hypot(a.x-b.x,a.y-b.y);}
// Atlas junctions are explicit shared vertices; different levels join only at road mouths.
inline std::vector<RoutePoint> roadRoute(const std::vector<RouteRoad>& roads,RoutePoint start,RoutePoint finish){
 struct Node {RoutePoint p;int level;bool mouth;}; struct Edge {size_t a,b;float cost;};
 std::vector<Node> nodes;std::vector<Edge> edges;
 for(const auto& r:roads){size_t prev=0;for(size_t i=0;i<r.path.size();++i){bool mouth=i==0||i+1==r.path.size();size_t n=nodes.size();for(size_t j=0;j<nodes.size();++j)if(routeDistance(nodes[j].p,r.path[i])<.05f&&(nodes[j].level==r.level||(mouth&&nodes[j].mouth)||(mouth&&nodes[j].level==0)||(nodes[j].mouth&&r.level==0))){n=j;break;}if(n==nodes.size())nodes.push_back({r.path[i],r.level,mouth});if(i){float d=routeDistance(nodes[prev].p,nodes[n].p);if(r.forward)edges.push_back({prev,n,d});if(r.backward)edges.push_back({n,prev,d});}prev=n;}}
 if(nodes.empty())return {};
 auto nearest=[&](RoutePoint p){size_t n=0;for(size_t i=1;i<nodes.size();++i)if(routeDistance(p,nodes[i].p)<routeDistance(p,nodes[n].p))n=i;return n;};
 size_t a=nearest(start),b=nearest(finish),N=nodes.size();std::vector<float> dist(N,std::numeric_limits<float>::infinity());std::vector<size_t> parent(N,N);std::vector<bool> done(N,false);dist[a]=0;
 for(size_t k=0;k<N;++k){size_t u=N;for(size_t i=0;i<N;++i)if(!done[i]&&(u==N||dist[i]<dist[u]))u=i;if(u==N||!std::isfinite(dist[u]))break;if(u==b)break;done[u]=true;for(auto e:edges)if(e.a==u&&dist[u]+e.cost<dist[e.b]){dist[e.b]=dist[u]+e.cost;parent[e.b]=u;}}
 if(!std::isfinite(dist[b]))return {};std::vector<RoutePoint> out;for(size_t u=b;;u=parent[u]){out.push_back(nodes[u].p);if(u==a)break;}std::reverse(out.begin(),out.end());return out;
}
}
