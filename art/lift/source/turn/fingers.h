#pragma once
#include "shape.h"
#include "near_turn.h"
namespace Lift {
inline void Drawing::turnHand(){
 const auto A=startLandmarks(),B=sideLandmarks(),C=faceLandmarks(),D=raisedLandmarks();
 const double n=f;
 auto phase=[](double t,double d){return mix(smooth(t),sat(t),d);};
 double toEdge=phase((n-15.)/5.15,.18);
 double toFace=::edge(19.34,24.76,n);
 double toCup=::edge(24.26,30.80,n);
 turn=toFace;
 up=toCup;
 face=turn*(1.-up);
 orient=key(n,{{15,{-69,0}},{17,{-48,0}},{19,{-13,0}},{20,{2,0}},{22,{37,0}},{24,{78,0}},{25,{89,0}},{27,{109,0}},{30,{136,0}}}).x*pi/180.;
 // Local depth order is resolved before any outlines. Hidden segments have
 // their own 3D landmarks. Never substitute one digit for a different one.
 auto position=[&](Pt a,Pt b,Pt c,Pt d){
    Pt q=mix(mix(mix(a,b,toEdge),c,toFace),d,toCup);
    return world(q);
 };
 auto combined=[&](Cubic a,Cubic b,Cubic c,Cubic d){
   return Cubic{position(a.a,b.a,c.a,d.a),position(a.b,b.b,c.b,d.b),position(a.c,b.c,c.c,d.c),position(a.d,b.d,c.d,d.d)};
 };
 knuckle.parts.clear();
 for(int j=0;j<A.silhouette.parts.size();j++)
   knuckle.parts.push_back(combined(A.silhouette.parts[j],B.silhouette.parts[j],C.silhouette.parts[j],D.silhouette.parts[j]));
 // At three-quarter view the index is still round, albeit partially
 // covered. Reshape the turn of the finger at contact instead of shrinking it.
 const double mid=4.*toCup*(1.-toCup),edgeOn=4.*toFace*(1.-toFace);
 auto setAt=[&](int i,Pt p,double wt){
   auto& part=knuckle.parts[(i-1)/3];
   Pt &q=((i-1)%3==0)?part.b:((i-1)%3==1?part.c:part.d);
   q=mix(q,world(p),wt);
   if(i%3==0&&i<51)knuckle.parts[i/3].a=q;
 };
 setAt(25,{46.35,-8.86},edgeOn);setAt(26,{42.78,-9.22},edgeOn);
 setAt(27,{39.47,-9.47},edgeOn);
 setAt(28,{41.79,-9.69},edgeOn);setAt(29,{43.,-10.87},edgeOn);
 setAt(30,{42.02,-12.54},edgeOn);setAt(31,{41.26,-13.86},edgeOn);
 setAt(32,{38.41,-14.41},edgeOn);
 setAt(16,{41.68,6.83},mid);setAt(17,{44.21,6.11},mid);setAt(18,{44.93,3.50},mid);
 setAt(19,{45.51,1.36},mid);setAt(20,{43.82,.38},mid);
 setAt(21,{41.95,.10},mid);
 setAt(22,{45.07,-.52},mid);setAt(23,{47.27,-1.92},mid);
 setAt(24,{47.31,-4.65},mid);
 setAt(25,{48.34,-7.76},mid);setAt(26,{45.14,-8.42},mid);
 setAt(27,{41.55,-7.73},mid);
 setAt(28,{44.64,-8.96},mid);setAt(29,{44.89,-11.39},mid);
 setAt(30,{43.33,-12.63},mid);setAt(31,{41.52,-14.29},mid);setAt(32,{38.91,-13.22},mid);
 setAt(33,{35.54,-12.59},mid);
 setAt(34,{32.11,-11.96},mid);
 auto crease=[&](const Stroke& a,const Stroke& b,const Stroke& c,const Stroke& d){
    Stroke s; int count=d.parts.size();
    double bounds[4]={0,.365,.734,1.}; if(count==2)bounds[1]=.689;bounds[count]=1.;
    for(int i=0;i<count;i++){
       auto frag=[&](const Stroke& t){return portion(t.parts[0],bounds[i],bounds[i+1]);};
       s.parts.push_back(combined(frag(a),frag(b),frag(c),d.parts[i]));
    }
    return s;
 };
 // At the ulnar view, overlapping pads occupy the same image space.
 // Recede the far fingertips behind the little finger, leaving an unbroken
 // curved contour on the near side and a small visible middle fingertip.
 double overlap=bell((n-19.63)/1.07);
 setAt(7,{27.43,5.63},overlap);setAt(8,{29.49,4.62},overlap);setAt(9,{31.71,4.22},overlap);
 setAt(10,{34.17,3.8},overlap);setAt(11,{36.74,3.6},overlap);setAt(12,{38.44,3.21},overlap);
 setAt(13,{39.83,2.93},overlap);setAt(14,{41.31,2.62},overlap);setAt(15,{42.06,1.74},overlap);
 setAt(16,{43.10,1.36},overlap);setAt(17,{43.91,.56},overlap);setAt(18,{44.21,-.57},overlap);
 setAt(19,{44.41,-1.34},overlap);setAt(20,{44.29,-1.91},overlap);setAt(21,{44.04,-2.36},overlap);
 setAt(22,{45.77,-3.18},overlap);setAt(23,{45.88,-4.73},overlap);
 setAt(24,{45.27,-6.11},overlap);setAt(25,{44.41,-8.19},overlap);
 setAt(26,{42.63,-9.24},overlap);setAt(27,{40.70,-10.04},overlap);
 setAt(28,{39.98,-10.40},overlap);setAt(29,{39.25,-10.61},overlap);
 setAt(30,{38.54,-10.85},overlap);setAt(31,{36.80,-11.41},overlap);setAt(32,{34.55,-11.91},overlap);
 // Anatomical order of the visible seams reverses at the edge-on view.
 lastGap=crease(A.a,B.a,C.a,D.a);
 seam1=crease(A.b,B.b,C.b,D.b);
 seam2=crease(A.c,B.c,C.c,D.c);
 lastGap.parts[0].a=knuckle.parts[4].d;seam2.parts[0].a=knuckle.parts[8].d;seam1.parts[0].a=knuckle.parts[6].d;
 auto adjust=[&](Pt& p,double x,double y){p=mix(p,world({x,y}),mid);};
 adjust(seam2.parts[0].b,39.14,-7.27);adjust(seam2.parts[0].c,37.28,-7.06);adjust(seam2.parts[0].d,34.49,-7.05);
 seam2.parts[1].a=seam2.parts[0].d;
 adjust(seam2.parts[1].b,32.28,-7.04);adjust(seam2.parts[1].c,29.24,-7.42);
 adjust(seam1.parts[0].b,40.34,-.03);adjust(seam1.parts[0].c,39.86,-.14);adjust(seam1.parts[0].d,38.93,-.33);
 seam1.parts[1].a=seam1.parts[0].d;
 adjust(seam1.parts[1].b,37.66,-.59);adjust(seam1.parts[1].c,36.41,-.70);adjust(seam1.parts[1].d,34.61,-.79);
 seam1.parts[2].a=seam1.parts[1].d;
 adjust(seam1.parts[2].b,32.42,-.8);adjust(seam1.parts[2].c,29.33,-.36);
 thumbLine=part(combined(A.web.parts[0],B.web.parts[0],B.web.parts[0],B.web.parts[0]));
 thumbLine.parts[0].a=knuckle.parts[2].d;
 thumbCrease=part(combined(B.web.parts[0],B.web.parts[0],C.web.parts[0],D.web.parts[0]));
 thumbCrease.parts[0]={knuckle.parts[12].d,knuckle.parts[12].d+Pt{-1.4,1.25},knuckle.parts[12].d+Pt{-3.6,.64},knuckle.parts[12].d+Pt{-5.16,-.16}};
 gapOpacity=::edge(15.,18.7,n)*(.85-.42*bell((n-20.)/1.53))+.12*turn;
 thumbOpacity=::edge(19.01,15.63,n);
 lowerOpacity=1.-.875*bell((n-19.66)/1.38);midOpacity=1.-.127*bell((n-19.86)/2.);
 gapOpacity*=1.-.38*overlap;
 wl=knuckle.start();wr=knuckle.end();
 wristline=Stroke(wr,position({-2.16,-9.44},{-2.11,-8.84},{-3.59,-8.11},{-4.1,-7.42}),
     position({-3.22,6.13},{-2.31,5.64},{-4.05,4.76},{-4.38,4.64}),wl);
 auto vc=[&](Pt a,Pt b){return mix(a,b,travel);};
 braceA=Stroke(sleeveL,sleeveL+vc({7.55,7.36},{12.35,2.24}),wl-vc({3.95,5.96},{9.72,2.52}),wl);
 braceB=Stroke(sleeveR,sleeveR+vc({4.54,8.13},{8.27,5.73}),wr-vc({4.5,6.37},{7.55,3.54}),wr);
 web=knuckle.parts[12].d;
 palm=knuckle.parts[0].d;
 middle=knuckle.parts[7].d;ring=knuckle.parts[5].d;outerIndex=knuckle.parts[9].d;
 // Tip records in invariant anatomical order. Positions in the narrow side
 // projection stay behind the outer pads. The six near-side crossings have their own
 // measured thumb and fingertip coordinates, installed by closeTurn below.
 const FirstExposure home(15);
 Pt ez=dir(home.roll);
 auto xy=[&](Pt p){return Pt{(p-home.wrist).dot(ez),(p-home.wrist).dot(perp(ez))};};
 auto record=[&](int i,Pt b,Pt j,Pt p,double r,bool hidden,double depth){
    finger[i]={world(b),world(j),world(p),depth,r,hidden};
 };
 auto tr=[&](Pt a,Pt b,Pt c,Pt d){return mix(mix(mix(a,b,toEdge),c,toFace),d,toCup);};
 auto prior=[&](int i){return xy(home.finger[i].pad);};
 double phi=orient;

 Pt bt=key(n,{{15,xy(home.finger[0].base)},{17,{10.71,7.51}},{19,{10.15,1.52}},{21,{9.6,-5.7}},{24.8,{9.31,-10.04}},{30,{10.93,-10.6}}});
 Pt jt=key(n,{{15,xy(home.finger[0].knuckle)},{17,{22.65,7.01}},{19,{21.78,-.91}},{21,{17.03,-8.64}},{24.8,{13.68,-17.6}},{30,{19.41,-15.58}}});
 Pt pt=key(n,{{15,prior(0)},{16,{31.82,7.06}},{17,{30.17,5.76}},{18,{28.37,2.98}},{19,{26.25,-2.36}},{20,{23.11,-7.43}},{21,{19.30,-12.49}},{22,{16.93,-16.77}},{23,{15.37,-21.04}},{24.71,{15.12,-24.22}},{27,{18.86,-21.86}},{30,{25.39,-17.22}}});
 record(0,bt,jt,pt,3.56,false,1.71+8.0*cos(phi)-4.5*up);
 thumb=finger[0].pad;
 Pt atEdge[4][3]={{{22.3,-1.7},{32.5,-3.96},{41.67,-4.88}},{{22.67,-1.9},{34.82,-3.64},{43.45,-4.91}},{{23.77,-2.55},{34.46,-3.59},{41.34,-4.82}},{{24.8,-3.04},{32.04,-3.83},{36.68,-5.01}}};
 Pt atOpen[4][3]={{{23.14,-11.55},{33.2,-12.58},{41.29,-12.99}},{{23.58,-6.04},{34.22,-6.52},{45.38,-6.56}},{{23.78,.42},{34.59,-.31},{42.57,-.46}},{{23.17,6.1},{31.47,6.11},{37.03,5.55}}};
 Pt atCup[4][3]={{{23.74,-6.08},{33.71,-6.12},{42.48,-10.13}},{{24.06,-.73},{35.72,-1.51},{45.53,-6.48}},{{23.21,5.22},{33.52,4.86},{43.10,-.01}},{{22.74,11.02},{30.8,11.91},{39.03,7.03}}};
 for(int m=0;m<4;m++){
   int i=m+1;auto e=home.finger[i];
   auto P=[&](Pt h,int k){return tr(xy(h),atEdge[m][k],atOpen[m][k],atCup[m][k]);};
   Pt b=P(e.base,0),j=P(e.knuckle,1),p=P(e.pad,2);
   p.y+=toCup*(1.-toCup)*(m==0?4.5:m==1?6.26:m==2?2.54:1.04);
   p.y+=edgeOn*(m==0?-2.13:m==1?-1.2:m==2?.27:1.55);
   p.x+=edgeOn*(m==0?-1.8:m==1?-.61:m==2?-.48:.35);
   p.y+=mid*(m==0?-.44:m==2?.59:0.);
   // In the few exposures where the depth order changes the projected
   // pad can no longer be inferred from a visible contour alone. Keep each
   // trace on a measured rail through the interrupted silhouette.
   static const Pt stations[14][4]={
     {{38.63,2.97},{43.03,1.84},{44.27,-3.04},{42.26,-7.9}},
     {{38.35,3.36},{42.76,1.2},{43.77,-3.38},{41.24,-8.21}},
     {{38.95,2.09},{42.63,.18},{42.54,-4.45},{40.31,-8.13}},
     {{39.89,-.58},{42.71,-1.56},{42.15,-4.15},{39.14,-6.23}},
     {{40.01,-5.84},{43.01,-4.32},{41.96,-2.84},{38.31,-1.03}},
     {{39.68,-9.74},{43.29,-5.56},{41.55,-1.19},{37.56,1.72}},
     {{39.83,-11.41},{43.91,-6.14},{41.86,-1.02},{37.06,2.79}},
     {{40.51,-12.36},{44.56,-6.59},{41.92,-.94},{36.84,4.22}},
     {{41.04,-12.87},{45.16,-6.71},{42.29,-.61},{36.94,5.32}},
     {{41.23,-12.86},{45.35,-6.52},{42.56,-.35},{37.06,5.65}},
     {{41.24,-12.22},{45.06,-5.72},{42.36,.27},{37.08,6.31}},
     {{41.22,-11.04},{44.97,-4.62},{41.95,.94},{36.89,6.95}},
     {{41.36,-10.77},{45.36,-4.64},{41.87,1.04},{36.98,7.36}},
     {{41.86,-11.14},{45.35,-5.89},{42.13,.26},{37.98,7.37}}
   };
   Pt offset=(f<30?stations[f-16][m]:array<Pt,4>{Pt{42.,-11.27},Pt{45.47,-6.52},Pt{42.53,-.42},Pt{39.03,7.03}}[m])-p;
   b=b+offset*.32;j=j+offset*.72;p=p+offset;
   bool occluded=(n<=16&&(i==1||i==4))||(n>=19&&n<=20&&(i==1||i==3))||(n==21&&i==1);
   double rz=(1.5-m)*6.21*cos(phi)+1.55*sin(phi);
   if(n>=25)rz=(m-1.5)*6.21*up+1.55;
   record(i,b,j,p,e.radius,occluded,rz);
 }
 closeTurn(*this);
}
}
