#include "ink.h"
using namespace Lift;
int main(int argc,char** argv){
 Session session;
 Cel stand(L"source/standing.png");Cel close(4*110*4,2*113*4,0xff292239);
 int k=0;
 for(int n=1;n<=30;++n){
   bool sample=n==1||n==15||n==23||n==30;
   if(argc==1&&!sample)continue;
   Drawing a(n);Pass p(a);
   Cel src(a.dest().c_str()),r=p.draw(src,stand);
   wchar_t out[100];swprintf(out,100,L"front/L/%02d.png",n);r.save(out);
   if(sample){
      showGrid(close,src,440*k,0,433,361,110,113,4);
      showGrid(close,r,440*k,452,433,361,110,113,4);
      ++k;
   }
   printf("%02d (%5.2f,%5.2f) %.2f + %.2f, exit %.2f\n", n,p.b.E.x,p.b.E.y,p.b.angle,p.b.fore,p.b.visible);
 }
 close.save(L"check/front/study.png");
 return 0;
}
