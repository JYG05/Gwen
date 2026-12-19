#pragma once
#include "pattern.h"
namespace Lift {
struct Landmarks{
 Stroke silhouette,a,b,c,web;
};
static Cubic portion(Cubic c,double l,double h){
  return {c.at(l),c.at(l)+c.tan(l)*((h-l)/3.),c.at(h)-c.tan(h)*((h-l)/3.),c.at(h)};
}
static Stroke part(Cubic c){return Stroke(c.a,c.b,c.c,c.d);}
static void append(Stroke& s,Cubic c){s.parts.push_back(c);}
static Landmarks startLandmarks(){
 FirstExposure a(15);
 Pt ex=dir(a.roll),ey=perp(ex);
 auto xy=[&](Pt p){return Pt{(p-a.wrist).dot(ex),(p-a.wrist).dot(ey)};};
 auto localStroke=[&](Stroke st){
  for(auto& q:st.parts)q={xy(q.a),xy(q.b),xy(q.c),xy(q.d)};
  return st;
 };
 auto k=localStroke(a.knuckle);auto &q=k.parts;
 Landmarks out;auto &s=out.silhouette;
 append(s,q[0]);append(s,q[1]);append(s,q[2]);
 append(s,portion(q[3],0,.49));append(s,portion(q[3],.49,.74));append(s,portion(q[3],.74,1));
 append(s,q[4]);append(s,q[5]);
 append(s,portion(q[6],0,.405));append(s,portion(q[6],.405,.71));append(s,portion(q[6],.71,1));
 append(s,portion(q[7],0,.35));append(s,portion(q[7],.35,.49));
 append(s,portion(q[7],.49,.61));append(s,portion(q[7],.61,.71));
 append(s,portion(q[7],.71,.86));append(s,portion(q[7],.86,1));
 out.web=localStroke(a.thumbLine);
 out.a=Stroke(q[3].at(.74),{37.4,.15},{31.12,-2.16},{25.13,-1.62});
 out.b=localStroke(a.seam1);out.c=localStroke(a.seam2);
 return out;
}
// Intermediate rail for the cuff and wrist projections. The final radial
// hand contour at the edge-on view is drawn in near_turn.h.
static Landmarks sideLandmarks(){
 Landmarks o;auto& p=o.silhouette;
 p=Stroke({.02,9.78},{3.92,10.96},{8.27,11.35},{12.16,10.54});
 p.to({17.91,9.55},{22.99,6.32},{27.66,5.42})
  .to({28.67,5.24},{29.63,5.04},{30.62,4.91})
  .to({33.56,4.51},{36.46,4.63},{38.29,4.4})
  .to({40.3,4.17},{41.45,3.54},{41.51,1.97})
  .to({43.51,1.98},{44.27,1.13},{44.31,-.45})
  .to({44.39,-1.41},{43.81,-2.29},{43.25,-2.86})
  .to({45.21,-2.79},{46.03,-4.13},{45.76,-5.7})
  .to({45.51,-7.07},{43.86,-8.32},{40.56,-8.37})
  .to({41.46,-10.03},{40.81,-11.04},{38.99,-11.48})
  .to({37.13,-11.86},{34.92,-12.17},{32.49,-12.38})
  .to({29.46,-12.64},{26.52,-12.86},{24.34,-12.90})
  .to({23.24,-12.93},{22.32,-12.91},{21.31,-12.91})
  .to({20.32,-12.91},{19.79,-12.91},{19.09,-12.92})
  .to({18.26,-12.93},{17.48,-12.93},{16.77,-12.88})
  .to({14.56,-12.73},{12.42,-12.55},{10.81,-12.34})
  .to({7.33,-11.95},{4.25,-11.98},{1.61,-11.55});
 o.a=Stroke(p.parts[4].d,{39.97,.41},{34.92,-.29},{26.93,.75});
 o.b=Stroke(p.parts[6].d,{39.12,-4.22},{33.21,-5.10},{26.26,-3.89});
 o.c=Stroke(p.parts[8].d,{37.65,-9.13},{33.41,-9.38},{27.84,-8.48});
 o.web=Stroke({26.23,5.89},{23.99,5.61},{21.81,5.14},{19.52,4.89});
 return o;
}
// Palm presented to the viewer, thumb slightly adducted. Relative to the
// wrist, the upper edge is the radial edge. Follow the short ascending thumb
// down through the web to index, middle, ring and a gently flexed little finger.
static Landmarks faceLandmarks(){
 Landmarks o;auto& p=o.silhouette;
 p=Stroke({-.35,9.59},{3.99,12.76},{9.46,13.07},{15.72,12.28});
 p.to({19.39,11.84},{22.61,10.17},{26.74,9.54})
  .to({27.8,9.37},{29.28,9.14},{30.41,8.92})
  .to({33.33,8.48},{36.81,8.34},{38.52,7.8})
  .to({41.56,6.81},{40.52,4.09},{38.58,2.77})
  .to({42.76,2.51},{45.72,1.96},{45.63,-.69})
  .to({45.56,-2.02},{44.11,-3.12},{41.22,-3.44})
  .to({44.65,-3.84},{48.29,-3.81},{48.18,-6.59})
  .to({48.1,-9.59},{41.93,-10.13},{36.27,-10.23})
  .to({40.27,-10.4},{44.89,-10.09},{44.54,-12.96})
  .to({44.31,-14.92},{41.13,-15.88},{37.55,-16.01})
  .to({32.49,-16.19},{26.92,-15.32},{23.84,-14.98})
  .to({21.64,-14.71},{17.98,-14.28},{18.08,-15.92})
  .to({18.37,-19.05},{18.90,-22.81},{17.75,-25.34})
  .to({16.39,-28.52},{12.77,-28.38},{12.22,-25.02})
  .to({11.59,-21.2},{10.81,-19.58},{8.35,-17.24})
  .to({6.19,-15.76},{3.28,-13.57},{1.47,-11.50});
 o.a=Stroke(p.parts[4].d,{35.14,2.62},{31.0,2.5},{25.04,3.57});
 o.b=Stroke(p.parts[6].d,{36.74,-3.69},{30.22,-3.60},{25.13,-2.6});
 o.c=Stroke(p.parts[8].d,{33.69,-10.25},{29.12,-10.09},{25.78,-9.32});
 o.web=Stroke(p.parts[12].d,{16.54,-12.76},{15.07,-11.01},{13.52,-10.02});
 return o;
}
// The pads round upward into a cup. The far index is shortened by depth,
// then covered by the middle finger. The little finger remains nearest.
static Landmarks raisedLandmarks(){
 Landmarks o;auto& p=o.silhouette;
 p=Stroke({-.64,10.11},{2.92,12.67},{7.19,15.28},{12.35,16.37});
 p.to({17.57,17.48},{24.2,17.62},{28.08,16.69})
  .to({29.24,16.48},{30.84,16.07},{32.10,15.57})
  .to({33.31,15.08},{34.4,14.61},{35.5,14.08})
  .to({36.3,13.71},{37.47,12.94},{38.33,12.39})
  .to({39.92,11.39},{41.55,9.89},{42.31,8.81})
  .to({43.15,7.66},{43.86,6.38},{44.40,5.38})
  .to({46.01,2.81},{47.79,-1.22},{48.12,-4.96})
  .to({48.45,-8.37},{47.65,-10.61},{45.56,-10.45})
  .to({45.7,-13.15},{43.64,-14.77},{41.12,-13.79})
  .to({38.24,-12.66},{36.68,-10.83},{34.26,-10.29})
  .to({31.14,-9.60},{27.49,-8.2},{25.22,-8.92})
  .to({23.32,-9.55},{22.13,-9.95},{22.72,-10.55})
  .to({25.47,-11.87},{29.29,-14.45},{28.95,-17.38})
  .to({28.81,-20.15},{26.64,-21.08},{23.98,-19.69})
  .to({20.72,-17.70},{16.22,-17.63},{13.17,-16.42})
  .to({8.64,-14.70},{4.69,-12.65},{1.41,-11.91});
 o.a=Stroke(p.parts[4].d,{41.12,9.54},{42.85,4.96},{40.22,4.43});
 o.a.to({38.28,3.94},{35.49,6.68},{33.3,7.57}).to({31.59,8.23},{29.17,8.76},{25.49,8.47});
 o.b=Stroke(p.parts[6].d,{46.67,1.24},{46.8,-4.57},{43.45,-3.72});
 o.b.to({41.52,-3.28},{39.02,.72},{35.48,1.46}).to({33.33,2.08},{30.70,2.39},{27.17,2.55});
 o.c=Stroke(p.parts[8].d,{42.9,-9.85},{41.39,-6.45},{37.28,-5.4});
 o.c.to({35.71,-4.93},{33.61,-4.72},{31.6,-4.52});
 o.web=Stroke(p.parts[12].d,{20.51,-10.61},{18.76,-11.31},{16.95,-11.66});
 return o;
}
}
