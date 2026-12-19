#pragma once
#include "joint.h"
namespace Lift {
struct Pass {
    const Drawing& a;
    Mantle b;
    CellRange box;
    Near skin,band,outer,inner,upper,lower,line,seam,roll,highlight,edgeLow,petal1,petal2,detail,side,hem,garment,old,opening;
    static CellRange area(const Drawing&t){
       CellRange r(t);r.x=445;r.y=379;r.w=133*r.k;r.h=132*r.k;return r;
    }
    static Path bellPath(const Drawing&a){
       Path p=a.armhole.path();p.join(a.crown.path()).join(a.rim.path(),true).join(a.throat.path(),true);return p;
    }
    Pass(const Drawing&t):a(t),b(a),box(area(a)),
      skin(box,b.skin,6,true),band(box,b.band,5,true),outer(box,b.outer.path(),6),inner(box,b.insideBand.path(),6),
      upper(box,b.skinOut.path(),7),lower(box,b.skinIn.path(),6),
      line(box,b.top.path(),7),seam(box,b.frill.path(),6),roll(box,b.edging.path(),5),
      highlight(box,b.glint.path(),6),edgeLow(box,b.ribbon.path(),6),petal1(box,b.petal1.path(),4),petal2(box,b.petal2.path(),5),
      detail(box,b.ridge.path(),5),side(box,a.crown.path(),11),hem(box,a.throat.path(),6),
      garment(box,bellPath(a),6,true),old(box,boundary(a),8,true),opening(box,a.rim.path(),11){}
    static double ink(double dist,double width,double feather=.48){
        return edge(width*.5+feather,width*.5-feather,dist);
    }
    static double xLine(double y){
       return spline(y,{{395,443.44},{397.68,446.4},{401,450.97},{405,454.95},{409,457.68},{413,459.61},{417,460.89},{421,461.67},{424,461.89},{428,461.54},{432,460.35},{436,458.54},{440,456.04},{444,453.78},{451,454.47}});
    }
    // Camera-space back hair remains fixed when the arm uncovers it.
    static RGB under(Pt q,double gap){
       double v=q.x-.48*(q.y-426.)-1.6*bell((q.y-433.)/8.1);
       double l=.32+.14*bell((v-493.)/5.33)-.18*bell((v-486.)/3.5)+.22*bell((v-500.)/6.1);
       RGB hair=mix(RGB(0x714986),RGB(0xe4c6f7),l);
       auto shade=mix(RGB(0x512b67),RGB(0x9067a8),.22+.69*edge(-.35,10.,gap));
       return mix(shade,hair,edge(473,487,q.x));
    }
    RGB warm(Pt p,double s,double v,int z,double d)const{
       double t=.095+.48*edge(5.8,.34,upper(z))+.51*edge(3.2,.25,lower(z));
       t+=.32*edge(4.09,.1,line(z))+.17*edge(4.4,.15,d)*edge(398.,412.,p.y);
       t+=.17*bell((s+9.3)/5.8);
       RGB c=mix(RGB(0xffefee),RGB(0xf19ca7),sat(t));
       c=mix(c,RGB(0xfffcfa),.67*bell((s-7.)/10.43)*bell((v+1.6)/8.72));
       c=mix(c,RGB(0xfffaf9),.77*bell((s+4.)/4.29)*bell((v+9.4)/2.24));
       c=mix(c,RGB(0xe4818c),.32*bell((v+10.66)/1.15)*bell((s-10.2)/9.6));
       return c;
    }
    RGB silk(double s,double v,int z)const{
       double t=.032+.38*edge(9.4,1.3,-band(z))+.14*edge(1.,-11.,v)+.10*edge(5.,14.,v);
       t+=.21*bell((edgeLow(z)+.23)/2.2)*edge(40.,34.,s);
       t+=.14*bell(roll(z)/1.92)+.14*bell(highlight(z)/1.73);
       t+=.29*edge(4.,.23,seam(z));
       RGB c=mix(RGB(0xfffbff),RGB(0xb792ce),sat(t));
       c=mix(c,RGB(0xfffdff),.79*bell((s-28.78-.016*v*v)/1.39)*bell((v-2.)/11.9));
       c=mix(c,RGB(0xfffdff),.84*bell((s-35.28-.034*v*v)/2.25)*bell((v-3.)/8.67));
       c=mix(c,RGB(0x835795),.48*ink(roll(z),.71)*edge(-12.,-8.,v));
       c=mix(c,RGB(0x9f74b8),.25*ink(highlight(z),.73));
       c=mix(c,RGB(0x9569a9),.5*ink(edgeLow(z),.81)*edge(16.,11.,v)*edge(-6.,-1.,v));
       double dp=hypot((s-34.42)/4.99,(v+11.72)/4.49);
       c=mix(c,RGB(0x9d79b5),.85*edge(1.47,.76,dp));
       c=mix(c,RGB(0xfaf0ff),.79*edge(1.05,.72,dp));
       c=mix(c,RGB(0x704984),.91*ink(petal1(z),1.27));
       c=mix(c,RGB(0x86589e),.87*ink(petal2(z),1.14));
       c=mix(c,RGB(0xdfc3ef),.8*ink(detail(z),1.08));
       c=mix(c,RGB(0x8b679f),.88*bell(dp*3.85));
       return c;
    }
    RGB tone(Pt p,RGB raw,RGB ref,int z)const{
       double x=p.x,y=p.y;
       double d=x-xLine(y);
       if(d< -1.85||x<454.25||y<382.)return raw;
       auto uv=b.local(p);double s=uv.x,v=uv.y;
       double skinD=skin(z),bandD=band(z),g=garment(z);
       double sideInk=min(side(z),hem(z));
       RGB c=raw;
       // The old outer hair lock lives on the back plane. The new skin
       // and band are opaque, including where both surfaces used to meet.
       double mask=edge(3.5,.87,old(z))*edge(.54,1.5,g)*edge(451.,447.,y);
       if(y>452.9||x>519){mask=0.;}
       if(y<425.6&&x>461.7){
          double base=lockCover(x,y);
          auto hi=under(p,d);
          c=mix(raw,mix(hi,ref,base),mask*edge(388.,399.,y));
       }else{
          c=mix(c,under(p,d),mask*edge(399.,413.,y));
       }
       if(y<429&&x<475)c=mix(c,under(p,d),edge(404.,416.,y)*edge(475.,469.,x)*edge(-.5,1.5,d)*edge(.34,2.,g));
       if(y>409.&&x<468.&&y<450.5){
          auto back=under(p,d);
          c=mix(c,back,edge(410.,419.,y)*edge(450.,443.,y)*edge(469.,465.,x)*edge(.4,1.4,g));
       }
       // Remove the stray short return line by tracing the underside of
       // the crescent-shaped lock once in the camera, below the new trim.
       if(y>413. && y<431.7&&x>=481.&&x<511.){
          double yt=spline(x,{{481,413.63},{486,417.06},{490,419.13},{494,420.55},{498,421.21},{501,421.04},{505,420.26},{508.9,419.0},{511,417.84}});
          double k=y-yt,weight=edge(481.,488.,x)*edge(510.24,505.,x)*edge(430.,425.9,y)*edge(-2.87,-.59,k);
          double grad=.25+.42*edge(492.,506.,x)+.052*bell((x-499.2)/1.82);
          RGB below=mix(RGB(0x744c91),RGB(0xe4c6f7),grad);
          RGB above=mix(RGB(0xebd8f6),RGB(0xd0b7df),.7*edge(-3.,.1,k));
          RGB flow=mix(above,below,edge(-.3,.3,k));
          flow=mix(flow,RGB(0x2b123e),.997*ink(abs(k),1.77));
          c=mix(c,flow,weight*edge(.26,1.22,g));
       }
       double fringe=min(skinD,bandD);
       if(g>0)c=mix(c,RGB(0x3e194e),.21*edge(4.2,.3,fringe)*edge(-.1,2.,g)*edge(389.,406.,y));
       else c=mix(c,RGB(0x77548f),.16*edge(3.92,.1,seam(z))*edge(.48,2.,-g));
       if(skinD<1.){
          auto sh=warm(p,s,v,z,d);
          auto original=edge(463.7,457.93,x)*edge(415.,399.,y);
          sh=mix(sh,ref,original*edge(.7,3.55,upper(z)));
          c=mix(c,sh,edge(.48,-.48,skinD));
       }
       if(bandD<.75)c=mix(c,silk(s,v,z),edge(.43,-.43,bandD));
       // One stroke per contour, rounded joins and cap ends.
       double lt=edge(444.,431.,y), fade=edge(454.25,456.67,x);
       double out=ink(upper(z),2.15);
       c=mix(c,RGB(0x35142b),out*.99);
       c=mix(c,RGB(0x481934),ink(lower(z),1.83)*.97);
       c=mix(c,RGB(0x68365a),.90*ink(line(z),1.49));
       c=mix(c,RGB(0x3e214b),.969*ink(seam(z),1.67));
       c=mix(c,RGB(0x2d0e37),.996*ink(min(outer(z),inner(z)),2.04));
       double mount=min((p-a.root).len(),(p-a.inner).len());
       c=mix(c,RGB(0x2f103a),.96*ink(sideInk,1.98)*edge(7.5,1.55,mount));
       // The true crown of the sleeve occludes the long hair. Use exactly
       // one bevel and one continuous dark contour; no trace of the old edge.
       if(x>=a.root.x-.22 && x<570. && side(z)<10.3 && v< -10.){
          double sd=side(z),along=x-a.root.x,weight=edge(.28,2.4,along)*edge(570.,550.,x)*edge(2.3,9.5,opening(z));
          double d0=(g>0?1.:-1.)*sd;
          double fill=edge(8.,3.2,d0)*edge(-6.48,-2.14,d0);
          double pin=bell((along-13.5)/7.75);
          RGB fabric=mix(RGB(0xfffbff),RGB(0xc8aae2),.135*edge(-5.3,-1.62,d0)+.21*pin+.34*bell((d0+4.41)/2.12)*pin);
          auto col=mix(fabric,ref,edge(-.35,.35,d0));
          col=mix(col,RGB(0x391943),ink(sd,1.73+.19*edge(529,551,x))*.996);
          c=mix(c,col,weight*fill);
       }
       // Collar and near edge of the bodice belong to the same full pose.
       double chest=edge(406.6,416.,y)*edge(443.,436.,y);
       c=mix(raw,c,edge(-.65,.91,d)*fade);
       c=mix(c,RGB(0x2c112c),.996*chest*ink(abs(d),2.06));
       return c;
    }
    Cel draw(Cel cel,const Cel& master)const {
       constexpr int K=CellRange::k;
       for(int j=381;j<507;++j)for(int i=453;i<571;++i){
          int z0=box.index(i,j);
          RGB sum,raw=RGB(cel.get(i,j)),ref(master.get(i,j));
          if(i>=490&&j>=423&&side(z0+box.w*2+2)<11.4){
             static const Drawing rest(0);
             static const Path cap=rest.crown.path();
             double x=i+.5,y=j+.5,dy=cap.Y(x)-y;
             // Do not sample the resting sleeve. Continue the stationary
             // strands down in the same direction into its hidden margin.
             double gap=7.8+.029*(x-490.);
             double up=max(0.,gap-dy);
             double vx=spline(x,{{490,.11},{504,.61},{512,-.37},{522,-.65},{532,.1},{543,.38},{553,.28},{567,.64}});
             auto c=master.sample(x-up*vx,y-up);
             if(x<498.){
                 c=mix(under({x,y},x-xLine(y)),c,edge(492.,498.,x));
             }
             ref=c;
          }
          for(int row=0;row<K;row++)for(int col=0;col<K;col++){
             Pt p{i+(col+.5)/K,j+(row+.5)/K};
             sum=sum+tone(p,raw,ref,z0+row*box.w+col);
          }
          cel.p[j*820+i]=(sum*(1./(K*K))).pix(A(cel.get(i,j)));
       }
       return cel;
    }
};
}
