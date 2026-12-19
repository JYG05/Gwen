#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <shlwapi.h>
#include <algorithm>
#include <vector>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <array>
#include <memory>
#include "fields.h"
using namespace std;
extern "C" const unsigned char DragonData[],PngData[],PngEnd[],ExtraData[],ExtraEnd[],StellarData[],StellarEnd[];
using Pixel=unsigned int;
#include "../strip.h"
struct XY{float x,y;};
struct Vtx{float x,y,u,v;};
#include "skeleton.h"
struct Params{
 int pose=0;
 float breath=0,tuft=0,wing=0,tail=0,blink=0,page=0,sway=0;
 float cover=0,lower=0,wrist=0,bell=0,clapper=0,foot=0,reach=0;
 float hand=0,summon=0,orbSize=0,orbit=0,floatY=0,glint=0;
 int exposure=0;
 Joints joints{};
 // Preserve the actual frame on a mid-transition click. Store at most one
 // extra drawing, and only allocate at an interrupt, never in the render loop.
 shared_ptr<const Params> residue;
 float residualWeight=0;
 bool reverse=false;
 Params(int p=0,float b=0):pose(p),breath(b){}
};
struct Controls:Params{
 Params from{};
 float mix=1;
 Controls(int p=0,float b=0):Params(p,b){}
 Controls(const Params& p):Params(p){}
};
using Channels=array<float,RigParamCount>;
inline Channels channels(const Params& c){
 Channels a{0,0,0,0,0,0,0,c.breath,c.tuft,c.wing,c.tail,c.blink,c.page,
     c.sway,c.cover,c.lower,c.wrist,c.bell,c.clapper,c.foot,c.reach,
     c.hand,c.summon,c.orbSize,c.orbit,c.floatY,c.glint};
 a[c.pose]=1;placement(a.data(),c.pose,c.joints);
 return a;
}
inline Pixel lerpPx(Pixel a,Pixel b,unsigned f){
 unsigned rb=0x00ff00ff;
 return (((a&rb)*(256-f)+(b&rb)*f)>>8&rb)|((((a>>8)&rb)*(256-f)+((b>>8)&rb)*f)&~rb);
}
#include "line.h"
// This player accepts the embedded, build-time verified v3 mesh rig only.
// The parent grids and the art meshes are verified against the bundled rig at build time.
struct Player{
 Conduct strip;
 vector<Pixel> maps[5];int levels[5]={};const Pixel* tex=nullptr;int res=0;
 XY orb{};float orbRadius=0;
 // Preserve the character mask under the tiny light effects. A click
 // between the orb and palm should not count as touching the dragon.
 RECT lightBox{};
 vector<BYTE> beneath;
 bool onlyLight(int x,int y)const{
   const auto& a=lightBox;
   return x>=a.left&&x<a.right&&y>=a.top&&y<a.bottom&&
       !beneath[(y-a.top)*(a.right-a.left)+x-a.left];
 }
 void rememberPalm(const Pixel* buf,int size){
   auto a=verts.front(),b=verts.back();
   auto limit=[size](float z){return LONG(clamp(int(z),0,size));};
   lightBox={limit(a.x-2),limit(a.y-.16f*size-2),limit(b.x+3),limit(b.y+3)};
   auto& box=lightBox;
   int width=max(0L,box.right-box.left);
   beneath.resize(width*max(0L,box.bottom-box.top));
   for(int y=box.top;y<box.bottom;y++)
     for(int x=box.left;x<box.right;x++)beneath[(y-box.top)*width+x-box.left]=BYTE(buf[y*size+x]>>24);
 }
 bool onOrb(float x,float y)const{
   return orbRadius>0&&hypotf(x-orb.x,y-orb.y)<=orbRadius;
 }
 vector<Vtx> verts;
 vector<Pixel> other,tile,saved;
 vector<XY> head,book;
 RECT pageBox{};
 vector<BYTE> pageInk;
 array<vector<unsigned short>,RigMeshCount> active;
 bool useActive=true;
 template<size_t N> void bindHead(const HeadKnot (&knots)[N]){
   head.resize(N);
   for(size_t i=0;i<N;++i){
     auto k=knots[i];
     auto a=verts[k.a],b=verts[k.b],c=verts[k.c];
     head[i]={a.x+k.u*(b.x-a.x)+k.v*(c.x-a.x),
              a.y+k.u*(b.y-a.y)+k.v*(c.y-a.y)};
   }
 }
 // Coordinates in the original 627 px Read art, following both curved page
 // blocks and the covers. Indent at each hand so the fingers stay body hits.
 // Use the same triangle diagonal as the Read mesh in rig.py. Binding after
 // deformation also follows opening, breath, and the entrance from sleep.
 void bindBook(){
   static constexpr XY outline[]={
     {248,322},{256,321},{260,315},{268,314},{272,309},{285,311},
     {300,316},{311,326},{323,316},{339,309},{356,305},{360,310},
     {369,310},{375,317},{383,318},{384,356},{375,356},{368,359},
     {364,364},{364,375},{368,381},{376,384},{349,392},{322,398},
     {291,392},{271,385},{278,381},{280,374},{278,364},{271,359},
     {263,357},{255,358}
   };
   const int stride=int(sqrt(double(verts.size())));
   if(stride<2||size_t(stride*stride)!=verts.size())return;
   book.clear();book.reserve(std::size(outline));
   const float scale=(stride-1)/627.f;
   for(auto q:outline){
     float s=q.x*scale,t=q.y*scale;
     int col=int(s),row=int(t),a=row*stride+col,b=a+1,c=a+stride;
     s-=col;t-=row;
     if(s+t>1){a=c+1;swap(b,c);s=1-s;t=1-t;}
     const auto &p=verts[a],&u=verts[b],&v=verts[c];
     book.push_back({p.x+s*(u.x-p.x)+t*(v.x-p.x),p.y+s*(u.y-p.y)+t*(v.y-p.y)});
   }
 }
 // The caller checks the alpha of the last displayed frame separately.
 static bool insideOutline(const vector<XY>& shape,float x,float y){
   bool inside=false;
   for(size_t i=0,j=shape.size()-1;i<shape.size();j=i++){
     auto a=shape[i],b=shape[j];
     if((a.y>y)!=(b.y>y) && x<a.x+(b.x-a.x)*(y-a.y)/(b.y-a.y))inside=!inside;
   }
   return inside;
 }
 bool onHead(float x,float y)const{return insideOutline(head,x,y);}
 bool onBook(int x,int y)const{
   const auto& r=pageBox;
   if(x>=r.left&&x<r.right&&y>=r.top&&y<r.bottom&&
      pageInk[(y-r.top)*(r.right-r.left)+x-r.left])return true;
   return insideOutline(book,x+.5f,y+.5f);
 }
 template<class T>const T* field(int n)const{
   auto offsets=(const unsigned*)(DragonData+64);
   return (const T*)(DragonData+offsets[n]);
 }
 int I(int f,int index){return field<int>(f)[index];}
 // UV coordinates never change when a mesh moves. Conservatively cull
 // triangles whose entire texture footprint, including the bilinear filter
 // and rounding margin, is transparent. Preserve original draw order.
 static int sheet(int m){
   if(m>=RigLiningL)return 4;
   int pose=modelPose[m];
   return pose==2?2:pose==6?3:pose>=4?1:0;
 }
 void indexCoverage(){
   for(int m=0;m<RigMeshCount;m++){
     auto &list=active[m];list.clear();
     auto &bitmap=maps[sheet(m)];int res=levels[sheet(m)];
     auto xy=(const XY*)(field<float>(uvs_uvs)+I(artMeshes_uvSourcesBeginIndices,m));
     auto ix=field<unsigned short>(positionIndices_indices)+I(artMeshes_positionIndexSourcesBeginIndices,m);
     int n=I(artMeshes_positionIndexSourcesCounts,m);
     list.reserve(n);
     for(int k=0;k<n;k+=3){
       XY a=xy[ix[k]],b=xy[ix[k+1]],c=xy[ix[k+2]];
       int l=max(0,int(min({a.x,b.x,c.x})*res)-2);
       int h=max(0,int(min({a.y,b.y,c.y})*res)-2);
       int r=min(res-1,int(max({a.x,b.x,c.x})*res)+2);
       int d=min(res-1,int(max({a.y,b.y,c.y})*res)+2);
       bool ink=false;
       for(int y=h;y<=d&&!ink;y++)for(int x=l;x<=r;x++)
          if(bitmap[y*res+x]>>24){ink=true;break;}
       if(ink)list.insert(list.end(),ix+k,ix+k+3);
     }
   }
 }
 bool load(int size){
  if(memcmp(DragonData,"MOC3\1",5)||I(0,4)!=RigMeshCount||I(0,5)!=RigParamCount)return false;
  int detail=size>=730?2048:size>=494?1536:size>=355?1280:size>=258?1024:size>=175?704:size>=131?512:384;
  if(levels[0]==detail)return true;
  // The two large originals have ~1.6 times the native density. Filter
  // those poses separately to avoid sparkling scales as the tail moves.
  int dim=size>=730?2048:max(288,detail*5/8);
  for(int index=0;index<3;index++){
  const auto* src=index==2?StellarData:index?ExtraData:PngData;
  const auto* end=index==2?StellarEnd:index?ExtraEnd:PngEnd;
  IStream* stream=SHCreateMemStream(src,(UINT)(end-src));if(!stream)return false;
  bool ok=false;
  {using namespace Gdiplus;
   Bitmap img(stream);
   if(img.GetWidth()==2048&&img.GetHeight()==2048){
    bool ink=index||accentInk(img);
    if(ink)
    for(int i=index==2?4:index;i<(index==2?5:4);i+=2){
    int level=i>=2?dim:detail;
    auto &bitmap=maps[i];levels[i]=level;bitmap.resize(level*level);
    if(level==2048){
      BitmapData data;Rect rect(0,0,2048,2048);
      ok=img.LockBits(&rect,ImageLockModeRead,PixelFormat32bppPARGB,&data)==Ok;
      if(!ok)break;
      for(int y=0;y<level;++y)
        copy_n((Pixel*)((BYTE*)data.Scan0+y*data.Stride),level,bitmap.data()+y*level);
      img.UnlockBits(&data);continue;
    }
    Bitmap target(level,level,level*4,PixelFormat32bppPARGB,(BYTE*)bitmap.data());
    Graphics g(&target);g.SetCompositingMode(CompositingModeSourceCopy);
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);g.SetPixelOffsetMode(PixelOffsetModeHalf);
    ok=g.DrawImage(&img,0,0,level,level)==Ok;
    if(!ok)break;
    }
   }}
  stream->Release();if(!ok){levels[0]=0;return false;}
  }
  if(!strip.load(maps[0],levels[0])){levels[0]=0;return false;}
  indexCoverage();return true;
 }
 inline Pixel sample(float u,float v)const{
  u=clamp(u-.5f,0.f,float(res-2));v=clamp(v-.5f,0.f,float(res-2));
  int x=int(u),y=int(v);auto t=&tex[y*res+x];unsigned f=unsigned((u-x)*256+.5f);
  return lerpPx(lerpPx(t[0],t[1],f),lerpPx(t[res],t[res+1],f),unsigned((v-y)*256+.5f));
 }
 static inline int edge(int ax,int ay,int bx,int by,int x,int y){return (bx-ax)*(y-ay)-(by-ay)*(x-ax);}
 static inline int bias(int x,int y){return (y<0||(y==0&&x>0))?0:1;}
 // Fixed subpixel edges give adjacent triangles exactly one owner per sample.
 void triangle(Pixel* buf,int size,int rows,Vtx a,Vtx b,Vtx c,float alpha){
  int ax=int(a.x*16+.5f),ay=int(a.y*16+.5f),bx=int(b.x*16+.5f),by=int(b.y*16+.5f),cx=int(c.x*16+.5f),cy=int(c.y*16+.5f);
  int area=edge(ax,ay,bx,by,cx,cy);if(!area)return;
  if(area<0){swap(b,c);swap(bx,cx);swap(by,cy);area=-area;}
  int l=max(0,(min({ax,bx,cx})+7)/16),r=min(size-1,(max({ax,bx,cx})-8)/16);
  int t=max(0,(min({ay,by,cy})+7)/16),d=min(rows-1,(max({ay,by,cy})-8)/16);
  int e0=bias(cx-bx,cy-by),e1=bias(ax-cx,ay-cy),e2=bias(bx-ax,by-ay);
  float ua=(a.u-c.u)/area,ub=(b.u-c.u)/area,va=(a.v-c.v)/area,vb=(b.v-c.v)/area;
  for(int y=t;y<=d;y++)for(int x=l;x<=r;x++){
   int X=x*16+8,Y=y*16+8;
   int A=edge(bx,by,cx,cy,X,Y),B=edge(cx,cy,ax,ay,X,Y);
   if(A<e0||B<e1||area-A-B<e2)continue;
   Pixel p=sample(c.u+A*ua+B*ub,c.v+A*va+B*vb);
   if(alpha<.999f)p=lerpPx(0,p,unsigned(alpha*256+.5f));
   unsigned q=p>>24;if(!q)continue;
   Pixel& dst=buf[y*size+x];
   dst=q==255?p:p+lerpPx(dst,0,q+1);
  }
 }
 // Subpixel coverage matters on a turning edge. Rasterize just the page's
 // bounding rectangle on a denser grid, then downsample premultiplied RGBA.
 void leaf(Pixel* buf,int size,const unsigned short* ix,int count,float alpha,int sampling=0,bool pickPage=false){
   int l=size,r=0,t=size,b=0;
   for(auto a:verts){
     l=min(l,int(floor(a.x)));r=max(r,int(ceil(a.x)));
     t=min(t,int(floor(a.y)));b=max(b,int(ceil(a.y)));
   }
   l=max(l,0);r=min(r,size);t=max(t,0);b=min(b,size);
   if(l>=r||t>=b)return;
   if(pickPage){pageBox={l,t,r,b};pageInk.resize((r-l)*(b-t));}
   int ss=sampling?sampling:size>540?5:8,n=ss*ss;
   int w=(r-l)*ss,h=(b-t)*ss;
   tile.assign(w*h,0);
   for(auto& a:verts){a.x=(a.x-l)*ss;a.y=(a.y-t)*ss;}
   for(int k=0;k<count;k+=3)
     triangle(tile.data(),w,h,verts[ix[k]],verts[ix[k+1]],verts[ix[k+2]],alpha);
   for(int y=t;y<b;++y)for(int x=l;x<r;++x){
     unsigned rb=0,ag=0;
     for(int sy=0;sy<ss;++sy){
       const Pixel* row=tile.data()+((y-t)*ss+sy)*w+(x-l)*ss;
       for(int sx=0;sx<ss;++sx){rb+=row[sx]&0xff00ff;ag+=(row[sx]>>8)&0xff00ff;}
     }
     auto mean=[n](unsigned value){return ((value&65535)+n/2)/n + ((((value>>16)+n/2)/n)<<16);};
     Pixel p=mean(rb)|(mean(ag)<<8);
     unsigned q=p>>24;
     // Only ink on the raised leaf can extend the hit area above the book.
     if(pickPage)pageInk[(y-t)*(r-l)+x-l]=q>=32;
     if(!q)continue;
     auto& dst=buf[y*size+x];
     dst=q>=255?p:p+lerpPx(dst,0,q+1);
   }
 }
 #include "scan.h"
 // Both cels have the same registered gaze. Slightly lead with the head,
 // then follow with the lower fabric. Both use premultiplied colours.
 void dissolve(Pixel* buf,int size,const Pixel* old,float amount,bool reverse=false){
  for(int y=0;y<size;++y){
    float phase=clamp((float(y)/size-.548f)*3.27f,-1.f,1.f);
    float a=clamp(.5f+1.52f*(amount-.5f-(reverse?-.099f:.099f)*phase),0.f,1.f);
    unsigned mix=unsigned(a*256+.5f);
    if(mix==256)continue;
    int pos=y*size;
    if(!mix)copy_n(old+pos,size,buf+pos);
    else for(int i=pos;i<pos+size;++i)buf[i]=lerpPx(old[i],buf[i],mix);
  }
 }
 void layer(Pixel* buf,int size,const Params& p,float bob,bool pick){
  paint(buf,size,p,bob,pick);
  if(p.residue&&p.residualWeight>0){
    saved.resize(size*size);
    paint(saved.data(),size,*p.residue,bob,false);
    dissolve(buf,size,saved.data(),1-p.residualWeight,p.reverse);
  }
 }
 void draw(Pixel* buf,int size,const Controls& ctrl,float bob=0){
  head.clear();book.clear();pageBox={};orbRadius=0;lightBox={};
  if(ctrl.mix<=0){layer(buf,size,ctrl.from,bob,true);return;}
  bool incoming=ctrl.mix>=.5f;
  layer(buf,size,ctrl,bob,incoming);
  if(ctrl.mix>=1)return;
  other.resize(size*size);
  layer(other.data(),size,ctrl.from,bob,!incoming);
  dissolve(buf,size,other.data(),ctrl.mix);
 }
 struct Weight{int idx;float weight;};
 int compose(int kb,int start,const float* values,Weight* weights){
   int begin=I(keyformBindings_parameterBindingIndexSourcesBeginIndices,kb);
   int count=I(keyformBindings_parameterBindingIndexSourcesCounts,kb);
   weights[0]={start,1};
   int n=1,stride=1;
   for(int a=0;a<count;a++){
    int p=I(parameterBindingIndices_bindingSourcesIndices,begin+a);
    int len=I(parameterBindings_keysSourcesCounts,p);
    const float* keys=field<float>(keys_values)+I(parameterBindings_keysSourcesBeginIndices,p);
    float v=clamp(values[p],keys[0],keys[len-1]);int lo=0;
    while(lo<len-2&&v>=keys[lo+1])lo++;
    float f=(v-keys[lo])/(keys[lo+1]-keys[lo]);
    int last=n;
    for(int j=0;j<last;j++){
     auto& w=weights[j];w.idx+=lo*stride;
     if(f>=1)w.idx+=stride;
     else if(f>0){weights[n++]={w.idx+stride,w.weight*f};w.weight*=1-f;}
    }
    stride*=len;
   }
   return n;
 }
 void parent(PoseGrid& grid,int pose,const float* values){
   int id=I(artMeshes_parentDeformerIndices,int(find(begin(modelPose),end(modelPose),pose)-modelPose));
   int kb=I(warpDeformers_keyformBindingSourcesIndices,id);
   Weight w[8];
   int n=compose(kb,I(warpDeformers_keyformSourcesBeginIndices,id),values,w);
   for(int a=0;a<n;a++){
     int base=I(warpDeformerKeyforms_keyformPositionSourcesBeginIndices,w[a].idx);
     auto p=(const XY*)(field<float>(keyformPositions_xys)+base);
     for(auto& k:grid.knots){
       k.x+=p->x*w[a].weight;k.y+=p->y*w[a].weight;p++;
     }
   }
 }
 void paint(Pixel* buf,int size,const Params& ctrl,float bob,bool pick){
  fill(buf,buf+size*size,0);
  if(!ctrl.pose)strip.select(maps[0],ctrl.exposure);
  auto values=channels(ctrl);
  PoseGrid grid;
  bool moving=ctrl.joints.active();
  if(moving)parent(grid,ctrl.pose,values.data());
  for(int m=0;m<I(0,4);m++){
   if(modelPose[m]!=int(ctrl.pose)||(m>=RigLiningL&&m<RigPalmGlow))continue;
   tex=maps[sheet(m)].data();res=levels[sheet(m)];
   int kb=I(artMeshes_keyformBindingSourcesIndices,m);
   Weight weights[128];
   int n=compose(kb,I(artMeshes_keyformSourcesBeginIndices,m),values.data(),weights);
   float alpha=0;const XY* positions[128];
   for(int j=0;j<n;j++){
    int idx=weights[j].idx;
    alpha+=field<float>(artMeshKeyforms_opacities)[idx]*weights[j].weight;
    positions[j]=(const XY*)(field<float>(keyformPositions_xys)+I(artMeshKeyforms_keyformPositionSourcesBeginIndices,idx));
   }
   if(alpha<.001f)continue;
   const XY* uv=(const XY*)(field<float>(uvs_uvs)+I(artMeshes_uvSourcesBeginIndices,m));
   int vc=I(artMeshes_vertexCounts,m);verts.resize(vc);
   for(int i=0;i<vc;i++){
    float x=0,y=0;
    for(int j=0;j<n;j++){auto p=positions[j][i];x+=p.x*weights[j].weight;y+=p.y*weights[j].weight;}
    if(moving){auto q=grid.point(x,y);x=q.x;y=q.y;}
    else{x=(x-.5f)*2.5f;y=(.5f-y)*2.5f;}
    verts[i]={(1+x)*size*.5f,(1-y)*size*.5f+bob,uv[i].x*res,uv[i].y*res};
   }
   // Glints bridge the accepted shorter palm and the unchanged orb anchor.
   if(m>=RigPalmGlow&&m<RigInstrument)
     for(auto& q:verts)q.x-=ctrl.hand*(m==RigPalmGlow?23.f:14.f)*size/820.f;
   if(pick)switch(m){
     case RigPalmGlow:rememberPalm(buf,size);break;
     case RigInstrument:{
       // Actual displayed pose, after breathing, tilt, hand changes and
       // scaling. A rotating square's AABB would grow at 45 degrees.
       auto a=verts.front(),b=verts.back();
       orb={(a.x+b.x)*.5f,(a.y+b.y)*.5f};
       orbRadius=hypotf(b.x-a.x,b.y-a.y)*.354f;
       break;
     }
     case RigStand:bindHead(HeadStand);break;
     case RigRead:bindHead(HeadRead);bindBook();break;
     case RigSleep:bindHead(HeadSleep);break;
     case RigHappy:bindHead(HeadHappy);break;
     case RigBookClosed:bindHead(HeadBookClosed);break;
     case RigHeadUp:bindHead(HeadHeadUp);break;
     case RigChime:bindHead(HeadChime);break;
   }
   auto ix=field<unsigned short>(positionIndices_indices)+I(artMeshes_positionIndexSourcesBeginIndices,m);
   if(m==RigPage){leaf(buf,size,ix,I(artMeshes_positionIndexSourcesCounts,m),alpha,0,pick);continue;}
   int countIx=I(artMeshes_positionIndexSourcesCounts,m);
   if(useActive&&!(m==RigStand&&strip.current)){ix=active[m].data();countIx=int(active[m].size());}
   if(m==RigStand&&!moving&&size<=540&&alpha>=.999f)
     standRows(buf,size,ix,countIx);
   if(m==RigInstrument){
     if(!moving&&ctrl.orbSize>.70f&&size<=540)dial(buf,size,alpha);
     else leaf(buf,size,ix,countIx,alpha,ctrl.orbSize<.60f?4:3);
     continue;
   }
   for(int k=0;k<countIx;k+=3)
     triangle(buf,size,size,verts[ix[k]],verts[ix[k+1]],verts[ix[k+2]],alpha);
  }
 }
};
