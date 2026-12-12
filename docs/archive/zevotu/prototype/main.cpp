#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>

// Eleeveon Worlds: Labadi — 2D prototype v0.1
// All artwork is generated with simple shapes, with no external assets.
struct Person { std::string name, line; Vector2 pos; Color shirt; float drift; };
struct Game {
    int area = 0; // 0 Torman, 1 Labadi Beach, 2 New Site
    Vector2 player{220, 390};
    float coins = 40;
    float minutes = 9 * 60;
    bool clue = false, metElder = false, talkedToWitness = false;
    std::string toast = "Walk with WASD / arrows. Press E near people or objects.";
    float toastTime = 8;
};
static const char* areaNames[] = {"TORMAN VILLAGE", "LABADI BEACH", "NEW SITE"};
static const int SW=1024, SH=680, HUD=112;
static float dist(Vector2 a, Vector2 b) {float dx=a.x-b.x,dy=a.y-b.y;return std::sqrt(dx*dx+dy*dy);}
static void circle(Vector2 p,float r,Color c){ DrawCircleV(p,r,c); }
static void building(int x,int y,int w,int h,Color c,const char* name){
    DrawRectangle(x+5,y+7,w,h,Color{38,55,54,70}); DrawRectangle(x,y,w,h,c);
    DrawRectangleLinesEx(Rectangle{(float)x,(float)y,(float)w,(float)h},3,Color{74,66,54,255});
    DrawRectangle(x+w/2-9,y+h-24,18,24,Color{69,72,82,255});
    DrawRectangle(x+14,y+15,22,18,Color{168,218,229,255});
    DrawText(name,x+9,y+45,13,Color{38,40,44,255});
}
static void tree(int x,int y,bool gourd=false){
    DrawRectangle(x-5,y,10,22,Color{109,80,50,255});
    circle(Vector2{(float)x,(float)y-10},25,gourd?Color{61,127,60,255}:Color{43,112,69,255});
    circle(Vector2{(float)x-10,(float)y-18},16,Color{57,140,80,255});
    if(gourd){circle(Vector2{(float)x-13,(float)y-4},5,Color{207,178,69,255});circle(Vector2{(float)x+12,(float)y-5},5,Color{210,172,68,255});}
}
static void patch(int x,int y){
    for(int i=0;i<5;i++) {int px=x+(i%3)*22,py=y+(i/3)*23; DrawLine(px,py,px+16,py-8,Color{57,110,60,255});circle(Vector2{(float)px+8,(float)py-4},7,Color{205,169,69,255});}
}
static void label(int x,int y,const char* name){DrawRectangle(x-6,y-5,MeasureText(name,16)+12,24,Color{251,245,215,240});DrawText(name,x,y,16,Color{37,48,56,255});}
static std::vector<Person> residents(int area){
    if(area==0) return {{"Elder Naa","Torman's oldest families remember the relocation.",{340,345},Color{160,68,69,255},0.2f},
       {"Kofi","I heard there was a missing compensation ledger.",{715,300},Color{65,100,160,255},1.0f},
       {"Market trader","Gourds once gave this place its name.",{565,500},Color{151,86,153,255},0.75f}};
    if(area==1) return {{"Beach worker","The wealthy guests aren't all the same.",{300,350},Color{219,97,65,255},0.8f},
       {"Driver","A bus to Torman costs five coins.",{640,395},Color{70,92,161,255},1.0f},
       {"Resident","Some of the best views are free.",{790,260},Color{143,65,142,255},0.5f}};
    return {{"Former clerk","I left Torman years ago. Please don't tell anyone where I am.",{740,360},Color{123,70,148,255},0.4f},
       {"Farmer","The mountain path is beautiful at dawn.",{380,340},Color{195,104,56,255},0.8f},
       {"Ferry operator","The boats cross between the lands every day.",{220,445},Color{50,99,138,255},0.5f}};
}
static void drawArea(int area,float time){
    if(area==0){
        ClearBackground(Color{157,188,126,255});
        DrawRectangle(0,0,SW,135,Color{99,167,186,255});
        for(int i=0;i<14;i++) DrawLine(i*85,116+(int)(std::sin(time+i)*5),i*85+45,119+(int)(std::sin(time+i)*5),Color{193,228,231,255});
        DrawRectangle(0,245,SW,92,Color{171,157,132,255});DrawRectangle(463,130,112,440,Color{171,157,132,255});
        DrawLine(0,292,SW,292,Color{225,216,182,255});
        building(75,166,125,78,Color{228,181,114,255},"Old homes");
        building(680,171,150,76,Color{207,170,114,255},"Town archive");
        building(765,397,160,95,Color{197,153,107,255},"Car shop");
        building(103,478,137,88,Color{223,180,115,255},"Torman market");
        for(auto p: std::vector<Vector2>{{75,375},{210,415},{905,350},{600,460},{355,550}})tree((int)p.x,(int)p.y,true);
        patch(300,180);patch(365,195);label(273,140,"Gourd gardens");
        DrawRectangle(670,548,245,66,Color{108,83,53,255});label(686,566,"Port development");
    } else if(area==1){
        ClearBackground(Color{203,187,142,255});DrawRectangle(0,0,SW,215,Color{65,156,196,255});
        for(int i=0;i<17;i++)DrawLine(i*65,193+(int)(std::sin(time*2+i)*7),i*65+35,196+(int)(std::sin(time*2+i)*7),Color{201,233,231,255});
        DrawRectangle(0,410,SW,88,Color{119,123,120,255});
        building(90,275,210,125,Color{219,215,190,255},"Beach club");
        building(710,245,225,156,Color{165,175,186,255},"Luxury apartments");
        building(410,275,195,124,Color{231,200,153,255},"Restaurant");
        for(int i=0;i<9;i++)tree(55+i*118,510+i%2*20);
        label(395,140,"Public beach");
    } else {
        ClearBackground(Color{129,170,113,255});
        DrawRectangle(0,0,SW,130,Color{109,150,119,255});
        DrawTriangle(Vector2{140,130},Vector2{420,-5},Vector2{660,130},Color{74,115,91,255});
        DrawTriangle(Vector2{400,130},Vector2{760,10},Vector2{1010,130},Color{80,119,103,255});
        DrawRectangle(0,450,SW,105,Color{111,154,178,255});
        DrawRectangle(0,291,SW,72,Color{153,142,122,255});
        building(615,175,210,105,Color{203,166,116,255},"Village houses");
        building(170,180,160,85,Color{185,159,108,255},"Small store");
        for(int i=0;i<13;i++)tree(30+i*78,175+(i%3)*120);
        label(410,68,"New Site highlands");label(185,473,"Ferry crossing");
    }
}
static void save(const Game& g){std::ofstream f("labadi-save.txt");if(f)f<<g.area<<' '<<g.player.x<<' '<<g.player.y<<' '<<g.coins<<' '<<g.minutes<<' '<<g.clue<<' '<<g.metElder<<' '<<g.talkedToWitness;}
static bool load(Game &g){std::ifstream f("labadi-save.txt");return bool(f>>g.area>>g.player.x>>g.player.y>>g.coins>>g.minutes>>g.clue>>g.metElder>>g.talkedToWitness) && g.area>=0 && g.area<3;}
static void notify(Game& g,std::string s){g.toast=s;g.toastTime=6.5f;}
static void travel(Game& g,int to){if(g.area==to)return;if(g.coins<5){notify(g,"Transport costs 5 coins. You don't have enough.");return;} g.coins-=5;g.minutes+=60;g.area=to;g.player={240,375};notify(g,std::string("Arrived in ")+areaNames[to]+". Fare: 5 coins.");}
int main(){
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);InitWindow(SW,SH,"Eleeveon Worlds: Labadi — 2D Prototype");SetTargetFPS(60);
    Game g;float elapsed=0;bool journal=false;bool travelMenu=false;bool intro=true;
    while(!WindowShouldClose()){
        float dt=GetFrameTime();elapsed+=dt;g.minutes+=dt*0.22f;if(g.toastTime>0)g.toastTime-=dt;
        if(IsKeyPressed(KEY_F5)){save(g);notify(g,"Game saved (F5).");}
        if(IsKeyPressed(KEY_F9)){if(load(g))notify(g,"Saved game loaded (F9).");else notify(g,"No saved game found.");}
        if(IsKeyPressed(KEY_J))journal=!journal;
        if(IsKeyPressed(KEY_T))travelMenu=!travelMenu;
        if(intro && (IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_SPACE))) intro=false;
        if(!intro && !journal && !travelMenu){
            Vector2 move{}; if(IsKeyDown(KEY_A)||IsKeyDown(KEY_LEFT))move.x-=1;
            if(IsKeyDown(KEY_D)||IsKeyDown(KEY_RIGHT))move.x+=1;
            if(IsKeyDown(KEY_W)||IsKeyDown(KEY_UP))move.y-=1;
            if(IsKeyDown(KEY_S)||IsKeyDown(KEY_DOWN))move.y+=1;
            float len=std::sqrt(move.x*move.x+move.y*move.y);if(len>0){g.player.x=std::clamp(g.player.x+move.x/len*205*dt,15.0f,1009.0f);g.player.y=std::clamp(g.player.y+move.y/len*205*dt,155.0f,545.0f);}
        }
        auto folks=residents(g.area);for(auto &p:folks){p.pos.x+=std::sin(elapsed*0.65f+p.pos.x*.01f)*p.drift*13.0f;p.pos.y+=std::cos(elapsed*0.7f+p.pos.y*.02f)*p.drift*9.0f;}
        if(!intro && !journal && !travelMenu && IsKeyPressed(KEY_E)){
            int best=-1;float bestD=74;for(int i=0;i<(int)folks.size();i++){float d=dist(g.player,folks[i].pos);if(d<bestD){best=i;bestD=d;}}
            if(best>=0){
                if(g.area==0 && best==0){g.metElder=true;notify(g,"Elder Naa: Our gourd gardens were here before the port. Find the old records.");}
                else if(g.area==0 && best==1){notify(g,"Kofi: A former clerk left for New Site. He may know about the ledger.");}
                else if(g.area==2 && best==0){if(g.clue){g.talkedToWitness=true;notify(g,"Former clerk: That ledger is real. I could help, if you protect my family.");}else notify(g,"Former clerk: I can't speak without proof from the old Torman archive.");}
                else notify(g,folks[best].name+": "+folks[best].line);
            }else if(g.area==0 && dist(g.player,{740,255})<110){g.clue=true;notify(g,"Found: an old compensation reference. Journal updated!");}
            else if(g.area==0 && dist(g.player,{820,445})<125)notify(g,"Car shop: Used car costs 800 coins. Your savings: "+std::to_string((int)g.coins));
            else notify(g,"Move closer to a character or an interactable building.");
        }
        if(travelMenu && !intro){if(IsKeyPressed(KEY_ONE)) {travel(g,0);travelMenu=false;}if(IsKeyPressed(KEY_TWO)){travel(g,1);travelMenu=false;}if(IsKeyPressed(KEY_THREE)){travel(g,2);travelMenu=false;}if(IsKeyPressed(KEY_ESCAPE))travelMenu=false;}
        BeginDrawing();drawArea(g.area,elapsed);
        for(auto &p:folks){circle({p.pos.x,p.pos.y+11},14,Color{40,58,47,55});DrawRectangle((int)p.pos.x-10,(int)p.pos.y-1,20,29,p.shirt);circle(p.pos,12,Color{105,69,49,255});DrawText(p.name.c_str(),(int)p.pos.x-MeasureText(p.name.c_str(),14)/2,(int)p.pos.y-30,14,BLACK);}
        DrawCircleV({g.player.x,g.player.y+14},15,Color{29,42,43,65});DrawRectangle((int)g.player.x-12,(int)g.player.y,24,30,Color{49,94,184,255});circle(g.player,13,Color{111,76,51,255});DrawCircleLines((int)g.player.x,(int)g.player.y,17,YELLOW);
        DrawRectangle(0,SH-HUD,SW,HUD,Color{24,37,47,255});
        DrawText(areaNames[g.area],18,SH-HUD+12,24,Color{248,226,161,255});
        int hour=((int)g.minutes/60)%24,min=(int)g.minutes%60;DrawText(TextFormat("Day %d  %02d:%02d   Coins: %d",(int)(g.minutes/1440)+1,hour,min,(int)g.coins),18,SH-HUD+46,19,RAYWHITE);
        DrawText("WASD / Arrows: Move    E: Interact    T: Travel    J: Journal    F5: Save    F9: Load",18,SH-29,16,Color{202,220,218,255});
        if(g.toastTime>0){DrawRectangle(9,9,SW-18,37,Color{25,44,50,237});DrawText(g.toast.c_str(),20,20,16,Color{246,244,211,255});}
        if(journal){DrawRectangle(150,100,724,445,Color{245,237,212,250});DrawRectangleLinesEx({150,100,724,445},4,DARKBROWN);DrawText("TOR MAN / TORMAN — INVESTIGATION JOURNAL",177,128,22,BLACK);
            DrawText("Elder's testimony",177,191,20,DARKBROWN);DrawText(g.metElder?"Collected: Torman's gourds predate the harbour.":"Not yet collected. Speak with Elder Naa.",177,220,17,BLACK);
            DrawText("Compensation document",177,271,20,DARKBROWN);DrawText(g.clue?"Found at the old town archive.":"Not found. Search Torman's archive.",177,300,17,BLACK);
            DrawText("Witness in New Site",177,351,20,DARKBROWN);DrawText(g.talkedToWitness?"Witness located. Trust remains uncertain.":"A former clerk may know more.",177,380,17,BLACK);
            DrawText("Press J to return to the world",177,486,17,DARKGRAY);
        }
        if(travelMenu){DrawRectangle(260,160,510,330,Color{245,237,212,252});DrawText("TRAVEL — Fare: 5 coins",296,205,24,BLACK);DrawText("1  Torman Village",296,265,21,DARKBROWN);DrawText("2  Labadi Beach",296,315,21,DARKBROWN);DrawText("3  New Site",296,365,21,DARKBROWN);DrawText("Press T to close",296,440,17,DARKGRAY);}
        if(intro){DrawRectangle(120,125,784,382,Color{23,39,48,245});DrawText("ELEEVEON WORLDS: LABADI",178,184,36,Color{247,222,146,255});DrawText("2D CODE-FIRST PROTOTYPE  v0.1",235,241,22,RAYWHITE);DrawText("Walk through Torman, speak to people, discover evidence,",164,300,18,RAYWHITE);DrawText("travel between the lands and begin an investigation.",188,332,18,RAYWHITE);DrawText("Press ENTER to play",346,414,24,Color{159,232,172,255});}
        EndDrawing();
    }
    CloseWindow();return 0;
}
