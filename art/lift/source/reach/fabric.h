#pragma once
#include "light.h"
namespace Lift {
struct CanvasShader{
 const Stage& bg;const Rise& a; Bones armAxis;
 Surface fingers{a};
 PixelField sleeve{silkShape(a),10},rim{{a.rim.path()},9},side{{a.side.path()},9},belt{{a.throat.path()},10},peak{{a.crown.path()},5},ribbon{{a.edge.path()},7};
 PixelField upper{upperFlap(a),17},mouth{belowRim(a),9},rear{lineBack(a),10},outer{{a.back.path()},7};
 PixelField lining{{a.lining.path()},5},fold{{a.fold.path()},6},hem{{a.rollHem.path()},7},roll{{a.rolled.path()},5},trace{{a.curlTip.path()},5};
 PixelField piping{{a.armhole.path()},15};
 PixelField fore{armShape(a),13},tube{{a.braceA.path(),a.braceB.path()},16},palm{Path(a.knuckle.path()).join(a.wristline.path()),8};
 PixelField corner{Path(a.curlTip.path()).join(a.rolled.path()),3};
 PixelField tips{Path(a.fold.path()).join(a.lining.path()).join(a.back.path(),true),3};

 PixelField streaks{{a.flute.path()},6},nearEdge{{a.upperRim.path()},4};
 Path rimsky=a.rim.path(),front=a.upperRim.path(),roof=a.crown.path(),throat=a.throat.path();
 CanvasShader(const Stage& b,const Rise& t):bg(b),a(t),armAxis(t){}
 RGB face(Pt p,double left,double top,double r,double nearBand) const{
   double x=p.x,y=p.y;
   Pt root=mix(a.inner,a.root,.58);Pt f=p-root;
   double v=(y-root.y)/max(a.drape.y-root.y,40.);
   double span=max(20.,a.crest.x-root.x);
   double h=(x-root.x)/span;
   // Light falls along the tension line from the gathering to the rim.
   double z=y-roof.Y(x),z2=y-((p.x-root.x)*.18+root.y);
   double width=max(.1,a.root.x-a.inner.x);
   double natural=throat.X(y);
   double dx=x-natural;
   double wave=(.97-h)*max(0.,h)*4.;
   double sag=(5.4+5.23*a.lifted)*max(0.,wave);
   auto ray=[&](double s,double dx){return bell((z-s)/max(.2,dx));};
   double fall=edge(-.34,.1,h)*edge(1.34,.26,h);
   auto e=(.08+.31*bell((dx-6.82)/6.89))*(1.-edge(a.inner.y+44.,a.drape.y,y));
   double w=.027+.14*bell((dx-3.42)/3.2)+.087*edge(7.6,.01,left);
   w+=.269*edge(13.,.11,nearBand)*edge(-.23,.81,v+.34);
   w+=.17*bell((dx-12.31-2.*sin(4.2*v))/2.7)*edge(.8,.21,v)*bell((v-.24)/.28);
   w+=.052*bell((dx+7.61-.37*(y-a.inner.y))/10.8);
   w+=.128*bell((f.x-(.91-.63*a.lifted)*f.y-6.4)/8.6)*edge(.31,.77,v);
   double brightT=edge(31.,62.,a.f);
   double across=x-(a.inner.x+(y-a.inner.y)*.083);
   double along=(y-a.inner.y)+(x-a.inner.x)*.50;
   double drag=along-(27.+4.8*brightT)-.62*across;
   double taper=bell((across-22.)/20.43)*edge(-1.,15.,along)*edge(84.,32.,along);
   w+=.31*bell((across-7.63-.3*along)/2.21)*edge(45.,9.,along);
   w+=.25*bell((across-5.31-.04*along)/4.5)*edge(53.,6.,along);
   w+=.174*edge(-2.,12.,across)*edge(31.,11.,across)*edge(1.,21.,drag);
   w+=.144*bell((across-17.-.19*along)/3.2)*edge(29.,8.,along);
   w+=.17*bell((z-2.71-.39*sag)/1.6)*edge(-.32,.08,h)*edge(1.38,.6,h);
   w+=.23*bell((z-8.8-.90*sag)/1.92)*edge(-.27,.05,h)*edge(1.18,.34,h);
   w+=fall*(.235*ray(3.2+.67*sag,1.67)+.178*ray(4.5+1.15*sag,2.52)+.114*ray(7.1+1.63*sag,2.3));
   w+=.122*edge(8.7,1.28,r)+.071*edge(4.2,.43,top);
   w+=.13*edge(-.1,4.,z2)*bell((z2-19.8-11.75*a.lifted)/7.6)*fall;
   // A narrow valley and its sky-lit lip follow the moving trim. Keep
   // the highest-contrast part close to the attachment, fading by tension.
   double z0=-streaks.at(int(p.x),int(p.y));
   double pulled=edge(30.,57.,a.f);
   double pole=x-a.armhole.parts[0].d.x;
   double deep=bell((pole+1.65+.014*along)/2.9)*edge(42.,19.5,along)*edge(0.,12.,along);
   w+=.31*deep*(1.-pulled*.66);
   w+=.192*bell((pole-5.74-.098*along)/2.55)*edge(35.,12.,along)*edge(0.,9.,along);
   double start=edge(a.flute.start().x+1.,a.flute.start().x+12.,x);
   double fade=edge(a.flute.end().x+3.,a.flute.end().x-6.,x);
   double edges=bell(z0/1.53)*(.22+.092*bell((h-.56)/.15));
   w+=start*fade*(edges-.071*bell((z0-2.59)/1.4))*(.96-.61*pulled);
   double drift=(y-a.armhole.parts[1].d.y)-.59*(x-a.armhole.parts[1].d.x);
   w+=.105*bell((drift-8.3)/3.12)*bell((x-a.armhole.parts[1].d.x-8.9)/12.1);
   RGB dye=mix(RGB(0xfffdff),RGB(0x9c6ebb),sat(w));
   dye=mix(dye,RGB(0xfffeff),.52*edge(5.,21.,dx)*edge(1.88,.08,r));
   return dye;
 }
 RGB insideMouth(Pt p,double fr,double d,double edgeA,double sd,double guard,double armD,double handD)const{
   double x=p.x,y=p.y;
   double ny=y-rimsky.Y(x);
   double length=max(1.,a.heel.y-a.crest.y);
   double v=(y-a.crest.y)/length;
   double t=a.lifted;
   double u=(x-a.crest.x)*.91+.2*max(ny,0.)+t*(4.4-14.*v);
   double gy=clamp(ny,0.,160.);
   double light=bell((u+6.)/19.)*bell((gy-28.)/31.);
   double depth=mix(22.,31.,t);
   double w=.17+.47*exp(-gy/depth)+.098*bell((u-32.)/14.)+.22*bell((u-12.-.38*gy)/13.2);
   w+=.137*bell((x-a.waist.x+4.)/7.9)*bell((y-a.waist.y)/27.);
   w-=.23*light+.129*edge(27.,72.,gy);
   w+=.111*bell((x-a.lowerCurl.x-2.+.29*(a.lowerCurl.y-y))/5.);
   w+=.107*edge(9.,1.4,edgeA)+.059*edge(6.,1.,sd);
   w+=.13*bell((u+.42*gy+6.)/10.23)*edge(23.,68.,gy);
   w+=.095*bell((x-a.insideCurl.x-(y-a.insideCurl.y)*.37-7.3)/3.7)*edge(a.elbow.y-3.,a.insideCurl.y+5.,y);
   w+=t*.133*edge(5.,.2,guard);
   // A narrow accent fans out from each fold, attenuating at the opening.
   double z=a.lowerCurl.y-y;
   double shift=x-a.lowerCurl.x+.265*z;
   double fin=bell((shift+1.15)/.94)*edge(-1.22,5.3,z)*edge(27.,10.,z);
   w+=.16*edge(3.,-4.,shift)*bell((shift-1.6)/5.2)*edge(39.,7.,z)+.291*fin;
   w+=.18*bell((x-a.elbow.x-4.1-.34*(y-a.elbow.y))/3.35)*edge(a.elbow.y-3.,a.elbow.y+6.6,y)*edge(a.insideCurl.y+5.,a.elbow.y+8.,y);
   double sideGlow=bell((x-a.waist.x-4.5-.414*(y-a.waist.y))/5.)*edge(a.toe.y+1.,a.waist.y+3.,y);
   w+=.11*sideGlow;
   w-=.098*edge(9.,38.,gy)*edge(1.,10.,sd)*edge(11.,1.,edgeA);
   double k=(y-a.waist.y)/max(1.,a.toe.y-a.waist.y);
   double breakAngle=x-(a.waist.x+(a.toe.x-a.waist.x)*k*.86);
   double tuck=bell((k-.61)/.36)*bell((breakAngle+3.46)/2.71);
   w+=.168*tuck*a.curlScale;
   w-=.142*bell((k-.78)/.34)*bell((breakAngle+8.)/6.1)*a.curlScale;
   w+=.089*bell((x-a.elbow.x-.17*(y-a.elbow.y))/3.1)*bell((y-a.elbow.y-8.34)/9.6);
   w-=.11*bell((x-a.insideCurl.x+.09*(y-a.insideCurl.y)-1.9)/3.6)*edge(3.,11.,y-a.elbow.y);
   auto silk=mix(RGB(0xfffdff),RGB(0x9b69b8),sat(w));
   double cast=edge(-9.,-1.,handD)*edge(a.wr.y-3.,a.wl.y+15.,y);
   silk=mix(silk,RGB(0x835b97),cast*.27);
   silk=mix(silk,RGB(0x774788),edge(-6.,-1.,armD)*.21);
   return silk;
 }
 RGB wrap(Pt p,double dr,double bd)const{
    Pt pivot=(a.wl+a.wr)*.5,rel=p-pivot;
    Pt axis=unit(mix(unit(pivot-(a.sleeveL+a.sleeveR)*.5),armAxis.F,edge(30.,40.,a.f)));
    double x=rel.dot(perp(axis)),y=-rel.dot(axis);
    double at=y+.025*x*x;
    double f=a.lifted;
    double distance=(pivot-(a.sleeveL+a.sleeveR)*.5).len();
    double travel=sat(y/distance);
    double glow=.005+.256*bell((x-11.71-2.03*travel)/4.56)+.183*bell((x+12.6+1.6*travel)/5.76);
    double moving=edge(30.,49.,a.f);
    glow+=(.519-.233*moving)*edge(4.,35.+f*36.,at)+(.39-.14*moving)*edge(14.,0.,dr)+.103*edge(14.,1.4,bd)*edge(.1,10.,at);
    glow+=moving*(.117*bell((at-29.1)/1.69)+.12*bell((at-38.5)/1.62)+.067*bell((at-48.)/1.82));
    glow+=.054*moving*edge(9.,.1,bd);
    glow-=.142*moving*bell((x+3.16)/6.7)*edge(3.,16.,at);
    glow+=.166*bell((at-9.2)/.94)+.187*bell((at-19.37)/1.12)+.135*bell((at-2.27)/.78);
    glow-=.092*bell((at-5.7)/1.87);
    glow+=f*.099*bell((x-9.)/5.6)*edge(10.,17.,at);
    glow+=f*.255*bell((at-18.9)/1.47);
    glow+=f*.108*bell((at-21.7)/1.33)*edge(4.,10.,abs(x));
    glow-=f*.136*bell((at-8.)/6.8)*edge(8.,13.,abs(x));
    glow-=f*.107*bell((at-15.31)/1.9);
    return mix(RGB(0xfffdff),RGB(0x9262ad),sat(glow));
 }
 Pixel shade(int i,int j)const{
    auto val=[&](const PixelField& d){return double(d.at(i,j));};
    int z=j*820+i;double x=i+.5,y=j+.5;
    Pt p{x,y};Pixel behind=behindFold(a,p,bg.clean.p[z]);
    double arm=val(fore),d=val(sleeve),palmD=val(palm);
    double strongest=max({d,arm,palmD});
    if(strongest < -8.45)return behind;
    RGB out(behind);double alpha=A(behind)/255.;
    auto apply=[&](RGB dye,double t){
       if(t<=0.)return;
       if(t>=1.){out=dye;alpha=1;return;}
       double ta=t+alpha*(1.-t);out=(out*(alpha*(1-t))+dye*t)*(1./max(1.e-7,ta));alpha=ta;
    };
    auto nib=[&](double distance,double width,Pixel cl,double opacity=1.){
       if(distance<2.1)apply(RGB(cl),ink(distance,width)*opacity);
    };
    double shade=edge(-7.51,-1.47,d)*edge(.02,-1.,d);
    shade=max(shade*.234,edge(-6.,-1.6,arm)*edge(.01,-.67,arm)*.114);
    if(palmD<0)shade=max(shade,edge(-5.3,-1.15,palmD)*.098);
    out=mix(out,RGB(0x5f3678),shade);
    // The collar, upper arm and gathered trim are inked together in
    // Finish, in front of this fixed backdrop and the hanging fabric.
    const double r=-val(rim),sd=-val(side),hh=-val(hem),dd=-val(ribbon);
    const double fr=val(upper),g=val(mouth),aL=-val(piping);
    if(d> -1.92){
       // A continuous surface with a darker rear layer showing through
       // the two curls. The seam at the small toe opens and then relaxes.
       double s=val(rear),q=-val(outer),lo=-val(fold);
       double backDepth=edge(a.under.y,a.insideCurl.y,y);
       double weight=.18+.51*edge(a.insideCurl.y+3.,a.under.y-8.,y)+.22*edge(8.,1.,dd);
       weight+=.17*edge(7.3,.01,q)+.18*edge(6.6,.14,lo);
       weight+=.124*bell((x-a.flare.x-3.)/5.);
       RGB rearDye=mix(RGB(0xfffbff),RGB(0x9567b0),sat(weight));
       if(y>a.insideCurl.y)
          rearDye=mix(RGB(0xebd2f3),RGB(0x8855a3),sat(.17+.37*edge(7.,0.,lo)+.11*edge(4.,1.,q)));
       RGB outerDye=face(p,-val(belt),-val(peak),r,aL);
       RGB innerDye=insideMouth(p,fr,d,dd,sd,hh,arm,palmD);
       auto base=mix(rearDye,innerDye,edge(-.54,.56,g));
       if(y<a.waist.y)base=mix(outerDye,base,edge(-.54,.56,g));
       base=mix(base,outerDye,edge(-.57,.57,fr));
       if(val(corner)>-.81){
         auto loop=mix(RGB(0xe3c9f1),RGB(0x8556a1),.43+.32*edge(2.,0.,-val(trace)));
         base=mix(base,loop,edge(-.7,.56,val(corner))*edge(.15,.83,a.curlScale));
       }
       apply(base,edge(-.65,.58,d));
       double wt=edge(a.drape.x+4.,a.elbow.x-4.,x);
       nib(dd,1.43,mix(RGB(0x41204c),RGB(0x633870),wt).pix(),.942);
       nib(q,1.66,0x3b2047,.99);
       double lighter=edge(a.lowerCurl.x-24.,a.lowerCurl.x-8.,x);
       nib(lo,mix(1.75,1.16,lighter),mix(RGB(0x391b46),RGB(0x74488a),lighter).pix(),1.-lighter*.32);
       nib(-val(lining),1.13,0x71488b,.82);
       nib(hh,1.79,0x30193e,.97);
       nib(-val(roll),1.79,0x30193e,.97);
       nib(-val(trace),1.21,0x492657,edge(.16,.76,a.curlScale)*.91);
       nib(sd,1.77,0x391c44,.98);
       nib(-val(belt),1.79,0x391b43);
       nib(-val(peak),1.69,0x391943,.983);
       nib(r,1.34,0x593668,.96);
    }
    // A slim, cool contact shadow under the gather at frame 30.
    // It follows the inside curve, then opens and softens over eight cels.
    if(a.f<40 && x>464 && x<494 && y>a.inner.y-1. && y<a.drape.y+1.){
       double b=1.-edge(30.,40.,a.f);
       double t=(y-a.inner.y)/(a.drape.y-a.inner.y);
       double dx=x-throat.X(y);
       double span=.68+2.31*bell((t-.246)/.109)+.87*bell((t-.401)/.17);
       double h=edge(-.024,.044,t)*edge(1.02,.824,t);
       double dip=bell((dx-.27-.45*span)/(span+.52));
       double bevel=bell((dx-1.55-.34*span)/1.44);
       auto cast=mix(RGB(0x371747),RGB(0x9a72ac),.71*edge(.46,4.1,dx));
       out=mix(out,cast,b*h*sat(.79*dip+.18*bevel)*edge(-.48,.78,dx));
       out=mix(out,RGB(0x301334),b*edge(-.16,.06,t)*edge(1.08,.88,t)*.68*ink(abs(dx),1.85));
    }
    if(arm>-1.9){
       double v=-val(tube),dye=max(0.,-fr);
       auto sock=wrap(p,dye,v);
       apply(sock,edge(-.71,.56,arm));
       nib(v,1.46+.15*a.lifted,0x512762,.827+.142*a.lifted);
       nib(-val(nearEdge),1.42,0x593668,.96);
    }
    return fingers.finish(out.pix(byteval(alpha*255)),i,j);
 }
 Cel paint()const{
    Cel c=bg.clean;
    for(int j=330;j<630;++j)for(int i=440;i<670;++i)c.p[j*c.w+i]=shade(i,j);return c;
 }
};
}
