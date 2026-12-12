// Prototype infrastructure geometry; existing road deck remains authoritative.
static void renderEngineering(const Terrain& terrain,const Camera3D& cam,const LightFunction& lit,float time,float rain){
 using namespace eleeveon::engine;
 static HydroGrid grid; static float previous=time;float dt=std::clamp(time-previous,0.f,.25f);previous=time;grid.step(dt,12+std::clamp(rain,0.f,1.f)*25, .65);
 auto beam=[&](Vector3 a,Vector3 b,float r,Color c){DrawCylinderEx(a,b,r,r,8,lit(c,a));};
 auto cube=[&](Vector3 p,float w,float h,float d,Color c){DrawCube(p,w,h,d,lit(c,p));};
 auto dam=terrain.point({14300,15900});Vector3 o{dam.x,dam.y,dam.z};
 if(std::hypot(o.x-cam.position.x,o.z-cam.position.z)<320){
 cube({o.x,o.y+5,o.z},48,10,5,GRAY);cube({o.x,o.y+1,o.z-13},48,.2f,22,BLUE);
 for(int i=-2;i<=2;++i){float x=o.x+i*8;cube({x,o.y+4,o.z+3},4,7,2,LIGHTGRAY);cube({x,o.y+2,o.z+4},2,3,.2f,SKYBLUE);}
 cube({o.x+16,o.y+2,o.z+9},12,4,8,BEIGE);
 for(int i=0;i<4;++i){Vector3 p{o.x-18+i*12,o.y+1,o.z+12};DrawSphere(p,.4f,grid.deliveredKW[i]>0?GREEN:RED);}
 }
 // Cable-stayed pylons above the existing inter-island bridge; no duplicate deck.
 if(std::hypot(3630-cam.position.x,1350-cam.position.z)<400){
 for(float x:{1730.f,1880.f})for(float z:{1344.f,1356.f}){beam({x,0,z},{x,35,z},.65f,LIGHTGRAY);for(int i=1;i<=4;++i)for(int s:{-1,1})beam({x,35-i*2.f,z},{x+s*i*7.f,12,z},.075f,GRAY);}
 }
 // Separate arch bridge construction exhibit, not a drivable road yet.
 auto a=terrain.point({15000,15430});if(std::hypot(a.x-cam.position.x,a.z-cam.position.z)<250){
 for(float z:{a.z-3,a.z+3})for(int i=0;i<16;++i){auto p=[&](int j){float t=j/16.f;return Vector3{a.x-20+40*t,a.y+3+12*4*t*(1-t),z};};beam(p(i),p(i+1),.28f,DARKGRAY);if(i%2==0)beam(p(i),{p(i).x,a.y+3,z},.12f,GRAY);}
 cube({a.x,a.y+2.7f,a.z},40,.6f,7,GRAY);
 }
}
