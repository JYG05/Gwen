#pragma once
#include "registry.h"
// Smooth interpolation of the user's screen annotation in the original
// 1549px crop. The lower edge must be common to both exposed windows.
double guide(double x){
   const Pt knots[]={{40,670.5},{82,680},{124,685},{177,690},{215,691.4},{266,691.4},{282,690.9},{301,686.5},{324,674.2},{348,661.3},{363,655}};
   int last=int(std::size(knots))-1;if(x<knots[0].x)return knots[0].y;
   for(int i=1;i<=last;i++)if(x<=knots[i].x){
      auto p=knots[i-1],q=knots[i];
      double d=q.x-p.x;
      auto slope=[&](int j){ auto s=knots[min(j+1,last)]-knots[max(j-1,0)];return s.y/s.x; };
      double t=(x-p.x)/d;
      return mix(p.y,q.y,smooth(t))+d*t*(1.-t)*(slope(i-1)*(1.-t)-slope(i)*t);
   }return knots[last].y;
}
// Sample the new underpainting strictly through the transparent openings.
// The approved foreground, including the complete cuff contours, remains fixed.
static Cel behindHair(const Cel& front,const Cel& tail){
   check(tail.w==1549&&tail.h==1015,"tail crop");
   Cel all=front;
   for(int y=443;y<703;y++)for(int x=90;x<=380;x++){
      auto before=front.get(x,y);
      const double u=x+.5,v=y+.5,d=v-guide(u);
      if(A(before)>=251||d>4.5||x<151)continue;
      if(u<242&&v<566)continue;
      if(u<169&&v<660)continue;
      if(u<226&&v<603&&u<752.-v*.92)continue;
      if(u<175&&v>651&&x<165)continue;
      bool nearSkirt=v>615&&u>243;
      Pt src;
      if(!nearSkirt){
         double w=edge(620.,678.,v),h=edge(667.,685.,v);
         double t=clamp(u+12.*edge(592.,460.,v)+2.5*edge(650.,588.,v)-6.*w,173.,353.);
         src={mix(t,178.+.65*(u-181.),h),mix(v+8.*w,702.5+d,h)};
      }else{
         double w=edge(-39.,-8.,d);
         double tx=mix(267.+.68*(u-275.),276.+.59*(u-275.),w);
         tx=min(306.,max(251.,tx));
         double ty=708.-.0016*(tx-267.)*(tx-267.);
         src={tx,ty+d};
      }
      Sample layer=read(tail,src);
      if(d<-3.&&layer.a>.8)layer=layer*(1./layer.a);
      if(d>=3.8)continue;
      auto actual=Sample::fill(before);
      all.p[y*all.w+x]=(actual+layer*(1.-actual.a)).straight();
   }
   return all;
}
