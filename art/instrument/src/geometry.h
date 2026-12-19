#pragma once
#include <cmath>
#include <algorithm>
#include <array>
namespace Orb {
constexpr double pi=3.14159265358979323846, r3=1.7320508075688772935;
constexpr double axisX=1., axisY=2.;
constexpr double width=.19, widthY=.21, thickness=.15, lift=.33, jewelR=.726, canvas=2.53;
constexpr double cr[3]={1,.5,-.5}, sr[3]={0,r3/2,r3/2};
inline double sq(double x){return x*x;}
inline double clamp(double x,double lo=0,double hi=1){return std::max(lo,std::min(hi,x));}
inline double smooth(double a,double b,double x){double t=clamp((x-a)/(b-a));return t*t*(3-2*t);}
inline double peak(double x){return sq(std::max(0.,1.-x*x));}
struct Band {
    double x,y,dx,dy,q,z,h,top,bottom,spacing;
    Band(double X,double Y,int i){
        x=X*cr[i]+Y*sr[i]; y=Y*cr[i]-X*sr[i];
        // Every level of the bevel is an ellipse, including the two rims.
        // Invert the monotone field 1/hypot(x/a(q),y/b(q)) - 1 = 0.
        // q=0 gives the centreline. q=-1 and +1 give the inner and outer edges.
        q=0;
        for(int step=0;step<4;step++){
            double a=axisX+width*q,b=axisY+widthY*q;
            double sx=sq(x/a),sy=sq(y/b),rho2=sx+sy;
            if(rho2<1e-20){q=-3;break;}
            q=clamp(q+(std::sqrt(rho2)-1)*rho2/(sx*width/a+sy*widthY/b),-3.,4.);
        }
        double a=axisX+width*q,b=axisY+widthY*q;
        double gx=x/sq(a),gy=y/sq(b);
        double inv=1/std::sqrt(gx*gx+gy*gy+1e-24);
        dx=gx*inv; dy=gy*inv;
        spacing=dx*(x/a)*width+dy*(y/b)*widthY;
        // Depth is keyed to the same polar angle as the original A4 weave.
        z=2*lift*x*y/(x*x+y*y+1e-20);
        h=thickness*std::sqrt(std::max(0.,1-q*q));
        top=z+h; bottom=z-h;
    }
    bool inside()const{return std::abs(q)<=1;}
};
inline int nearest(const Band* b){
    int id=-1;
    for(int i=0;i<3;i++)if(b[i].inside() && (id<0||b[i].top>b[id].top))id=i;
    return id;
}
}
