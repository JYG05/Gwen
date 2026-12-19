#pragma once
// The reference is the user's near-side roll of the left hand. Numbering
// below follows the 30 Hz source, with the first decoded exposure at zero.
// The animation uses the existing camera and the original full-body wrist
// pose. Local u follows the raised arm, v is the cross-palm axis. The near
// thumb scissors over the index shaft while the other fingertips stack.
namespace Lift {
inline void closeTurn(Drawing& a){
 const int f=a.f;
 if(f<18||f>23)return;
 const auto L=a.local(a.wl),R=a.local(a.wr);
 Stroke p,thumb,outerThumb,first,second,third;
 double opacity=1,fadeIn=0;
 Pt p0,p1,p2,p3,p4;
 Pt jt,bt;
 bool mask1=false,mask2=false,mask3=false,mask4=false;
 auto off=[](Pt p){return Stroke(p,p,p,p);};
 // Each outline is a single traversal from the lower wrist contact to
 // the upper one. A stroke ends at a T-junction if the next surface
 // passes in front; no sleeve or thumb contour shows through a finger.
 if(f==18){ // Reference 26. The index is in front, thumb still below its shaft.
  p=Stroke(L,{3.53,10.94},{8.08,11.84},{11.66,11.87});
  p.to({18.05,12.41},{25.06,8.17},{30.55,6.27})
   .to({31.76,6.01},{32.58,5.25},{32.94,4.33});
  Pt junction=p.end();
  p.to({35.93,4.02},{38.57,4.81},{40.95,4.05})
   .to({42.1,3.67},{42.88,2.84},{42.87,1.77});
  Pt fi=p.end();
  p.to({44.72,1.74},{45.8,.59},{45.93,-1.03})
   .to({46.01,-2.05},{45.55,-3.27},{44.61,-4.21});
  Pt se=p.end();
  p.to({44.97,-5.7},{43.99,-7.31},{42.41,-8.63});
  Pt th=p.end();
  p.to({41.62,-10.51},{38.53,-12.91},{35.62,-13.75})
   .to({30.42,-15.27},{24.72,-14.69},{19.5,-14.07})
   .to({13.21,-13.29},{7.25,-12.99},R);
  thumb=Stroke(junction,{33.15,3.8},{33.18,3.15},{33.02,2.53});
  thumb.to({32.63,.98},{31.12,.01},{29.21,.34})
       .to({25.91,.91},{21.61,1.8},{17.53,2.0});
  first=Stroke(fi,{42.06,-.73},{36.68,-2.05},{32.68,-2.57});
  second=Stroke(se,{40.70,-7.16},{34.23,-7.46},{27.64,-6.49});
  third=Stroke(th,{39.83,-10.16},{33.68,-11.24},{29.42,-10.39});
  p0={29.88,3.22};bt={10.78,7.41};
  p1={39.16,1.96};p2={42.89,-.42};p3={42.59,-4.58};p4={40.15,-8.12};
  opacity=.91;a.gapOpacity=.73;a.midOpacity=.86;a.lowerOpacity=.72;
 }
 if(f==19){ // Reference 30. A short arc crosses the root of the index.
  p=Stroke(L,{4.48,11.14},{8.53,11.66},{12.25,11.08});
  p.to({17.42,10.34},{21.28,7.79},{25.68,5.32})
   .to({29.23,3.47},{33.19,3.92},{37.76,3.56})
   .to({41.61,3.25},{43.37,2.66},{43.55,.29});
  Pt fi=p.end();
  p.to({46.22,-.39},{46.76,-2.84},{45.33,-5.37});
  Pt se=p.end();
  p.to({45.1,-7.59},{41.3,-10.95},{38.46,-11.76})
   .to({33.02,-13.74},{27.36,-13.96},{22.13,-13.58})
   .to({15.3,-12.99},{7.68,-12.68},R);
  thumb=Stroke({24.25,4.76},{26.17,3.44},{28.03,2.46},{29.56,1.69});
  thumb.to({31.29,.91},{31.95,-.83},{31.21,-2.47})
       .to({30.47,-4.12},{28.74,-4.78},{27,-4.01})
       .to({23.98,-2.71},{19.96,-1.28},{15.8,.33});
  first=Stroke(fi,{43.06,-2.79},{37.82,-4.05},{31.71,-4.31});
  second=Stroke(se,{42.78,-8.25},{37.21,-8.93},{31.14,-8.32});
  third=Stroke({40.7,-10.24},{38.17,-11.17},{35.56,-11.45},{32.47,-11.52});
  p0={28.28,-1.16};bt={10.71,6.72};
  p1={40.23,-.27};p2={43.31,-2.23};p3={41.66,-4.07};p4={38.84,-5.84};
  mask3=true;mask4=true;opacity=.99;a.gapOpacity=.84;a.midOpacity=.53;a.lowerOpacity=.11;
 }
 if(f==20){ // Reference 33-34. The thumb passes closer to the viewer.
  p=Stroke(L,{4.65,11.19},{9.52,10.96},{13.52,9.77});
  p.to({18.67,8.35},{22.02,5.77},{26.12,4.51})
   .to({30.01,3.39},{34.67,3.57},{38.49,3.08})
   .to({40.11,2.77},{41.66,2.26},{42.05,1.21});
  Pt se=p.end();
  p.to({44.55,.96},{45.70,-.82},{45.11,-3.22});
  Pt fi=p.end();
  p.to({46.77,-4.04},{46.72,-6.76},{44.91,-8.25})
   .to({42.64,-10.58},{39.02,-11.81},{35.41,-12.36})
   .to({30.29,-13.17},{25.52,-13.47},{21.83,-13.33})
   .to({15.89,-13.11},{7.85,-12.37},R);
  thumb=Stroke({15.44,6.45},{19.25,2.94},{24.48,-1.38},{27.56,-3.95});
  thumb.to({29.13,-5.03},{29.45,-6.86},{28.43,-8.34})
       .to({27.41,-9.83},{25.58,-10.17},{24.02,-9.09})
       .to({20.63,-6.98},{16.92,-5.61},{11.86,-3.28});
  first=Stroke(fi,{42.73,-2.64},{36.58,-3.81},{29.87,-4.09});
  second=Stroke(se,{39.15,1.04},{35.04,.42},{30.77,.91});
  third=off(fi);
  p0={25.79,-6.52};bt={10.48,4.06};
  p1={41.56,-5.15};p2={43.50,-2.09};p3={41.34,-2.05};p4={37.92,-2.48};
  mask3=true;mask4=true;opacity=1.01;a.gapOpacity=.81;a.midOpacity=.51;a.lowerOpacity=0.;
 }
 if(f==21){ // Reference 36-37. The pad is still in front as it clears the index.
  p=Stroke(L,{4.48,11.38},{9.71,10.81},{14.14,9.52});
  p.to({18.26,8.35},{21.67,5.81},{25.52,5.1})
   .to({29.78,4.36},{35.26,4.65},{38.11,4.18})
   .to({39.44,3.98},{40.09,3.4},{40.35,2.54});
  Pt fi=p.end();
  p.to({42.65,2.31},{44.84,.92},{44.21,-1.28});
  Pt se=p.end();
  p.to({46.58,-1.89},{47.46,-5.24},{45.03,-6.83});
  Pt th=p.end();
  p.to({46.38,-9.81},{44.12,-11.48},{41.24,-12.18})
   .to({36.21,-13.60},{29.78,-13.30},{25.51,-13.31});
  Pt contact=p.end();
  p.to({25.36,-13.78},{25.11,-14.21},{24.69,-14.58})
   .to({23.41,-15.86},{21.55,-15.84},{20.21,-14.52})
   .to({19.63,-13.99},{19.06,-13.47},{18.47,-13.01});
  Pt upper=p.end();
  p.to({12.56,-12.61},{6.86,-12.03},R);
  thumb=Stroke(contact,{25.87,-12.26},{25.61,-11.00},{24.65,-10.05});
  thumb.to({21.94,-7.2},{18.52,-2.61},{14.11,.25});
  outerThumb=Stroke(upper,{16.18,-10.99},{13.52,-8.51},{10.88,-6.75});fadeIn=.77;
  first=Stroke(fi,{37.58,2.88},{32.79,1.52},{28.42,2.16});
  second=Stroke(se,{41.09,-1.72},{34.23,-3.02},{25.72,-1.97});
  third=Stroke(th,{42.53,-6.47},{34.32,-7.84},{26.56,-6.74});
  p0={22.43,-12.24};bt={10.14,.20};
  p1={41.95,-8.81};p2={43.98,-4.44};p3={41.54,-.22};p4={37.42,1.07};
  mask4=true;opacity=.973;a.gapOpacity=.39;a.midOpacity=.76;a.lowerOpacity=.86;
 }
 if(f==22){ // Reference 39. The little fingertip emerges below the ring finger.
  p=Stroke(L,{4.59,11.99},{9.13,11.63},{14.68,10.41});
  p.to({18.22,9.76},{22.69,6.69},{26.68,6.4})
   .to({30.69,5.88},{35.04,6.32},{38.22,5.51})
   .to({40.13,4.97},{40.61,2.94},{39.33,1.77});
  Pt fi=p.end();
  p.to({42.79,1.77},{45.16,.77},{44.95,-1.41})
   .to({44.86,-2.44},{44.19,-3.04},{42.97,-3.24});
  Pt se=p.end();
  p.to({46.01,-3.45},{47.38,-5.71},{45.44,-7.61})
   .to({44.95,-8.16},{44.0,-8.28},{42.88,-8.51});
  Pt th=p.end();
  p.to({45.67,-9.38},{45.29,-12.51},{41.48,-13.49})
   .to({35.63,-14.91},{25.44,-13.49},{20.71,-13.93});
  Pt contact=p.end();
  p.to({20.95,-14.47},{21.31,-15.01},{21.64,-15.52})
   .to({22.71,-17.09},{22.36,-18.92},{20.87,-19.93})
   .to({19.38,-20.95},{17.56,-20.61},{16.48,-19.04})
   .to({15.44,-17.59},{14.13,-15.8},{12.77,-14.12});
  Pt upper=p.end();
  p.to({9.57,-13.62},{5.01,-12.83},R);
  thumb=Stroke(contact,{19.25,-11.23},{16.53,-7.66},{13.99,-5.01});
  outerThumb=Stroke(upper,{11.62,-12.81},{10.38,-11.3},{8.92,-10.35});fadeIn=.41;
  first=Stroke(fi,{35.54,2.12},{29.59,1.49},{24.7,2.56});
  second=Stroke(se,{38.87,-3.84},{30.49,-3.73},{25.20,-2.91});
  third=Stroke(th,{39.17,-8.96},{30.92,-8.31},{25.05,-8.02});
  p0={19.06,-17.28};bt={9.81,-3.74};
  p1={41.73,-10.76};p2={44.30,-5.62};p3={41.81,-.52};p4={36.98,3.28};
  opacity=.76;a.gapOpacity=.74;a.midOpacity=.91;a.lowerOpacity=.96;
 }
 if(f==23){ // Reference 43-45. Leave enough web for the final opening of the thumb.
  p=Stroke(L,{4.21,12.34},{9.32,12.24},{15.16,11.27});
  p.to({18.57,10.7},{22.52,8.59},{26.85,7.86})
   .to({31.87,7.29},{35.04,7.27},{38.35,6.63})
   .to({40.98,6.09},{40.57,3.48},{38.86,2.16});
  Pt fi=p.end();
  p.to({42.37,2.04},{45.38,1.65},{45.36,-.96})
   .to({45.27,-2.26},{44.16,-3.1},{41.73,-3.39});
  Pt se=p.end();
  p.to({44.86,-3.59},{47.80,-4.10},{47.42,-6.42})
   .to({47.18,-8.72},{43.76,-9.17},{39.45,-9.45});
  Pt th=p.end();
  p.to({42.31,-9.61},{44.76,-10.37},{44.16,-12.53})
   .to({43.42,-14.87},{39.34,-15.07},{36.32,-15.03})
   .to({29.38,-15.11},{20.44,-13.6},{18.59,-14.95});
  Pt contact=p.end();
  p.to({19.12,-16.78},{19.21,-18.06},{19.68,-19.95})
   .to({20.21,-21.89},{19.62,-23.24},{18.01,-24.05})
   .to({16.41,-24.87},{14.64,-24.3},{13.78,-22.6})
   .to({12.52,-19.93},{11.05,-17.61},{9.39,-15.62})
   .to({6.78,-14.41},{3.92,-12.94},R);
  thumb=Stroke(contact,{17.61,-12.61},{16.1,-10.47},{14.51,-9.03});
  first=Stroke(fi,{34.17,2.14},{29.27,1.95},{25.02,2.97});
  second=Stroke(se,{37.36,-3.79},{29.57,-3.52},{25.12,-2.83});
  third=Stroke(th,{34.64,-9.61},{30.36,-9.47},{25.65,-8.93});
  p0={16.56,-21.19};bt={9.5,-7.28};
  p1={41.33,-12.2};p2={44.73,-6.38};p3={42.1,-.74};p4={36.94,4.41};
  opacity=.41;a.gapOpacity=.93;a.midOpacity=.98;a.lowerOpacity=.98;
 }
 // Relaxed chibi thumb. The distal and proximal phalanges share the
 // same direction; only the silhouette rounds off at the very tip.
 jt=mix(bt,p0,.572);
 // Project only once. The same paths feed both body ink and the overlay.
 auto screen=[&](Stroke z){
   for(auto& q:z.parts)q={a.world(q.a),a.world(q.b),a.world(q.c),a.world(q.d)};
   return z;
 };
 a.knuckle=screen(p);a.knuckle.parts[0].a=a.wl;a.knuckle.parts.back().d=a.wr;
 a.thumbLine=screen(thumb);
 a.thumbCrease=screen(fadeIn?outerThumb:off(thumb.start()));
 a.thumbOpacity=opacity;a.radialInk=fadeIn;
 a.lastGap=screen(first);a.seam1=screen(second);a.seam2=screen(third);
 a.web=a.thumbLine.start();
 a.palm=a.knuckle.parts[0].d;
 a.finger[0]={a.world(bt),a.world(jt),a.world(p0),
              spline(f,{{17,3.8},{18,6.1},{19,9.7},{20,12.4},{21,11.8},{22,8.7},{23,5.1},{24,1.3}}),3.56,false};
 Pt loc[]={p0,p1,p2,p3,p4};bool hide[]={false,mask1,mask2,mask3,mask4};
 const Pt base[6][4]={
   {{19.98,2.1},{21.96,-1.7},{24.26,-5.24},{27.24,-8.07}},
   {{20.96,-.21},{22.29,-1.91},{24.01,-4.41},{26.16,-6.29}},
   {{21.73,-3.18},{22.59,-2.61},{23.81,-2.57},{25.13,-2.38}},
   {{22.31,-6.65},{22.92,-3.39},{23.71,-1.61},{24.25,.78}},
   {{22.76,-8.94},{23.21,-4.47},{23.68,-.93},{23.62,2.64}},
   {{23.01,-10.32},{23.41,-5.36},{23.72,-.21},{23.31,4.35}}};
 const Pt joint[6][4]={
   {{29.69,.77},{34.11,-2.79},{35.45,-6.46},{35.57,-9.69}},
   {{30.98,-1.98},{34.41,-3.72},{35.12,-5.53},{34.41,-7.61}},
   {{32,-5.74},{34.63,-2.51},{34.90,-2.44},{33.16,-3.27}},
   {{32.64,-8.95},{34.56,-4.31},{34.71,-1.10},{32.22,.96}},
   {{33.01,-10.82},{34.42,-5.48},{34.59,-.76},{31.67,3.45}},
   {{33.15,-11.72},{34.31,-6.18},{34.59,-.57},{31.5,4.89}}};
 for(int m=0;m<4;++m){
   Tip& t=a.finger[m+1];t.pad=a.world(loc[m+1]);t.hidden=hide[m+1];
   t.knuckle=a.world(joint[f-18][m]);t.base=a.world(base[f-18][m]);
   t.depth=(1.5-m)*6.21*cos(a.orient)+1.55*sin(a.orient);
 }
 a.thumb=a.finger[0].pad;a.middle=a.finger[2].pad;a.ring=a.finger[3].pad;a.outerIndex=a.finger[1].pad;
}
}
