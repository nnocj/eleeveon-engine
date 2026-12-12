// Included inside labadi namespace; all dimensions are scene metres.
static void renderLandmarks(const Terrain& terrain,const Camera3D& cam,const LightFunction& lit,float time){
 using namespace eleeveon::engine;
 for(const auto& site:landmarkSites){auto p=terrain.point(site.p);Vector3 o{p.x,p.y,p.z};if(std::hypot(o.x-cam.position.x,o.z-cam.position.z)>320)continue;
 auto box=[&](float x,float y,float z,float w,float h,float d,Color c){Vector3 q{o.x+x,o.y+y,o.z+z};DrawCube(q,w,h,d,lit(c,q));};
 auto cyl=[&](float x,float y,float z,float h,float r,float top,Color c){Vector3 q{o.x+x,o.y+y,o.z+z};DrawCylinderEx(q,{q.x,q.y+h,q.z},r,top,12,lit(c,q));};
 auto tree=[&](float x,float z,float h){float y=terrain.height({site.p.x+x/S,site.p.z+z/S})-o.y;cyl(x,y,z,h,.24f,.15f,BROWN);Vector3 q{o.x+x,o.y+y+h,o.z+z};DrawSphereEx(q,h*.43f,6,7,lit(DARKGREEN,q));};
 switch(site.kind){
 case LandmarkKind::Lighthouse:
 box(0,.5f,0,8,1,8,LIGHTGRAY);for(int i=0;i<8;++i)cyl(0,1+i*2.5f,0,2.5f,2.5f-i*.13f,2.37f-i*.13f,i%2?RED:RAYWHITE);cyl(0,21,0,.6f,2.2f,2.2f,DARKGRAY);cyl(0,21.6f,0,2.5f,1.5f,1.5f,SKYBLUE);cyl(0,24.1f,0,1.5f,2,0,RED);{float a=lighthouseBeam(time)*.0174532925f;DrawSphere({o.x+std::cos(a)*1.5f,o.y+22.8f,o.z+std::sin(a)*1.5f},.35f,YELLOW);}break;
 case LandmarkKind::Fort:
 for(int side:{-1,1}){box(side*7,2,0,1,4,15,BEIGE);box(0,2,side*7,15,4,1,BEIGE);for(int z:{-7,7})box(side*7,3,z,3,6,3,LIGHTGRAY);}box(0,2,0,8,4,7,BEIGE);break;
 case LandmarkKind::FishingHarbour:
 box(0,.3f,0,12,.6f,5,BROWN);for(int i=0;i<4;++i){box(-4+i*3,.7f,3,1.4f,.6f,4,i%2?BLUE:RED);box(-4+i*3,1,3,1,.2f,3,BEIGE);}break;
 case LandmarkKind::Canopy:
 {float left=terrain.height({site.p.x-36/S,site.p.z}),right=terrain.height({site.p.x+36/S,site.p.z});auto y=[&](float x){return canopySurface(x,left,o.y,right)-o.y;};
 for(int i=-36;i<36;++i){float x=i+.5f;box(x,y(x)-.1f,0,1.02f,.2f,3,BROWN);for(int side:{-1,1}){box(x,y(x)+1,side*1.45f,1.02f,.1f,.1f,BEIGE);if(i%2==0)box(x,y(x)+.5f,side*1.45f,.1f,1,.1f,BROWN);}}
 for(int x=-12;x<=12;x+=8){tree(x,4,9);float base=terrain.height({site.p.x+x/S,site.p.z})-o.y;float h=y(x)-base;if(h>0)for(int side:{-1,1})box(x,base+h/2,side*1.2f,.3f,h,.3f,BROWN);}}break;
 case LandmarkKind::Waterfall:
 for(int i=0;i<5;++i){float x=i*1.1f-2.2f;box(x,3,0,1.2f,6,2,GRAY);box(x,3,1.15f,.65f,6,.12f,SKYBLUE);DrawSphere({o.x+x,o.y+.25f+std::abs(std::sin(time*4+i))*.3f,o.z+2},.45f,RAYWHITE);}box(0,.1f,3,7,.15f,5,BLUE);break;
 case LandmarkKind::Pond:
 cyl(0,.05f,0,.12f,7,7,DARKGREEN);for(int i=0;i<3;++i){box(-3+i*3,.35f,0,1.1f,.35f,2.8f,Color{85,100,45,255});box(-3+i*3,.3f,1.7f,.55f,.25f,1.1f,Color{85,100,45,255});}break;
 case LandmarkKind::SheaFarm:for(int x=-12;x<=12;x+=6)for(int z=-12;z<=12;z+=6)tree(x,z,4);break;
 case LandmarkKind::Savannah:for(int i=0;i<7;++i){float x=i*4-12;box(x,.8f,0,.65f,.7f,1.6f,BEIGE);for(int s:{-1,1})for(int z:{-1,1})box(x+s*.22f,.3f,z*.5f,.13f,.6f,.13f,BROWN);}break;
 case LandmarkKind::Rural:for(int i=0;i<3;++i){float x=i*6-6;cyl(x,0,0,2.5f,2,2,BEIGE);cyl(x,2.5f,0,1.8f,2.4f,0,BROWN);}break;
 }
 }
}
