#pragma once
#include "../back.h"
#include "albedo.h"
namespace Lift {
struct Dist {
  static constexpr int x0=432,y0=366,width=190,height=270;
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
  Dist(const Path& pts,double band=6,bool fill=true){draw(pts,band,fill);finish(fill);}
  Dist(initializer_list<Path> paths,double band=6){
    for(auto &p:paths){Path k=p;k.ln(p.end());drawOpen(k,band);}
    finish(false);
  }
  void drawOpen(const Path& in,double band){
    // Retrace for an open path: no implicit line from the end back to start.
    Path q=in;q.pts.insert(q.pts.end(),in.pts.rbegin(),in.pts.rend());draw(q,band,false);
  }
};
inline Path boundary(const Drawing& a){
   Path p=a.upper.path();
   p.c(a.topKnot+Pt{6.84,3.8},a.root-Pt{.14,9.87},a.root);
   p.join(a.crown.path()).join(a.side.path()).join(a.rolled.path());
   auto h=a.hem.path();int last=int(h.pts.size())-1;while(last>0&&h.pts[last].x>a.tipRoll.x)last--;
   for(int j=last;j>=0;j--)p.ln(h.pts[j]);
   p.join(a.back.path(),true);
   auto v=a.edge.path();int first=0;while(first<48&&v.pts[first].x<a.under.x)first++;
   for(int j=first;j>=0;--j)p.ln(v.pts[j]);
   p.join(a.throat.path(),true);
   p.c(a.inner+Pt{-1.97,-4.47},a.lowKnot+Pt{-2.,7.53},a.lowKnot);
   p.ln(a.armBottom).join(a.body.path(),true).ln(a.armTop);return p;
}
// One side lock crosses in front of the shoulder near the collar. Resolve it
// from the original full body at camera coordinates, never from animated UV.
inline double lockCover(double x,double y){
   if(y>431||y<370||x<459||x>530)return 0;
   double y0=spline(x,{{460,379},{463.2,386},{464.7,393.8},{467.7,398.3},{470.7,402.4},{474.3,409.24},{478.68,415.6},{483.92,419.9},{491.38,422.64},{503.6,424.3},{510.,416.}});
   return edge(y0+1.52,y0-.45,y)*edge(459.,466.,x);
}
// The only newly visible background in 01–15 is a narrow return of the
// existing sash, back hair and flared dress. Extend their projected tangents
// into the original silhouette once. The result is fixed across all cels.
inline void continueBehind(Back& bg,const Dist& occupied){
 auto& src=bg.whole;auto& layer=bg.quiet[0];
 for(int j=415;j<633;j++){
  double y=j+.5;
  double seam=spline(y,{{435,455.9},{451,454.47},{462,455.6},{473,460.67},{484,466.66},{493,470.46},{506,475.96},{528,481.15},{545,486.38},{569,494.34},{588,502.04},{602,508.88},{612,514.48},{623,521.4},{638,532.65}});
  for(int i=440;i<610;i++){
    double x=i+.5,d=occupied.at(i,j);
    if(d<-7.5){layer.p[820*j+i]=src.get(i,j);continue;}
    double e=x-seam;
    RGB raw(src.get(i,j)),guide(layer.get(i,j));
    // Material continuation at the waist. The stroke across the sash must
    // meet the old one with the same slope even at the last exposure.
    double bound=spline(y,{{450,456.3},{466,459.7},{478,462.5},{485,463.9},{501,464.46},{516,464.76},{525,466.45},{535,473.3},{560,478.26},{582,479.7},{604,486.7},{620,494.4}});
    double slope=spline(y,{{472,-.67},{489,-.31},{499,.36},{523,.32},{530,.32},{552,.07},{591,0}});
    double z=x-bound,dx=.5*(z+sqrt(z*z+2.56));
    auto cloth=src.sample(x-dx,y-slope*dx);
    double shadow=edge(529,544,y)*edge(565,544,y)*edge(-4.,5.,d);
    cloth=mix(cloth,RGB(0xdbc0e8),shadow*.45);
    double ww=bell((e-4.1)/11.);
    RGB hair=mix(RGB(0xb590cd),RGB(0x8864a8),ww*.78);
    hair=mix(hair,RGB(0x78548d),.4*edge(480.,437.,y));
    double yy=interp(x,{{489,593},{501,601.4},{508,603.1},{512,610.1},{520,615.55},{527,616.76},{536,615.8},{545,611.6},{554,605.3},{564,596.5},{570,593.9},{577,593.9},{580,590.3},{586,581}});
    double extra=max(0.,yy+4.25-y);
    double curl=edge(548,565,x);
    double u=x+(.38+.45*curl)*extra,v=y+extra;
    if(x>519&&x<564)u=min(u,560.5+.43*(v-600));
    auto curlTone=src.sample(u,v);
    auto glimmer=mix(RGB(0xaf8dc7),RGB(0xe4cdf0),edge(1.,13.,e));
    glimmer=mix(glimmer,RGB(0xb190cc),.22*bell((e-17.)/3.3));
    auto soft=bg.plate.sample((x+3.1)*1.526,y*1.535+6.65);
    glimmer=mix(glimmer,soft,.22*edge(5.,13.,e));
    RGB fill=mix(glimmer,curlTone,edge(13.,2.8,extra)*edge(1.,8.,e));
    hair=mix(hair,fill,edge(530,600,y));
    // A slim line, on the dress side only. Never terminate it inside a gap.
    auto back=mix(cloth,hair,edge(-.81,.81,e));
    back=mix(back,RGB(0x452250),edge(1.62,.31,abs(e))*.955);
    // Upper waist has a continuous single seam, with no tuft or white hole.
    if(y<485){
       auto fillEdge=mix(hair,guide,.1);
       back=mix(fillEdge,back,edge(477.,484.,y));
    }
    if(y>565&&x>=523)back=mix(back,fill,edge(565.,589.,y)*edge(523,537,x));
    // The inside edge of the skirt runs behind the return. The small
    // negative space that opens between them reveals the same lock.
    if(y>=523&&x<537.){
       double clip=interp(y,{{523,466.9},{535,473.5},{559,479.2},{584,482.4},{606,489.6},{620,494.4}});
       double eta=x-clip;
       double uu=x-.5*(eta+sqrt(eta*eta+8.));
       RGB fabric=src.sample(uu,y-max(0.,x-uu)*.16*edge(554.,533.,y));
       RGB silk=mix(RGB(0xf9f3ff),RGB(0xcfb0e1),.47*bell((e+7.6)/8.1)+.14*bell((e+2.35)/2.8));
       silk=mix(silk,RGB(0xf5ebfb),.35*edge(568,589,y));
       RGB full=mix(fabric,silk,edge(-6.,2.,eta));
       auto plume=mix(RGB(0x916bb1),RGB(0xe4ccf3),.15+.62*edge(-2.,14.,e));
       plume=mix(plume,RGB(0x77508b),.29*bell((e-2.0)/7.));
       plume=mix(plume,fill,edge(604,622,y)*edge(3,10,e));
       RGB edgeTone=mix(full,plume,edge(-.56,.56,e));
       edgeTone=mix(edgeTone,RGB(0x42244f),.95*edge(1.70,.41,abs(e)));
       back=mix(back,edgeTone,edge(523.,539.,y)*edge(536.,519.,x));
    }
    double m=edge(-4.83,-1.54,d)*edge(426,441,y);
    if(y>529&&y<610&&x<528)m=max(m,edge(-5.65,-2.,d)*edge(529,540,y));
    layer.p[j*820+i]=mix(raw,back,m).pix(A(src.get(i,j)));
  }
 }
}
}
#include "paint.h"
#include "skin.h"
#include "finish.h"
namespace Lift {
struct Study {
 Back bg;
 Drawing rest{0};
 Dist base=Dist(boundary(rest));
 Study(){continueBehind(bg,base);}
 Cel draw(int n)const{
    if(n<=15)return Cel(L"L/15.png");
    Drawing a(n);Mapping proj(a,rest),skin(a,rest,false);Detail lines(a,bg.whole,skin); Surface lightField(a); SilkFinish joint(a,lines);
    Dist area(boundary(a)),rim({a.rim.path(),a.edge.path(),a.fold.path(),a.lining.path(),a.hem.path(),a.back.path()},3.5),
         hand(Path(a.knuckle.path()).join(a.wristline.path())),sil({a.knuckle.path()},7);
    Cel c=bg.whole;
    double detLo=10,detHi=-10,drawn=0;
    for(int j=377;j<632;j++)for(int i=439;i<619;i++){
       double x=i+.5,y=j+.5,ia=area.at(i,j),io=base.at(i,j);
       if(ia< -4.5&&io< -6.2&&hand.at(i,j)<-7.5&&!(ia<-1.65&&io>-14.5&&x>488&&x<599&&y>544&&y<628))continue;
       auto raw=bg.whole.get(i,j);
       auto under=bg.quiet[0].get(i,j);
       double al=mix(edge(-2.51,-1.3,ia),edge(-1.85,-.95,ia),edge(522,536,y)*edge(552.,517.,x));
       RGB paint=RGB(under);
       if(al>0){
          Pt q{x,y},uv=proj.uv(q);
          auto rgb=sampleInk(bg.whole,uv);
          Pt gx=(proj.uv(q+Pt{.25,0})-uv)*4.,gy=(proj.uv(q+Pt{0,.25})-uv)*4.;
          double J=cross(gx,gy);detLo=min(detLo,J);detHi=max(detHi,J);
          // The same fabric rolls toward the viewer. Modulate only the
          // interior illumination and contact shadow, never crossfade cels.
          double soft=edge(148,217,rgb.g);
          double shade=soft*edge(.7,3.7,ia)*(1-edge(-3.6,-.62,rim.at(i,j)))*edge(446.,477.,y)*a.t;
          shade*=1.-edge(-3.,.5,hand.at(i,j));
          double light=(.997-J)*8.3+2.6*bell((x-a.elbow.x-6.)/13)*bell((y-a.elbow.y-25.)/41);
          rgb=rgb+RGB(.66,1.,.51)*(shade*clamp(light,-5.,5.));
          // Single contact shade on the far silk, following the five pads.
          if(hand.at(i,j)<-1.1){
             double d=sil.at(i,j);double sh=edge(-7.,-1.75,d)*edge(529-a.t*10.,568-a.t*10.,y);
             rgb=mix(rgb,RGB(0x6b467d),.117*sh*a.t);
          }
          rgb=lines.draw(rgb,paint,q,uv,ia);
          paint=mix(paint,rgb,al);
          drawn++;
       }
       paint=lines.finish(paint,RGB(under),Pt{x,y},ia,io);
       paint=joint.polish(paint,RGB(raw),x,y,ia,io);
       double shade=edge(-6.,-1.,hand.at(i,j))*edge(-.71,-1.69,hand.at(i,j))*edge(-2.,-7.,lines.wrist.at(i,j))*edge(-3.,2.,lines.drop.at(i,j));
       paint=mix(paint,RGB(0x62406a),.098*shade);
       double cover=lockCover(x,y);
       // The silk is opaque in its own moving outline. Where it clears
       // the outer curl, accumulate the new coverage across the silhouette.
       double garment=edge(-1.35,-.18,ia);
       int alpha=byteval(A(raw)+(255.-A(raw))*garment);
       if(A(raw)<254 && ia> -1.60){
          double ink=edge(1.63,.32,abs(ia));
          auto dye=ia>.0?paint:RGB(0x482253);
          paint=mix(dye,RGB(0x351b42),ink);
       }
       auto pass=mix(paint,RGB(raw),cover).pix(alpha);
       c.p[j*820+i]=lightField.finish(pass,i,j);
    }
    printf("L%02d  contour area %.0f  min-max material determinant %.4f..%.4f\n",n,drawn,detLo,detHi);
    return c;
 }
};
}
