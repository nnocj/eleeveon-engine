// Included inside labadi namespace. Globe is a bounded 2D overlay, not a second world simulation.
static void drawPlanetaryGlobe(float px,float pz){
 using namespace eleeveon::engine::planet;
 Planet planet; auto player=atlasToGeo(planet,px,pz);
 static double lonOffset=0,latOffset=0;
 if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)){auto delta=GetMouseDelta();lonOffset=std::remainder(lonOffset-delta.x*.008,2*pi);latOffset=std::clamp(latOffset+delta.y*.008,-pi,pi);}
 if(IsKeyPressed(KEY_HOME)){lonOffset=latOffset=0;}
 auto view=frame(planet,{std::clamp(player.lat+latOffset,-pi/2,pi/2),std::remainder(player.lon+lonOffset,2*pi),0});
 float r=std::min(GetScreenWidth(),GetScreenHeight())*.31f,cx=GetScreenWidth()*.5f,cy=GetScreenHeight()*.5f;
 DrawRectangle(0,0,GetScreenWidth(),GetScreenHeight(),Color{8,15,28,245});
 DrawCircle(int(cx),int(cy),r+4,Color{70,125,175,255}); DrawCircle(int(cx),int(cy),r,Color{24,76,116,255});
 // Bounded screen-space globe sampling: no global terrain allocation.
 const int step=4;
 for(int sy=-int(r);sy<int(r);sy+=step)for(int sx=-int(r);sx<int(r);sx+=step){
  double u=(sx+step*.5)/r,v=(sy+step*.5)/r,q=1-u*u-v*v;
  if(q<.035)continue;
  auto direction=view.east*u+view.south*v+view.up*std::sqrt(q);
  auto rgb=geographyColour(geography(geographic(planet,direction*planet.radius)));
  Color color{static_cast<unsigned char>(rgb.r),static_cast<unsigned char>(rgb.g),static_cast<unsigned char>(rgb.b),255};
  DrawRectangle(int(cx)+sx,int(cy)+sy,step,step,color);
 }
 auto project=[&](Geo g){return globeProject(planet,view,g);};
 auto line=[&](Vec a,Vec b,Color c){if(a.z>=0&&b.z>=0)DrawLineV({cx+float(a.x)*r,cy+float(a.y)*r},{cx+float(b.x)*r,cy+float(b.y)*r},c);};
 for(int lat=-75;lat<=75;lat+=15)for(int lon=-180;lon<180;lon+=3)line(project({lat*pi/180,lon*pi/180,0}),project({lat*pi/180,(lon+3)*pi/180,0}),Color{75,130,155,255});
 for(int lon=-180;lon<180;lon+=15)for(int lat=-90;lat<90;lat+=3)line(project({lat*pi/180,lon*pi/180,0}),project({(lat+3)*pi/180,lon*pi/180,0}),Color{75,130,155,255});
 for(const auto& coast:eleeveon::engine::worldCoasts())for(size_t i=0;i<coast.size();++i){auto a=coast[i],b=coast[(i+1)%coast.size()];line(project(atlasToGeo(planet,a.x*S,a.z*S)),project(atlasToGeo(planet,b.x*S,b.z*S)),LIME);}
 for(const auto& continent:continents){auto q=project({continent.latitude,continent.longitude,0});if(q.z>.2){int xx=int(cx+q.x*r),yy=int(cy+q.y*r);DrawCircle(xx,yy,3,continent.inhabited?GOLD:LIGHTGRAY);DrawText(continent.name,xx+5,yy-5,12,RAYWHITE);}}
 auto here=project(player);if(here.z>=0)DrawCircle(int(cx+here.x*r),int(cy+here.y*r),4,YELLOW);
 DrawText("ZEVOTU / PLANETARY GLOBE",20,20,22,RAYWHITE);
 DrawText("Hold Ctrl+G | Left drag: rotate | Home: recenter",20,GetScreenHeight()-36,14,RAYWHITE);
 DrawText(TextFormat("Radius %.0f km | Developed atlas 32 km2 | 6 continents",planet.radius/1000),20,50,16,RAYWHITE);
}
