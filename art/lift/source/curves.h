#pragma once
#include "canvas.h"
// Offline sleeve curves. One set of junctions is shared by the fabric,
// returning hem and lining. No time-varying registration of hair or skin.
namespace Cloth {
struct Path {
 vector<Pt> pts;
 explicit Path(Pt q){pts.push_back(q);}
 Pt start()const{return pts.front();}
 Pt end()const{return pts.back();}
 Path& ln(Pt b){pts.push_back(b);return *this;}
 Path& join(const Path& b,bool rev=false){
    if(rev)pts.insert(pts.end(),b.pts.rbegin(),b.pts.rend());else pts.insert(pts.end(),b.pts.begin(),b.pts.end());
    return *this;
 }
 Path& c(Pt b,Pt e,Pt d){
    auto a=end();int n=int(((a-b).len()+(b-e).len()+(e-d).len())*1.35)+3;
    for(int i=1;i<=n;++i){double t=i/double(n),u=1-t;ln(a*(u*u*u)+b*(3*t*u*u)+e*(3*t*t*u)+d*(t*t*t));}return *this;
 }
 double X(double y)const{
    for(size_t j=1;j<pts.size();j++){
      Pt a=pts[j-1],b=pts[j];if((a.y>y)!=(b.y>y))return mix(a.x,b.x,(y-a.y)/(b.y-a.y));
    }
    return abs(start().y-y)<abs(end().y-y)?start().x:end().x;
 }
 double Y(double x)const{
    for(size_t j=1;j<pts.size();j++){
      Pt a=pts[j-1],b=pts[j];if((a.x>x)!=(b.x>x))return mix(a.y,b.y,(x-a.x)/(b.x-a.x));
    }
    return abs(start().x-x)<abs(end().x-x)?start().y:end().y;
 }
};
inline double bell(double v){return exp(-v*v);}
inline double interp(double t,initializer_list<Pt> nodes){
  Pt a=*nodes.begin();if(t<a.x)return a.y;
  for(Pt b:nodes){if(t<b.x)return mix(a.y,b.y,(t-a.x)/(b.x-a.x));a=b;}return a.y;
}
// All coordinates are raw atlas pixels. Only this bounded work area can be
// touched. End result is still a full unlayered cel for the B74 player.
#ifndef AA
#define AA 4
#endif
constexpr int S=AA,L=431,T=328,Ri=670,Bo=637;
constexpr int W=(Ri-L)*S,H=(Bo-T)*S;
struct Painter {
  vector<RGB> surface;
  vector<double> mat;vector<float> alpha=vector<float>(W*H,1.f);
  vector<unsigned char> covered=vector<unsigned char>(W*H,0);
  int cover(int x,int y)const{
    int sum=0;
    for(int j=0;j<S;j++)for(int i=0;i<S;i++)sum+=covered[((y-T)*S+j)*W+(x-L)*S+i];
    return (sum*255+S*S/2)/(S*S);
  }
  Painter():surface(W*H),mat(W*H){}
  static double X(int i){return L+(i+.5)/S;}
  static double Y(int j){return T+(j+.5)/S;}
  static int col(double x){return clamp(int(ceil((x-L)*S-.5)),0,W);}
  static int row(double y){return clamp(int(ceil((y-T)*S-.5)),0,H);}
  template<class Fill>
  void paint(const Path& outline,Fill brush){
     vector<vector<double>> xs(H);
     auto p=outline.pts.back();
     for(auto q:outline.pts){
       int b=row(min(p.y,q.y)),e=row(max(p.y,q.y));
       if(e>b)for(int j=b;j<e;j++)xs[j].push_back(mix(p.x,q.x,(Y(j)-p.y)/(q.y-p.y)));
       p=q;
     }
     for(int j=0;j<H;j++){
       auto& cut=xs[j];if(cut.empty())continue;sort(cut.begin(),cut.end());
       check(cut.size()%2==0,"unpaired contour");
       for(size_t k=0;k<cut.size();k+=2){
          int e=col(cut[k+1]);for(int i=col(cut[k]);i<e;i++){
            int idx=j*W+i;covered[idx]=1;alpha[idx]=1;surface[idx]=brush(X(i),Y(j),surface[idx]);
          }
       }
     }
  }
  template<class F>
  void trace(const Path& line,double radius,F style){
    int lo=W,hi=0,top=H,low=0;
    for(size_t k=1;k<line.pts.size();k++){
       auto a=line.pts[k-1],b=line.pts[k];Pt d=b-a;double den=d.norm2();if(den<1e-10)continue;
       int xl=col(min(a.x,b.x)-radius),xr=col(max(a.x,b.x)+radius),yl=row(min(a.y,b.y)-radius),yr=row(max(a.y,b.y)+radius);
       lo=min(xl,lo);hi=max(xr,hi);top=min(yl,top);low=max(yr,low);
       for(int j=yl;j<yr;j++)for(int i=xl;i<xr;i++){
          Pt q{X(i)-a.x,Y(j)-a.y};double t=sat(d.dot(q)/den);
          double n=(q-d*t).norm2();if(n>radius*radius)continue;
          auto &v=mat[j*W+i];v=max(v,1.-sqrt(n)/radius);
       }
    }
    for(int j=top;j<low;j++)for(int i=lo;i<hi;i++){
       int z=j*W+i;auto d=mat[z];if(!d)continue;
       surface[z]=style(X(i),Y(j),radius*(1-d),surface[z]);mat[z]=0;
    }
  }
  void ink(const Path& line,double width,Pixel c,double opacity=1.0,double feather=.48){
    double h=width*.5;
    trace(line,h+feather,[&](double x,double y,double d,RGB base){int k=row(y)*W+col(x); if(opacity>.81&&d<h)covered[k]=1;
       double q=opacity*edge(h+feather,h-feather,d);double a=alpha[k]+q*(1-alpha[k]);alpha[k]=float(a);return mix(base,RGB(c),q/max(1e-8,a));});
  }
  void blush(const Path& line,double span,Pixel c,double strength){
    trace(line,span*1.9,[&](double,double,double d,RGB base){return mix(base,RGB(c),strength*bell(d/span));});
  }
  RGB sample(int x,int y)const{
    RGB m{};double sum=0;
    for(int j=0;j<S;j++)for(int i=0;i<S;i++){
       double dx=(i+.5)/S-.5,dy=(j+.5)/S-.5;
       double w=1.1-.7*(dx*dx+dy*dy);
       m=m+surface[((y-T)*S+j)*W+(x-L)*S+i]*w;sum+=w;
    }
    return m*(1/sum);
  }
  RGB softened(int x,int y,double softness)const{
    auto m=sample(x,y);if(softness<=0)return m;
    auto u=(sample(x-1,y)+sample(x+1,y)+sample(x,y+1)+sample(x,y-1))*.25;
    auto v=(sample(x-1,y-1)+sample(x-1,y+1)+sample(x+1,y-1)+sample(x+1,y+1))*.25;
    return mix(m,mix(u,v,.155),softness);
  }
};
}
