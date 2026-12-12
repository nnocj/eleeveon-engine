// Outer ocean only: the existing terrain and collision patch is untouched.
static double curvedOceanHeight(eleeveon::engine::planet::Planet planet,double centerX,double centerZ,double x,double z,double baseHeight=-1,double inner=2250,double transition=1500){
 using namespace eleeveon::engine::planet;
 double e=x-centerX,s=z-centerZ;
 double edge=std::max(std::abs(e),std::abs(s));
 double t=std::clamp((edge-inner)/transition,0.,1.);
 t=t*t*(3-2*t);
 return baseHeight+surfaceDrop(planet,std::hypot(e,s))*t;
}
static void drawPlanetaryOceanExtension(Color color){
 using namespace eleeveon::engine::planet;
 Planet planet;
 constexpr int segments=32;
 constexpr double radii[]={2250,2750,3500,4500,6000,8000,11000};
 auto vertex=[&](double radius,int i){double a=2*pi*i/segments;double c=std::cos(a),s=std::sin(a),m=std::max(std::abs(c),std::abs(s));double x=2000+radius*c/m,z=2000+radius*s/m;return Vector3{float(x),float(curvedOceanHeight(planet,2000,2000,x,z)),float(z)};};
 for(unsigned k=0;k+1<sizeof(radii)/sizeof(radii[0]);++k)for(int i=0;i<segments;++i){auto a=vertex(radii[k],i),b=vertex(radii[k],i+1),c=vertex(radii[k+1],i+1),d=vertex(radii[k+1],i);DrawTriangle3D(a,b,c,color);DrawTriangle3D(a,c,d,color);}
}
// Local recovery-ocean mesh centred on the capsule so splashdowns preserve a
// curved horizon even when the camera is far from the main map centre.
static void drawCurvedRecoveryOcean(Vector3 center,Color color){
 using namespace eleeveon::engine::planet;
 Planet planet;
 constexpr int segments=48;
 constexpr double radii[]={0,120,260,450,700,1000,1450,2050,2850,3900,5300,7000,9200};
 auto vertex=[&](double radius,int i){double a=2*pi*i/segments;double x=center.x+radius*std::cos(a),z=center.z+radius*std::sin(a);return Vector3{float(x),float(curvedOceanHeight(planet,center.x,center.z,x,z,center.y,520,1100)),float(z)};};
 for(unsigned k=0;k+1<sizeof(radii)/sizeof(radii[0]);++k){
  for(int i=0;i<segments;++i){
   auto a=vertex(radii[k],i),b=vertex(radii[k],i+1),c=vertex(radii[k+1],i+1),d=vertex(radii[k+1],i);
   DrawTriangle3D(a,b,c,color);
   DrawTriangle3D(a,c,d,color);
  }
 }
}
