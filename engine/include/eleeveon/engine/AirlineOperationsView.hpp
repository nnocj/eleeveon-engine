#pragma once
#include "ConcurrentAirlineOperations.hpp"
#include "raylib.h"
namespace eleeveon::engine::planet::aviation_global {
struct AirlineOperationsView {
 ConcurrentAirlineOperations ops;bool active=false,running=false;int rate=3;static constexpr std::array<int,4> rates{{1,30,120,240}};
 void open(){if(!ops.initialized)ops.start(5*3600+50*60);active=true;running=false;}
 void close(){active=false;running=false;}
 void input(float dt){if(IsKeyPressed(KEY_ESCAPE)){close();return;}if(IsKeyPressed(KEY_ENTER)&&!ops.blocked)running=!running;if(IsKeyPressed(KEY_T))rate=(rate+1)%int(rates.size());if(running){ops.step(std::clamp(double(dt),0.,.25)*rates[rate]);if(ops.blocked)running=false;}}
 void draw()const{
  ClearBackground({12,24,36,255});int w=GetScreenWidth(),h=GetScreenHeight();auto ports=airports();int minute=int(std::fmod(ops.now,86400.)/60),day=int(ops.now/86400.)+1;
  DrawText("ZEVOTU | AIRLINE OPERATIONS PREVIEW",16,12,20,RAYWHITE);
  DrawText(TextFormat("Day %d  %02d:%02d | %s | %dx | 12 aircraft | %u arrived | %u cancelled",day,minute/60,minute%60,running?"RUNNING":"PAUSED",rates[rate],ops.completed,ops.cancelled),16,39,15,SKYBLUE);
  DrawText("Concurrent flights | destination pre-reserved | origin released after climb",16,60,14,GOLD);
  int y=88;int rowHeight=std::max(14,std::min(23,(h-320)/int(services.size())));int font=std::min(16,rowHeight-2);
  DrawText("DAILY TIME    SERVICE          STATUS                 ARR / CANCEL",16,y,14,LIGHTGRAY);y+=20;
  for(size_t i=0;i<services.size();++i){auto s=services[i];const auto& r=ops.rows[i];int m=int(s.departure/60);const bool current=ops.rowActive(int(i));Color color=r.status==AirlineOperations::Status::Cancelled||r.status==AirlineOperations::Status::Blocked?ORANGE:current?LIME:r.due>=0?GOLD:RAYWHITE;if(current)DrawRectangle(12,y-2,std::max(1,w-24),rowHeight,{33,59,68,255});DrawText(TextFormat("%02d:%02d     %s-%s %s",m/60,m%60,ports[s.from].code,ports[s.to].code,s.type==Class::Passenger?"PAX":"CGO"),16,y,font,color);DrawText(AirlineOperations::statusLabel(r.status),std::min(235,w/2),y,font,color);DrawText(TextFormat("%u / %u",r.arrived,r.cancelled),std::min(390,w*3/4),y,font,color);y+=rowHeight;}
  y+=8;DrawText(TextFormat("Active %u | Peak %u | %s",ops.activeCount(),ops.peak,ops.notice),16,y,14,ops.blocked?ORANGE:SKYBLUE);y+=19;
  for(const auto& m:ops.movements)if(m.active()){auto s=services[m.row];DrawText(TextFormat("ZV-%02d %s-%s | %s | %.0f km | %.0f kg",m.tail+1,ports[s.from].code,ports[s.to].code,m.label(),m.flight.remaining()/1000,m.flight.fuel),16,y,14,m.fault?ORANGE:LIME);y+=19;}
  for(int i=0;i<3;++i){int slot=ops.clearance[i];DrawText(slot<0?TextFormat("%s: clear",ports[i].code):TextFormat("%s: ZV-%02d reserved",ports[i].code,ops.movements[slot].tail+1),16+i*std::max(110,w/3),y,13,slot<0?LIGHTGRAY:GOLD);}y+=20;
  DrawText(TextFormat("Depot fuel: AVR %.0f | VHI %.0f | SVA %.0f kg",ops.supply.depot[0],ops.supply.depot[1],ops.supply.depot[2]),16,y,14,RAYWHITE);
  DrawText("Enter: run/pause | T: time rate | Esc: return (simulation paused)",16,h-40,14,SKYBLUE);
  DrawText("Separate clock and fleet; parked inventory only, no physical fleet stands or live traffic.",16,h-21,13,LIGHTGRAY);
 }
};
}
