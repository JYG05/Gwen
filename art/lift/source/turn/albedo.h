#pragma once
#include "fingers.h"
namespace Lift {
// New paint is evaluated on one body-wide material chart. The cloth anchors
// are matched by arc identity (including the hidden sides of both returns).
// A minimum-curvature field extends the albedo of the approved drawing into
// the moving folds without copying a second set of outlines or a limb sprite.
struct Knot { Pt x,d; };
struct Chart{
 vector<Knot> knots;
 vector<Pt> w;
 static double kernel(Pt d){double rr=d.norm2()*.0001;return rr<1.e-14?0.:rr*log(rr);}
 void pin(Pt x,Pt q){
    for(auto &k:knots)if((k.x-x).norm2()<1.25)return;
    knots.push_back({x,q-x});
 }
 void splinePair(const Stroke& a,const Stroke& b,int n){
    check(a.parts.size()==b.parts.size(),"control correspondence");
    for(size_t j=0;j<a.parts.size();j++)for(int k=0;k<=n;k++)
      pin(a.parts[j].at(k/double(n)),b.parts[j].at(k/double(n)));
 }
 Chart(const Drawing& a,const Drawing& o,bool silk=true){
    for(Pt p:vector<Pt>{{431,379},{447,400},{453,408},{460,419},{455,445},{452,477},{445,509},{449,582},{462,632},{618,468},{619,608},{456,386},{464,389},{466,396},{469,399}})pin(p,p);
    // Shared torso contacts. The front hair is resolved by depth at draw.
    splinePair(a.body,o.body,4);splinePair(a.upper,o.upper,3);splinePair(a.cap,o.cap,2);
    splinePair(a.armhole,o.armhole,2);splinePair(a.crown,o.crown,4);splinePair(a.throat,o.throat,4);
    splinePair(a.rim,o.rim,3);splinePair(a.side,o.side,3);splinePair(a.edge,o.edge,4);splinePair(a.back,o.back,2);
    splinePair(a.fold,o.fold,3);splinePair(a.lining,o.lining,3);splinePair(a.hem,o.hem,4);splinePair(a.rolled,o.rolled,2);
    if(!silk){splinePair(a.wristline,o.wristline,3);splinePair(a.braceA,o.braceA,2);splinePair(a.braceB,o.braceB,2);}
    // The silk is parameterised independently of fingers touching it.
    // The hand's own shading is evaluated by the sculpted outline below.


    solve();bake();
 }
 void solve(){
    int n=int(knots.size()),m=n+3;vector<vector<double>> v(m,vector<double>(m+2,0));
    for(int i=0;i<n;++i){
       auto p=knots[i];
       for(int j=0;j<n;++j)v[i][j]=kernel(p.x-knots[j].x);
       v[i][i]+=1.7e-5;
       v[i][n]=v[n][i]=1.;v[i][n+1]=v[n+1][i]=(p.x.x-515)*.01;v[i][n+2]=v[n+2][i]=(p.x.y-520)*.01;
       v[i][m]=p.d.x;v[i][m+1]=p.d.y;
    }
    for(int k=0;k<m;++k){
       int b=k;for(int i=k+1;i<m;i++)if(abs(v[i][k])>abs(v[b][k]))b=i;
       swap(v[b],v[k]);double div=v[k][k];check(abs(div)>1.e-14,"singular cloth constraint");
       for(int j=k;j<m+2;j++)v[k][j]/=div;
       for(int i=0;i<m;i++)if(i!=k){double s=v[i][k];for(int j=k;j<m+2;j++)v[i][j]-=s*v[k][j];}
    }
    for(int i=0;i<m;++i)w.push_back({v[i][m],v[i][m+1]});
 }
 Pt exact(Pt p)const{
    int n=int(knots.size());Pt d=w[n]+w[n+1]*((p.x-515)*.01)+w[n+2]*((p.y-520)*.01);
    for(int i=0;i<n;i++)d=d+w[i]*kernel(p-knots[i].x);
    return p+d;
 }
 static constexpr int x0=422,y0=360,nx=112,ny=143;
 vector<Pt> grid=vector<Pt>(nx*ny);
 void bake(){
    for(int y=0;y<ny;y++)for(int x=0;x<nx;x++)grid[y*nx+x]=exact(Pt{double(x0+2*x),double(y0+2*y)});
 }
 static Pt cubic(Pt a,Pt b,Pt c,Pt d,double t){
    return b+((c-a)*.5+(a-b*2.5+c*2.-d*.5+((b-c)*1.5+(d-a)*.5)*t)*t)*t;
 }
 Pt uv(Pt p)const{
    double x=(p.x-x0)*.5,y=(p.y-y0)*.5;int i=int(x),j=int(y);
    auto row=[&](int k){
       const Pt *q=&grid[(j+k)*nx+i];return cubic(q[-1],q[0],q[1],q[2],x-i);
    };
    return cubic(row(-1),row(0),row(1),row(2),y-j);
 }
};
// Integrate the updates of each anchor between adjacent exposures rather
// than flattening the changing depth of the bell into one large distortion.
// A single lookup is made in the original painted material at the end.
struct Mapping{
 vector<Chart> charts;
 explicit Mapping(const Drawing& a,const Drawing& o,bool silk=true){
   int high=a.f;
   if(silk){
     while(high>15){
        int low=max(15,high-1);
        charts.emplace_back(Drawing(high),Drawing(low),true);
        high=low;
     }
   }
   charts.emplace_back(Drawing(high),o,silk);
 }
 Pt uv(Pt p)const{
   for(auto& step:charts){
     p.x=clamp(p.x,426.,639.);p.y=clamp(p.y,364.,638.);
     p=step.uv(p);
   }
   return p;
 }
};
// Cardinal filtering in the native 820-pixel drawing avoids repeated
// downsampling. Every cel uses the same original colour values only once.
inline RGB sampleInk(const Cel& c,Pt p){
  p=p-Pt{.5,.5};int ix=int(p.x),iy=int(p.y);double tx=p.x-ix,ty=p.y-iy;
  auto cubic=[](RGB a,RGB b,RGB c,RGB d,double t){
     return b+((c-a)*.61+(a*1.22-b*2.39+c*1.78-d*.61+((b-c)*1.39+(d-a)*.61)*t)*t)*t;
  };
  auto row=[&](int k){
    auto q=&c.p[(iy+k)*c.w+ix];return cubic(q[-1],q[0],q[1],q[2],tx);
  };
  return cubic(row(-1),row(0),row(1),row(2),ty);
}
}
