#pragma once
#include "registry.h"
// The editable area begins underneath the dark lower seam of each cuff.
// These are the only two regions where the approved crop is retouched.
const Mask hairL({
 {298,451},{318,449},{332,450},{350,446},{370,458},{392,467},
 {413,473},{436,475},{463,471},{476,467},{481,470},
 {469,504},{431,557},{389,618},{333,703},
 {293,770},{264,807},{229,821},{179,807},{145,744},{146,678},
 {185,604},{219,559},{264,515}});
const Mask hairR({
 {1098,472},{1120,474},{1140,474},{1160,470},{1180,462},
 {1200,448},{1221,430},{1236,417},{1279,434},{1360,460},
 {1427,499},{1465,570},{1468,662},{1430,720},
 {1377,759},{1344,792},{1313,805},{1273,777},{1229,721},
 {1184,650},{1139,576},{1105,504}});
// Keep the two original outer tresses; transition to the new hair within
// the matching highlights. Do not bend or deform any clothing or hands.
static Cel hairArtwork(const Cel& locked,const Cel& change){
  check(locked.w==1549&&locked.h==1015&&change.w==1550&&change.h==1015,"check crop dimensions");
  Cel art=locked;
  int L=0,Rt=0,bleed=0;
  for(int y=405;y<846;y++)for(int x=123;x<1499;x++){
    if(x>520&&x<1070)continue;
    bool right=x>800;const auto& m=right?hairR:hairL;
    double ramp=edge(474.,560.,y);
    auto pt=Pt{x+.5,y+.5};
    double w=m.weight(pt,mix(3.2,10.,ramp));
    if(w<.00001)continue;
    double offset=right?4.+edge(630.,760.,y)*.8:0.;
    auto a=Sample::fill(locked.get(x,y)),b=read(change,{x+.5+offset,y+.5});
    auto q=mix(a,b,w).straight();
    if(q==locked.get(x,y))continue;
    if(right)++Rt;else ++L;
    if((!right && y<442)||(right && y<409))++bleed;
    art.p[y*art.w+x]=q;
  }
  printf("Hair matte L %d R %d, above mask %d\n",L,Rt,bleed);
  check(!bleed,"locked region");
  return art;
}
