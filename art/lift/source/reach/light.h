#pragma once
#include "gesture.h"
namespace Lift {
// Soft, reflected light on the hair newly uncovered by the hem. All
// caustics follow a static lock. Only the cast shadow moves with the cloth.
inline Pixel behindFold(const Rise& a,Pt p,Pixel base){
   if(a.f<=30||p.y<482||p.y>=631.||p.x<488||p.x>=589||A(base)<255)return base;
   const double y=p.y,x=p.x;
   auto root=spline(y,{{480,471},{528,482.82},{539,491.14},{561,497.06},{580,501.01},{592,505.86},{602,510.43},{612,515.2},{625,522.97},{637,532.27}});
   auto divide=spline(y,{{476,576.42},{483,581.87},{493,583.18},{507,579.95},{523,570.4},{540,561.37},{558,555.31},{570,554.18},{584,555.64},{599,560.22},{609,565.1},{618,575.4},{625,583.21},{634,588.71}});
   auto ridge=spline(y,{{473,537.59},{491,550.84},{508,554.84},{528,545.62},{548,536.14},{566,532.65},{580,533.19},{597,541.32},{611,552.63},{623,565.6},{634,573.4}});
   double v=x-root,l=divide-x;
   // As the old shadow withdraws, the dress and lock share one edge.
   // Preserve the outermost ink pixel and the fold below this short seam.
   if(y>589. && y<608.5 && v<.4 && v> -5.3){
       double k=edge(30.,41.,a.f)*edge(589.,593.,y)*edge(608.5,602.8,y)
               *edge(-5.3,-2.83,v)*edge(-.44,-1.23,v);
       auto fabric=mix(RGB(0xead6f5),RGB(0xfaf2ff),edge(-4.,.3,v)*.38);
       auto bond=mix(fabric,RGB(0x46204e),ink(abs(v)*.91,1.76,.62));
       base=mix(RGB(base),bond,k).pix();
   }
   double inside=edge(1.88,6.45,v)*edge(2.31,6.13,l);
   if(inside<1e-4)return base;
   double dz=x-ridge;
   double strength=edge(30.,46.,a.f);
   double t=edge(496.,554.,y)*edge(631.,604.,y);
   double thin=edge(592.,611.,y)*edge(631.,616.5,y)*edge(487.,523.,x);
   double alpha=inside*strength*max(.89*t,thin);
   if(alpha<1e-4)return base;
   // Long violet ribbons, with a bright edge running down the turned side.
   auto stripe=[](double z,double c,double width){return bell((z-c)/width);};
   double shine=.34+.23*edge(500.,617.,y)-.104*stripe(v,5.7,9.3);
   shine+=.27*stripe(dz,-1.2,12.7)+.137*stripe(dz,6.71,4.2);
   shine-=.125*stripe(dz,-11.2,5.74)+.144*stripe(l,3.8,5.34);
   shine+=.112*stripe(dz,-15.8,3.5)*edge(503.,558.,y)-.086*stripe(dz,-6.8,2.1);
   shine+=.088*stripe(dz,-7.+.092*(y-571.),1.81)*edge(613.,568.,y);
   shine-=.047*stripe(dz,-16.-.1*(y-602.),2.46)*edge(556.,600.,y);
   RGB hair=mix(RGB(0x9168ac),RGB(0xfffbff),sat(shine));
   double w=1.0-edge(580.,620.,y);
   // Do not sample the silhouette, line art or the skirt. The diffuse
   // shadow rotates and moves up the same lock as the curl straightens.
   double z=y-a.heel.y-10.86+.25*(x-a.heel.x)+.008*(x-a.heel.x)*(x-a.heel.x);
   double shadow=.24*stripe(z,0.,10.4)*stripe(x-a.heel.x,1.3,36.4);
   shadow+=.084*stripe(z,11.3,17.1)*w;
   hair=mix(hair,RGB(0x70448d),shadow);
   return mix(RGB(base),hair,alpha).pix(255);
}
}
