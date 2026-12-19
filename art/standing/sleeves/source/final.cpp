#include "fixed.h"
#include "hair.h"
#include "tail.h"
static Pixel over(Pixel c,Pixel bg){
 return mix(RGB(bg),RGB(c),A(c)/255.).pix();
}
static void compare(const Cel& before,const Cel& after,const wchar_t* name,int x0,int y0,int dw,int dh,int k,Pixel bg){
   Cel page(dw*k*2+3,dh*k,0xff796f92);
   for(int n=0;n<2;n++){
      Cel tmp=n?after:before;
      for(auto& c:tmp.p)c=over(c,bg);
      for(int y=0;y<page.h;y++)for(int x=0;x<dw*k;x++)
         page.p[y*page.w+n*(dw*k+3)+x]=tmp.sample(x0+(x+.5)/k,y0+(y+.5)/k).pix();
   }
   page.save(name);
}
static void zoom(const Cel& art,const wchar_t* name,int x0,int y0,int dw,int dh,int k,Pixel bg){
   Cel temp=art;for(auto& c:temp.p)c=over(c,bg);
   Cel out(dw*k,dh*k,0);
   for(int y=0;y<out.h;y++)for(int x=0;x<out.w;x++)
     out.p[y*out.w+x]=temp.sample(x0+(x+.5)/k,y0+(y+.5)/k).pix();
   out.save(name);
}
int main(){
 Session session;
 Cel initial(L"source/base.png"),appr(L"source/long-hair.png"),hair(L"source/flow.png");
 Cel approvedHair=hairArtwork(appr,hair),tail(L"source/tail.png");
 Cel gen=behindHair(approvedHair,tail);
 gen.save(L"Final-detail.png");
 zoom(gen,L"check/verify.png",0,0,1549,1015,1,0x28213d);
 check(initial.w==820&&initial.h==820&&gen.w==1549&&gen.h==1015,"unexpected dimensions");
 Cel work=initial;
 constexpr int samples=6;
 int minx=820,miny=820,maxx=0,maxy=0;
 int count[2]={},alphaChange[2]={};
 for(int y=506;y<760;y++)for(int x=163;x<656;x++){
    int side=x>410;
    if(x>375&&x<465)continue;
    auto& mask=side?rightRegion:leftRegion;
    auto& field=side?rightMap:leftMap;
    Pt u{(x+.5-156)*3.,(y+.5-463)*3.};
    auto coverage=[&](Pt p,double f){
      double val=mask.weight(p,f);
      if(!side&&p.x<320){
        if(p.y<440)val=max(val,upperOpening.weight(p,f));
        if(p.x<174&&p.y>604)val=max(val,lowerOpening.weight(p,f));
      }
      return val;
    };
    if(coverage(u,15.)<1.e-6)continue;
    Sample sample={{0,0,0},0};
    Pixel src=initial.get(x,y);
    double weight=0;
    for(int j=0;j<samples;j++)for(int i=0;i<samples;i++){
      double xx=u.x+3*((i+.5)/samples-.5),yy=u.y+3*((j+.5)/samples-.5);
      Pt p{xx,yy};double a=coverage(p,12.);
      if(a<=.00001)continue;
      auto r=read(gen,field.map(p));
      sample=sample+r*a;weight+=a;
    }
    if(weight<.00001)continue;
    double area=samples*samples;
    auto merged=Sample::fill(src)*(1.-weight/area)+sample*(1./area);
    Pixel q=merged.straight();
    if(A(q)>247&&A(src)>=246)q=(q&0x00ffffff)|(src&0xff000000);
    if(q==src)continue;
    work.p[y*820+x]=q;
    if(A(q)!=A(src))alphaChange[side]++;
    count[side]++;minx=min(minx,x);maxx=max(maxx,x);miny=min(miny,y);maxy=max(maxy,y);
 }
 work.save(L"Standing-final.png");
 Cel reload(L"Standing-final.png");
 int outside=0,all=0,hand=0;
 for(int y=0;y<820;y++)for(int x=0;x<820;x++){
   if(initial.get(x,y)==reload.get(x,y))continue;
   all++; if(warm(initial.get(x,y)))hand++;
   if(!((x>=192&&x<=370&&y>=540&&y<752)||(x>=164&&x<213&&y>=666&&y<750)||(x>=200&&x<263&&y>=510&&y<610)||(x>=468&&x<=651&&y>=540&&y<757)))outside++;
 }
 printf("Changed %.2f%% L/R %d %d; alpha %d %d; x %d ... %d y %d ... %d. Outside %d\n",100.*all/(820.*820.),count[0],count[1],alphaChange[0],alphaChange[1],minx,maxx,miny,maxy,outside);
 printf("Warm body changes = %d\n",hand);
 check(!hand,"hand pixels");
 compare(initial,work,L"check/t-left.png",192,535,166,224,5,0x231e37);
 compare(initial,work,L"check/t-right.png",470,535,172,226,5,0xfaf8f5);
 compare(initial,work,L"check/t-side.png",154,480,515,282,1,0x28213d);
 zoom(work,L"Detail.png",170,481,490,281,3,0x29233e);
 zoom(work,L"check/t-light.png",85,22,650,780,1,0xfdfcff);
 check(!outside,"protected pixels");
   Cel artReload(L"Final-detail.png");
   int gap=0,protectedPixels=0,tailUpdates=0,under=0;
   for(int y=0;y<artReload.h;y++)for(int x=0;x<artReload.w;x++){
     auto p=approvedHair.get(x,y),q=artReload.get(x,y);
     bool roi=x>=80&&x<=381&&y>=436&&y<=706;
     if(p!=q){
       tailUpdates++; if(!roi||A(p)>=251) protectedPixels++;
       if(y>guide(x)+6.)under++;
     }
     if(roi&&x>=155&&x<=370&&y>=459&&y<guide(x)-5.&&A(p)<180&&A(q)<244)gap++;
   }
   printf("Tail underlay changed %d px, protected %d, missed %d, below %d\n",tailUpdates,protectedPixels,gap,under);
   zoom(artReload,L"check/check-tail.png",0,320,530,530,2,0xf5f2fa);
   zoom(artReload,L"check/check-tail-night.png",0,320,530,530,2,0x28213d);
   compare(approvedHair,artReload,L"Tail-comparison.png",0,320,555,532,1,0x312c46);
   zoom(work,L"check/integrated-tail.png",82,456,253,309,3,0x29233e);
   zoom(work,L"check/day-tail.png",82,456,253,309,3,0xfefeff);
   check(!protectedPixels,"hair and cuffs locked");
}
