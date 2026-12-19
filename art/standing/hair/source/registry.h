#pragma once
#include "rgba.h"
// Paired landmarks register only the editor's two inpaint regions;
// preserve every source pixel outside the two bounded masks.
struct Link {double x,y,u,v;};
struct Register {
 vector<Pt> pts,terms;
 static double rbf(Pt d){double r=d.norm2();return r<1.e-12?0.:.5*r*log(r);}
 explicit Register(initializer_list<Link> links,double smooth=.0009){
   int n=int(links.size()),N=n+3;
   vector<vector<double>> system(N,vector<double>(N+2));
   int k=0;
   for(auto s:links){
     pts.push_back(Pt{s.x,s.y}*.01);
     system[k][N]=s.u-s.x;system[k][N+1]=s.v-s.y;++k;
   }
   for(int i=0;i<n;++i){
     for(int j=0;j<n;++j)system[i][j]=(i==j?smooth:rbf(pts[i]-pts[j]));
     system[i][n]=system[n][i]=1.;
     system[i][n+1]=system[n+1][i]=pts[i].x;
     system[i][n+2]=system[n+2][i]=pts[i].y;
   }
   for(int j=0;j<N;j++){
     int b=j;for(int i=j+1;i<N;i++)if(abs(system[i][j])>abs(system[b][j]))b=i;
     swap(system[j],system[b]);auto& v=system[j];auto t=v[j];
     check(abs(t)>1e-10,"registration anchors");
     for(int l=j;l<N+2;l++)v[l]/=t;
     for(int i=0;i<N;i++)if(i!=j){auto& row=system[i];auto u=row[j];for(int l=j;l<N+2;l++)row[l]-=v[l]*u;}
   }
   for(auto& row:system)terms.push_back({row[N],row[N+1]});
 }
 Pt map(Pt p)const{
   int n=pts.size();Pt z=p*.01;
   Pt q=p+terms[n]+terms[n+1]*z.x+terms[n+2]*z.y;
   for(int i=0;i<n;i++)q=q+terms[i]*rbf(z-pts[i]);
   return q;
 }
};
struct Mask {
  vector<Pt> path;
  explicit Mask(initializer_list<Pt> contour):path(contour){}
  double weight(Pt p,double feather)const{
     bool pos=false;double m=1e10;
     auto a=path.back();for(auto b:path){
       if((a.y>p.y)!=(b.y>p.y)&&p.x<mix(a.x,b.x,(p.y-a.y)/(b.y-a.y)))pos=!pos;
       Pt d=b-a;
       double dist=(p-a-d*sat((p-a).dot(d)/max(d.norm2(),1.e-12))).norm2();
       m=min(m,dist);a=b;
     }
     return edge(-feather,feather,(pos?1:-1)*sqrt(m));
  }
};
struct Sample{
 RGB rgb;double a;
 Sample operator+(const Sample& b)const{return {rgb+b.rgb,a+b.a};}
 Sample operator-(const Sample& b)const{return {rgb-b.rgb,a-b.a};}
 Sample operator*(double f)const{return {rgb*f,a*f};}
 static Sample fill(Pixel p){double f=A(p)/255.;return {RGB(p)*f,f};}
 Pixel straight()const{if(a<.5/255.)return 0;return (rgb*(1./a)).pix(byteval(255.*a));}
};
inline Sample read(const Cel& m,Pt p){
   int x=int(p.x-.5),y=int(p.y-.5);double a=p.x-x-.5,b=p.y-y-.5;
   check(x>=0&&y>=0&&x+1<m.w&&y+1<m.h,"source crop");
   auto q=m.p.data()+y*m.w+x;
   return mix(mix(Sample::fill(q[0]),Sample::fill(q[1]),a),mix(Sample::fill(q[m.w]),Sample::fill(q[m.w+1]),a),b);
}
