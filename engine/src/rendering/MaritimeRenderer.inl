static void renderMaritime(const Terrain& terrain,const Camera3D& cam,const LightFunction& lit,float time){
 using namespace eleeveon::engine;
 for(size_t i=0;i<vesselSpecs.size();++i){auto spec=vesselSpecs[i];auto pose=(i==2?resortFerryPose(time):transitPose(shippingPath,time+i*19.f,spec.speed,6));float x=pose.p.x*S,z=pose.p.z*S;if(std::hypot(x-cam.position.x,z-cam.position.z)>350)continue;
 float y=eleeveon::engine::seaLevel+eleeveon::engine::waterWave(x,z,time)+vesselHeave(time,float(i));rlPushMatrix();rlTranslatef(x,y,z);rlRotatef(pose.heading*57.2957795f,0,1,0);
 auto box=[&](float a,float b,float c,float w,float h,float d,Color col){DrawCube({a,b,c},w,h,d,lit(col,{x,y+b,z}));};
 box(0,.2f,0,spec.width,.65f,spec.length*.82f,DARKBLUE);box(0,.65f,0,spec.width*.9f,.2f,spec.length*.78f,LIGHTGRAY);
 if(i>0){box(0,1.4f,-spec.length*.2f,spec.width*.65f,1.4f,spec.length*.23f,WHITE);box(0,1.7f,-spec.length*.08f,spec.width*.55f,.45f,.12f,SKYBLUE);}
 if(i==3)for(int j=0;j<4;++j)box(0,1.5f,spec.length*(.04f+j*.09f),spec.width*.8f,1.5f,spec.length*.08f,j%2?ORANGE:GRAY);
 if(i==7)box(0,2.8f,0,spec.width*.7f,1.4f,spec.length*.6f,WHITE);
 DrawSphere({-spec.width*.5f,1,0},.12f,RED);DrawSphere({spec.width*.5f,1,0},.12f,GREEN);
 if(!pose.stopped)for(int j=1;j<=3;++j)DrawCube({0,.03f,-spec.length*.5f-j*1.5f},spec.width+j*.5f,.025f,.25f,Fade(WHITE,.25f));rlPopMatrix();}
 // Scenic pier infrastructure. Passenger transfers remain terminal based.
 for(int i=0;i<2;++i){auto dock=ferryDock(i);auto a=terrain.point(dock.shore);if(std::hypot(a.x-cam.position.x,a.z-cam.position.z)>180)continue;
 float deck=dockDeckHeight(a.y),length=dockWalkLength(dock);
 rlPushMatrix();rlTranslatef(a.x,deck,a.z);rlRotatef(dock.heading*57.2957795f,0,1,0);
 DrawCube({0,-.15f,length*.5f},4,.3f,length,lit(BROWN,{a.x,deck,a.z}));
 for(float z=2;z<length;z+=5)for(float x:{-1.7f,1.7f}){DrawCube({x,-2,z},.35f,4,.35f,lit(DARKGRAY,{a.x,deck,a.z}));DrawCube({x,.55f,z},.12f,1.1f,.12f,LIGHTGRAY);}
 for(float x:{-1.7f,1.7f})DrawCube({x,1.05f,length*.5f},.12f,.12f,length-1.f,LIGHTGRAY);
 DrawCube({0,2,-1},3,.65f,.2f,lit(SKYBLUE,{a.x,deck,a.z}));DrawCube({0,1,-1},.15f,2,.15f,DARKGRAY);
 rlPopMatrix();
 auto pose=resortFerryPose(time);if(ferryTerminal(pose)==i){auto g=ferryGangway(i,pose);float endY=seaLevel+waterWave(pose.p.x*S,pose.p.z*S,time)+vesselHeave(time,2)+.75f;float dx=std::cos(dock.heading)*.8f,dz=-std::sin(dock.heading)*.8f;Vector3 u{g.start.x*S+dx,deck,g.start.z*S+dz},v{g.start.x*S-dx,deck,g.start.z*S-dz},w{g.end.x*S-dx,endY,g.end.z*S-dz},q{g.end.x*S+dx,endY,g.end.z*S+dz};DrawTriangle3D(u,v,w,LIGHTGRAY);DrawTriangle3D(u,w,q,LIGHTGRAY);DrawTriangle3D(w,v,u,LIGHTGRAY);DrawTriangle3D(q,w,u,LIGHTGRAY);}
 }
 // Station entrances and port structures are surface geometry; tunnel simulation is separate.
 for(auto p:{subwayPath.front(),subwayPath.back()}){auto a=terrain.point(p);if(std::hypot(a.x-cam.position.x,a.z-cam.position.z)>220)continue;DrawCube({a.x,a.y+2,a.z},10,4,7,lit(LIGHTGRAY,{a.x,a.y,a.z}));DrawCube({a.x,a.y+1.5f,a.z+3.55f},4,3,.15f,DARKBLUE);DrawCube({a.x,a.y+4.2f,a.z},11,.4f,8,BLUE);}
 auto port=terrain.point({14800,15330});if(std::hypot(port.x-cam.position.x,port.z-cam.position.z)<240){for(int j=0;j<4;++j){float x=port.x+j*5;DrawCube({x,port.y+1,port.z+8},4,2,8,j%2?ORANGE:BLUE);}DrawCube({port.x,port.y+5,port.z+14},.7f,10,.7f,GRAY);DrawCube({port.x+4,port.y+10,port.z+14},9,.5f,.5f,YELLOW);}
 if(std::hypot(port.x-cam.position.x,port.z-cam.position.z)<240){for(int i=0;i<3;++i){float x=port.x+25+i*12;for(int side:{-1,1})DrawCube({x+side*3,port.y+6,port.z+14},.6f,12,.6f,GRAY);DrawCube({x,port.y+12,port.z+14},8,.7f,.8f,YELLOW);float h=4+2*std::sin(time*.4f+i);DrawLine3D({x,port.y+12,port.z+14},{x,port.y+h,port.z+14},DARKGRAY);DrawCube({x,port.y+h,port.z+14},1,.3f,1,ORANGE);}}
}
