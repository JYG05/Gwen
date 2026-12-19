#pragma once
namespace Lift {
// All exposed hair follows camera-space splines. None of its coordinates
// depend on the arm's rotation or on which fingers cross in front of it.
struct SilkFinish{
 const Drawing& a;const Detail& base;
 Stroke underarm,innerBand;
 Dist armpit,arcline,lowerBand,cuff,shadeFlap;
 SilkFinish(const Drawing& t,const Detail& lines):a(t),base(lines),
   underarm({459.64,413.78},{460.21,416.63},a.lowKnot-Pt{3.92,1.56},a.lowKnot),
   innerBand(makeBand(a)),armpit({underarm.path()},3.5),arcline({a.cap.path()},4),lowerBand({innerBand.path()},4.1),
   cuff({a.lining.path()},2.4),shadeFlap({a.curlTip.path()},2.6){}
 static Stroke makeBand(const Drawing& a){
   Pt k=a.lowKnot,p=a.inner;
   Pt l=mix(Pt{459.13,439.03},Pt{462.15,436.65},a.travel);
   Stroke s(k,k+Pt{-1.85,5.75},l+Pt{1.72,-4.76},l);
   return s.to(l+Pt{-.74,2.06},p+Pt{-1.4,-1.62},p);
 }
 static double ink(double distance,double width,double feather=.64){return edge(width*.5+feather,width*.5-feather,distance);}
 RGB polish(RGB rgb,RGB old,double x,double y,double ia,double io)const{
   int i=int(x),j=int(y);
   auto D=[&](const Dist& d){return -d.at(i,j);};
   auto stroke=[&](double d,double width,Pixel cl,double opacity){
     rgb=mix(rgb,RGB(cl),opacity*ink(d,width));
   };
   double visible=edge(15.,19.,a.f);
   if(y>409.1 && y<462.2 && x>=457 && x<486.6){
     double join=edge(15.,22.5,a.f)*edge(410.,414.,y);
     double torso=spline(y,{{405,457.22},{410,459.08},{416,460.64},{422,461.79},{427,461.81},{432,460.39},{437,457.94},{443,455.35}});
     double dl=x-torso;
     double by=underarm.path().Y(x);
     double bx=innerBand.path().X(y);
     double capY=a.cap.path().Y(x);
     double iy=by-y;
     double ridge=capY-y;
     double sep=x-a.lowKnot.x;
     double cc=mix(iy,ridge,edge(-.51,.51,sep));
     if(x<=a.lowKnot.x+8.&&y<426.&&dl>-1.2){
       double light=.143+.39*edge(6.6,.28,dl)+.34*edge(5.1,.04,cc);
       RGB natural=mix(RGB(0xffefed),RGB(0xefa1aa),light);
       natural=mix(natural,RGB(0xfffbfa),.51*edge(6.32,11.,cc));
       rgb=mix(rgb,natural,join*edge(-.26,.62,cc)*edge(8.,3.,sep)*edge(13.,6.5,cc));
     }
     if(y>=414&&y<a.inner.y+4.){
        double v=innerBand.end().y-y;
        double m=join*edge(.18,-1.21,cc)*edge(2.14,-.27,x-bx);
        double line=x-bx;
        auto shadow=mix(RGB(0x4f2c65),RGB(0x966cad),.34+.49*edge(.31,10.34,dl));
        auto trim=mix(RGB(0xbb96d0),RGB(0xfaf2ff),edge(.12,5.4,line));
        trim=mix(trim,RGB(0x8e699d),.48*edge(4.1,.11,v));
        auto material=mix(shadow,trim,edge(-.48,.53,line)*edge(-1.,1.,v));
        rgb=mix(rgb,material,m*edge(-.58,.65,dl));
        if(dl>-.2&&line>-.3&&v>0){
            rgb=mix(rgb,trim,join*.82*edge(.33,1.45,line)*edge(5.6,2.,line)*edge(.05,3.,v)*edge(-.48,-1.62,cc));
        }
        if(y>417.4 && y<441.)stroke(abs(dl),1.75,0x331933,join*.98*edge(417.4,419.5,y)*edge(441.,437.,y)*edge(bx+1.6,bx,x));
        stroke(D(lowerBand),1.72,0x321638,.95*join);
     }
     stroke(D(armpit),1.84,0x401b32,.96*join);
     stroke(D(arcline),1.42,0x60365e,.82*join);
   }
   if(ia<-.6 && y>438. && y<518. && x>455&&x<483.){
      double m=visible*edge(-.61,-2.,ia)*edge(-5.,-.2,io)*edge(438.,449.,y)*edge(518.,504.,y);
      double lead=spline(y,{{437,458.1},{451,454.47},{462,455.6},{473,460.67},{484,466.66},{493,470.46},{506,475.96},{528,481.15}});
      double delta=x-lead;
      double l=.074+.34*edge(1.,16.,delta)+.16*bell((delta-9.)/3.5)+.07*bell((delta-4.1)/1.53);
      auto lock=mix(RGB(0x6a4387),RGB(0xedd5fa),l);
      rgb=mix(rgb,lock,m*edge(.81,3.8,delta));
   }
   if(ia<-.65&&y>544&&y<628&&x>488&&x<599.){
      // A single, continuous dark skirt seam runs in front of the long curl.
      double m=edge(-.71,-1.84,ia)*edge(544.,560.,y)*edge(628.,614.,y);
      double atten=visible*edge(-12.2,-4.,io);
      double border=spline(y,{{526,491.9},{539,494.36},{561,497.06},{580,501.01},{592,505.86},{602,510.43},{612,515.2},{625,522.97}});
      double d=x-border;
      double divide=spline(y,{{542,575.4},{565,568.31},{584,559.98},{592,559.12},{598,559.98},{608,563.96},{616,570.31},{625,580.67}});
      double band=x-divide;
      double flow=x-.48*(y-590.)-.009*(y-590.)*(y-590.);
      double curve=flow+2.7*bell((y-601.)/9.3);
      double baseLight=.37+.23*edge(555.,627.,y)+.076*bell((curve-533.)/5.93)+.19*bell((curve-541.4)/6.94);
      baseLight-=.14*bell((curve-526.)/6.7)+.21*bell((band+2.6)/8.64)+.11*bell((d-5.7)/10.);
      auto lock=mix(RGB(0x875ca1),RGB(0xfffaff),sat(baseLight));
      auto other=mix(RGB(0xb394cf),RGB(0xfffeff),.18+.45*edge(2.,21.,band)+.26*bell((band-17.71)/8.));
      other=mix(other,RGB(0x9463af),.41*bell((band-11.-.66*(y-590.))/2.47)*edge(568.,583.,y));
      lock=mix(lock,other,edge(-.42,.51,band));
      lock=mix(lock,RGB(0x542a64),ink(abs(band),1.66)*(.65+.25*edge(582.,606.,y)));
      lock=mix(lock,RGB(0x51295f),.30*edge(-8.1,-.64,ia));
      double mask=atten*m*edge(611.,596.,y)*edge(587.,570.,x);
      double beneath=m*visible*edge(-13.1,-5.7,io)*edge(616.,603.,y);
      auto lit=mix(rgb,lock,mask*edge(-.36,1.34,d));
      rgb=mix(lit,lock,beneath*.36*edge(5.,2.,d)*edge(-.61,.71,d));
      auto bright=mix(RGB(0xfffaff),RGB(0xd0b7e5),.30+.24*bell((d+5.73)/4.21));
      rgb=mix(rgb,bright,m*visible*edge(562.,584.,y)*edge(614.,604.,y)*edge(-4.,-1.,d)*edge(-.6,-1.25,d)*.78);
      stroke(abs(d),1.82,0x42224e,m*visible*edge(-8.,-3.,io));
   }
   // The edge is painted once in visible depth order. Return and toe are
   // slightly thinner in the bright underside, consistent with the master.
   if(x>a.drape.x-2. && y>a.crest.y-8.){
     stroke(D(cuff),1.18,0x71488b,visible*.74);
     if(D(base.rim)<3.1){
       double m=visible*edge(a.drape.x+1.3,a.drape.x+7.8,x);
       double r=D(base.rim);
       double weight=edge(a.crest.x-8.,a.crest.x+9.,x)*edge(18.,26.,a.f);
       if(ia>.24&&y>429.){
          auto sky=mix(RGB(0xfffaff),RGB(0xead8f3),.12+.32*bell((x-a.crest.x-8.)/5.6));
          auto shadow=mix(RGB(0xb18cc5),RGB(0xd9b7e3),edge(.1,6.2,r));
          auto silk=mix(sky,shadow,edge(-.72,.72,base.drop.at(i,j)));
          double keep=edge(.46,2.75,ia)*edge(3.1,1.8,r)*edge(.2,2.,D(base.band))*edge(-.37,.91,-base.arm.at(i,j));
          rgb=mix(rgb,silk,weight*keep*.85);
       }
       stroke(r,1.31,0x542a61,m*(.33+.52*weight));
     }
     if(y>a.lip.y-3.){
       stroke(D(base.side),1.73,0x381a41,visible*.78);
       stroke(D(base.roll),1.72,0x301b39,visible*.81);
       stroke(D(shadeFlap),1.05,0x66376b,visible*.60);
     }
   }
   return rgb;
 }
};
}
