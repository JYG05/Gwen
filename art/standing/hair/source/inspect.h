#pragma once
#include "registry.h"
// Logical coordinates in the 1494x984 detail extract.
constexpr double W=1494.,H=984.;
static Pixel flat(Pixel c,Pixel bg){return mix(RGB(bg),RGB(c),A(c)/255.).pix();}
static void detail(const Cel& art,const wchar_t* name,int x0,int y0,int dw,int dh,int k,Pixel bg){
   Cel temp=art;for(auto& c:temp.p)c=flat(c,bg);
   Cel out(dw*k,dh*k,0);
   for(int y=0;y<out.h;y++)for(int x=0;x<out.w;x++)
     out.p[y*out.w+x]=temp.sample(x0+(x+.5)/k,y0+(y+.5)/k).pix();
   out.save(name);
}
[[maybe_unused]] static Cel reference(const Cel& art){
 Cel out((int)W,(int)H,0);
 for(int y=0;y<out.h;y++)for(int x=0;x<out.w;x++){
   Pt p{clamp((x+.5)*art.w/W,.5,art.w-.51),clamp((y+.5)*art.h/H,.5,art.h-.51)};
   out.p[y*out.w+x]=read(art,p).straight();
 }
 return out;
}
static void split(const Cel& source,const Cel& target,const wchar_t* name,int x0,int y0,int dw,int dh,int k,Pixel bg){
   Cel page(dw*k*2+4,dh*k,0xff867b9d);
   for(int n=0;n<2;n++){
      Cel tmp=n?target:source;
      for(auto& c:tmp.p)c=flat(c,bg);
      for(int y=0;y<page.h;y++)for(int x=0;x<dw*k;x++)
         page.p[y*page.w+n*(dw*k+4)+x]=tmp.sample(x0+(x+.5)/k,y0+(y+.5)/k).pix();
   }
   page.save(name);
}
