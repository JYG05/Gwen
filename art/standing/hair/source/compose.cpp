#include "regions.h"
// Composite only the retouched hair. The original sprite remains at its
// original origin, with straight alpha and the original face, arms and dress.
static Sample artAt(const Cel& patch,Pt p){
  Pt v=mapArt(p);
  auto q=read(patch,{v.x*patch.w/W,v.y*patch.h/H});
  if(q.a>248./255.)return q*(1./q.a);
  if(q.a<3./255.)return {{0,0,0},0};
  return q;
}
static void put(const Cel& patch,const Cel& src,Cel& out,Pt p,double pitch,int x,int y,int samples){
   double w=exposure(p);
   if(w<.000001&&exposure(p+Pt{-1.,0.})<.000001&&exposure(p+Pt{1.,0.})<.000001)return;
   Sample sum={{0,0,0},0};double total=0.;
   for(int a=0;a<samples;a++)for(int b=0;b<samples;b++){
      Pt z=p+Pt{(a+.5)/samples-.5,(b+.5)/samples-.5}*pitch;
      double cover=exposure(z);
      if(cover<=0.)continue;
      auto q=artAt(patch,z);
      total+=cover;sum=sum+q*cover;
   }
   if(total<=1.e-6)return;
   const Pixel base=src.get(x,y);
   double inv=1./(samples*samples);
   auto fresh=Sample::fill(base)*(1.-total*inv)+sum*inv;
   Pixel cut=fresh.straight();
   out.p[y*out.w+x]=cut;
}
static void render(const Cel& orig,const Cel& patch,Cel& output,int samples){
   for(int y=330;y<=608;y++)for(int x=180;x<651;x++){
     if(x>=350&&x<=484)continue;
     Pt p{(x+.5-167)*3.,(y+.5-301)*3.};
     put(patch,orig,output,p,3.,x,y,samples);
   }
}
static void details(const Cel& orig,const Cel& patch){
   Cel result=orig;
   for(int y=72;y<=914;y++)for(int x=55;x<1448;x++){
     if(x>530&&x<970)continue;
     Pt p{x+.5,y+.5};
     put(patch,orig,result,p,1.,x,y,1);
   }
   result.save(L"check/high.png");
   detail(result,L"check/hair.png",0,0,1494,984,1,0x231e37);
}
int main(int argc,char** argv){
 Session windows;
 Cel orig(L"source/approved.png"),patch(L"source/pass.png");
 check(orig.w==820&&orig.h==820,"approved standing size");
 Cel work=orig;
 render(orig,patch,work,argc>1?atoi(argv[1]):5);
 work.save(L"Standing.png");
 Cel reload(L"Standing.png");
 int edits=0,skin=0,excess=0,body=0,protectedArea=0,knob=0,l=820,t=820,r=0,b=0;
 int pixels[5]={};
 // Outline in the marked screenshot's extracted reference. Test all pixels
 // in the actual lobe, allowing the unmarked long strand to curve inward.
 Mask removed({{1310,563},{1335,569},{1358,580},{1374,600},{1386,620},{1386,678},
 {1383,710},{1378,750},{1375,760},{1365,770},{1355,780},{1336,790},
 {1292,790},{1272,780},{1258,770},{1249,760},{1251,750},{1257,740},
 {1263,720},{1265,700},{1272,690},{1282,680},{1291,670},{1299,660},
 {1302,650},{1302,618},{1305,600},{1309,580}});
 int removedCount=0;
 for(int y=480;y<578;y++)for(int x=573;x<644;x++){
    double u=(x+.5-167)*3.*1488./1494.,v=(y+.5-301)*3.*980./984.;
    if(removed.weight({u,v},.35)>.5){
     if(A(orig.get(x,y))>0)removedCount++;
     if(A(reload.get(x,y))>0){
       ++knob;if(knob<8)printf("in red %d,%d a %d\n",x,y,A(reload.get(x,y)));
     }
    }
 }
 printf("Removed %d nonzero-alpha pixels inside the guide\n",removedCount);
 for(int y=0;y<orig.h;y++)for(int x=0;x<orig.w;x++){
    auto a=orig.get(x,y),c=reload.get(x,y);
    if(a==c)continue;
    ++edits;
    Pt k{(x+.5-167)*3.,(y+.5-301)*3.};
    if((warm(a)&&A(a)>128)||(warm(c)&&A(c)>128))skin++;
    if((x>=281&&x<=330&&y>=512&&y<=567)||(x>=503&&x<=550&&y>=512&&y<=568))++body;
    if(cuffDist(k)<-0.8||tailDist(k)<-.8)++protectedArea;

    if(!((x>=182&&x<=346&&y>=326&&y<=603)||(x>=492&&x<=648&&y>=405&&y<=597)))++excess;
    l=min(x,l);r=max(x,r);b=max(y,b);t=min(y,t);
    ++pixels[x<410?(y<398?0:y<515?1:2):(y<493?3:4)];
 }
 printf("Changed %d of %dx%d (%.2f%%) at (%d,%d)..(%d,%d); hand %d, outside %d. Hair target coverage %d %d %d %d %d\n",edits,orig.w,orig.h,edits*100./(orig.w*orig.h),l,t,r,b,skin,excess,pixels[0],pixels[1],pixels[2],pixels[3],pixels[4]);
 split(orig,reload,L"Compare.png",187,312,464,309,2,0xf7f5fc);
 detail(reload,L"check/whole-dark.png",0,0,820,820,1,0x2a233e);
 split(orig,reload,L"check/left.png",181,318,172,297,4,0x2a233e);
 split(orig,reload,L"check/right.png",479,351,192,273,4,0xfdfbff);
 detail(reload,L"check/day.png",185,318,470,308,3,0xfaf8fd);
 detail(reload,L"check/night.png",185,318,470,308,3,0x29233e);
 if(argc==1||argc>2)details(Cel(L"source/locks.png"),patch);
 printf("Changed in full hand bounds %d, sleeve or tail interior %d, residual tuft pixels %d\n",body,protectedArea,knob);
 check(!skin&&!excess&&!body&&!protectedArea&&!knob,"protected pixels changed");
}
