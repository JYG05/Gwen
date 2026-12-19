#pragma once
#include "pattern.h"
namespace Lift {
inline void Drawing::drawHand(){
 // Body, hand and all cloth stations live on one character-wide drawing.
 // Constrain the wrist with the original B74 depth and angular path.
 Pt w=wrist-Pt{516.,521.};
 Pt finalTravel=Pose(false,15).wrist-Pt{516.,521.};
 auto Q=[&](double x,double y,double X,double Y){return Pt{x,y}+w+(Pt{X-x,Y-y}-finalTravel)*t;};
 wl=Q(507.92,528.12,523.57,517.78);
 wr=Q(527.13,519.78,543.42,507.29);
 palm=Q(508.85,539.68,526.74,528.31);
 thumb=Q(523.1,553.54,544.31,544.8);
 web=Q(527.04,549.36,547.47,541.02);
 middle=Q(533.78,562.4,553.57,552.15);
 cleft=Q(536.41,561.05,556.42,550.62);
 ring=Q(539.24,560.62,559.01,550.12);
 outerIndex=Q(544.9,546.16,565.18,534.37);
 knuckle=Stroke(wl,Q(507.45,530.71,524.36,520.44),palm-mix(Pt{.65,2.38},Pt{.71,2.54},t),palm);
 // Tangent controls here are vectors, so maintain their metric as the
 // skin foreshortens rather than translating them a second time.

 knuckle.to(Q(510.67,545.19,528.34,535.96),Q(516.91,548.62,537.61,540.39),thumb-Pt{1.94,.76})
   .to(Q(523.84,555.93,545.15,546.8),Q(526.14,554.2,547.39,545.24),web)
   .to(Q(531.30,554.42,550.69,546.02),Q(528.44,562.16,548.84,551.91),middle)
   .to(middle+Pt{1.52,.04},cleft-Pt{.61,-1.15},cleft)
   .to(cleft+Pt{1.06,.32},ring-Pt{.93,-.62},ring)
   .to(Q(542.08,558.58,562.01,547.85),Q(545.04,552.33,565.43,541.01),outerIndex)
   .to(Q(544.22,538.38,564.91,527.26),Q(532.12,524.27,549.73,512.78),wr);
 thumbLine=Stroke(web,Q(525.3,545.20,546.13,537.42),Q(520.72,542.98,540.7,534.3),Q(518.22,537.4,539.42,529.57));
 seam1=Stroke(cleft,Q(538.12,554.42,558.11,543.94),Q(537.68,546.81,557.62,535.7),Q(531.57,538.40,550.32,529.89));
 seam2=Stroke(Q(541.95,556.14,562.07,546.53),Q(543.55,551.65,563.9,541.59),Q(541.,543.20,561.2,535.59),Q(537.13,537.27,556.99,530.62));
 wristline=Stroke(wr,Q(522.56,516.02,538.48,505.1),Q(509.22,521.11,524.87,512.73),wl);
 braceA=Stroke(sleeveL,Q(496.7,508.48,511.25,502.67),Q(503.35,519.16,519.62,511.82),wl);
 braceB=Stroke(sleeveR,Q(519.68,497.42,535.32,490.58),Q(519.25,508.99,538.92,500.92),wr);
 // Bone anchors are indexed by identity, independent of front-to-back
 // sorting. Occluded pads remain tracked; no extra stroke is painted there.
 finger[0]={Q(513.11,536.12,530.15,526.02),Q(518.24,545.75,537.36,537.62),Q(522.85,551.41,543.16,542.84),2.68,3.54,false};
 finger[1]={Q(519.24,537.82,538.66,529.13),Q(525.46,545.86,545.79,536.58),Q(531.12,554.89,551.35,545.69),1.52,3.32,true};
 finger[2]={Q(525.82,539.36,544.76,528.91),Q(532.21,549.28,551.69,539.61),Q(533.24,559.43,553.12,549.61),2.10,3.66,false};
 finger[3]={Q(532.01,538.52,550.62,529.22),Q(538.34,548.95,557.70,538.27),Q(538.39,558.02,558.67,547.93),1.67,3.14,false};
 finger[4]={Q(537.78,537.73,557.54,531.03),Q(542.54,545.62,562.65,538.24),Q(542.19,553.43,562.24,544.21),.98,2.85,true};
}
}
