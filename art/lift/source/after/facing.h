#pragma once
namespace Lift {
inline void Rise::cup(const Drawing& a,const Drawing& b){
 // Correspondences in drawing order from the ulnar wrist, around the
 // little, ring, middle, and index fingertips, along the web and thumb.
 // The final camera-space offsets are authored for this chibi character.
 const Pose aim(false,75);
 auto target=[&](Pt q){return Pt{q.dot(dir(aim.roll)),q.dot(perp(dir(aim.roll)))};};
 double s=f;
 auto evolve=[&](Pt from,Pt prev,Pt out,double thumb=0.){
    Pt q=a.local(from),p=b.local(prev),z=target(out);
    Pt vel=q-p;
    double m=mix(.535,.72,thumb),l=mix(.916,.978,thumb);
    Pt mid=mix(q,z,m);
    // Keep proximal length steady as the palm tips out of view. The
    // finger shafts retain volume at the last three-quarter turn.
    mid.y+=1.38*::edge(13.,42.,q.x)*(1.-thumb);
    double weight=::edge(30.,36.,s);
    Pt x=key(s,{{29,p},{30,q},{43,mid},{58,mix(q,z,l)},{75,z},{76,z}});
    double impulse=max(0.,s-30.)*bell((s-30.)/2.5);
    x=x+Pt{vel.x-slope(vel.x,(mid.x-q.x)/13.),vel.y-slope(vel.y,(mid.y-q.y)/13.)}*(impulse*.53);
    return world(x);
 };
 Stroke finalHand({5.94,7.17},{8.92,4.52},{12.21,3.54},{16.85,3.19});
 finalHand.to({21.04,2.88},{25.15,2.46},{28.62,1.63})
   .to({30.45,1.23},{32.31,.78},{33.92,.17})
   .to({35.62,-.48},{37.31,-1.16},{38.87,-1.92})
   .to({40.32,-2.61},{41.58,-3.29},{42.63,-3.96})
   .to({44.61,-5.24},{46.3,-6.47},{47.85,-7.76})
   .to({49.91,-9.43},{51.96,-11.22},{53.67,-12.65})
   .to({55.61,-13.43},{57.11,-14.98},{56.75,-16.53})
   .to({56.43,-17.97},{55.16,-18.96},{53.82,-18.56})
   .to({53.42,-20.47},{51.13,-21.03},{48.72,-20.46})
   .to({45.21,-19.93},{41.86,-18.57},{38.14,-18.36})
   .to({34.03,-18.14},{30.43,-18.02},{27.44,-18.29})
   .to({26.19,-18.48},{24.97,-18.82},{23.99,-19.36})
   .to({26.79,-19.81},{30.45,-20.48},{31.94,-22.73})
   .to({33.38,-24.94},{31.24,-26.73},{28.23,-25.99})
   .to({24.1,-24.99},{19.54,-23.53},{15.15,-22.55})
   .to({6.52,-20.68},{-1.11,-16.51},{-6.04,-8.25});
 auto transfer=[&](const Stroke& x,const Stroke& y,const Stroke& z,bool hand=false){
   Stroke out;check(x.parts.size()==z.parts.size(),"hand landmarks");
   for(size_t j=0;j<x.parts.size();++j){
      auto& p=x.parts[j];auto& u=y.parts[j];auto& q=z.parts[j];
      double wt=hand&&j>=12?1:0;
      auto m=[&](Pt g,Pt h,Pt v){return evolve(g,h,v,wt);};
      out.parts.push_back({j?out.end():m(p.a,u.a,q.a),m(p.b,u.b,q.b),m(p.c,u.c,q.c),m(p.d,u.d,q.d)});
   }
   return out;
 };
 knuckle=transfer(a.knuckle,b.knuckle,finalHand,true);
 wl=knuckle.start();wr=knuckle.end();
 Stroke wristTarget(finalHand.end(),{-6.11,-3.55},{-1.28,4.13},finalHand.start());
 wristline=transfer(a.wristline,b.wristline,wristTarget);
 wristline.parts[0].a=wr;wristline.parts[0].d=wl;
 // Short seams in the stacked pads. No palm creases or nail outlines.
 auto& h=finalHand.parts;
 Stroke gp(h[4].d,{45.2,-5.94},{47.25,-8.12},{46.26,-9.64});
 gp.to({45.45,-10.88},{41.97,-9.27},{39.12,-8.08})
   .to({36.63,-7.02},{33.76,-6.14},{30.17,-5.84});
 Stroke m1(h[6].d,{53.31,-14.51},{51.47,-15.27},{49.55,-14.8});
 m1.to({47.98,-14.39},{45.66,-13.31},{43.04,-12.44})
    .to({39.53,-11.29},{36.64,-10.52},{33.37,-10.04});
 Stroke m2(h[8].d,{51.11,-18.28},{49.13,-17.16},{46.54,-16.36});
 m2.to({44.15,-15.63},{41.3,-14.94},{38.52,-14.69});
 lastGap=transfer(a.lastGap,b.lastGap,gp);
 seam1=transfer(a.seam1,b.seam1,m1);
 seam2=transfer(a.seam2,b.seam2,m2);
 lastGap.parts[0].a=knuckle.parts[4].d;seam2.parts[0].a=knuckle.parts[8].d;seam1.parts[0].a=knuckle.parts[6].d;
 gapOpacity=mix(a.gapOpacity,.76,lifted);midOpacity=mix(a.midOpacity,.94,lifted);
 lowerOpacity=mix(a.lowerOpacity,.89,lifted);thumbOpacity=0;turn=1;
 up=mix(a.up,1.,::edge(30.,34.,s));orient=mix(a.orient,pi*171./180.,::edge(29.,64.,s));
 web=knuckle.parts[12].d;palm=knuckle.parts[0].d;
 middle=knuckle.parts[7].d;ring=knuckle.parts[5].d;outerIndex=knuckle.parts[9].d;
 // Arm and cuff share both endpoints. These two cubic sides run into
 // the very same wrist seam as the hand contour, including at the apex.
 auto side=[&](Pt p,Pt q,double amount,double slope,Pt old,Pt old2){
    Pt dir=unit(q-p);double l=(q-p).len();
    Pt s1=dir*l*.317+perp(dir)*amount,s2=dir*l*.311-perp(dir)*slope;
    double v=::edge(30.,42.,s);
    auto scale=[&](Pt k,Pt t){return mix(k,t,v);};
    return Stroke(p,p+scale(old,s1),q-scale(old2,s2),q);
 };
 braceA=side(sleeveL,wl,1.21+lifted*2.7,.66-2.37*lifted,{12.35,2.24},{9.72,2.52});
 braceB=side(sleeveR,wr,-.96-2.36*lifted,-.63+2.03*lifted,{8.27,5.73},{7.55,3.54});
 static const Pt end[5][3]={
  {{8.31,-14.91},{20.5,-21.2},{28.56,-22.99}},
  {{22.31,-14.51},{36.91,-16.14},{50.13,-18.76}},
  {{23.9,-9.79},{39.41,-12.58},{54.32,-16.28}},
  {{23.25,-5.81},{38.07,-8.87},{49.15,-12.01}},
  {{23.58,-1.29},{34.83,-3.85},{43.08,-7.68}}
 };
 for(int i=0;i<5;i++){
    auto p=a.finger[i],r=b.finger[i];
    auto pos=[&](Pt m,Pt n,int j){return evolve(m,n,end[i][j],i==0);};
    finger[i]={pos(p.base,r.base,0),pos(p.knuckle,r.knuckle,1),pos(p.pad,r.pad,2),mix(p.depth,i==0?-12.8:(i-2.5)*7.3,lifted),p.radius,false};
 }
 thumb=finger[0].pad;
}
}
