// Bounded snapshot viewer, using Raylib's production graphics API.
#ifndef ELEEVEON_SCENE_VALIDATE_ONLY
#include <raylib.h>
#include <rlgl.h>
#endif
#include <eleeveon/math/Math.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
struct Vertex { float x,y,z,u,v; };
struct Triangle { int texture,r,g,b; Vertex v[3]; };
int main(int argc,char** argv) {
    if(argc>3) return 2;
    const std::filesystem::path snapshot=argc>=2?std::filesystem::path(argv[1]):std::filesystem::path("scene/scene.txt");
    std::ifstream in(snapshot); std::string magic; int count=0, nt=0;
    if(!(in>>magic>>count>>nt) || magic!="ELEEVSCENE1" || count<0 || count>100000 || nt<0 || nt>128) return 2;
    std::vector<std::string> files(nt);
    for(int i=0;i<nt;i++) { if(!(in>>files[i]) || files[i]!="texture-"+std::to_string(i)+".png") return 2; }
    std::vector<Triangle> triangles(count); float bound=1;
    for(auto& t:triangles) {
        if(!(in>>t.texture>>t.r>>t.g>>t.b) || t.texture< -1 || t.texture>=nt || std::min({t.r,t.g,t.b})<0 || std::max({t.r,t.g,t.b})>255) return 2;
        for(auto& v:t.v) {
            if(!(in>>v.x>>v.y>>v.z>>v.u>>v.v) || !eleeveon::math::Vec3{v.x,v.y,v.z}.finite()||!std::isfinite(v.u)||!std::isfinite(v.v) || std::max({std::abs(v.x),std::abs(v.y),std::abs(v.z)})>100000000.f) return 2;
            bound=std::max({bound,std::abs(v.x),std::abs(v.y),std::abs(v.z)});
        }
    }
    if(in>>magic) return 2;
    if(argc==3 && std::string(argv[2])=="--validate") { std::cout<<"triangles="<<count<<" textures="<<nt<<"\n"; return 0; }
    #ifdef ELEEVEON_SCENE_VALIDATE_ONLY
    return 2;
    #else
    SetConfigFlags(FLAG_WINDOW_RESIZABLE); InitWindow(960,600,"Eleeveon | Scene application");
    if(!IsWindowReady()) return 3;
    std::vector<Texture2D> textures;
    for(const auto& f:files) { auto tex=LoadTexture((snapshot.parent_path()/f).string().c_str()); if(!tex.id) { for(auto old:textures) UnloadTexture(old); CloseWindow(); return 4; } textures.push_back(tex); }
    std::stable_sort(triangles.begin(),triangles.end(),[](const auto&a,const auto&b){return a.texture<b.texture;});
    // Scale to a bounded view space so both small objects and kilometre-scale scenes fit.
    float factor=10.f/bound, yaw=.65f, pitch=.55f, radius=24.f;
    Camera3D camera{}; camera.target={0,0,0}; camera.up={0,1,0}; camera.fovy=50; camera.projection=CAMERA_PERSPECTIVE;
    SetTargetFPS(30);
    while(!WindowShouldClose()) {
        if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)) { auto delta=GetMouseDelta(); yaw-=delta.x*.006f; pitch=std::clamp(pitch+delta.y*.006f,-1.4f,1.4f); }
        radius=std::clamp(radius*std::pow(.9f,GetMouseWheelMove()),2.f,80.f);
        camera.position={radius*std::cos(pitch)*std::sin(yaw),radius*std::sin(pitch),radius*std::cos(pitch)*std::cos(yaw)};
        BeginDrawing(); ClearBackground(Color{24,34,46,255}); BeginMode3D(camera); DrawGrid(20,1);
        rlDisableBackfaceCulling();
        for(std::size_t i=0;i<triangles.size();) {
            int tex=triangles[i].texture; std::size_t end=std::min(i+1024,triangles.size()); rlCheckRenderBatchLimit(3072); rlSetTexture(tex<0?rlGetTextureIdDefault():textures[tex].id); rlBegin(RL_TRIANGLES);
            while(i<end && triangles[i].texture==tex) { const auto& t=triangles[i++];
                rlColor4ub(t.r,t.g,t.b,255);
                for(const auto& v:t.v) { rlTexCoord2f(v.u,1-v.v); rlVertex3f(v.x*factor,v.y*factor,v.z*factor); }
            } rlEnd();
        }
        rlDrawRenderBatchActive(); rlSetTexture(0); rlEnableBackfaceCulling(); EndMode3D();
        DrawText("Drag to orbit | Wheel to zoom | Esc to close",16,16,18,RAYWHITE);
        DrawText("Static scene preview - not gameplay simulation",16,42,14,LIGHTGRAY); EndDrawing();
    }
    for(auto t:textures) UnloadTexture(t); CloseWindow(); return 0;
    #endif
}
