#pragma once
#include "fabric.h"
namespace Lift {
// Continuity with the approved starting painting. Only illumination inside
// the drawn fabric can transfer. Geometry, line work, hair and every finger
// are resolved independently on the current exposure.
struct ClothTone{
 const Stage& b;Cel accepted{L"front/L/30.png"};
 CanvasShader home;Cel reference;
 vector<RGB> delta;
 ClothTone(const Stage& b): b(b),home(b,b.start),reference(home.paint()),delta(820*820){
   vector<RGB> raw(delta.size());vector<double> valid(raw.size(),0);
   for(int y=392;y<601;y++)for(int x=453;x<600;x++){
      int j=820*y+x;
      Pixel u=accepted.p[j],v=reference.p[j];
      double d=home.sleeve.at(x,y);
      double arms=max(home.fore.at(x,y),home.palm.at(x,y));
      if(A(u)<253||A(v)<253||arms>-.9||d<.35)continue;
      double r=edge(84.,168.,min(G(u),G(v)));
      r*=edge(.36,1.83,d);
      r*=edge(-.75,-1.64,arms);
      RGB add=RGB(u)-RGB(v);
      raw[j]=add*min(1.,82./max({1.,abs(add.r),abs(add.g),abs(add.b)}));
      valid[j]=r;
   }
   for(int y=392;y<599;y++)for(int x=454;x<598;x++){
      int j=820*y+x;
      RGB dye{};double weight=.1;
      for(int l=-2;l<=2;l++)for(int k=-2;k<=2;k++){
         int z=j+l*820+k;
         double w=bell(l/1.12)*bell(k/1.12)*valid[z];
         dye=dye+raw[z]*w;weight+=w;
      }
      delta[j]=mix(dye*(1./weight),raw[j],.64*valid[j]);
   }
 }
 RGB color(Pt u)const{
   int x=int(u.x-.5),y=int(u.y-.5);double s=u.x-.5-x,t=u.y-.5-y;
   const auto q=&delta[y*820+x];return mix(mix(q[0],q[1],s),mix(q[820],q[821],s),t);
 }
 void grade(const CanvasShader& w,Cel& c)const{
   double n=w.a.f,fade=1.-edge(30.,43.,n);
   if(fade==0)return;
   static const Exposure joint30(30);
   Chart chart(w.a,joint30,true);
   for(int y=386;y<624;y++)for(int x=450;x<607;x++){
      int j=y*820+x;Pt p{x+.5,y+.5};
      auto pix=c.p[j];double k=w.sleeve.at(x,y);
      double inside=edge(.2,2.,k)*edge(-.42,-1.74,max(w.fore.at(x,y),w.palm.at(x,y)));
      if(inside>0&&G(pix)>63){
        Pt old=chart.uv(p);
        double m=inside*fade*edge(67.,162.,G(pix));
        RGB out=RGB(pix)+color(old)*m;
        c.p[j]=out.pix(A(pix));
      }
   }
 }
};
}
