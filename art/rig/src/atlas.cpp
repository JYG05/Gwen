// Build the texture atlas and separate the silhouette layers for the original-drawing rig.
#include <windows.h>
#include "eyelids.h"
#include <gdiplus.h>
#include <vector>
#include <algorithm>
#include <cmath>
#include <queue>
#include <cstdio>
using namespace Gdiplus;
using namespace std;
using Pixel=unsigned;
const int W=2048;
Pixel atlas[W*W];
void save(Bitmap& b,const wchar_t* name){
 CLSID png; CLSIDFromString(L"{557cf406-1a04-11d3-9a73-0000f81ef32e}",&png);
 if(b.Save(name,&png,nullptr)!=Ok)exit(4);
}
void layer(const wchar_t* file,int ax,int ay,int w,int h,vector<POINT> holes={}){
 Bitmap src(file);
 if(src.GetLastStatus()!=Ok) exit(2);
 if(holes.empty()&&src.GetWidth()==unsigned(w)&&src.GetHeight()==unsigned(h)){
    BitmapData pixels; Rect all(0,0,w,h);
    if(src.LockBits(&all,ImageLockModeRead,PixelFormat32bppARGB,&pixels)!=Ok)exit(4);
    for(int y=0;y<h;++y){
      auto row=(Pixel*)((BYTE*)pixels.Scan0+y*pixels.Stride);
      copy_n(row,w,atlas+(ay+y)*W+ax);
    }
    src.UnlockBits(&pixels);return;
 }
 Bitmap b(w,h,PixelFormat32bppARGB);
 {Graphics g(&b);g.SetInterpolationMode(InterpolationModeHighQualityBicubic);g.SetPixelOffsetMode(PixelOffsetModeHalf);
 g.DrawImage(&src,0,0,w,h);}
 Rect rc(0,0,w,h); BitmapData data;
 b.LockBits(&rc,ImageLockModeRead,PixelFormat32bppARGB,&data);
 auto p=(Pixel*)data.Scan0;
 if(!holes.empty()){
  // Remove only connected paper. Pearl highlights inside line art stay opaque.
  vector<bool> seen(w*h);
  queue<int> q;
  auto push=[&](int i){ if(i<0||i>=w*h||seen[i])return;
    Pixel c=p[i]; int r=c>>16&255,g=c>>8&255,b=c&255;
    if(min({r,g,b})>179 && max({r,g,b})-min({r,g,b})<20){seen[i]=1;q.push(i);}
  };
  for(auto pt:holes)push(pt.x+w*pt.y);
  while(!q.empty()){
   int i=q.front();q.pop();p[i]=0;push(i-1);push(i+1);push(i+w);push(i-w);
  }
  for(int i=w+1;i<w*(h-1)-1;i++)if(p[i]&&(seen[i-1]||seen[i+1]||seen[i+w]||seen[i-w])){
   int v=(p[i]>>8)&255; int a=clamp(290-v*3/2,0,255);
   if(v>60)p[i]=(a<<24)|0x2a143e;
  }
 }
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  int i=y*w+x; Pixel c=p[i];if(!holes.empty()&&(c>>24)<20)c=0;
  atlas[(ay+y)*W+ax+x]=c;
 }
 b.UnlockBits(&data);
}
// Orthographic cutouts. Root overlap remains in the same position in both
// skin weights. The face, shoulders, sleeves and hands are never separated.
void attach(int sx,int sy,int width,int height,int l,int t,int w,int h,int dx,int dy,
            vector<POINT> path,int seedX,int seedY){
 HRGN r=CreatePolygonRgn(path.data(),int(path.size()),WINDING);if(!r)exit(7);
 vector<BYTE> region(w*h);
 queue<int> q;
 auto add=[&](int x,int y){
    if(x<0||y<0||x>=w||y>=h||region[y*w+x]||!PtInRegion(r,x+l,y+t))return;
    if((atlas[(sy+t+y)*W+sx+l+x]>>24)<16)return;
    region[y*w+x]=1;q.push(y*w+x);
 };
 add(seedX-l,seedY-t);
 if(q.empty()){fprintf(stderr,"Bad root: %d %d\n",seedX,seedY);exit(8);}
 while(!q.empty()){
    int i=q.front();q.pop();
    for(int u=-1;u<=1;++u)for(int v=-1;v<=1;++v)add(i%w+u,i/w+v);
 }
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   if(!region[y*w+x])continue;
   auto& source=atlas[(sy+t+y)*W+sx+l+x];
   auto& target=atlas[(dy+y)*W+dx+x];
   if(target){fprintf(stderr,"UV collision %d,%d\n",dx+x,dy+y);exit(6);}
   target=source;
   bool seam=false;
   for(int u:{-2,0,2})for(int v:{-2,0,2}){
     int a=l+x+u,b=t+y+v;
     if(a<0||a>=width||b<0||b>=height||PtInRegion(r,a,b))continue;
     seam|=(atlas[(sy+b)*W+sx+a]>>24)>175;
   }
   // A seam only exists at the fixed hinge. Never duplicate a free tip
   // just because it comes within two samples of the adjacent lock.
   if(dx==1480&&dy==4&&l+x<220)seam=false;
   if(dx==1700&&dy==4&&l+x>595)seam=false;
   if(dx==1480&&dy==230&&t+y<580)seam=false;
   if(dx==1480&&dy==680&&t+y<440)seam=false;
   if(!seam||source>>24<248)source=0;
 }
 DeleteObject(r);
}
// Keep the opaque character including all white highlights. This only drops
// isolated flecks along the contact with the clear outside area.
void island(int sx,int sy,int w,int h,int seedX,int seedY){
 vector<BYTE> seen(w*h);
 queue<int> q;
 auto add=[&](int x,int y){
    if(x<0||x>=w||y<0||y>=h||seen[y*w+x]||!(atlas[(sy+y)*W+sx+x]>>24))return;
    seen[y*w+x]=1;q.push(y*w+x);
 };
 add(seedX,seedY);if(q.empty())exit(9);
 while(!q.empty()){
    int i=q.front();q.pop();
    for(int u=-1;u<=1;u++)for(int v=-1;v<=1;v++)add(i%w+u,i/w+v);
 }
 for(int i=0;i<w*h;++i)if(!seen[i])atlas[(sy+i/w)*W+sx+i%w]=0;
}
void stock(){
 layer(L"assets/Standing-soft.png",0,0,820,820);
 // These coordinates are in the user's 820 x 820 drawing (no re-scaling).
 attach(0,0,820,820,77,336,198,182,1480,4,{{77,354},{208,353},{221,356},{236,351},{245,348},{242,373},{249,399},
    {249,410},{235,433},{233,445},{226,451},{216,460},{207,469},{201,493},{180,494},{97,516},{77,512}},155,422);
 attach(0,0,820,820,560,334,176,186,1700,4,{{567,360},{583,353},{595,358},{610,354},{737,344},{735,520},{657,499},
    {619,495},{604,470},{593,452},{579,441},{570,431},{586,405},{578,382}},670,420);
 attach(0,0,820,820,68,484,200,234,1480,230,{{72,526},{140,494},{199,490},{218,512},{216,524},{216,528},{211,529},
    {191,557},{190,581},{209,600},{225,596},{246,581},{244,600},{236,619},{224,635},{199,657},{181,674},
    {174,688},{146,694},{74,657}},124,586);
 island(0,0,820,793,411,288);
 layer(L"assets/Sleep-01.png",0,794,1254,1254);
 // The upper two 627 x 627 squares of the original sheet.
 layer(L"assets/pat.png",834,0,627,627,{{1,1},{155,422},{194,222},{475,190},{475,252},{426,110}});
 layer(L"assets/read.png",1280,890,627,627,{{1,1},{456,265},{187,279},{464,211},{510,406}});
 attach(834,0,627,627,80,235,170,170,1480,487,{{89,274},{191,256},{212,264},{215,280},{229,281},
  {237,335},{219,340},{200,349},{181,369},{156,367},{128,371},{110,390},{91,389}},149,323);
 attach(834,0,627,627,430,235,150,170,1700,487,{{448,254},{476,248},{559,291},{570,398},
    {513,375},{461,346},{445,334},{449,302},{454,283}},505,317);
 attach(834,0,627,627,70,350,180,185,1480,680,{{71,402},{124,375},{151,368},{191,368},
    {194,398},{166,420},{160,437},{164,445},{189,454},{217,451},{239,444},{226,483},
    {185,503},{158,526},{84,503}},119,440);
 island(834,0,627,627,352,192);
}
struct Sheet{
 int w,h;vector<Pixel> p;
 explicit Sheet(const wchar_t* path,int width=0,int height=0){
  Bitmap source(path);if(source.GetLastStatus()!=Ok){fwprintf(stderr,L"Missing %ls\n",path);exit(3);}
  w=width?width:source.GetWidth();h=height?height:source.GetHeight();
  p.resize(w*h);
  Bitmap image(w,h,w*4,PixelFormat32bppARGB,(BYTE*)p.data());
  {Graphics g(&image);g.SetCompositingMode(CompositingModeSourceCopy);
   g.SetInterpolationMode(InterpolationModeHighQualityBicubic);g.SetPixelOffsetMode(PixelOffsetModeHalf);
   g.DrawImage(&source,0,0,w,h);}
  for(auto& c:p)if(c>>24<25)c=0;
 }
 Pixel& at(int x,int y){return p[x+y*w];}
 void pack(int dx,int dy,int x=0,int y=0,int sw=0,int sh=0,vector<POINT> path={}){
  if(!sw)sw=w;if(!sh)sh=h;
  if(x+sw>w||y+sh>h||dx+sw>W||dy+sh>W){fprintf(stderr,"Bad bounds at %d %d\n",dx,dy);exit(5);}
  HRGN r=path.empty()?nullptr:CreatePolygonRgn(path.data(),int(path.size()),WINDING);
  for(int j=0;j<sh;j++)for(int i=0;i<sw;i++){
    if(r&&!PtInRegion(r,x+i,y+j))continue;
    auto& d=atlas[(dy+j)*W+dx+i];
    if(d){fprintf(stderr,"Overlap at %d %d\n",dx+i,dy+j);exit(6);}
    d=at(x+i,y+j);
  }
  if(r)DeleteObject(r);
 }
};

