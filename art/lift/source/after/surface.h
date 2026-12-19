#pragma once
#include "rise.h"
namespace Lift {
struct PixelField {
  static constexpr int x0=432,y0=321,width=243,height=316;
  vector<float> d=vector<float>(width*height,1e3);
  vector<int> cuts=vector<int>(width*height,0);
  float at(int x,int y)const{return d[(y-y0)*width+x-x0];}
  void draw(const Path& pts,double band,bool fill){
     auto p0=pts.pts.back();
     for(auto q0:pts.pts){
       Pt p=p0-Pt{x0+.5,y0+.5},q=q0-Pt{x0+.5,y0+.5};p0=q0;
       Pt V=q-p;double norm=V.norm2();if(norm<1e-14)continue;
       if(fill&&abs(p.y-q.y)>1e-9){
         int a=max(0,int(ceil(min(p.y,q.y)))),b=min(height,int(ceil(max(p.y,q.y))));
         for(int j=a;j<b;++j){
           int i=clamp(int(ceil(p.x+(q.x-p.x)*(j-p.y)/(q.y-p.y))),0,width);
           if(i<width)cuts[j*width+i]^=1;
         }
       }
       int l=max(0,int(ceil(min(p.x,q.x)-band))),r=min(width-1,int(floor(max(p.x,q.x)+band)));
       int a=max(0,int(ceil(min(p.y,q.y)-band))),b=min(height-1,int(floor(max(p.y,q.y)+band)));
       for(int j=a;j<=b;j++)for(int i=l;i<=r;i++){
          Pt e=Pt{double(i),double(j)}-p;double length=(e-V*sat(V.dot(e)/norm)).norm2();
          auto& v=d[j*width+i];v=min(v,float(length));
       }
     }
  }
  void finish(bool fill){
    for(int j=0;j<height;j++){int on=0;for(int i=0;i<width;i++){
       int z=j*width+i;on^=cuts[z];d[z]=sqrtf(d[z])*((fill&&on)?1:-1);
    }}
  }
  PixelField(const Path& pts,double band=6,bool fill=true){draw(pts,band,fill);finish(fill);}
  PixelField(initializer_list<Path> paths,double band=6){
    for(auto &p:paths){Path k=p;k.ln(p.end());drawOpen(k,band);}
    finish(false);
  }
  void drawOpen(const Path& in,double band){
    // Retrace for an open path: no implicit line from the end back to start.
    Path q=in;q.pts.insert(q.pts.end(),in.pts.rbegin(),in.pts.rend());draw(q,band,false);
  }
};

inline Path silkShape(const Rise& a){
 auto p=a.armhole.path();p.join(a.crown.path()).join(a.side.path()).join(a.rolled.path());
 p.join(a.rollHem.path(),true).join(a.back.path(),true);
 auto lead=part(portion(a.edge.parts[0],0,.39));p.join(lead.path(),true);
 p.join(a.throat.path(),true);
 return p;
}
inline Path bandShape(const Rise& a){
 auto p=a.cap.path();p.join(a.crestBand.path()).join(a.armhole.path(),true).join(a.arcs.path(),true);return p;
}
inline Path upperShape(const Rise& a){
 auto p=a.upper.path();p.join(a.cap.path(),true).join(a.armpit.path(),true);
 p.c({457.56,405.44},{449.11,398.88},{446.46,397.72}).ln(a.armTop);return p;
}
inline Path armShape(const Rise& a){
 auto p=a.braceA.path();p.join(a.wristline.path(),true).join(a.braceB.path(),true);
 auto arc=part(a.rim.parts[2]);p.join(arc.path(),true);return p;
}
inline Path belowRim(const Rise& a){
 auto p=a.rim.path();p.join(a.side.path()).join(a.hem.path(),true)
       .join(a.lining.path(),true).join(a.fold.path(),true).join(a.edge.path(),true);return p;
}
inline Path lineBack(const Rise& a){
 auto p=a.edge.path();p.join(a.fold.path()).join(a.lining.path()).join(a.back.path(),true);return p;
}
inline Path upperFlap(const Rise& a){
 auto p=a.armhole.path();p.join(a.crown.path()).join(a.rim.path(),true).join(a.throat.path(),true);
 return p;
}
inline double ink(double distance,double width,double feather=.638){return edge(width*.5+feather,width*.5-feather,distance);}
inline double lockAlpha(Pt p){
   if(p.y>430.||p.y<365||p.x<458||p.x>523)return 0;
   double y=spline(p.x,{{460,379},{463.2,386},{464.7,393.8},{467.7,398.3},{470.7,402.4},{474.3,409.24},{478.68,415.6},{483.92,419.9},{491.38,422.64},{498.6,424.45},{505.04,420.52},{511.84,417.17},{516.32,413.31},{519.24,407.64},{520.07,400.09},{522.,382.}});
   return edge(y+1.6,y-.43,p.y)*edge(459.,466.,p.x)*edge(522.,519.,p.x);
}
struct Stage{
 Back bg;Cel still{L"L/30.png"},clean{still};
 Rise start{30};
 const Cel& original=bg.whole;
 PixelField exposure{silkShape(start),13},oldCuff{bandShape(start),9},oldArm{armShape(start),6},oldPalm{Path(start.knuckle.path()).join(start.wristline.path()),7};
 Stage();
};
}
#include "ground.h"
