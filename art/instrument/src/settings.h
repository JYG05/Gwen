#pragma once
#include "pigment.h"
namespace Orb {
// Six four-point bezels, indexed by the end of each closed loop.
inline double star(double u,double v,double indent){
    double x=std::abs(u),y=std::abs(v);
    return .5*(x+y+std::sqrt(sq(x+y)+indent*x*y));
}
inline Color jewel(const Shot& s, double U, double V, bool small=false){
    auto &j=ramps[s.orb?HONEY:IRIS];
    double a=std::abs(U),b=std::abs(V),r=a+b;
    // Strongly faceted diamond pavilion and a smaller cut table
    double shade;
    if(b>a){
        shade=U>0?(V>0?.27:.45):(V>0?.58:.93);
    }else{
        shade=U>0?(V>0?.55:.74):(V>0?.35:.64);
    }
    const double st=V*.08+U*.11;
    double table=std::max(a*1.35+b*.62,a*.66+b*1.28);
    if(table<.43)shade=.50-.23*U-.13*V+.14*smooth(-.04,-.05,U+V*.46);
    else shade+=.09*(1-r)-st*.5;
    shade+=.25*peak((b-a)/.038)+.12*peak((table-.43)/.023);
    shade+=.29*peak((r-.895)/.043);
    if(V<0)shade+=.13*peak((U-.04)/.061);
    if(small)shade+=.06;
    Color col=j.shade(shade);
    if(U<.01&&V<.0)col=mix(col,white,.90*peak((V+.4)/.16)*peak((U+.16)/.14));
    return col;
}
inline void stonework(Pixel& pixel,const Band* all,const Shot& s,double X,double Y,double R){
    if(R<1.60||R>2.37)return;
    for(int k=0;k<3;k++){
        auto &b=all[k];
        double xx=b.x,yy=std::abs(b.y)-axisY;
        if(std::abs(xx)>.62||std::abs(yy)>.48)continue;
        auto& m=surface(s.band(k));
        const double dir=b.y>0?1.:-1.;
        double left=-.58*cr[k]-.81*sr[k],top=(.58*sr[k]-.81*cr[k])*dir;
        double U=xx/.239,V=yy/.293;
        double d=star(U,V,6.1);
        double gemx=xx/.096,gemy=yy/.145,gr=std::abs(gemx)+std::abs(gemy);
        if(d>1.0&&pixel.alpha>0){
            double shade=star((xx+left*.012)/.246,(yy+top*.019)/.30,5.);
            pixel.c=mix(pixel.c,m.k[0],.36*smooth(1.33,.91,shade));
        }
        // Pair of engraved pin-stars on the shoulders of the crown.
        if(std::abs(xx)>.17&&b.inside()){
            // Orthogonal tangent/normal frame at the engraving. This keeps
            // the star tips square and the pinprick round on the new arc.
            constexpr double t=.325, dotT=.459;
            double tx=axisX*std::cos(t),ty=-axisY*std::sin(t);
            double inv=1/std::sqrt(tx*tx+ty*ty);
            double u=std::abs(xx)-axisX*std::sin(t),v=std::abs(b.y)-axisY*std::cos(t);
            double sx=(u*tx+v*ty)*inv,sy=(v*tx-u*ty)*inv;
            double key=star(sx/.066,sy/.092,10.);
            double dot=std::sqrt(sq(std::abs(xx)-axisX*std::sin(dotT))+sq(std::abs(b.y)-axisY*std::cos(dotT)))/.017;
            double fill=std::min(key,dot);
            if(fill<1.2)pixel.overlay(m.k[0],.76);
            if(fill<.93)pixel.overlay(m.shade(.74+.25*(sy>0?1:-1)*top+.08*left));
            if(fill<.53)pixel.overlay(m.k[7],.89);
        }
        if(d>1.0)continue;
        // Keep the cut faces intact; the four-point setting has a finer outline.
        d=remapEdge(d,.056,clamp(.092*outlinePx,.09,.241),.585);
        double side=(U>0?1:-1)*left, face=(V>0?1:-1)*top;
        double warm=side*.51+face*.49;
        double pane=std::abs(U)>std::abs(V)?face:side;
        double value=.52+.30*warm+.14*pane+.13*(1.-d);
        if(std::abs(U)>.7*std::abs(V))value+=.08;
        if(d<.82)value=.65-.20*warm-.095*pane;
        if(d<.72)value=.72+.12*warm;
        Color col=m.shade(value);
        col=mix(col,m.k[0],smooth(.923,.966,d));
        col=mix(col,m.k[7],peak((d-.868)/.044)*.76);
        col=mix(col,m.k[0],peak((d-.79)/.032)*.64);
        col=mix(col,m.k[1],smooth(1.29,1.15,gr));
        col=mix(col,m.k[7],.92*peak((gr-1.22)/.043));
        if(gr<=1.015)col=jewel(s,gemx,gemy);
        if(gr<=1.015&&gr>.915)col=mix(col,m.k[0],smooth(.915,1.025,gr)*.85);
        col=contour(col,s.band(k),.54*smooth(.887,.968,d));
        pixel.overlay(col);
    }
    (void)X;(void)Y;
}
// A few pinned specular starbursts on the metal, kept away from the core.
inline void glint(Pixel& pixel, double x,double y,double size,Color tint){
    if(std::abs(x)>size*1.35 || std::abs(y)>size*1.35)return;
    double u=(.9903*x-.1392*y)/size, v=(.1392*x+.9903*y)/size;
    double shape=star(u/.81,v,55);
    double rr=u*u+v*v;
    double bloom=.40*peak(rr*1.35)+.37*peak(rr*8);
    pixel.overlay(tint,bloom);
    pixel.overlay(white,smooth(1.05,.5,shape));
}
inline void polish(Pixel& pixel,const Shot& s, double x,double y){
    Color tint=s.palette==1?s.light():Color(0xfff8ea);
    glint(pixel,x+1.230,y+1.330,.132,tint);
    glint(pixel,x+.95,y-.544,.068,tint);
    glint(pixel,x-1.594,y-.091,.081,tint);
}
}
