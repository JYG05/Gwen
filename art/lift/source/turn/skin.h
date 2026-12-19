#pragma once
namespace Lift {
// All subpixel edges share the same 820-unit camera, including the contour
// across the wrist and the upper hem. Resolve the visible surface per ray.
struct CellRange {
    static const int k=4;
    int x,y,w,h;
    CellRange(const Drawing& a):x(int(a.wrist.x)-21),y(int(a.wrist.y)-28),w(86*k),h(82*k){}
    int index(int i,int j)const{return (j-y)*k*w+(i-x)*k;}
};
struct Near {
 vector<float> d;
 Near(const CellRange& r,const Path& p,double band,bool solid=false){
   int w=r.w,h=r.h;double k=r.k;d.resize(w*h,65536.f);
   vector<unsigned char> parity(w*h,0);
   Pt zero{r.x+.5/k,r.y+.5/k};auto u=p.end();bool skip=!solid;
   for(auto q:p.pts){
     auto s=(u-zero)*k,t=(q-zero)*k;u=q;if(skip){skip=false;continue;}
     auto v=t-s;double size=v.norm2();if(size<1.e-11)continue;
     int l=max(0,int(ceil(min(s.x,t.x)-k*band))),r1=min(w-1,int(floor(max(s.x,t.x)+k*band)));
     int start=max(0,int(ceil(min(s.y,t.y)-k*band))),end=min(h-1,int(floor(max(s.y,t.y)+k*band)));
     for(int j=start;j<=end;++j){
       if(solid&&min(s.y,t.y)<=j&&max(s.y,t.y)>j){
         int i=max(0,int(ceil(s.x+(j-s.y)*v.x/v.y)));
         if(i<w)parity[j*w+i]^=1;
       }
       for(int i=l;i<=r1;i++){
         Pt delta{double(i)-s.x,double(j)-s.y};
         auto& old=d[j*w+i];old=min(old,float((delta-v*sat(delta.dot(v)/size)).norm2()));
       }
     }
   }
   for(int j=0;j<h;j++){bool in=false;for(int i=0;i<w;i++){
     int ix=j*w+i;in^=bool(parity[ix]);d[ix]=sqrtf(d[ix])*(in?-.25f:.25f);
   }}
 }
 double operator()(int i)const{return d[i];}
};
struct Surface{
 const Drawing& a;CellRange r;
 Near hand,rib,wrist,first,central,outer,nearSide,upperThumb;
 Surface(const Drawing& t):a(t),r(t),
   hand(r,Path(a.knuckle.path()).join(a.wristline.path()),4.5,true),rib(r,a.knuckle.path(),2.1),
   wrist(r,a.wristline.path(),2.2),first(r,a.thumbLine.path(),2.3),central(r,a.seam1.path(),2.4),
   outer(r,a.seam2.path(),2.3),nearSide(r,a.lastGap.path(),2.7),upperThumb(r,a.thumbCrease.path(),3.4){}
 Pixel finish(Pixel under,int i,int j)const{
    const int K=CellRange::k;
    if(i<r.x||j<r.y||(i-r.x)*K>=r.w||(j-r.y)*K>=r.h)return under;
    int z0=r.index(i,j);
    if(hand(z0+2*r.w+2)>2.35)return under;
    RGB bg(under),sum{};double ba=A(under)/255.,amount=0;
    auto ink=[](double d,double width){return edge(width*.5+.42,width*.5-.42,d);};
    for(int sy=0;sy<K;sy++)for(int sx=0;sx<K;sx++){
      int z=z0+sy*r.w+sx;
      double d=hand(z);
      if(d>1.17){sum=sum+bg*ba;amount+=ba;continue;}
      Pt w{i+(sx+.5)/K,j+(sy+.5)/K};
      Pt local=a.local(w);
      auto x=local.x,y=local.y;
      // Skin planes: cooler knuckles, thenar highlight, soft finger pads.
      double warmth=.034+.192*edge(9.,44.,x)+.085*edge(-6.,14.,y);
      warmth+=.058*bell((x-19.)/10.2)*bell((y+6.)/7.1)*a.turn;
      warmth+=.25*edge(3.72,.1,-d);
      warmth+=a.turn*.264*bell((w-a.web).len()/5.25);
      double roll=a.turn*(1.-a.up*.45);
      double valley=(y+6.46)+.34*(x-13.2);
      warmth+=.135*roll*bell(valley/3.5)*bell((x-13.41)/6.7);
      warmth-=.104*roll*bell((valley+4.11)/4.3)*bell((x-9.)/7.6);
      warmth+=.082*a.turn*edge(-.56,6.12,y)*bell((x-21.)/11.2);
      RGB c=mix(RGB(0xffedeb),RGB(0xfaafb1),warmth);
      c=mix(c,RGB(0xfff8f6),(.2+.10*a.turn)*bell((x-12.5)/9.)*bell(y/10.));
      c=mix(c,RGB(0xfff6f1),.33*bell((w-a.thumb).len()/4.2)*a.turn);
      for(int k=1;k<5;k++){
         auto& f=a.finger[k];if(f.hidden)continue;
         auto v=f.pad-f.knuckle;
         auto rxy=w-f.knuckle;
         double t=sat(rxy.dot(v)/max(v.norm2(),.5));
         c=mix(c,RGB(0xfffbf8),.22*bell((rxy-v*t).len()/2.15)*edge(24.,36.,x));
      }
      auto etch=[&](double dist,Pt end,Pixel col,double thickness,double strength){
         if(dist>2.05||strength<.005)return;
         double wgt=edge(.18,5.25,(w-end).len())*strength;
         c=mix(c,RGB(0xe29294),.21*wgt*bell(dist/1.53));
         c=mix(c,RGB(col),wgt*ink(dist,thickness));
      };
      if(a.f<18||a.f>23)etch(first(z),a.thumbLine.end(),0x913639,1.21,.79*a.thumbOpacity);
      etch(nearSide(z),a.lastGap.end(),0xa04d53,1.04,.67*a.gapOpacity);
      etch(central(z),a.seam1.end(),0x9e4447,1.03,.72*a.midOpacity);
      etch(outer(z),a.seam2.end(),0xa4464a,1.03,.69*a.lowerOpacity);
      if(a.f>=18&&a.f<=23){
         // The integrated thenar surface rolls across the finger roots.
         // A short soft contact accent follows its edge at peak overlap.
         auto l=a.finger[0];
         auto v=l.pad-l.knuckle;auto delta=w-l.knuckle;
         double depth=bell((a.f-20.25)/1.8);
         double t=sat(delta.dot(v)/v.norm2());
         double dx=(delta-v*t).len();
         double soft=depth*edge(4.65,1.48,dx);
         c=mix(c,RGB(0xffeeec),.55*soft);
         c=mix(c,RGB(0xfffbf6),.42*soft*bell((delta-v*.8).len()/2.9));
         double outside=edge(2.15,4.01,dx);
         double occlusion=bell(first(z)/2.33)*outside*edge(1.9,6.3,(w-a.thumbLine.end()).len());
         c=mix(c,RGB(0xc86b75),depth*.238*occlusion);
         double baseOpacity=1;
         if(a.f==19||a.f==20){
            baseOpacity=edge(0,7.05,(w-a.thumbLine.start()).len());
            if(a.f==19)baseOpacity=.36+.64*baseOpacity;
         }
         etch(first(z),a.thumbLine.end(),0x913639,1.13,.84*a.thumbOpacity*baseOpacity);
         if(a.radialInk>.0)etch(upperThumb(z),a.thumbCrease.end(),0x923942,1.1,.78*a.radialInk);
      }
      double rim=ink(rib(z),1.31),base=ink(wrist(z),1.11);
      double fill=edge(.42,-.42,d);
      double opacity=fill+(1.-fill)*max(.975*rim,.94*base);
      c=mix(c,RGB(0x9a494e),base*.97);
      c=mix(c,RGB(0x89373e),rim*.96);
      sum=sum+c*opacity+bg*((1.-opacity)*ba);amount+=opacity+(1.-opacity)*ba;
    }
    return amount<.001?under:(sum*(1./amount)).pix(byteval(255.*amount/(K*K)));
 }
};
}
