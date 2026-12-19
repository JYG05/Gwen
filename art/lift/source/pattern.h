#pragma once
#include "math2d.h"
#include <map>
namespace Lift {
// Project the original 820-unit shoulder/wrist arc. The garment's material
// stations keep their identities through occlusion. Every junction is shared.
struct Cubic {
  Pt a,b,c,d;
  Pt at(double t)const{double s=1.-t;return a*(s*s*s)+b*(3*s*s*t)+c*(3*s*t*t)+d*(t*t*t);}
  Pt tan(double t)const{double s=1.-t;return ((b-a)*(s*s)+(c-b)*(2.*s*t)+(d-c)*(t*t))*3.;}
};
struct Stroke{
  vector<Cubic> parts;
  Stroke()=default;
  Stroke(Pt a,Pt b,Pt c,Pt d){parts.push_back({a,b,c,d});}
  Pt start()const{return parts.front().a;}
  Pt end()const{return parts.back().d;}
  Stroke& to(Pt b,Pt c,Pt d){parts.push_back({end(),b,c,d});return *this;}
  Path path()const{
    Path p(start());
    for(const auto& c:parts)for(int j=1;j<=48;j++)p.ln(c.at(j/48.));
    return p;
  }
};
struct Tip {Pt base,knuckle,pad;double depth,radius;bool hidden;};
struct Drawing:Pose{
 double t,h,k;
 Pt armTop,armBottom,topKnot,lowKnot,inner,root,lip,drape,crest,elbow,waist,insideCurl,lowerCurl,returnPt,toe,tipRoll,heel,under,flare,sleeveL,sleeveR;
 Pt wl,wr,palm,thumb,web,middle,cleft,ring,outerIndex;
 Stroke body,upper,lower,cap,armhole,crown,side,rim,edge,back,fold,lining,hem,rolled,curlTip,throat,wrapped,knuckle,thumbLine,seam1,seam2,wristline,braceA,braceB;
 array<Tip,5> finger;
 Drawing(int num):Pose(false,num){
   check(num>=0&&num<=15,"review batch");
   t=u/smooth(15./75.);
   h=t*(.72+.28*t); // free hem follows the pull at the cuff
   k=t*(.89+.11*t);
   auto Q=[&](double x,double y,double X,double Y){return mix(Pt{x,y},Pt{X,Y},t);};
   auto H=[&](double x,double y,double X,double Y){return mix(Pt{x,y},Pt{X,Y},h);};
   auto K=[&](double x,double y,double X,double Y){return mix(Pt{x,y},Pt{X,Y},k);};
   armTop={455.2,384.1};armBottom={459.1,439.1};
   topKnot=Q(478.55,416.45,482.52,414.12);lowKnot=Q(462.35,423.73,465.43,422.44);
   inner=Q(460.87,448.7,464.05,447.94);
   root=Q(490.25,441.64,495.93,437.1);
   // Shoulder line starts at the collar and returns at the original armhole.
   // The foreground side lock stays in front of this one continuous contour.
   upper=Stroke(armTop,Q(470.4,387.6,471.95,386.2),Q(471.5,403.45,476.4,401.15),topKnot);
   lower=Stroke(armBottom,Q(461.75,441.87,462.5,439.3),Q(463.25,444.42,465.8,442.81),inner);
   body=Stroke({446.4,397.57},{462.6,408.5},{465.21,429.63},armBottom);
   cap=Stroke(lowKnot,Q(467.18,419.08,467.82,418.46),Q(472.74,417.06,477.56,414.74),topKnot);
   armhole=Stroke(inner,Q(463.88,444.53,467.58,443.73),Q(466.45,445.34,470.84,444.1),Q(471.29,439.92,473.12,438.06));
   armhole.to(Q(474.56,441.74,477.48,439.95),Q(478.24,440.24,480.7,437.59),Q(479.79,435.14,482.62,432.76))
     .to(Q(481.24,437.95,485.83,435.89),Q(486.5,440.43,491.14,437.84),root);
   // Uninterrupted bell mouth. The wrist crosses the opening; neither
   // branch of the lower S curve is spliced to the hand or to the skirt.
   drape=Q(469.88,521.14,475.16,524.6);
   crest=Q(511.88,488.18,528.53,482.45);
   lip=Q(570.63,515.9,580.68,504.33);
   Pt topMid=Q(526.55,465.93,535.86,459.5),dt=Q(17.6,9.43,18.56,9.69);
   crown=Stroke(root,Q(502.92,452.83,509.92,447.15),topMid-dt,topMid);
   Pt drop=Q(.0,12.58,0.,12.1);
   crown.to(topMid+dt,lip-drop,lip);
   throat=Stroke(inner,Q(469.88,471.31,476.14,468.38),Q(467.25,503.47,473.3,506.39),drape);
   sleeveL=Q(489.3,500.52,503.7,495.31);
   sleeveR=Q(513.9,488.24,530.78,482.45);
   Pt arch=Q(6.75,-.26,6.21,-.19),reach=Q(7.21,-6.58,7.37,-7.41);
   Pt dip=Q(530.58,503.67,548.69,493.82),dt2=Q(8.22,.04,6.96,.07);
   rim=Stroke(drape,Q(470.78,514.45,475.41,514.67),sleeveL-reach,sleeveL);
   rim.to(sleeveL+reach,crest-arch,crest)
      .to(crest+arch,Q(523.81,492.46,539.68,485.98),Q(522.35,496.68,540.31,489.39))
      .to(Q(520.76,501.33,539.78,493.59),dip-dt2*.55,dip)
      .to(dip+dt2,Q(559.04,490.96,571.9,486.92),lip);
   waist=K(552.42,547.48,568.7,535.94);
   toe=H(579.92,588.63,589.23,580.24);
   Pt n=K(566.62,566.22,580.24,557.48),ns=K(5.5,4.4,5.24,6.33);
   side=Stroke(lip,lip+drop,waist-Pt{0,10.36},waist);
   side.to(waist+Pt{0,7.90},n-ns,n).to(n+ns,toe-Pt{0.95,7.14},toe);
   elbow=K(509.88,549.84,521.19,548.91);
   insideCurl=K(486.42,581.87,495.18,580.42);
   lowerCurl=H(539.24,604.35,548.12,600.02);
   returnPt=H(515.89,613.46,524.53,609.75);
   flare=H(510.25,602.13,518.86,598.51);
   heel=H(527.85,616.46,535.89,612.89);
   under=K(484.65,534.72,491.58,537.05);
   tipRoll=H(570.80,592.71,580.31,584.26);

   edge=Stroke(drape,K(472.71,538.55,477.59,541.54),elbow-Pt{0,12.4},elbow);
   edge.to(elbow+Pt{0,11.67},insideCurl-Pt{0,13.07},insideCurl);
   under=edge.parts[0].at(.39);
   Pt foldOut=H(10.24,1.76,10.06,1.69);
   fold=Stroke(insideCurl,insideCurl+Pt{0,10.1},flare-foldOut,flare);
   fold.to(flare+foldOut*1.38,lowerCurl-Pt{0,6.73},lowerCurl);
   lining=Stroke(lowerCurl,lowerCurl+Pt{0,7.37},returnPt+Pt{5.83,2.14},returnPt);
   hem=Stroke(returnPt,returnPt+Pt{3.74,2.13},heel-Pt{5.37,.17},heel);
   hem.to(heel+H(25.73,-.65,25.9,-.65),toe-H(9.02,4.68,8.68,4.3),toe-H(2.7,.85,2.9,.76))
     .to(toe-H(1.33,.07,1.34,.04),toe-Pt{.55,-.15},toe);
   rolled=Stroke(toe,toe+Pt{.96,5.27},tipRoll+Pt{5.99,1.31},tipRoll);
   curlTip=Stroke(tipRoll,tipRoll+Pt{2.25,-2.14},toe-Pt{2.50,.19},toe);
   back=Stroke(under,under+Pt{.78,15.95},insideCurl-Pt{.41,13.9},insideCurl);
   // The rear silk continues behind the front fold and reappears below it.
   back.to(insideCurl+Pt{0,10.1},flare-foldOut,flare)
     .to(flare+Pt{1.65,5.08},returnPt-Pt{2.77,1.83},returnPt);
   drawHand();
 }
 void drawHand();
};
}
