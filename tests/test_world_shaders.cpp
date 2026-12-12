#include "eleeveon/engine/WorldShaders.hpp"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <array>
using namespace eleeveon::engine::world_shaders;
int main(int argc,char** argv){
 struct Entry{const char* name;const char* code;Stage stage;};
 const Entry entries[]={{"shadow.vert",shadowVertex,Stage::Vertex},{"shadow.frag",shadowFragment,Stage::Fragment},{"depth.frag",depthFragment,Stage::Fragment},{"surface.vert",surfaceVertex,Stage::Vertex},{"surface.frag",surfaceFragment,Stage::Fragment},{"water.vert",waterVertex,Stage::Vertex},{"water.frag",waterFragment,Stage::Fragment}};
 for(auto entry:entries){
  auto desktop=source(entry.code,Dialect::Desktop330,entry.stage);auto es=source(entry.code,Dialect::ES100,entry.stage);
  if(desktop!=entry.code||es.rfind("#version 100\n",0)!=0||es.find("#version 330")!=std::string::npos||es.find("out vec4 finalColor;")!=std::string::npos)return 1;
  if(entry.stage==Stage::Fragment&&es.find("gl_FragColor")==std::string::npos)return 2;
  if(argc==2){for(auto pair:{std::pair{"desktop",desktop},std::pair{"es",es}}){auto dir=std::filesystem::path(argv[1])/pair.first;std::filesystem::create_directories(dir);std::ofstream out(dir/entry.name);out<<pair.second;if(!out)return 3;}}
 }
 if(lightLimit(Dialect::ES100)!=2||lightLimit(Dialect::Desktop330)!=8||shadowResolution(Dialect::ES100,false)!=512||shadowResolution(Dialect::Desktop330,true)!=2048||instancedTrees(Dialect::ES100)||normalMaps(Dialect::ES100))return 4;
 if(!source("invalid shader",Dialect::ES100,Stage::Fragment).empty())return 5;
 std::cout<<"7 shader source pairs and platform budgets verified\n";
}
