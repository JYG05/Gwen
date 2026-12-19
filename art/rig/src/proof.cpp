#include "rig.h"
#include <chrono>
#include <string>
static void require(bool test,const char* why){
 if(!test){fprintf(stderr,"FAILED %s\n",why);exit(7);}
}
#include "audit.h"
#include "registration.h"
#include "stellar-audit.h"
using namespace Gdiplus;
static void save(Bitmap& image,const wchar_t* name){
 CLSID png;CLSIDFromString(L"{557cf406-1a04-11d3-9a73-0000f81ef32e}",&png);
 require(image.Save(name,&png,nullptr)==Ok,"write png");
}
static void label(Graphics& g,const wstring& text,int x,int y,int px,
                    Color color,bool bold=false,StringAlignment align=StringAlignmentNear){
 FontFamily family(L"Microsoft YaHei UI");Gdiplus::Font f(&family,float(px),bold?FontStyleBold:FontStyleRegular,UnitPixel);
 StringFormat format;format.SetAlignment(align);format.SetLineAlignment(StringAlignmentCenter);
 SolidBrush type(color);
 g.DrawString(text.c_str(),-1,&f,PointF(float(x),float(y)),&format,&type);
}
struct Guide{
 Player& p;
 vector<Pixel> buf;
 Guide(Player& model):p(model){}
 void paint(Controls c,int s){
   require(p.load(s),"load texture level");
   buf.resize(s*s);p.draw(buf.data(),s,c);
 }
 void image(Controls c,int s,const wchar_t* path){
   paint(c,s);
   Bitmap img(s,s,s*4,PixelFormat32bppPARGB,(BYTE*)buf.data());save(img,path);
 }
 void figure(Graphics& g,Controls c,int size,int x,int y,bool show=false){
   paint(c,size);
   Bitmap img(size,size,size*4,PixelFormat32bppPARGB,(BYTE*)buf.data());
   g.DrawImage(&img,x,y,size,size);
   if(show){
    vector<PointF> boundary;
    for(auto h:p.head)boundary.emplace_back(x+h.x,y+h.y);
    SolidBrush fill(Color(55,83,238,191));Pen line(Color(250,55,188,153),2.3f);
    g.FillPolygon(&fill,boundary.data(),int(boundary.size()));
    g.DrawPolygon(&line,boundary.data(),int(boundary.size()));
   }
 }
 void exports(){
   const wchar_t* names[]={L"check/Standing.png",L"check/Reading.png",L"check/Sleep-final.png",
    L"check/Pat.png",L"check/CloseBook.png",L"check/LookUp.png",L"check/Ring.png"};
   for(int i=0;i<7;i++)image(Params(i),820,names[i]);
   for(int hand:{1,-1}){
     Motion m;m.touchBody(0,hand);
     image(m.frame(1.42),820,hand>0?L"check/Stellar-left.png":L"check/Stellar-right.png");
   }
   Bitmap pair(1136,576,PixelFormat32bppARGB);
   {
     Graphics g(&pair);g.SetSmoothingMode(SmoothingModeAntiAlias);
     LinearGradientBrush sky(Point(0,0),Point(1136,576),Color(255,43,37,67),Color(255,61,51,86));
     g.FillRectangle(&sky,0,0,1136,576);
     for(int hand:{1,-1}){
       Motion m;m.touchBody(0,hand);m.update(1.95,false);
       figure(g,m.frame(1.95),540,hand>0?24:572,18);
     }
   }
   save(pair,L"check/Both-palms.png");
   image(Params(0),320,L"check/Standing-320.png");
   paint(Params(0),820);
   Bitmap stand(820,820,820*4,PixelFormat32bppPARGB,(BYTE*)buf.data());
   Bitmap hands(810,294,PixelFormat32bppARGB);
   {Graphics g(&hands);g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
     g.SetPixelOffsetMode(PixelOffsetModeHalf);
     g.DrawImage(&stand,Rect(0,0,810,294),214,443,405,147,UnitPixel);}
   save(hands,L"check/Hands.png");
   Bitmap approved(L"assets/Standing-soft.png");
   require(approved.GetWidth()==820&&approved.GetHeight()==820,"approved stand");
   int samples=0;long sum=0;
   for(int y=109;y<342;++y)for(int x=305;x<527;x++){
     Color r,s;
     approved.GetPixel(x,y,&r);stand.GetPixel(x,y,&s);
     if(r.GetA()!=255)continue;
     int d=abs(r.GetR()-s.GetR())+abs(r.GetG()-s.GetG())+abs(r.GetB()-s.GetB());
     sum+=d;samples++;
   }
   printf("Original face / neutral model: %d visible pixels, mean channel error %.3f of 255\n",samples,sum/(3.*samples));
   require(samples>45000&&sum/(3.*samples)<1.5,"approved face ink");
 }
 void poster(bool hits){
   int width=1500,height=hits?532:860;
   Bitmap img(width,height,PixelFormat32bppARGB);
   {
    Graphics g(&img);g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    LinearGradientBrush sky(Point(0,0),Point(width,height),Color(255,29,25,48),Color(255,58,47,83));
    g.FillRectangle(&sky,0,0,width,height);
    Color muted(255,198,181,231),white(255,253,248,255),gold(255,248,211,137),mint(255,165,240,217);
    label(g,hits?L"摸头范围":L"白龙娘",48,60,36,white,true);
    label(g,hits?L"绿线内可摸头。站立时点击身体可唤出法器，点击法器顺时针旋转。":L"V0.1.3",hits?238:204,65,21,hits?mint:muted);
    label(g,hits?L"摇铃时暂停触碰":L"五个常用动作",1450,63,22,muted,false,StringAlignmentFar);
    Pen rule(Color(70,208,182,242),1);
    g.DrawLine(&rule,48,109,width-48,109);
    const int pose[]={0,3,2,6,1};
    for(int i=0;i<5;i++){
       int cx=174+288*i;
       figure(g,Params(pose[i]),300,cx-150,133,hits&&i!=3);
       label(g,actions[i],cx,469,23,hits&&i!=3?mint:white,true,StringAlignmentCenter);
    }
    if(!hits){
       g.DrawLine(&rule,48,515,width-48,515);
       label(g,L"任务完成后继续阅读",48,559,25,white,true);
       label(g,L"同一次演示的连续取样    /    60 FPS",1450,560,19,muted,false,StringAlignmentFar);
       const double ts[]={2.86,3.54,4.24,4.99,6.42,9.62,10.48,11.38};
       const wchar_t* word[]={L"读完一页",L"合书",L"抬头",L"起身",L"摇铃",L"收铃",L"落座",L"翻开书"};
       Review r;r.start(1,0,Params(1),false,false);
       for(int i=0;i<8;i++){
          int cx=120+i*180;
          auto c=r.render(ts[i],{});
          figure(g,c,188,cx-94,591);
          label(g,word[i],cx,805,20,i==4?gold:muted,false,StringAlignmentCenter);
       }
    }
   }
   save(img,hits?L"check/HitAreas.png":L"check/preview.png");
 }
};
int main(){
 ULONG_PTR token;GdiplusStartupInput si;
 if(GdiplusStartup(&token,&si,nullptr)!=Ok)return 3;
 {
   Player p;Guide guide(p);
   checkSchedules();RegistrationTests::audit(p);checkChime(p);checkStellar(p);
   guide.exports();guide.poster(false);guide.poster(true);
   checkPlayback(p);sampleTracks();
 }
 GdiplusShutdown(token);
 return 0;
}
