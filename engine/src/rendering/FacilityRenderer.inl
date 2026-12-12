static void renderFacilities(const Terrain& terrain,const Camera3D& cam,const LightFunction& lit,bool dark,bool recoveryApronOccupied){
 using namespace eleeveon::engine;
 for(auto d:{space::verticalCrewPad,space::capsuleLandField})if(std::hypot(cam.position.x-d.x,cam.position.z-d.z)<1800.)space::recoverySiteMarkings(d,d.x==space::verticalCrewPad.x,dark);
 if(std::hypot(cam.position.x-space::capsuleOceanZone.x,cam.position.z-space::capsuleOceanZone.z)<1400.)space::oceanRecoveryMarkers(dark);
 auto industrial=terrain.point({9600,23000});
 if(std::hypot(cam.position.x-industrial.x,cam.position.z-industrial.z)<300){
 for(int i=0;i<3;++i){Vector3 p{industrial.x+18+i*8.f,industrial.y,industrial.z+18};DrawCylinderEx(p,{p.x,p.y+9,p.z},2,2,12,lit(LIGHTGRAY,p));DrawCylinderEx({p.x,p.y+9,p.z},{p.x,p.y+10,p.z},2,0,12,lit(GRAY,p));}
 }
 // Segment and cull the long runway so ground views do not draw all 5 km.
 if(std::abs(cam.position.x-aerospaceRunwayX)<3500){
 auto pavement=[&](float x,float z,float w,float d,Color c){Vector3 q{x,aerospaceRunwayElevation+.08f,z};DrawCube(q,w,.12f,d,lit(c,q));};
 for(auto r:aerospaceSurfaces)for(float z=r.z-r.length/2;z<r.z+r.length/2;z+=100){float len=std::min(100.f,r.z+r.length/2-z);if(std::abs(z+len/2-cam.position.z)<3500)pavement(r.x,z+len/2,r.width,len,r.width==100?DARKGRAY:GRAY);}
 for(float z=aerospaceRunwayNorth+20;z<aerospaceRunwaySouth;z+=60){if(std::abs(z-cam.position.z)>3500)continue;pavement(aerospaceRunwayX,z,.8f,30,RAYWHITE);if(dark&&std::abs(z-cam.position.z)<1200)for(float side:{-1.f,1.f})DrawSphereEx({aerospaceRunwayX+side*49,aerospaceRunwayElevation+.2f,z},.22f,5,5,WHITE);}
 for(float z:{aerospaceRunwayNorth+12,aerospaceRunwaySouth-12})for(int i=-8;i<=8;++i)pavement(aerospaceRunwayX+i*5,z,2,12,RAYWHITE);
 if(std::abs(cam.position.z-aerospaceTerminalZ)<1800){Vector3 terminal{aerospaceTerminalX,aerospaceRunwayElevation+6,aerospaceTerminalZ};DrawCube(terminal,28,12,48,lit(LIGHTGRAY,terminal));Vector3 glass{terminal.x+14.1f,terminal.y,terminal.z};DrawCube(glass,.2f,6,44,lit(SKYBLUE,glass));pavement(aerospaceStandX,aerospaceStandZ,18,2,YELLOW);pavement(aerospaceRunwayX,2900,1,20,YELLOW);pavement(5550,2900,40,.5f,YELLOW);}
 if(std::abs(cam.position.z-aerospaceTerminalZ)<900){
  // Ground support staging area, clear of the runway and shuttle stand.
  if(!recoveryApronOccupied)for(int i=0;i<3;++i){auto pose=supportVehiclePose(float(std::fmod(GetTime(),40.0)),i);Vector3 v{pose.x,aerospaceRunwayElevation+.85f,pose.z};DrawCube(v,2.5f,1.7f,4.5f,lit(i==0?ORANGE:RAYWHITE,v));DrawCube({v.x,v.y+.45f,v.z-1.3f*std::cos(pose.heading)},2.2f,.65f,.9f,lit(SKYBLUE,v));}
 }
 if(std::abs(cam.position.z-aerospaceStagingZ)<900){
  // Mark the staging bay without putting obstacles in the tow corridor.
  auto mark=[&](float x,float z,float w,float d){Vector3 q{x,aerospaceRunwayElevation+.52f,z};DrawCube(q,w,.03f,d,lit(YELLOW,q));};
  for(float z:{aerospaceStagingZ-15,aerospaceStagingZ+15})mark(aerospaceStagingX,z,13,.35f);
  for(float x:{aerospaceStagingX-6.5f,aerospaceStagingX+6.5f})mark(x,aerospaceStagingZ,.3f,30);
 }
 if(dark)for(int i=0;i<10;++i){float z=aerospaceRunwayNorth-20-i*25;if(std::abs(z-cam.position.z)<1200)DrawSphereEx({aerospaceRunwayX,aerospaceRunwayElevation+.2f,z},.22f,5,5,WHITE);}
 }
 if(std::hypot(cam.position.x-runwayX,cam.position.z-runwayZ)>1500)return;
 auto strip=[&](float x,float z,float w,float d,Color c){for(float a=-d/2;a<d/2;a+=4){float len=std::min(4.f,d/2-a);auto p=terrain.point({x/S,(z+a+len/2)/S},.08f);Vector3 q{p.x,p.y,p.z};DrawCube(q,w,.12f,len,lit(c,q));}};
 for(auto r:airportSurfaces)strip(r.x,r.z,r.width,r.length,r.x==runwayX?DARKGRAY:GRAY);
 // Taxi guidance and parking stands, painted flush with the pavement.
 Color taxi{235,190,35,255};
 strip(taxiX,runwayCenter,.25f,runwayLength-20,taxi);
 for(float z:{northExit,runwayZ,southExit})strip(runwayX-25,z,20,.25f,taxi);
 for(int i=-2;i<=2;++i){float z=runwayZ+i*32.f;strip(runwayX-65,z,48,.3f,taxi);strip(runwayX-83,z,.4f,12,RAYWHITE);}
 auto building=[&](float x,float z,float w,float d,float h,Color c){auto p=terrain.point({x/S,z/S});Vector3 q{p.x,p.y+h/2,p.z};DrawCube(q,w,h,d,lit(c,q));};
 building(runwayX-112,runwayZ,22,150,9,LIGHTGRAY);
 building(runwayX-100,runwayZ,2,146,5,SKYBLUE);

 building(runwayX-112,runwayZ+105,10,10,18,LIGHTGRAY);
 auto tower=terrain.point({(runwayX-112)/S,(runwayZ+105)/S},19.f);Vector3 tq{tower.x,tower.y,tower.z};DrawCube(tq,15,4,15,lit(GRAY,tq));
 for(int i=-2;i<=2;++i)building(runwayX-94,runwayZ+i*32.f,12,3,3,LIGHTGRAY);
 for(float z=northExit;z<southExit;z+=24)strip(runwayX,z,.45f,8,RAYWHITE);
 for(float z:{runwayNorth+10,runwaySouth-10})for(int i=-4;i<=4;++i)strip(runwayX+i*2.5f,z,1,6,RAYWHITE);
 if(dark){
 auto lamp=[&](float x,float z,Color c,float lift=.16f){if(std::hypot(x-cam.position.x,z-cam.position.z)>950)return;auto p=terrain.point({x/S,z/S},lift);DrawSphereEx({p.x,p.y,p.z},.16f,5,5,c);};
 for(float z=northExit;z<=southExit;z+=40){for(float side:{-1.f,1.f})lamp(runwayX+side*runwayWidth/2,z,WHITE);lamp(taxiX-7,z,BLUE);lamp(taxiX+7,z,BLUE);lamp(taxiX,z,GREEN,.12f);}
 for(int i=-12;i<=12;i+=3){lamp(runwayX+i,runwayNorth+2,GREEN);lamp(runwayX+i,runwaySouth-2,RED);}
 for(int i=0;i<5;++i)lamp(runwayX,runwayNorth-20-i*15,WHITE);
 lamp(runwayX-112,runwayZ+105,RED,22.f);
 }
}
