#pragma once
#include "../after/surface.h"
namespace Lift {
struct Bones {
 // Angles measured outwards from the vertical. O is the shoulder socket.
 // Keep the accepted hand pivot and both projected limb axes independent
 // of sleeve folds. In Drawing the historic field "elbow" is a cloth cusp.
 Pt O,E,W,U,V,F,A,exit;
 double angle,fore,visible,exitOffset,armT;
 static constexpr double length=69.75;
 Pt at(double down,double across=0.)const {return O+U*down+V*across;}
 Pt local(Pt p)const{return {(p-O).dot(U),(p-O).dot(V)};}
 Bones(const Drawing& a) {
   O=a.shoulder;W=a.wrist;
   double s=sat(a.u/smooth(30./75.));
   // Ease the upper arm out first. The wrist leads the second part.
   angle=21.36+11.05*(1.-pow(1.-s,3.7))+1.95*s;
   if(a.f>30)angle=spline(a.f,{{29,34.25402},{30,34.36},{33,34.9},{36,36.03},{39,38.39},{42,42.01},{46,48.14},{50,54.89},{54,61.27},{58,66.84},{62,70.78},{66,73.5},{70,75.71},{75,76.96},{76,76.96}});
   U=dir((90.-angle)*pi/180.); V=perp(U);
   E=at(length);F=unit(W-E);A=perp(F);
   fore=atan2(F.x,F.y)*180./pi;
   double trail=-1.; Pt last=a.drape;
   // Find where the actual elbow-wrist axis emerges through the curved
   // aperture. The midpoint of the two ends of the cuff is not that point.
   auto opening=a.rim.path();
   for(auto const& p:opening.pts){
      Pt seg=p-last;double t=cross(F,seg);
      if(abs(t)>1e-10){
        double r=cross(last-E,seg)/t,v=cross(last-E,F)/t;
        if(v>=0.&&v<=1.&&r>0&&r<(W-E).len())trail=max(trail,r);
      }
      last=p;
   }
   check(trail>0,"forearm must emerge through aperture");
   exit=E+F*trail;visible=(W-exit).len();
   exitOffset=A.dot((a.sleeveL+a.sleeveR)*.5-E);
   armT=edge(31.,75.,a.f);
 }
};
struct Yoke:Bones {
 Stroke skinOut,skinIn,top,outer,insideBand,frill,edging,glint,ribbon,petal1,petal2,ridge;
 Pt outerCorner,innerCorner,seal;double center;
 Path band,skin;
 Yoke(const Drawing& a):Bones(a),band(a.inner),skin(a.armTop) {
   auto p=[&](double t,double z){return at(t,z);};

   Pt yoke=a.armTop;
   outerCorner=p(25.6,-13.65);innerCorner=p(25.6,11.8);
   Pt peak=p(5.3+3.45*armT,-14.05-.35*armT);
   skinOut=Stroke(yoke,yoke+mix(Pt{11.65,1.9},Pt{5.49,-.8},armT),peak-U*(8.46-3.10*armT),peak);
   skinOut.to(peak+U*(6.4-1.6*armT),p(19.2,-13.44),outerCorner);
   skinIn=Stroke({457.94,409.22},{459.88,412.69},innerCorner-U*6.12,innerCorner);
   top=Stroke(innerCorner,p(21.86,5.75),p(21.35,-7.94),outerCorner);
   double start=0,stop=1;
   for(int i=0;i<32;++i){
      double t=(start+stop)*.5;
      if(local(top.parts[0].at(t)).y>0.)start=t;else stop=t;
   }
   center=local(top.parts[0].at((start+stop)*.5)).x;
   skin=skinOut.path();skin.join(top.path(),true).join(skinIn.path(),true);
   skin.c({455.3,404.4},{451.1,400.5},{446.2,397.72}).ln(yoke);
   // Track a single cloth join on either side of the sleeve.
   Pt a1=p(31.3,-15.58),a2=p(36.8,-16.96);
   outer=Stroke(outerCorner,p(26.4,-15.21),p(29.85,-16.95),a1);
   outer.to(p(32.20,-17.32),p(35.64,-18.95),a2)
        .to(p(39.16,-19.57+.89*armT),a.root-mix(Pt{.95,6.51},U*3.89+V*1.72,armT),a.root);
   Pt v=p(37.1,15.46);
   insideBand=Stroke(innerCorner,p(28.3,12.42),p(34.84,16.28),v);
   insideBand.to(p(40.37,16.52),a.inner-mix(Pt{1.87,2.21},U*2.8+V*1.44,armT),a.inner);
   frill=a.armhole;
   band=top.path();band.join(outer.path()).join(frill.path(),true).join(insideBand.path(),true);
   edging=Stroke(p(29.7,13.5),p(24.47,6.54),p(24.58,-7.46),p(29.74,-15.1));
   glint=Stroke(p(35.5,15.),p(29.41,7.63),p(29.86,-4.32),p(32.4,-9.6));
   ribbon=Stroke(p(43.7,16.04),p(37.65,10.43),p(34.51,4.29),p(34.72,-6.29));
   ridge=Stroke(p(30.73,-14.13),p(35.73,-9.27),p(37.86,-9.27),p(40.88,-14.28));
   seal=p(34.41,-11.69);
   petal1=Stroke(p(25.21,-10.56),p(29.19,-10.97),p(31.27,-7.86),p(34.93,-5.88));
   petal1.to(p(39.47,-6.17),a.root-U*7.26+V*1.93,a.root-U*3.48+V*.17);
   petal2=Stroke(p(28.63,-12.07),p(31.23,-10.74),p(33.23,-9.51),p(34.82,-8.34));
   petal2.to(p(36.75,-8.97),p(37.12,-10.71),p(38.26,-12.04))
         .to(p(36.32,-13.21),p(33.28,-13.88),p(32.45,-14.32))
         .to(p(31.13,-13.85),p(30.39,-12.70),p(28.63,-12.07));
 }
};
}
namespace Lift {
// Everything is drawn on the same 820-unit exposure. Keep the approved
// 30th pose as the boundary condition. The elbow, aperture, palm and all
// ten sleeve control points are unambiguously attached to this gesture.
struct Exposure: Rise {
 Exposure(int n):Rise(n){
   if(n==30){
      Yoke y(*this);topKnot=y.outerCorner;lowKnot=y.innerCorner;
      upper=y.skinOut;cap=y.top;armpit=lower=y.skinIn;
      arcs=y.insideBand;crestBand=y.outer;
      return;
   }
   Bones bones(*this);
   static const Drawing a(30),b(29);
   static const Bones before(b),start(a);
   double k=n-30.,hold=2.28*tanh(k/2.28)*(1.-::edge(35.,56.,n)),bloom=::edge(30.,71.,n);
   // The three scallops are carried around the humerus in order. The
   // tangent of the preceding drawing dissipates as the weight settles.
   auto locate=[&](Pt p,Pt q,Pt to) {
      auto P=start.local(p),Q=before.local(q);Pt u=mix(P,to,bloom)+(P-Q)*hold;
      return bones.at(u.x,u.y);
   };
   Pt seam[10]={{42.42,19.86},{39.21,14.73},{42.88,10.39},{39.92,5.51},
     {44.29,1.68},{44.32,-3.22},{40.47,-6.47},{44.75,-9.41},{46.53,-14.68},{46.69,-17.83}};
   auto knots=[&](const Stroke& c,int idx){
      if(!idx)return c.start();
      auto u=c.parts[(idx-1)/3];return idx%3==1?u.b:(idx%3==2?u.c:u.d);
   };
   for(int i=0;i<10;i++)seam[i]=locate(knots(a.armhole,i),knots(b.armhole,i),seam[i]);
   inner=seam[0];root=seam[9];
   armhole=Stroke(inner,seam[1],seam[2],seam[3]);
   for(int i=4;i<10;i+=3)armhole.to(seam[i],seam[i+1],seam[i+2]);
   // Anchor both ends of the feathered band on the new grip and fold.
   Yoke y(*this);topKnot=y.outerCorner;lowKnot=y.innerCorner;
   upper=y.skinOut;cap=y.top;armpit=lower=y.skinIn;
   arcs=y.insideBand;crestBand=y.outer;
   auto next=[&](Pt p,Pt q,Pt f39,Pt f50,Pt f62,Pt end){
     return key(n,{{29,q},{30,p},{39,f39},{50,f50},{62,f62},{75,end},{76,end}});
   };
   // Upper edge, eased out before tension pulls the hanging outer edge
   // inward. The arm is inside this complete contour all the way to exit.
   auto v0=a.crown.parts[0],v1=b.crown.parts[0];
   Pt t=next(v0.b-v0.a,v1.b-v1.a,{9.63,3.98},{8.9,1.31},{8.02,.08},{7.26,-.46});
   Pt mid=next(v0.d,v1.d,{535.,428.84},{531.43,411.58},{530.14,393.26},{529.65,385.47});
   Pt drag=next(v0.d-v0.c,v1.d-v1.c,{11.74,2.61},{9.24,-.56},{7.18,-2.16},{6.58,-2.9});
   Pt lipControl=crown.parts[1].c;
   crown=Stroke(root,root+t,mid-drag,mid);
   crown.to(mid+drag,lipControl,lip);
   auto l0=a.throat.parts[0],l1=b.throat.parts[0];
   Pt bend=next(l0.b-l0.a,l1.b-l1.a,{10.97,16.77},{4.66,16.47},{-1.98,17.33},{-4.9,17.73});
   Pt toward=next(l0.c,l1.c,{482.64,498.28},{479.87,491.8},{476.9,488.24},{475.58,487.10});
   throat=Stroke(inner,inner+bend,toward,drape);
   flute.parts[0].a=armhole.parts[1].d+Pt{1.15,1.21};
   flute.parts[0].b=flute.start()+mix(Pt{13.49,13.21},Pt{7.1,4.26},lifted);
   // Optical centre of the facing cuff projected onto the forearm.
   // Adjust both rails together only between the two shared end seams.
   auto midpoint=[&](double u){return (braceA.parts[0].at(u)+braceB.parts[0].at(u))*.5;};
   double offset=(midpoint(.5)-bones.E).dot(bones.A);
   Pt shift=bones.A*(-.86*offset*::edge(30.,41.,n));
   for(auto* rail:{&braceA,&braceB}){
      auto& c=rail->parts[0];c.b=c.b+shift;c.c=c.c+shift;
   }
 }
};
}
