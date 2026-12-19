#pragma once
#include "reader.h"
#include "face.h"
namespace Sky {
struct Place {
 int x=0,y=0,w=0,h=0,card=0,space=0,dir=0;
 int focus=0;
 double scale()const{return card/680.;}
 int offset()const{return dir>0?space:0;}
 bool operator==(const Place& r)const{
   return w==r.w&&h==r.h&&dir==r.dir&&card==r.card&&focus==r.focus;
 }
 GD::PointF local(float X,float Y)const{return {float((X-offset())/scale()-40.),float(Y/scale()-12.)};}
};
inline Place locate(RECT work,POINT anchor,int radius,int mid,int size,int dpi,int hand){
 // Leave the active edge of the instrument, horns and fingertips uncovered.
 Place p;p.dir=hand;
 int start=anchor.x+hand*int(std::lround(.32*radius));
 int room=std::max(1,hand>0?int(work.right)-start:start-int(work.left));
 int tall=std::max(1,int(work.bottom-work.top));
 double desired=std::clamp(std::max(dpi/128.,size/411.),.735,1.43);
 double scale=std::min({desired,room/733.,tall/470.});
 p.card=std::max(1,int(std::floor(680*scale)));
 p.space=std::max(0,int(std::floor(50*scale)));
 p.w=p.card+p.space;p.h=std::max(1,int(std::round(464*p.scale())));
 p.x=hand>0?start:start-p.w;
 p.y=std::clamp(mid-p.h/2,int(work.top),std::max(int(work.top),int(work.bottom)-p.h));
 p.focus=int(std::lround((anchor.y-p.y)/p.scale()));
 return p;
}
inline void castLight(Buffer& page,const Place& f){
 // Inverse distance from the projecting gem, with a soft aperture. Interpolate
 // a continuous transmittance field to avoid a polygon seam on pale desktops.
 float scale=float(f.scale());
 auto curve=[](float q){q=std::clamp(q,0.f,1.f);return q*q*(3.f-2.f*q);};
 const int count=std::min(page.width,int(std::ceil(scale*253.f)));
 for(int i=0;i<count;i++){
   float x=(i+.5f)/scale,dx=x/246.f;
   float t=(1.f-curve(.99f*dx));
   float mid=f.focus+(224.f-f.focus)*dx;
   float div=1.f/(2.2f+dx*222.f);
   int pos=f.dir>0?i:f.w-1-i;
   for(int j=0;j<f.h;j++){
      float z=std::abs(((j+.5f)/scale-mid)*div);
      if(z>=1.12f)continue;
      float shade=curve((1.12f-z)*3.2f);
      float silk=curve((.63f-z)*4.f);
      float weight=t*shade*(.26f+.17f*silk+.09f*curve((.29f-z)*5.5f));
      unsigned alpha=unsigned(255*weight+.5f);
      unsigned R=unsigned((158+44*silk)*weight+.5f),G=unsigned((121+45*silk)*weight+.5f);
      page.data[j*f.w+pos]=alpha<<24|R<<16|G<<8|alpha;
   }
 }
}
inline void rays(GD::Graphics& g,const Place& pos){
 auto state=g.Save();
 float scale=float(pos.scale());
 if(pos.dir<0)g.TranslateTransform(float(pos.w),0);
 g.ScaleTransform(pos.dir*scale,scale);
 Paint p(g);
 float y=float(pos.focus);
 // Taper toward the surface of the orb. The fan converges under the
 // dark glass. The type stays upright whichever hand is raised.
 for(int j=10;j>=1;j--)p.circle(7.5f,y,j*1.1f,0x12d2a2ff);
 p.star(7.5f,y,7.8f,0xfffcf6ff);
 for(int i=0;i<6;i++){
   float target[]={39,89,158,222,316,396};
   GD::LinearGradientBrush fiber(GD::PointF(0,0),GD::PointF(225,0),GD::Color(i==2?0xd4fff5ff:0x9fe0c6ff),GD::Color(0x00ece4ff));
   GD::Pen pen(&fiber,i==2?1.65f:1.04f);
   float t=target[i];g.DrawBezier(&pen,0.f,y,55.f,y+(t-y)*.34f,114.f,y+(t-y)*.49f,209.f,t);
 }
 for(int i=0;i<4;i++){
    float u[]={34,57,79,106},b[]={144,222,292,79};
    float x=u[i],v=y+(b[i]-y)*(x/207.),r=i==1?10:4;
    for(int j=4;j>0;j--)p.circle(x,v,r*.52f*j,0x0dc49dff);
    p.star(x,v,r,0xfffcf6ff);
 }
 g.Restore(state);
}
struct Request{
 Place pos;Presentation pane;
 std::shared_ptr<const View> data;
 Epoch utc=0;
 bool operator==(const Request& b)const{
   if(!data||!b.data||!(pos==b.pos)||!(pane==b.pane))return false;
   if(pane.page==2)return utc==b.utc;
   if(data->serial!=b.data->serial)return false;
   if(pane.page==0)return utc/60==b.utc/60;
   return utc/30==b.utc/30;
 }
 bool sameFace(const Request& b)const{return pos==b.pos&&pane.art()==b.pane.art();}
};
struct Projection {
 Buffer raster;
 Request r;
 bool draw(Gallery& library,Buffer& tile,const Request& spec){
   if(!face(library,spec.pane,*spec.data,spec.utc,tile))return false;
   r=spec;auto& pos=r.pos;
   raster.set(pos.w,pos.h);castLight(raster,pos);
   auto dst=raster.surface(),src=tile.surface();GD::Graphics g(&dst);
   g.SetInterpolationMode(GD::InterpolationModeHighQualityBicubic);
   g.SetPixelOffsetMode(GD::PixelOffsetModeHalf);
   rays(g,pos);
   return g.DrawImage(&src,pos.offset(),0,pos.card,pos.h)==GD::Ok;
 }
};
class Compositor {
 std::thread worker;
 std::mutex guard;std::condition_variable signal;
 Request latest;
 std::shared_ptr<const Projection> result;
 bool pending=false,quit=false,reset=false;
 void paint(){
   Gallery library;Buffer tile;
   for(;;){
     std::unique_lock<std::mutex> l(guard);
     signal.wait(l,[&]{return pending||quit||reset;});
     if(quit)return;
     if(reset){
       result.reset();reset=false;
       if(!pending){l.unlock();library.drop();tile=Buffer{};continue;}
     }
     Request current=latest;pending=false;l.unlock();
     auto page=std::make_shared<Projection>();
     if(page->draw(library,tile,current)){
       std::lock_guard<std::mutex> lock(guard);
       if(!reset&&(!pending||current.sameFace(latest)))result=std::move(page);
     }
   }
 }
 public:
 void submit(const Request& req){
   if(!worker.joinable()){
     try{worker=std::thread([this]{paint();});}catch(...){return;}
   }
   std::lock_guard<std::mutex> l(guard);
   if(latest==req)return;
   latest=req;reset=false;pending=true;signal.notify_one();
 }
 std::shared_ptr<const Projection> fetch(){
   std::lock_guard<std::mutex> l(guard);
   return result;
 }
 void clear(){
   std::lock_guard<std::mutex> l(guard);
   latest={};result.reset();pending=false;reset=true;signal.notify_one();
 }
 void stop(){
   {std::lock_guard<std::mutex> l(guard);quit=true;}
   signal.notify_one();if(worker.joinable())worker.join();
 }
 ~Compositor(){stop();}
};
}
