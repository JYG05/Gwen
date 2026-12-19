#pragma once
#include "../turn/sculpt.h"
namespace Lift {
struct JointLine {
 // Angles measured outwards from the vertical. O is the shoulder socket.
 // Keep the accepted hand pivot and both projected limb axes independent
 // of sleeve folds. In Drawing the historic field "elbow" is a cloth cusp.
 Pt O,E,W,U,V,F,A,exit;
 double angle,fore,visible,exitOffset,armT;
 static constexpr double length=69.75;
 Pt at(double down,double across=0.)const {return O+U*down+V*across;}
 Pt local(Pt p)const{return {(p-O).dot(U),(p-O).dot(V)};}
 JointLine(const Drawing& a) {
   O=a.shoulder;W=a.wrist;
   double s=sat(a.u/smooth(30./75.));
   // Ease the upper arm out first. The wrist leads the second part.
   angle=21.36+11.05*(1.-pow(1.-s,3.7))+1.95*s;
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
   armT=s;
 }
};
struct Mantle:JointLine {
 Stroke skinOut,skinIn,top,outer,insideBand,frill,edging,glint,ribbon,petal1,petal2,ridge;
 Pt outerCorner,innerCorner,seal;double center;
 Path band,skin;
 Mantle(const Drawing& a):JointLine(a),band(a.inner),skin(a.armTop) {
   auto p=[&](double t,double z){return at(t,z);};

   Pt yoke=a.armTop;
   outerCorner=p(25.6,-13.65);innerCorner=p(25.6,11.8);
   Pt peak=p(5.3,-14.05);
   skinOut=Stroke(yoke,yoke+Pt{11.65,1.9},peak-U*8.46,peak);
   skinOut.to(peak+U*6.4,p(19.2,-13.44),outerCorner);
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
        .to(p(39.16,-19.57),a.root-Pt{.95,6.51},a.root);
   Pt v=p(37.1,15.46);
   insideBand=Stroke(innerCorner,p(28.3,12.42),p(34.84,16.28),v);
   insideBand.to(p(40.37,16.52),a.inner-Pt{1.87,2.21},a.inner);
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
