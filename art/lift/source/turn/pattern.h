#pragma once
// The already approved set supplies the exact contact and velocity at 15.
// Draw directly in the same full character coordinate space.
#define Drawing FirstExposure
#include "../fingers.h"
#undef Drawing
namespace Lift {
struct Drawing:FirstExposure{
 double radialInk=0,travel=0,turn=0,up=0,face=0,orient=0;
 Stroke lastGap,secondGap,thumbCrease,fnSide;
 double gapOpacity=0,thumbOpacity=1,lowerOpacity=1,midOpacity=1;
 Pt local(Pt p)const{return {(p-wrist).dot(dir(roll)),(p-wrist).dot(perp(dir(roll)))};}
 Pt world(Pt p)const{return wrist+dir(roll)*p.x+perp(dir(roll))*p.y;}
 Drawing(int n):FirstExposure(min(n,15)){
    check(n>=0&&n<=30,"batch 2 range");
    if(n<=15)return;
    static_cast<Pose&>(*this)=Pose(false,n);
    const FirstExposure p15(15),p14(14),p13(13);
    const double s=travel=(n-15.)/15.;
    // Each station continues the previous exposure's one-sided derivative.
    // The hem carries less load, the far lining is allowed to be hidden.
    auto trans=[&](Pt a,Pt b,Pt c,Pt v,Pt vd){
      Pt vel=(a*3.-b*4.+c)*.5;
      return mix(a,v,smooth(s))+(vel*(1-s)-vd*s)*(15*s*(1-s));
    };
    #define ARC(fld,x,y,dx,dy) trans(p15.fld,p14.fld,p13.fld,{x,y},{dx,dy})
    #define POS(fld,x,y,dx,dy) fld=ARC(fld,x,y,dx,dy)
    POS(topKnot,491.34,408.92,.52,-.47);
    POS(lowKnot,470.1,421.15,.36,-.11);
    POS(inner,467.38,444.62,.21,-.37);
    POS(root,505.67,425.66,.47,-.84);
    upper=Stroke(armTop,ARC(upper.parts[0].b,474.15,384.51,.1,-.15),ARC(upper.parts[0].c,484.7,396.12,.52,-.36),topKnot);
    lower=Stroke(armBottom,ARC(lower.parts[0].b,463.1,440.05,.05,-.05),ARC(lower.parts[0].c,467.1,441.54,.12,-.12),inner);
    cap=Stroke(lowKnot,ARC(cap.parts[0].b,474.5,414.25,.4,-.33),ARC(cap.parts[0].c,484.32,409.28,.6,-.38),topKnot);
    armhole=Stroke(inner,ARC(armhole.parts[0].b,471.63,439.51,.27,-.37),ARC(armhole.parts[0].c,475.31,439.77,.33,-.43),ARC(armhole.parts[0].d,478.39,432.76,.36,-.44));
    armhole.to(ARC(armhole.parts[1].b,484.15,434.26,.46,-.53),ARC(armhole.parts[1].c,488.7,429.63,.43,-.55),ARC(armhole.parts[1].d,489.35,425.87,.48,-.62))
      .to(ARC(armhole.parts[2].b,493.72,427.86,.45,-.76),ARC(armhole.parts[2].c,500.47,428.02,.52,-.82),root);
    POS(drape,482.36,526.81,.18,-.34);
    POS(crest,550.63,455.39,.94,-2.36);
    POS(lip,578.16,470.84,-1.16,-2.56);
    Pt mid=ARC(crown.parts[0].d,540.85,438.4,-.28,-1.66);
    Pt dt=mix(Pt{18.56,9.69},Pt{15.63,4.0},smooth(s));
    Pt drop=mix(Pt{0,12.1},Pt{0,13.2},s);
    crown=Stroke(root,ARC(crown.parts[0].b,517.32,430.36,.1,-1.18),mid-dt,mid);
    crown.to(mid+dt,lip-drop,lip);
    throat=Stroke(inner,ARC(throat.parts[0].b,480.15,462.14,.18,-.3),ARC(throat.parts[0].c,481.18,506.19,.33,-.46),drape);
    POS(sleeveL,519.18,482.52,.62,-1.11);
    Pt tangent=mix(Pt{7.37,-7.41},Pt{9.5,-11.88},s);
    Pt arch=mix(Pt{6.21,-.19},Pt{5.7,-.06},smooth(s));
    Pt notch=ARC(rim.parts[2].d,561.44,460.26,.66,-2.51);
    Pt slope2=mix(Pt{6.96,.07},Pt{4.11,1.36},smooth(s));
    Pt dip=ARC(rim.parts[3].d,568.53,463.89,.16,-2.52);
    rim=Stroke(drape,ARC(rim.parts[0].b,481.87,513.2,.13,-.54),sleeveL-tangent,sleeveL);
    rim.to(sleeveL+tangent,crest-arch,crest)
       .to(crest+arch,ARC(rim.parts[2].c,558.81,457.56,.95,-2.53),notch)
       .to(ARC(rim.parts[3].b,563.52,462.62,.30,-2.57),dip-slope2*.55,dip)
       .to(dip+slope2,ARC(rim.parts[4].c,573.68,465.36,-.41,-2.62),lip);
    // The cuff slides progressively across the underside of the opening.
    // Both ends of the sleeve are on one and the same mouth curve.
    double span=smooth(s)*.31;
    sleeveR=mix(rim.parts[2].at(.1195),rim.parts[1].at(1.-span),::edge(.0,.63,s));
    POS(waist,559.01,508.48,-1.32,-1.81);
    POS(toe,586.52,557.23,-.83,-1.62);
    Pt hook=ARC(side.parts[1].d,570.92,534.72,-1.50,-1.47);
    Pt tangent2=mix(Pt{5.24,6.33},Pt{6.21,6.68},s);
    side=Stroke(lip,lip+drop,waist-Pt{0,11.06},waist);
    side.to(waist+Pt{0,8.36},hook-tangent2,hook).to(hook+tangent2,toe-Pt{1.13,7.93},toe);
    POS(elbow,525.46,543.33,-.39,-.76);
    POS(insideCurl,515.27,566.97,.92,-1.26);
    POS(lowerCurl,553.67,582.78,-.04,-1.55);
    POS(returnPt,540.8,592.11,.63,-1.58);
    POS(flare,535.86,580.67,.66,-1.44);
    POS(heel,548.84,594.87,.36,-1.61);
    POS(tipRoll,578.66,561.93,-.79,-1.68);
    Pt f1=mix(Pt{0,12.4},Pt{1.6,10.22},smooth(s));
    Pt f2=mix(Pt{0,13.07},Pt{1.37,9.91},smooth(s));
    Pt f3=mix(Pt{0,6.73},Pt{.61,5.75},smooth(s));
    edge=Stroke(drape,ARC(edge.parts[0].b,483.22,541.35,.2,-.44),elbow-f1,elbow);
    edge.to(elbow+f1*.94113,insideCurl-f2,insideCurl);
    under=edge.parts[0].at(.39);
    Pt foldOut=mix(Pt{10.06,1.69},Pt{8.28,1.69},smooth(s));
    fold=Stroke(insideCurl,insideCurl+f2*.77276,flare-foldOut,flare);
    fold.to(flare+foldOut*1.38,lowerCurl-f3,lowerCurl);
    lining=Stroke(lowerCurl,lowerCurl+f3*1.096,returnPt+mix(Pt{5.83,2.14},Pt{4.16,1.64},smooth(s)),returnPt);
    hem=Stroke(returnPt,returnPt+mix(Pt{3.74,2.13},Pt{2.63,1.86},s),heel-mix(Pt{5.37,.17},Pt{3.29,.21},s),heel);
    hem.to(heel+mix(Pt{25.9,-.65},Pt{17.92,-1.74},s),toe-mix(Pt{8.68,4.3},Pt{7.19,7.64},s),toe-mix(Pt{2.9,.76},Pt{2.62,1.38},s))
       .to(toe-Pt{1.34,.04},toe-Pt{.55,-.15},toe);
    rolled=Stroke(toe,toe+Pt{.96,5.27},tipRoll+Pt{5.99,1.31},tipRoll);
    curlTip=Stroke(tipRoll,tipRoll+Pt{2.25,-2.14},toe-Pt{2.50,.19},toe);
    back=Stroke(under,under+mix(Pt{.78,15.95},Pt{3.96,12.53},smooth(s)),insideCurl-mix(Pt{.41,13.9},Pt{3.56,10.2},smooth(s)),insideCurl);
    back.to(insideCurl+f2*.77276,flare-foldOut,flare)
        .to(flare+Pt{1.65,5.08},returnPt-Pt{2.77,1.83},returnPt);
    #undef ARC
    #undef POS
    turnHand();
 }
 void turnHand();
};
}
