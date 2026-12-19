#pragma once
#include "sky-time.h"
#include <memory>
#include <gdiplus.h>
#include <shlwapi.h>
#include <array>
namespace Sky {
namespace GD=Gdiplus;
#define SKY_EMBED(name) extern "C" const unsigned char Sky##name[], Sky##name##End[]
SKY_EMBED(face1); SKY_EMBED(face2); SKY_EMBED(face3); SKY_EMBED(face4);
SKY_EMBED(face5); SKY_EMBED(face6); SKY_EMBED(face7); SKY_EMBED(face8);
SKY_EMBED(lunar); SKY_EMBED(hours); SKY_EMBED(minutes); SKY_EMBED(seconds);
#undef SKY_EMBED
struct Plate {
 IStream* stream=nullptr;
 std::unique_ptr<GD::Bitmap> bitmap;
 bool open(const BYTE* first,const BYTE* end){
    if(bitmap)return true;
    stream=SHCreateMemStream(first,UINT(end-first));if(!stream)return false;
    bitmap=std::make_unique<GD::Bitmap>(stream);
    if(bitmap->GetLastStatus()==GD::Ok)return true;
    drop();return false;
 }
 void drop(){bitmap.reset();if(stream)stream->Release();stream=nullptr;}
 ~Plate(){drop();}
};
struct Gallery{
 Plate assets[12];
 bool prepare(int n){
   #define SKY_DATA(f) {Sky##f, Sky##f##End}
   const BYTE* pair[][2]={SKY_DATA(face1),SKY_DATA(face2),SKY_DATA(face3),
       SKY_DATA(face4),SKY_DATA(face5),SKY_DATA(face6),SKY_DATA(face7),
       SKY_DATA(lunar),SKY_DATA(hours),SKY_DATA(minutes),SKY_DATA(seconds),SKY_DATA(face8)};
   #undef SKY_DATA
   for(int i=n;i<=(n==6?10:n);i++)if(!assets[i].open(pair[i][0],pair[i][1]))return false;
   return true;
 }
 GD::Bitmap* get(int i){return assets[i].bitmap.get();}
 void drop(){for(auto& it:assets)it.drop();}
};
struct Buffer{
 int width=0,height=0;
 vector<unsigned> data;
 void set(int w,int h){
    if(w!=width||h!=height){width=w;height=h;data.resize(size_t(w)*h);}
    std::fill(data.begin(),data.end(),0);
 }
 GD::Bitmap surface(){return GD::Bitmap(width,height,width*4,PixelFormat32bppPARGB,(BYTE*)data.data());}
 bool resize(const Buffer& src,int w,int h){
    set(w,h);
    GD::Bitmap from(src.width,src.height,src.width*4,PixelFormat32bppPARGB,(BYTE*)src.data.data());
    auto dst=surface();GD::Graphics g(&dst);
    g.SetCompositingMode(GD::CompositingModeSourceCopy);
    g.SetInterpolationMode(GD::InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(GD::PixelOffsetModeHalf);
    return g.DrawImage(&from,0,0,w,h)==GD::Ok;
 }
};
constexpr unsigned white=0xfffbf8ff,ice=0xffe6edff,violet=0xffe7d3ff,yellow=0xffffe2ac;
struct Paint{
 GD::Graphics& g;
 GD::FontFamily chin{L"Microsoft YaHei UI"},song{L"宋体"},serif{L"Cambria"};
 enum Face{Plain,Title,Digits};
 explicit Paint(GD::Graphics& a):g(a){
    g.SetSmoothingMode(GD::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(GD::TextRenderingHintAntiAliasGridFit);
    g.SetPixelOffsetMode(GD::PixelOffsetModeHalf);
 }
 void line(float x,float y,float a,float b,unsigned color,float size=1.f){
   GD::Pen p(GD::Color(color),size);p.SetStartCap(GD::LineCapRound);p.SetEndCap(GD::LineCapRound);g.DrawLine(&p,x,y,a,b);
 }
 void circle(float x,float y,float r,unsigned color,float stroke=0){
   if(stroke>0){GD::Pen p(GD::Color(color),stroke);g.DrawEllipse(&p,x-r,y-r,r*2,r*2);}
   else{GD::SolidBrush b{GD::Color(color)};g.FillEllipse(&b,x-r,y-r,2*r,2*r);}
 }
 void star(float x,float y,float r,unsigned color){
   GD::PointF f[8];for(int i=0;i<8;i++){float length=(i%2?.19f:1.f)*r;
      f[i]={x+length*.78f*float(std::sin(i*tau/8)),y-length*float(std::cos(i*tau/8))};}
   GD::SolidBrush b{GD::Color(color)};g.FillPolygon(&b,f,8);
 }
 void text(wstring value,float x,float y,float width,float size,unsigned color=white,Face face=Plain,int align=0,bool strong=false){
   if(value.empty())return;
   const GD::FontFamily* family=face==Digits?&serif:face==Title?&song:&chin;
   if(!family->IsAvailable())family=chin.IsAvailable()?&chin:GD::FontFamily::GenericSansSerif();
   int style=strong&&family->IsStyleAvailable(GD::FontStyleBold)?GD::FontStyleBold:GD::FontStyleRegular;
   GD::Font font(family,size,style,GD::UnitPixel);
   GD::StringFormat fmt(GD::StringFormat::GenericTypographic());
   fmt.SetFormatFlags(GD::StringFormatFlagsNoWrap|GD::StringFormatFlagsNoFitBlackBox);
   fmt.SetAlignment(align<0?GD::StringAlignmentNear:align>0?GD::StringAlignmentFar:GD::StringAlignmentCenter);
   fmt.SetLineAlignment(GD::StringAlignmentCenter);fmt.SetTrimming(GD::StringTrimmingEllipsisCharacter);
   float h=2.24f*size;
   GD::RectF box(x-(align<0?0.f:align>0?width:width*.5f),y-h*.5f,width,h);
   GD::SolidBrush b{GD::Color(color)};
   g.DrawString(value.c_str(),int(value.size()),&font,box,&fmt,&b);
 }
 void highlight(float x,float y,float w,float h,unsigned color){
   float d=std::min(h,20.f);GD::GraphicsPath path;
   path.AddArc(x,y,d,d,180,90);path.AddArc(x+w-d,y,d,d,270,90);
   path.AddArc(x+w-d,y+h-d,d,d,0,90);path.AddArc(x,y+h-d,d,d,90,90);path.CloseFigure();
   GD::SolidBrush b{GD::Color(color)};g.FillPath(&b,&path);
 }
};
struct Presentation {
 int theme=0,page=0,skip[2]{},hot=-1;
 bool operator==(const Presentation& b)const{
   return page==b.page&&theme==b.theme&&skip[0]==b.skip[0]&&skip[1]==b.skip[1]&&hot==b.hot;
 }
 int art()const{return page==2?(theme==2?11:6):theme+page*3;}
 void clamp(const View& v){
   for(int i=0;i<2;i++)skip[i]=std::clamp(skip[i],0,std::max(0,(int(v.jobs[i].size())-1)/2));
 }
};
struct Row{
 int section,row;float x,y,end,h;
 bool within(float u,float v)const{return u>=x&&u<=end&&std::abs(v-y)<h/2;}
};
inline Row layout(int theme,int id){
 int part=id/2,k=id%2;
 if(theme==1)return {part,k,177.f,86.f+215*part+66*k,551,56};
 if(theme==2)return {part,k,116.f+42*part,107.f+218*part+54*k,531.f+42*part,53};
 return {part,k,126,122.f+184*part+58*k,540,53};
}
inline int hit(const Presentation& pane,const View& d,float x,float y){
 if(pane.page!=1)return -1;
 for(int i=0;i<4;i++){
   auto r=layout(pane.theme,i);
   if(r.within(x,y)&&d.jobs[r.section].size()>size_t(2*pane.skip[r.section]+r.row))return i;
 }
 int sect=y<220?0:1;
 if(d.jobs[sect].size()<=2)return -1;
 auto v=y-sect*(pane.theme==0?184.f:pane.theme==1?215.f:218.f);
 if(pane.theme==1)return (x>30&&x<155&&v>45&&v<175)?4+sect:-1;
 if(pane.theme==2)return v>22&&v<80&&x>97&&x<560+sect*42?4+sect:-1;
 return v>37&&v<94&&x>106&&x<521?4+sect:-1;
}
}
