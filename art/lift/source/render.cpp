#include "sculpt.h"
using namespace Lift;
int main(int argc,char**argv){
   Session session;
   Study study;
   Cel t(684,1000,0xff292239);
   Cel zoom(712,1072,0xff292239);
   int pos=0;
   for(int i=0;i<=15;i++){
     if(argc>1&&i!=0&&i!=7&&i!=12&&i!=15)continue;
     auto c=study.draw(i);
     wchar_t filename[50];swprintf(filename,50,L"check/L%02d.png",i);c.save(filename);
     showGrid(t,c,(i%4)*171,i/4*250,439,380,171,250,1,false);
     if(i==0||i==7||i==12||i==15){
        showGrid(zoom,c,pos%2*356,pos/2*536,433,371,178,268,2,false);
        pos++;
     }
   }
   zoom.save(L"check/early.png");if(argc==1)t.save(L"check/fifteen.png");
}
