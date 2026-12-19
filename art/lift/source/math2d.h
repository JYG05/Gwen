#pragma once
#include "pose.h"
#include "curves.h"
#include <numeric>
namespace Lift {
using namespace Cloth;
constexpr double pi=3.141592653589793;
inline Pt dir(double a){return Pt{cos(a),sin(a)};}
inline Pt perp(Pt v){return {-v.y,v.x};}
inline Pt unit(Pt v){return v*(1./max(.000001,v.len()));}
inline double herm(double f,double a,double b,double ta,double tb){
  return a+(b-a)*smooth(f)+f*(1.-f)*(ta*(1.-f)-tb*f);
}
inline double slope(double a,double b){return a*b>1e-13?2*a*b/(a+b):0;}
inline double spline(double v,initializer_list<Pt> knots){
  const Pt *p=knots.begin(),*e=knots.end()-1;
  if(v<=p->x)return p->y;if(v>=e->x)return e->y;
  while(v>(p+1)->x)++p;
  auto s=[](Pt a,Pt b){return (b.y-a.y)/(b.x-a.x);};
  double h=p[1].x-p[0].x,m=s(p[0],p[1]),a=p==knots.begin()?m:slope(m,s(p[-1],p[0])),
    b=p+1==e?m:slope(m,s(p[1],p[2]));
  return herm((v-p->x)/h,p->y,p[1].y,h*a,h*b);
}
inline double ellipse(Pt p,Pt center,double rx,double ry){Pt v=p-center;return bell(v.x/rx)*bell(v.y/ry);}
inline double cross(Pt a,Pt b){return a.x*b.y-a.y*b.x;}
inline bool inside(const Path& path,Pt s){
   bool result=false;Pt prev=path.end();
   for(auto p:path.pts){
     if((prev.y>s.y)!=(p.y>s.y) && s.x<(p.x-prev.x)*(s.y-prev.y)/(p.y-prev.y)+prev.x)result=!result;
     prev=p;
   }
   return result;
}
struct Key{double f;Pt q;};
inline Pt key(double t,initializer_list<Key> k){
  auto p=k.begin(),end=k.end()-1;
  if(t<=p->f)return p->q;if(t>=end->f)return end->q;
  while(t>p[1].f)++p;
  auto s=[](Key a,Key b){return (b.q-a.q)*(1./(b.f-a.f));};
  auto align=[](Pt a,Pt b){return Pt{slope(a.x,b.x),slope(a.y,b.y)};};
  auto d=s(p[0],p[1]),a=(p==k.begin()?d:align(s(p[-1],p[0]),d)),b=(p+1==end?d:align(d,s(p[1],p[2])));
  double h=p[1].f-p[0].f,z=(t-p->f)/h;
  return mix(p[0].q,p[1].q,smooth(z))+(a*(1-z)-b*z)*(z*(1-z)*h);
}
inline Pt point(const Path& p,double u){
 double t=sat(u)*(p.pts.size()-1);
 int k=int(t);
 return k+1<int(p.pts.size())?mix(p.pts[k],p.pts[k+1],t-k):p.end();
}
inline void showGrid(Cel& dst,const Cel& src,int dx,int dy,int x,int y,int w,int h,int k,bool flip=false,bool mark=false){
 for(int j=0;j<h*k;j++)for(int i=0;i<w*k;i++){
   double a=x+(i+.5)/k,b=y+(j+.5)/k;
   if(flip)a=832.-a;
   int u=floor(a),v=floor(b);
   Pixel px=src.get(u,v);
   auto c=mix(RGB(0x282238),src.sample(a,b),A(px)/255.);
   if(mark && ((!((i+x*k)%(10*k)))||(!((j+y*k)%(10*k)))))c=mix(c,RGB(0x10848a),.28);
   dst.p[(j+dy)*dst.w+dx+i]=c.pix();
 }
}
}
