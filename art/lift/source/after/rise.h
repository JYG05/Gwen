#pragma once
#include "../turn/sculpt.h"
namespace Lift {
// New arm and silk exposure in the approved camera. Pose is numeric joint
// motion only. All cloth contours descend from the approved drawings 29,30.
struct Rise:Drawing{
 double pull=0, flat=0, curlScale=1, lifted=0;
 Stroke armpit,arcs,crestBand,flute,rollHem,upperRim,belowArm,hiddenA,hiddenB;
 Rise(int n):Drawing(30){
    check(n>=30&&n<=75,"last exposures"); static_cast<Pose&>(*this)=Pose(false,n);
    static const Drawing a(30),b(29);
    double s=n;lifted=(u-a.u)/(1.-a.u);
    pull=::edge(30.,68.,s); flat=::edge(31.,65.,s);curlScale=1.-flat;
    // Frame 76 is a virtual hold: each motion eases to rest at full height.
    auto k=[&](Pt p,Pt q,Pt i,Pt j,Pt z,Pt y){
       return key(s,{{29,q},{30,p},{39,i},{50,j},{62,z},{75,y},{76,y}});
    };
    #define T(p,a1,b1,a2,b2,a3,b3,a4,b4) k(a.p,b.p,{a1,b1},{a2,b2},{a3,b3},{a4,b4})
    #define MOVE(p,...) p=T(p,__VA_ARGS__)
    MOVE(topKnot,495.5,405.9,500.6,402.4,505,399.7,506.7,398.9);
    MOVE(lowKnot,473.2,420.77,475.85,420.74,478.48,421.76,479.35,422.39);
    MOVE(inner,469.42,441.6,473.17,439.51,476.17,438.04,477.51,437.35);
    MOVE(root,510.43,420.21,515.2,415.36,518.32,411.27,519.43,409.53);
    upper=Stroke(armTop,T(upper.parts[0].b,475,383.59,476,382.57,477,382.41,477.31,382.4),
                  T(upper.parts[0].c,488.24,392.38,491.22,390.45,494.45,390.11,495.4,390.3),topKnot);
    armpit=Stroke({459.64,413.78},{460.21,416.63},lowKnot-Pt{3.92,1.56}-Pt{1.02,.27}*lifted,lowKnot);
    lower=armpit;
    cap=Stroke(lowKnot,T(cap.parts[0].b,477.34,411.94,480.7,408.5,482.91,406.6,483.43,405.87),
               T(cap.parts[0].c,488.37,406,493,402.82,496.93,400.13,498.27,399.37),topKnot);
    armhole=Stroke(inner,T(armhole.parts[0].b,474,436.97,478.1,434.83,481.3,434.6,482.42,433.74),
              T(armhole.parts[0].c,478.62,436.5,483,434.61,486.47,434.64,487.85,434.2),
              T(armhole.parts[0].d,481.62,429.63,486.17,427.62,489.74,427.29,491.2,426.63));
    armhole.to(T(armhole.parts[1].b,487.49,430.6,491.77,428.38,495.84,427.46,497.15,426.51),
             T(armhole.parts[1].c,492.46,426.5,497.75,424.45,501.74,422.87,503.22,421.75),
             T(armhole.parts[1].d,493.84,421.96,499.04,418.68,502.94,416.8,504.13,415.34))
        .to(T(armhole.parts[2].b,498.16,423.3,504.2,420.36,507,418.04,509.03,416.94),
             T(armhole.parts[2].c,505.1,422.98,511.25,418.12,515.77,414.7,517.18,413.37),root);
    Pt bend=k({462.15,436.65},{461.95,436.81},{465,433.86},{468.43,431.76},{472.04,431.73},{473.18,432.12});
    arcs=Stroke(lowKnot,lowKnot+Pt{-1.85,5.75},bend+Pt{1.72,-4.76},bend);
    arcs.to(bend+Pt{-.74,2.06},inner+Pt{-1.4,-1.62},inner);
    crestBand=Stroke(topKnot,topKnot+Pt{6.84,3.8}-Pt{.18,3.15}*lifted,root-Pt{.14,9.87}+Pt{-1.5,2.1}*lifted,root);
    MOVE(drape,482.7,522.22,480.4,515.46,479.35,508.02,479.11,505.18);
    MOVE(sleeveL,525.11,469.83,533.66,449.43,538.56,431.24,540.28,423.81);
    MOVE(sleeveR,541.69,441.19,537.3,419.67,534.23,401.51,532.41,394.19);
    MOVE(crest,547.77,438.83,542.91,417.06,539.1,399.43,537.31,392.12);
    MOVE(lip,561.88,449.45,553.42,427.5,549.64,406.82,548.11,399.08);
    // Cloth is gathered under the same three scallops as frame 30.
    Pt mid=T(crown.parts[0].d,534.87,428.93,532.37,414.89,531.37,397.06,531.59,390.49);
    Pt dt=k({15.63,4.0},{15.68,4.09},{12.18,2.38},{9.2,-1.21},{6.67,-4.43},{5.6,-4.48});
    Pt drop=k({0,13.2},{0,13.12},{1.,10.8},{1.34,8.52},{1.,8.77},{.96,8.29});
    crown=Stroke(root,T(crown.parts[0].b,519.27,424.45,522.33,416.95,524.53,407.82,524.32,403.47),mid-dt,mid);
    crown.to(mid+dt,lip-drop,lip);
    throat=Stroke(inner,T(throat.parts[0].b,480.46,459.3,477.5,455.85,477.2,453.44,477.07,452.17),
                       T(throat.parts[0].c,483.12,501.21,479.57,494.41,476.38,490.33,474.26,487.97),drape);
    // Keep the entire front and back rim, including the occluded interval.
    Pt tang=k({9.5,-11.88},{9.36,-11.58},{8.49,-11.84},{5.45,-11.01},{1.25,-10.65},{-1.6,-10.05});
    Cubic previous=a.rim.parts[0],prior=b.rim.parts[0];
    auto lead=portion(previous,0,.5),last=portion(previous,.5,1);
    auto lead0=portion(prior,0,.5),last0=portion(prior,.5,1);
    Pt dip=k(lead.d,lead0.d,{496.47,496.24},{498.62,486.4},{501.46,477.89},{502.35,474.12});
    Pt flow=k(last.b-last.a,last0.b-last0.a,{7.16,-8.19},{9.97,-8.15},{13.52,-6.61},{14.31,-5.7});
    rim=Stroke(drape,k(lead.b,lead0.b,{483.12,514.45},{481.2,503.34},{484.92,492.33},{486.72,487.44}),dip-flow,dip);
    rim.to(dip+flow,sleeveL-tang*.92,sleeveL);
    // Preserve the original handle length when the first Bezier is split.
    rim.parts[1].c=sleeveL-tang*(.5+.69*::edge(30.,52.,s));
    Pt arc=k({5.7,-.06},{5.71,-.06},{4.34,-.1},{4.12,-.19},{4.74,-.08},{5.05,0});
    auto a0=portion(a.rim.parts[1],0,.69),b0=portion(b.rim.parts[1],0,.69);
    Pt approach=k(a0.d-a0.c,b0.d-b0.c,{6.49,-4.72},{4.26,-5.11},{2.39,-5.97},{2.25,-6.06});
    rim.to(sleeveL+tang*.69,sleeveR-approach,sleeveR);
    rim.to(sleeveR+approach*(.31/.69),crest-arc*.31,crest);
    Pt v0=T(rim.parts[2].d,553.61,442.68,546.9,420.2,543.82,401.36,541.57,394.24);
    Pt v1=T(rim.parts[3].d,557.21,445.07,550.,422.64,546.66,403.58,544.96,395.99);
    Pt slope2=k({4.11,1.36},{4.15,1.34},{2.79,1.33},{2.76,.98},{2.88,.97},{3.52,.83});
    rim.to(crest+arc,T(rim.parts[2].c,551.88,441.52,545.96,419.02,542.52,400.56,540.63,393.26),v0)
       .to(T(rim.parts[3].b,555.09,443.73,547.9,421.44,544.65,402.06,542.7,395.03),v1-slope2*.55,v1)
       .to(v1+slope2,T(rim.parts[4].c,559.61,446.26,552.37,424.43,548.7,404.27,547.17,397.27),lip);
    upperRim.parts.assign(rim.parts.begin(),rim.parts.begin()+3);
    belowArm.parts.assign(rim.parts.begin()+3,rim.parts.end());
    MOVE(waist,547.18,493.12,541.13,476.64,539.82,457.91,539.18,449.03);
    MOVE(toe,576.28,543.73,562.54,529.84,554.18,516.48,551.37,511.13);
    Pt hook=T(side.parts[1].d,559.81,520.86,552.74,505.27,550.24,490.97,550.11,484.84);
    Pt t2=k({6.21,6.68},{6.14,6.66},{6.45,7.53},{4.88,8.16},{2.57,8.59},{1.66,8.89});
    Pt tend=k({1.13,7.93},{1.13,7.93},{1.29,7.71},{.7,8.19},{-.45,8.05},{-1.42,7.54});
    side=Stroke(lip,lip+drop,waist-Pt{0,11.06+pull*6.7},waist);
    side.to(waist+Pt{0,8.36+3.46*pull},hook-t2,hook).to(hook+t2,toe-tend,toe);
    MOVE(elbow,522.38,536.92,519.02,529.46,516.5,522.74,515.39,519.65);
    MOVE(insideCurl,515.48,558.07,510.67,549.18,505.15,541.38,502.93,538.16);
    MOVE(lowerCurl,550.27,571.92,543.83,562.06,537.25,552.37,534.13,548.11);
    MOVE(returnPt,539.07,580.67,532.39,570.58,524.89,560.21,521.38,555.82);
    MOVE(flare,534.43,568.97,527.48,559.47,520.17,549.89,516.8,545.54);
    MOVE(heel,547.77,583.01,541.16,573.41,533.72,563.42,530.44,559.38);
    Pt f1=mix(Pt{1.6,10.22},Pt{-.62,7.49},lifted);
    Pt f2=mix(Pt{1.37,9.91},Pt{.22,7.42},lifted);
    Pt f3=mix(Pt{.61,5.75},Pt{.49,5.78},lifted);
    edge=Stroke(drape,T(edge.parts[0].b,483.5,535.96,481.98,528.41,484,520.24,485.3,517.13),elbow-f1,elbow);
    edge.to(elbow+f1*.94113,insideCurl-f2,insideCurl);
    under=edge.parts[0].at(.39);
    Pt foldOut=mix(Pt{8.28,1.69},Pt{7.07,.59},lifted);
    fold=Stroke(insideCurl,insideCurl+f2*.77276,flare-foldOut,flare);
    fold.to(flare+foldOut*1.38,lowerCurl-f3,lowerCurl);
    lining=Stroke(lowerCurl,lowerCurl+f3*1.096,returnPt+mix(Pt{4.16,1.64},Pt{6.27,1.93},lifted),returnPt);
    // The tiny outward roll shares both endpoints with the hem. While
    // unrolling, its lining and top approach one common C1 continuous arc.
    Pt arcEnd=mix(Pt{-7.86,4.70},Pt{-1.97,10.51},flat);
    tipRoll=toe+arcEnd;
    Pt outgoing=mix(Pt{.96,5.27},unit(tend)*3.49,flat);
    Pt incoming=mix(Pt{5.99,1.31},Pt{.69,-3.65},flat);
    rolled=Stroke(toe,toe+outgoing,tipRoll+incoming,tipRoll);
    curlTip=Stroke(tipRoll,tipRoll+mix(Pt{2.25,-2.14},incoming,flat),toe+mix(Pt{-2.50,-.19},outgoing,flat),toe);
    Pt hemEnd=mix(Pt{7.12,-10.55},Pt{2.57,-13.68},flat);
    Pt slope0=mix(Pt{3.29,.21},Pt{3.95,.49},lifted);
    hem=Stroke(returnPt,returnPt+mix(Pt{2.63,1.86},Pt{2.9,2.28},lifted),heel-slope0,heel);
    hem.to(heel+mix(Pt{14.1,-1.17},Pt{8.88,1.14},lifted),tipRoll-hemEnd,tipRoll);
    rollHem=hem;hem.parts.push_back(curlTip.parts[0]);
    back=Stroke(under,under+mix(Pt{3.96,12.53},Pt{1.85,11.27},lifted),insideCurl-mix(Pt{3.56,10.2},Pt{1.67,8.73},lifted),insideCurl);
    back.to(insideCurl+f2*.77276,flare-foldOut,flare).to(flare+Pt{1.65,5.08},returnPt-Pt{2.77,1.83},returnPt);
    hiddenA=Stroke(under,under-Pt{.35,25.9},sleeveL-Pt{9.68,6.11},sleeveL);
    hiddenB=Stroke(insideCurl,insideCurl+Pt{2.1,14.4},flare-Pt{6.92,9.44},flare);
    // The shallow gathers originate under the trim. As tension rotates
    // around the mouth they rise and diminish along with the small return.
    Pt startPleat=armhole.parts[1].d+Pt{1.15,1.21};
    Pt finishPleat=crest+mix(Pt{9.35,-4.36},Pt{-10.1,14.61},lifted);
    flute=Stroke(startPleat,startPleat+mix(Pt{13.49,13.21},Pt{9.37,7.21},lifted),
                 finishPleat-mix(Pt{14.48,9.73},Pt{2.25,-8.25},lifted),finishPleat);
    #undef MOVE
    #undef T
    cup(a,b);
 }
 void cup(const Drawing& a,const Drawing& b);
};
}
#include "facing.h"
