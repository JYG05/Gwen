// Deterministic offline art proof. Fixtures only live in this tool.
#define _WIN32_WINNT 0x0A00
#define WINVER 0x0A00
#define UNICODE
#include <objidl.h>
#include "pet/rig.h"
#include "pet/motion.h"
#include "projection.h"
#include <random>
#include <cstdio>
#include <fcntl.h>
#include <io.h>
using namespace Sky;
struct Session{
 ULONG_PTR tok;GD::GdiplusStartupInput g;
 Session(){if(GD::GdiplusStartup(&tok,&g,nullptr)!=GD::Ok)std::exit(2);}
 ~Session(){GD::GdiplusShutdown(tok);}
};
void save(Buffer& b,const wchar_t* file){
 auto dst=b.surface();CLSID png;CLSIDFromString(L"{557cf406-1a04-11d3-9a73-0000f81ef32e}",&png);
 if(dst.Save(file,&png,nullptr)!=GD::Ok)std::exit(3);
}
std::shared_ptr<View> samples(Epoch time){
 auto v=make_shared<View>();v->serial=45;
 v->limitState=v->listState=Fetch::ready;
 v->quota[0]={};v->quota[1]={true,42,time+86400*5};
 for(int j=0;j<4;j++)v->jobs[j/2].push_back({string(),(const wchar_t*[]){L"优化翻页动效",L"调整摇铃节奏",L"修复睡眠唤醒",L"导出星环原画"}[j],time-(const long long[]){480,180,802,1888}[j],{}});
 return v;
}
inline void put(Buffer& dst,const Buffer& source,int x,int y,int opacity=256){
 if(opacity<=0)return;
 for(int j=max(0,-y);j<min(source.height,dst.height-y);j++){
   auto* d=dst.data.data()+dst.width*(j+y)+x;
   auto* s=source.data.data()+j*source.width;
   for(int i=max(0,-x);i<min(source.width,dst.width-x);i++){
     auto p=s[i];if(!(p>>24))continue;
     if(opacity!=256)p=lerpPx(0,p,opacity);
     d[i]=p+lerpPx(d[i],0,(p>>24)+1);
   }
 }
}
struct SceneProof{
 static constexpr int W=1080,H=544,n=456;
 Buffer backdrop,front,pet,tile;Player player;Motion motion;Gallery lib;
 Projection panels[3];
 Epoch now=1797389034;auto fixture()const{return samples(now);}
 SceneProof(){
   if(!player.load(n))std::exit(4);
   pet.set(n,n);
   background(1);
   motion.nextBlink=3.55;
 }
 void background(int sign,bool light=false){
   backdrop.set(W,H);
   for(int j=0;j<H;j++)for(int i=0;i<W;i++){
     double x=sign>0?i:W-i;
     double u=(x-.29*W)/(W*.44),v=(j-.42*H)/(.55*H);
     double w=(x-.79*W)/(W*.47),z=(j-.85*H)/(.69*H);
     double l=std::exp(-2.2*(u*u+v*v)),g=std::exp(-1.7*(w*w+z*z));
     auto c=[](double v){return unsigned(std::clamp(v,0.,255.)+.5);};
     backdrop.data[j*W+i]=light?0xfff3f0fc:(0xff000000|(c(18+29*l+14*g)<<16)|(c(16+21*l+10*g)<<8)|c(36+46*l+27*g));
   }
   auto page=backdrop.surface();GD::Graphics g(&page);Paint p(g);
   std::mt19937 rand(389);for(int i=0;i<127;i++){
     float u=float(rand()%(W-30))+15,v=float(rand()%(H-30))+15;
     if(i%18==6)p.star(u,v,4.7f,0x62e6d4ff);
     else p.circle(u,v,.44f+(rand()%54)*.013f,((rand()%114+53)<<24)|0xd8d2ff);
   }
   p.text(L"光幕演示   ·   示例数据",sign>0?W-32.f:32.f,H-20.f,330.f,15.f,light?0xff625a78:0xa9d2c9f1,Paint::Plain,sign>0?1:-1);
 }
 void draw(double t,int sign,int theme,bool showApp=true){
   auto control=motion.frame(t);front=backdrop;
   player.draw(pet.data.data(),n,control);
   int x=sign>0?0:W-n,y=(H-n)/2;
   put(front,pet,x,y);
   auto& spell=motion.stellar;
   double reveal=spell.reveal(t);
   if(!showApp||reveal<=.001)return;
   int nPage=spell.panel(t);Presentation pane;pane.theme=theme;pane.page=nPage;
   auto& panel=panels[nPage];
   POINT a{x+int(lround(player.orb.x)),y+int(lround(n*(sign>0?246.72:242.)/820.))};
   auto location=locate({14,0,W-14,H},a,int(lround(player.orbRadius)),H/2,n,112,sign);
   auto utc=now+(int)t;
   if(!panel.r.data||!panel.r.sameFace({location,pane,{},utc})||(nPage==2&&panel.r.utc!=utc)){
     if(!panel.draw(lib,tile,{location,pane,fixture(),utc}))std::exit(5);
   }
   put(front,panel.raster,location.x,location.y,int(lround(256*reveal)));
 }
 void hold(int hand,int theme,int page,bool light=false){
   auto& s=motion.stellar;
   s.open(0.,hand);for(int i=0;i<page;i++)s.spin(.59);
   background(hand,light);draw(2.15,hand,theme);
 }
 void video(){
   _setmode(_fileno(stdout),_O_BINARY);
   for(int sign:{1,-1}){
     auto& s=motion.stellar;s=Stellar{};
     background(sign);
     for(int frame=0;frame<60*10;frame++){
       double t=frame/60.;
       if(frame==26){s.open(t,sign);s.rate(240);}
       if(frame==162||frame==285||frame==417)s.spin(t);
       if(frame==523)s.recall(t);
       if(t>=.44)s.tick(t,false,false);
       draw(t,sign,sign>0?0:2);
       if(fwrite(front.data.data(),sizeof(unsigned),front.data.size(),stdout)!=front.data.size())std::exit(6);
     }
   }
 }
};
int main(int argc,char** argv){
 Session startup;
 SceneProof movie;
 if(argc>1){movie.video();return 0;}
 for(int j=0;j<9;j++){
    int page=j==8?2:(j<7?j/3:1),theme=j==8?2:(j<6?j%3:0);
    movie.hold(j==3||j==4||j==6?-1:1,theme,page,j==7);
    wchar_t file[64];swprintf(file,64,L"inspect/view%d.png",j+1);
    save(movie.front,file);
 }
 return 0;
}
