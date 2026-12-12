static void drawAircraftLights(const eleeveon::engine::AviationLights& l,float wing,float tail,float nose){
 auto lamp=[](Vector3 p,Color c,float r){DrawSphereEx(p,r,5,5,c);};
 if(l.navigation){lamp({-wing,0,0},RED,.13f);lamp({wing,0,0},GREEN,.13f);lamp({0,0,-tail},WHITE,.12f);}
 if(l.beacon){lamp({0,.68f,0},RED,.16f);lamp({0,-.65f,0},RED,.13f);}
 if(l.strobe){lamp({-wing,0,-.3f},WHITE,.22f);lamp({wing,0,-.3f},WHITE,.22f);}
 if(l.landing){lamp({-1.3f,0,.9f},WHITE,.18f);lamp({1.3f,0,.9f},WHITE,.18f);}
 if(l.taxi)lamp({0,-.45f,nose-.5f},WHITE,.15f);
 if(l.cabin){for(int i=-2;i<=2;++i){lamp({-.66f,.24f,i*.65f},GOLD,.09f);lamp({.66f,.24f,i*.65f},GOLD,.09f);}}
}
