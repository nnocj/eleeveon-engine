#include "eleeveon/engine/Foundation.hpp"
#include <fstream>
#include <cassert>
using namespace eleeveon::engine;
int main(){
 ResourceBudget b(100);assert(b.reserve(80));assert(!b.reserve(21));assert(!b.release(81));assert(b.release(80));assert(b.used()==0);
 EventBus bus;SceneLifecycle scenes(bus);std::vector<std::string> log;auto id=bus.subscribe([&](const Event& e){log.push_back(e.topic+":"+e.value);});assert(scenes.transition("title"));assert(!scenes.transition("title"));assert(scenes.transition("gameplay"));assert(log.size()==4);assert(log.back()=="scene.enter:gameplay");bus.unsubscribe(id);scenes.transition("pause");assert(log.size()==4);
 auto root=std::filesystem::path("foundation-test-assets");std::filesystem::create_directories(root/"audio");{std::ofstream f(root/"audio/a.txt");f<<"abc";}AssetRegistry r;assert(r.scan(root));assert(r.count()==1);assert(r.find("audio/a.txt")->bytes==3);assert(!r.scan(root/"missing"));assert(r.count()==1);std::filesystem::remove_all(root);
 WorldDimensions d{8,8};assert(d.areaKm2()==64);
}
