#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include <iostream>
#include <cstdio>
#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <omp.h>
#include "metal.h"
#include "settings.h"
#include "inscription.h"
using namespace Orb;
using std::cout;
using std::endl;
using std::abs;
const CLSID pngClass={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
struct Core{
    int w,h,id;
    double cx,cy,r1,r2;
    std::vector<unsigned> rgba;
    Core(int k):id(k){
        Gdiplus::Bitmap bmp(k?L"src/opal.png":L"src/galaxy.png");
        w=bmp.GetWidth();h=bmp.GetHeight();if(w<1||h<1)throw std::runtime_error("missing core texture");
        cx=k?619.5:624.5;cy=k?635.:636.;
        r1=k?518.:520.;r2=k?523.:525.;
        rgba.resize(w*h);Gdiplus::Rect rc(0,0,w,h);Gdiplus::BitmapData data{};
        if(bmp.LockBits(&rc,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&data)!=Gdiplus::Ok)throw std::runtime_error("texture error");
        for(int y=0;y<h;y++)memcpy(rgba.data()+y*w,(char*)data.Scan0+y*data.Stride,w*4);
        bmp.UnlockBits(&data);
    }
    Color at(double x,double y)const{
        double xx=cx+x*r1,yy=cy+y*r2;
        int i=int(xx),j=int(yy),idx=j*w+i;
        double a=xx-i,b=yy-j;
        return mix(mix(Color(rgba[idx]),Color(rgba[idx+1]),a),mix(Color(rgba[idx+w]),Color(rgba[idx+w+1]),a),b);
    }
};
int part=-1;
bool engraved=true;
Pixel render(const Shot& s, const Core& orb, const Lettering& letters,int sx,int sy,double X,double Y){
    double R=std::sqrt(X*X+Y*Y);
    if(R>2.385)return {};
    Pixel pix;
    if(R<=jewelR){
        if(part>0)return {};
        double r=R/jewelR;
        Color rgb=orb.at(X/jewelR,Y/jewelR);
        Color rim=s.orb?0x802d51:0x34115d;
        rgb=mix(rgb,rim,smooth(.975,.989,r)*.94);
        return {rgb,1};
    }
    Band v[3]={{X,Y,0},{X,Y,1},{X,Y,2}};
    int id=nearest(v);
    if(part>=0){
        int group=std::max(0,id);
        for(int k=0;k<3;k++){
            if(star(v[k].x/.239,(std::abs(v[k].y)-axisY)/.293,6.1)<=1.)group=k;
        }
        if(group!=part)return {};
    }
    if(id>=0)pix={metal(v,id,s,X,Y,R),1};
    else if(R<1.014)pix.overlay(s.hue(),.40*peak((R-jewelR)/.104));
    if(engraved)letters.apply(pix,id,sx,sy);
    stonework(pix,v,s,X,Y,R);
    polish(pix,s,X,Y);
    return pix;
}
unsigned channel(double x){return unsigned(clamp(x+.5,0,255));}
void shot(const Shot& s,const Core& orb,int n,int aa,std::wstring name){
    const Lettering letters(n*aa);
    std::vector<unsigned> pixels(n*n);
    const double scale=2*canvas/n;
    #pragma omp parallel for schedule(dynamic,4)
    for(int y=0;y<n;y++)for(int x=0;x<n;x++){
        Color sum;double opacity=0;
        for(int i=0;i<aa;i++)for(int j=0;j<aa;j++){
            auto frag=render(s,orb,letters,x*aa+j,y*aa+i,scale*(x+(j+.5)/aa)-canvas,scale*(y+(i+.5)/aa)-canvas);
            sum=sum+frag.c*frag.alpha;opacity+=frag.alpha;
        }
        if(opacity>0){
            sum=sum/opacity;
            pixels[y*n+x]=(channel(255*opacity/(aa*aa))<<24)|(channel(sum.r)<<16)|(channel(sum.g)<<8)|channel(sum.b);
        }
    }
    Gdiplus::Bitmap img(n,n,n*4,PixelFormat32bppARGB,(BYTE*)pixels.data());
    if(img.Save(name.c_str(),&pngClass,nullptr)!=Gdiplus::Ok)throw std::runtime_error("PNG save failed");
}
int main(int argc,char** argv){
    Gdiplus::GdiplusStartupInput g; ULONG_PTR token;
    if(Gdiplus::GdiplusStartup(&token,&g,nullptr)!=Gdiplus::Ok)return 2;
    omp_set_num_threads(std::min(16,omp_get_max_threads()));
    luna=5; sol=9; part=-1;
    const Shot galaxy{3,0};
    Core original(0);
    if(argc>1&&std::string(argv[1])=="study"){
        for(int k: {17,22,25}){
            outlinePx=k*.1;
            for(int n: {50,150,196,392}){
                shot(galaxy,original,n,n<100?24:n<=196?12:8,L"proof/line-"+std::to_wstring(k)+L"-"+std::to_wstring(n)+L".png");
            }
        }
    }else{
        for(int n: {50,128,150,196,392})
            shot(galaxy,original,n,n<100?24:n<=196?12:8,L"layers/instrument-"+std::to_wstring(n)+L".png");
        shot(galaxy,original,2048,4,L"A4-Greek-ink-2048.png");
        engraved=false;
        shot(galaxy,original,4096,4,L"layers/instrument-base.png");
    }
    Gdiplus::GdiplusShutdown(token);
    return 0;
}
