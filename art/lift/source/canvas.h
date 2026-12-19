#pragma once
// The existing B74 cel format is a complete straight-alpha RGBA image.
// Read it without premultiplication so untouched pixels round-trip exactly.
#define NOMINMAX
#include <windows.h>
#include <algorithm>
namespace Gdiplus { using std::min;using std::max; }
#include <gdiplus.h>
#undef RGB
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <vector>
#include <array>
#include <utility>
#include <string>
#include <initializer_list>
#include <stdexcept>
using namespace std;
using Pixel=uint32_t;
using namespace Gdiplus;
static void check(bool ok,const char* s){if(!ok){fprintf(stderr,"L16-30: %s\n",s);exit(3);}}
struct Session {
  ULONG_PTR tok;GdiplusStartupInput si;
  Session(){check(GdiplusStartup(&tok,&si,nullptr)==Ok,"GDI+");}
  ~Session(){GdiplusShutdown(tok);}
};
inline int R(Pixel a){return int(a>>16&255);}
inline int G(Pixel a){return int(a>>8&255);}
inline int B(Pixel a){return int(a&255);}
inline int A(Pixel a){return int(a>>24);}
inline double sat(double v){return min(1.,max(0.,v));}
inline double smooth(double v){v=sat(v);return v*v*(3.-2.*v);}
inline double edge(double a,double b,double v){return smooth((v-a)/(b-a));}
inline int byteval(double v){return max(0,min(255,int(v+.5)));}
template<class T> inline T mix(T a,T b,double f){return a+(b-a)*f;}
struct Point2{
  double x,y;
  Point2 operator+(Point2 q) const{return {x+q.x,y+q.y};}
  Point2 operator-(Point2 q) const{return {x-q.x,y-q.y};}
  Point2 operator*(double k) const{return {k*x,k*y};}
  double dot(Point2 q)const{return x*q.x+y*q.y;}
  double norm2()const{return x*x+y*y;}
  double len()const{return sqrt(norm2());}
};
using Pt=Point2;
struct RGB{
  double r,g,b;
  RGB():r(0),g(0),b(0){}
  RGB(double a,double c,double d):r(a),g(c),b(d){}
  RGB(Pixel p):r(R(p)),g(G(p)),b(B(p)){}
  RGB operator+(RGB q)const{return {r+q.r,g+q.g,b+q.b};}
  RGB operator-(RGB q)const{return {r-q.r,g-q.g,b-q.b};}
  RGB operator*(double k)const{return {r*k,g*k,b*k};}
  Pixel pix(int a=255)const{return (Pixel(a)<<24)|(byteval(r)<<16)|(byteval(g)<<8)|byteval(b);}
};
struct Cel {
  int w=0,h=0;vector<Pixel> p;
  Cel()=default;
  Cel(int W,int H,Pixel c):w(W),h(H),p(W*H,c){}
  explicit Cel(const wchar_t* name){
    Bitmap b(name);check(b.GetLastStatus()==Ok,"source missing");
    w=b.GetWidth();h=b.GetHeight();p.resize(w*h);
    BitmapData d;Rect area(0,0,w,h);
    check(b.LockBits(&area,ImageLockModeRead,PixelFormat32bppARGB,&d)==Ok,"read");
    for(int y=0;y<h;y++)copy_n((const Pixel*)((BYTE*)d.Scan0+d.Stride*y),w,p.data()+y*w);
    b.UnlockBits(&d);
  }
  Pixel get(int x,int y)const{return p[y*w+x];}
  RGB sample(double x,double y)const{
    x=clamp(x-.5,.0,w-1.00001);y=clamp(y-.5,.0,h-1.00001);
    int i=int(x),j=int(y);auto at=p.data()+i+w*j;
    return mix(mix(RGB(at[0]),RGB(at[1]),x-i),mix(RGB(at[w]),RGB(at[w+1]),x-i),y-j);
  }
  static Cel base(int n,bool edited=false){
    check(n>=0&&n<=30,"range");
    wchar_t file[64];if(!n)wcscpy(file,L"../ends/L-00.png");
    else if(edited&&n<=15)swprintf(file,64,L"../L01-15-v2/L/%02d.png",n);
    else swprintf(file,64,edited?L"L/%02d.png":L"../L/%02d.png",n);
    Cel c(file);check(c.w==820&&c.h==820,"base resolution");return c;
  }
  void save(const wchar_t* name)const{
    Bitmap b(w,h,w*4,PixelFormat32bppARGB,(BYTE*)p.data());
    CLSID png;CLSIDFromString(L"{557cf406-1a04-11d3-9a73-0000f81ef32e}",&png);
    check(b.Save(name,&png,nullptr)==Ok,"save");
  }
};
inline bool warm(Pixel c){return R(c)>B(c)+6 && R(c)>G(c)+10 && R(c)>80;}
