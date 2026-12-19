#pragma once
#include "sky-data.h"
namespace Sky {
constexpr double tau=6.2831853071795864769,rad=tau/360.;
struct Phase{
 double longitude,light;
 const wchar_t* name;
 // Geocentric apparent phase from ecliptic elongation. Short-period lunar
 // corrections from Paul Schlyter's low precision ephemeris. UTC input.
 static Phase at(Epoch utc){
   const double d=double(utc)/86400.-10956.; // 2000 January 0 UT
   auto s=[](double degrees){return std::sin(degrees*rad);};
   auto c=[](double degrees){return std::cos(degrees*rad);};
   auto wrap=[](double a){return a-360.*std::floor(a/360.);};
   auto anomaly=[&](double mean,double ecc){
     double a=mean*rad,x=a+ecc*s(mean);
     for(int i=0;i<4;i++)x-=(x-ecc*std::sin(x)-a)/(1.-ecc*std::cos(x));
     return std::atan2(std::sqrt(1-ecc*ecc)*std::sin(x),std::cos(x)-ecc)/rad;
   };
   double ms=wrap(356.047+.9856002585*d),ws=282.9404+4.70935E-5*d;
   double ls=ms+ws,sun=ws+anomaly(ms,.016709-1.151E-9*d);
   double n=wrap(125.1228-.0529538083*d),w=wrap(318.0634+.1643573223*d),m=wrap(115.3654+13.0649929509*d);
   double f=m+w,delta=f+n-ls,u=w+anomaly(m,.05490);
   double lon=n+std::atan2(s(u)*c(5.1454),c(u))/rad;
   lon+=-1.274*s(m-2*delta)+.658*s(2*delta)-.186*s(ms)-.059*s(2*m-2*delta)
          -.057*s(m-2*delta+ms)+.053*s(m+2*delta)+.046*s(2*delta-ms)+.041*s(m-ms)
          -.035*s(delta)-.031*s(m+ms)-.015*s(2*f-2*delta)+.011*s(m-4*delta);
   double lat=std::asin(s(u)*s(5.1454))/rad-.173*s(f-2*delta)-.055*s(m-f-2*delta)
              -.046*s(m+f-2*delta)+.033*s(f+2*delta)+.017*s(2*m+f);
   auto angle=wrap(lon-sun);
   double q=c(lat)*c(angle);
   double illuminated=.5*(1.-(q-.00257)/std::sqrt(1.-.00514*q+.00257*.00257));
   auto tag=angle<6.4||angle>=353.6?L"新月":angle<83.6?L"蛾眉月":angle<96.4?L"上弦月":
     angle<173.6?L"盈凸月":angle<186.4?L"满月":angle<263.6?L"亏凸月":angle<276.4?L"下弦月":L"残月";
   return {angle,std::clamp(illuminated,0.,1.),tag};
 }
};
}