void eyes(){
 Sheet a(L"assets/Standing-soft.png");
 // Closed eyelids from the original rig. The eyelashes never move the
 // jaw, nose, cheeks or fringe. Mask down to the two eye sockets.
 Sheet lid(L"assets/blink.png",240,130);
 for(int y=0;y<130;++y)for(int x=0;x<240;++x){
   int px=288+x,py=221+y;
   float dl=hypotf((px-353)/53.f,(py-300)/25.f);
   float dr=hypotf((px-472)/52.f,(py-281)/25.f);
   unsigned f=unsigned(255*clamp((1.17f-min(dl,dr))/.20f,0.f,1.f));
   lid.at(x,y)=(lid.at(x,y)&0xffffff)|(f<<24);
 }
 lid.pack(1280,1536);
 // Clean lid beneath the irises. Keep the existing bangs and blush.
 for(int i=0;i<240;i++){
    int lo=130,hi=0;
    for(int y=i<118?64:58;y<(i<118?98:84);y++){
       unsigned px=lid.at(i,y);
       bool green=((px>>8)&255)<116;
       if((px>>24)>140&&green&&((i>=28&&i<=106)||(i>=147&&i<218))){
          lo=min(y,lo);hi=max(y,hi);
       }
    }
    if(hi<=0)continue;
    int up=lo-2,dn=hi+2;
    for(int y=up;y<=dn;y++){
       float k=(y-up)/float(dn-up);unsigned col=lid.at(i,y)&0xff000000;
       for(int shift=0;shift<24;shift+=8){
          float a=(lid.at(i,up)>>shift)&255,b=(lid.at(i,dn)>>shift)&255;
          col|=int(a+(b-a)*k)<<shift;
       }
       lid.at(i,y)=col;
    }
 }
 // Separate top lashes from the pupils. As each lash travels down
 // it brings a strip of skin with it, leaving the round iris underneath.
 for(int side=0;side<2;side++)for(int x=0;x<96;x++){
   float center=LidGuide::follow(side,x+.5f),edge=LidGuide::edge(side,x+.5f);
   int px=x+(side?428:301);
   for(int j=0;j<64;j++){
     int i=(side?1900:1790)+x+(1610+j)*W;
     int py=j+(side?241:261);
     float d=py-center;
     unsigned skin=0xffffefee;
     auto c=a.at(px,py);
     float factor=clamp(min(edge-d+1, 24.f+d),0.f,1.f);
     if(d>edge+.45f)continue;
     int g=c>>8&255;
     float coverage=clamp((199.f-g)/87,0.f,1.f);
     if(d<-10.f||px<(side?437:307)||px>(side?516:390))coverage=0;
     if(d<-5&&px>331&&px<392)coverage=0;
     if(d<-5&&px>433&&px<485)coverage=0;
     if(d<-4.0f&&px>=484&&px<=499)coverage=0;
     if(d<-4.f&&((px>=321&&px<333)||px>496))coverage=0;
     if(d<-5.25f&&px>=318&&px<332)coverage=0;
     if(d<-(3.5f+.8f*(px<365||px>458)))coverage*=clamp((d+5.25f)*.9f,0.f,1.f);
     float socket=side?clamp(min((px-435.f)/9,(506.f-px)/12),0.f,1.f)
                       :clamp(min((px-319.f)/10,(392.f-px)/9),0.f,1.f);
     float alpha=max(coverage,socket*clamp((d+21.f)/9.f,0.f,1.f));
     unsigned col=unsigned(255*alpha*factor)<<24;
     for(int sh=0;sh<24;sh+=8){
       float base=(skin>>sh)&255;
       col|=unsigned(base+coverage*(int(c>>sh&255)-base)+.5f)<<sh;
     }
     atlas[i]=col;
   }
 }
 // Soften the small gaps between consecutive eyelash samples.
 for(int pass=0;pass<6;pass++){
  auto fresh=lid.p;
  for(int j=55;j<99;j++)for(int i=29;i<216;i++){
     if(i>106&&i<147)continue;
     int y=j+221,x=i+288;
     float f=min(hypotf((x-356)/44.f,(y-303)/10.f),hypotf((x-475)/42.f,(y-290)/10.f));
     if(f>1.10f)continue;
     int q=i+j*240;
     unsigned col=fresh[q]&0xff000000;
     for(int sh=0;sh<=16;sh+=8)
       col|=(((fresh[q-1]>>sh&255)+2*(fresh[q]>>sh&255)+(fresh[q+1]>>sh&255)+2)/4)<<sh;
     lid.at(i,j)=col;
  }
 }
 lid.pack(1536,1536);
 a.pack(1790,1536,301,271,96,55,{{304,298},{318,297},{312,291},{325,290},{321,282},{329,285},{335,284},
    {349,279},{363,278},{375,280},{382,284},{393,294},{389,301},{387,313},{371,317},
    {350,321},{341,320},{334,317},{327,309},{323,305},{311,303}});
 a.pack(1900,1536,428,251,96,55,{{435,282},{437,274},{446,266},{464,261},{478,261},{489,256},{495,258},
    {491,264},{512,262},{503,268},{520,268},{514,274},{501,280},{497,293},{490,299},
    {478,302},{451,303},{444,300},{438,292}});
 for(int side=0;side<2;side++)for(int x=0;x<96;x++){
   float center=LidGuide::follow(side,x+.5f);
   float bound=center+LidGuide::edge(side,x+.5f);
   int px=x+(side?428:301);
   for(int y=0;y<55;y++){
     auto &c=atlas[(side?1900:1790)+x+(1536+y)*W];
     if(!c)continue;
     int py=y+(side?251:271);
     if(py<bound-1.6f || px<(side?440:325)||px>(side?500:387))c=0;
   }
 }
}
#include "celebration.h"
#include "stellar-atlas.h"
int main(){
 ULONG_PTR token;GdiplusStartupInput si;
 if(GdiplusStartup(&token,&si,nullptr)!=Ok)return 3;
 stock();eyes();Celebration::build();
 Bitmap tex(W,W,W*4,PixelFormat32bppARGB,(BYTE*)atlas);
 {
 Graphics g(&tex);g.SetSmoothingMode(SmoothingModeAntiAlias);
 LinearGradientBrush paper(Point(1282,1702),Point(1340,1755),Color(255,239,214,220),Color(255,255,249,238));
 Pen border(Color(255,114,80,113),2.6f),edge(Color(185,221,197,204),3.0f);
 g.FillRectangle(&paper,1282,1702,80,54);g.DrawLine(&edge,1282,1752,1360,1752);
 g.DrawRectangle(&border,1282,1702,80,54);
 }
 save(tex,L"dist/model/Dragon.png");
 Bitmap preview(1024,1024,PixelFormat32bppARGB);
 {Graphics g(&preview);g.Clear(Color(255,50,45,66));g.SetInterpolationMode(InterpolationModeHighQualityBicubic);g.DrawImage(&tex,0,0,1024,1024);}
 save(preview,L"check/atlas.png");
 StellarAtlas::build();
 return 0;
}
