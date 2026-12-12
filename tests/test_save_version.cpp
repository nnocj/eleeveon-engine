#include "labadi/World.hpp"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <cassert>
int main(){namespace fs=std::filesystem;const std::string p="stage09-version-test.save";labadi::World w;w.state.money=123;assert(w.save(p));std::ifstream in(p);std::string data((std::istreambuf_iterator<char>(in)),{});in.close();assert(data.rfind("LABADI_V03 2",0)==0);data[11]='1';{std::ofstream o(p);o<<data;}labadi::World loaded;assert(loaded.load(p));assert(loaded.state.money==123);w.state.money=456;assert(w.save(p));assert(loaded.load(p));assert(loaded.state.money==456);assert(loaded.load(p+".bak"));assert(loaded.state.money==123);data[11]='9';{std::ofstream o(p);o<<data;}assert(!loaded.load(p));assert(loaded.state.money==123);fs::remove(p);fs::remove(p+".bak");}
