#pragma once
#include "pigment.h"
namespace Orb {
// A stylized ribbon of jewelry metal: pearl enamel, polished shoulders,
// a fine line cut into each edge and two strips of reflected sky.
inline Color metal(const Band* all,int i,const Shot& s,double X,double Y,double R){
    auto &b=all[i];
    Finish f=s.band(i);auto &p=surface(f);
    bool dark=f==ONYX;
    double q=b.q,u=std::abs(q),nx=b.dx*cr[i]-b.dy*sr[i],ny=b.dy*cr[i]+b.dx*sr[i];
    double along=(X*.84-Y*.54), across=(.54*X+.84*Y);
    double L=-.54*nx-.842*ny;
    double K=.842*nx-.54*ny;
    double bandlight=.46-.16*across+.11*std::sin(along*4.8+.2)+.18*L;
    double shift=.31*L-.095*std::sin(2.15*X+2.9*Y);
    double m=q-shift;
    double t=.40+.245*bandlight+.12*L*q + .055*peak(u/.74)-.16*sq(u);
    t+=.087*peak(m/.52)+.069*smooth(.28,.225,std::abs(m));
    t+=.087*peak((q+.48*L-.22*K)/.23);
    t-=.082*smooth(.12,.154,m)*smooth(.60,.54,m);
    t-=.054*smooth(-.32,-.37,m);
    double window=along+across*.16+.12*q+.117*K-.13*L+.137*q*L;
    double fire=peak((window+.53)/.30)+peak((window-1.42)/.235)+peak((window+1.57)/.185);
    double spark=peak((window+.33)/.038)+.83*peak((window-1.23)/.055)+.6*peak((window+1.42)/.03);
    double pool=peak((m+.065)/.18);
    t+=.17*fire+.095*spark+.11*pool-.044*peak((m+.36)/.14);
    t-=.115*(1-smooth(.97,1.30,R))*(.5+.5*std::abs(b.z/lift));
    if(dark)t=.022+.746*t+.15*pool+.04*peak((q+.27)/.3);
    if(f==MOON)t+=.044;
    if(f==VIOLET)t=.80*t+.055*pool-.033;
    Color col=p.shade(t);
    double glint=smooth(.03,.94,.46+.38*L-.1*Y+.11*K+.48*fire);
    col=mix(col,f==VIOLET?p.k[6]:white,(.24*fire+.14*spark+.11*glint)*peak(m/.44)*(dark?.67:1.));
    col=mix(col,p.k[7],(.67*glint+.16*fire+.055)*peak((m+.109)/.041));
    col=mix(col,p.k[6],(.26+.32*glint)*peak((m-.35)/.035));
    // Keep the outside contour near the palm line weight. Ease the
    // inside edge so both the galaxy and the small lettering stay clear.
    const double originalU=u;
    const double line=.050+.011*(1.-L*q);
    if(u>.525){
        const double nominal=outlinePx*2.*canvas/196.;
        const double widthAtPoint=nominal*(q>0?1.:.84)*(1.-.065*L*q);
        const double target=clamp(widthAtPoint/b.spacing,.12,.348);
        u=remapEdge(u,line,target,.525);
    }
    // Chamfered metal rims
    if(u>.674){
        double v=(u-.685)/.315;
        double facing=L*(q>0?1:-1);
        double hilite=.38+.25*facing+.15*fire;
        double reflected=.55+.19*facing+.08*bandlight+.2*peak((v-hilite)/.21)-.09*v;
        reflected+=.14*peak((v-.12)/.12)+.14*peak((v-.79)/.13);
        Color lip=p.shade(reflected+(dark?.045:0.));
        lip=mix(lip,p.k[7],.75*peak((v-hilite)/.105));
        lip=mix(lip,p.k[0],.52*peak((v-.065)/.105));
        lip=mix(lip,white,(dark?.78:.81)*peak((v-.77)/.060));
        lip=mix(lip,p.k[2],.54*smooth(.8,.89,v));
        col=mix(col,lip,smooth(.68,.728,u));
        col=mix(col,p.k[0],(.55+.16*(1-glint))*peak((u-.718)/.024));
        col=mix(col,p.k[7],.91*peak((u-.685)/.015));
    }
    // Light from the orb on the six inside edges.
    double core=smooth(1.37,.785,R);
    col=mix(col,s.reflection(),core*(dark?.10:.17));
    col=col+s.hue()*(core*((dark?.118:.055)+.22*peak((q+.87)/.09)));
    if(dark){
        col=mix(col,p.k[7],(.34+.22*glint)*peak((u-.891)/.046));
        col=mix(col,p.k[6],(.3+.23*glint)*peak((u-.667)/.048));
    }
    // Occlusion and reflected light at the twelve crossovers.
    for(int k=0;k<3;k++){
        if(k==i)continue;
        auto& next=all[k];
        double margin=(std::abs(next.q)-1)*next.spacing;
        double dz=next.z-b.z;
        if(margin<.24&&margin>-.002&&dz>.011){
            double h=clamp(dz/.3);
            double front=(next.dx*cr[k]-next.dy*sr[k])*.48+(next.dy*cr[k]+next.dx*sr[k])*.82;
            double shoulder=front*(next.q>0?1:-1);
            double w=.104+shoulder*.063;
            double amt=(.14+.15*(.5+.5*shoulder))*peak(margin/.193)+.18*smooth(w,w-.019,margin)+.27*peak(margin/.037);
            Color sh=mix(p.k[0],s.shadow(),.27);
            col=mix(col,sh,amt*h);
            col=mix(col,ramps[s.band(k)].k[4],.11*h*peak((margin-.03)/.062));
        }
    }
    // Tapered violet ink silhouette like the other desktop character art.
    col=mix(col,p.k[0],smooth(1.-line-.006,1.-line+.004,u)*.96);
    if(dark)col=mix(col,p.k[6],.64*smooth(.969,.99,originalU));
    if(f==VIOLET)col=mix(col,p.k[6],.47*smooth(.972,.995,originalU));
    // Let the ink taper inward at pixel scale, never past the metal boundary.
    if(u>.84){
        const double edge=smooth(1.-line-.079,1.-line+.007,u);
        col=contour(col,f,(f==VIOLET?.38:.62)*edge);
    }
    return col;
}
}
