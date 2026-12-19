#pragma once
// Use the compiled deformer bindings, not the motion clock's requested
// angle, for the measurements. Read both vertex orientation and pixels.
static void checkStellar(Player& p){
 using namespace RegistrationTests;
 constexpr int s=320;
 require(p.load(s),"stellar validation density");
 vector<Pixel> buf(s*s),plain(s*s),prior(s*s);
 int tested=0;
 double angleError=0,radiusChange=0,maxChange=0,faceDelta=0;
 for(int hand:{1,-1}){
   Motion m;
   m.rng.seed(731);m.resetAt(Stand,0,{},false);
   require(m.touchBody(0,hand),"summon from standing");
   double previous=0;
   for(int f=0;f<=294;++f){
     double now=f/60.;
     if(f==69||f==78||f==98)require(m.stellar.spin(now),"queue turns");
     if(f==236)require(m.touchBody(now,hand),"manual withdrawal");
     require(m.update(now,false)==Stand,"one continuous standing clock");
     Controls c=m.frame(now);
     p.draw(buf.data(),s,c);
     if(c.orbSize>.03f){
       Surface surface(p,c);
       auto a=surface.at(RigInstrument,196,196);
       auto b=surface.at(RigInstrument,196,16);
       double angle=atan2(b.x-a.x,a.y-b.y)*180/3.141592653589793;
       if(angle<-.02)angle+=360;
       if(previous>300&&angle<1)angle+=360;
       double requested=360*c.orbit;
       angleError=max(angleError,abs(remainder(angle-requested,360)));
       radiusChange=max(radiusChange,abs(distance(a,b)/c.orbSize-180.*128.16/392));
       double palmX=hand>0?666.5:150+12*(1-c.orbSize);
       require(abs(a.x-palmX)<.1,"instrument tracks the chosen palm");
       require(distance({a.x*s/820,a.y*s/820},p.orb)<.08,"touch surface on actual pivot");
       require(p.onOrb(p.orb.x,p.orb.y)&&!p.onOrb(p.orb.x+2*p.orbRadius,p.orb.y),"orb hit radius");
       require(angle>=previous-.04&&angle-previous<5.4,"smooth clockwise drive");
       if(f==104)require(abs(angle-120)<.1,"Sol vertical");
       if(f==139)require(abs(angle-240)<.3,"Luna vertical");
       if(f==174)require(abs(angle-360)<.1,"Astra vertical");
       previous=angle;
     }else if(c.orbSize==0)require(p.orbRadius==0,"no hidden click target");
     if(f%8==0){
       p.useActive=false;p.draw(plain.data(),s,c);p.useActive=true;
       require(plain==buf,"stellar transparent-triangle culling");
       Params body=m.body(Stand,now);
       p.draw(plain.data(),s,body);
       // All original hair and face pixels inside the framing horns.
       for(int y=16;y<140;++y)for(int x=100;x<216;++x)
         if(plain[y*s+x]!=buf[y*s+x])faceDelta++;
     }
     if(f>0){
       double delta=0;
       for(int i=0;i<s*s;i++){
         if((buf[i]>>24)>24)require(i>s&&i<s*(s-1)&&i%s&&i%s<s-1,"unclipped stellar scene");
         for(int sh=0;sh<=24;sh+=8)
           delta+=abs(int(buf[i]>>sh&255)-int(prior[i]>>sh&255));
       }
       maxChange=max(maxChange,delta/(4.*255*s*s));
     }
     prior=buf;++tested;
   }
   require(!m.stellar.active()&&abs(previous-360)<.03,"three strokes then complete withdrawal");
   p.draw(plain.data(),s,m.body(Stand,294./60));
   require(plain==buf,"exact return to original standing drawing");
 }
 printf("Stellar: %d frames, angle error %.5f deg, radius error %.4f, face changes %.0f, max frame delta %.5f.\n",
        tested,angleError,radiusChange,faceDelta,maxChange);
 require(angleError<.01&&radiusChange<.12&&faceDelta==0&&maxChange<.028,"stellar registration and continuity");
 // The 392 px artwork has no solid metal beyond a 58 px radius in
 // model space. Check the entire swept disc against the original hair.
 require(p.load(820),"native hair silhouette");
 vector<Pixel> ink(820*820);
 p.draw(ink.data(),820,Params(0));
 for(int hand:{1,-1}){
   double clearance=1e3;
   for(int i=1;i<=24;i++)for(int sign:{-1,1}){
     Params c;c.hand=hand;c.summon=1;c.orbSize=i/24.f;c.floatY=sign;
     auto centre=Surface(p,c).at(RigInstrument,196,196);
     int x0=int(centre.x),y0=int(centre.y);
     for(int y=y0-79;y<=y0+79;y++)for(int x=x0-79;x<=x0+79;x++){
       if((ink[y*820+x]>>24)<100)continue;
       clearance=min(clearance,hypot(x+.5-centre.x,y+.5-centre.y)-58.*c.orbSize);
     }
   }
   printf("Palm %d: minimum clearance to hair %.2f model pixels.\n",hand,clearance);
   require(clearance>5.5,"rotating metal clears hair");
 }
}
