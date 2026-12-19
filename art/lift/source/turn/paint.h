#pragma once
namespace Lift {
// All material zones are evaluated together in the camera of the 820 cel.
// The body joins, the hand and the sleeve share vertices. The same paths
// supply the visible ink and the inspection overlay.
struct Detail {
 const Drawing& a;
 const Cel& original;
 const Mapping& skin;
 Path rimPath;
 Dist rim,fold,back,roll,edge,outer,crown,side,throat,drop,bottom,hem,arm,band,hand,rib,web,divider,little,armLeft,armRight,wrist,shadow;
 static Path wrapped(const Drawing& a){
    auto p=a.braceA.path();p.join(a.wristline.path(),true).join(a.braceB.path(),true);
    auto m=a.rim.path();
    int j=48;while(j<145&&m.pts[j+1].x<a.sleeveR.x)++j;
    for(int i=j;i>=48;--i)p.ln(m.pts[i]);
    return p;
 }
 static Path below(const Drawing& a){
    Path p=a.rim.path();p.join(a.side.path()).join(a.hem.path(),true)
       .join(a.lining.path(),true).join(a.fold.path(),true).join(a.edge.path(),true);return p;
 }
 static Path backSilk(const Drawing& a){
    Path p=a.edge.path();p.join(a.fold.path()).join(a.lining.path()).join(a.back.path(),true);return p;
 }
 Detail(const Drawing& d,const Cel& src,const Mapping& skinMap):
  a(d),original(src),skin(skinMap),rimPath(a.rim.path()),
  rim({a.rim.path()},9),fold({a.fold.path(),a.lining.path()},8),back({a.back.path()},5),roll({a.rolled.path()},6),
  edge({a.edge.path()},7),outer({a.crown.path(),a.side.path(),a.throat.path()},6),
  crown({a.crown.path()},5),side({a.side.path()},8),throat({a.throat.path()},6),
  drop(below(a),11),bottom(backSilk(a),9),hem({a.hem.path()},6),
  arm(wrapped(a),7),band({a.braceA.path(),a.braceB.path()},16),
  hand(Path(a.knuckle.path()).join(a.wristline.path()),8),rib({a.knuckle.path()},8),
  web({a.thumbLine.path()},4),divider({a.seam1.path()},4),little({a.seam2.path()},4),
  armLeft({a.braceA.path()},4),armRight({a.braceB.path()},4),wrist({a.wristline.path()},4),
  shadow(Path(a.knuckle.path()).join(a.wristline.path()),11){}
 RGB finish(RGB out,RGB behind,Pt q,double ia,double io)const{
   int i=int(q.x),j=int(q.y);double x=q.x,y=q.y;
   auto D=[&](const Dist& d){return d.at(i,j);};
   auto fade=[](double a,double b,double v){return ::edge(a,b,v);};
   auto ink=[](double d,double w){return ::edge(w*.5+.61,w*.5-.61,d);};
   if(y<453||x<464)return out;
   if(y>519&&x<539){
      double amt=fade(526,536,y)*fade(626,612,y)*fade(539,517,x);
      double end=spline(y,{{526,491.9},{539,494.36},{561,497.06},{580,501.01},{592,505.86},{602,510.43},{612,515.2},{625,522.97}});
      double delta=x-end;
      double slant=x-472.-(y-536)*.263;
      double light=.49*bell((delta+8.)/6.1)+.14*bell((delta+2.)/3.3)+.19*bell((slant-7.)/6.);
      auto silk=mix(RGB(0xfffcff),RGB(0xceb0e0),light);
      auto hair=mix(RGB(0x8c65a5),RGB(0xe4c6f5),.09+.69*fade(-.5,14.,delta));
      hair=mix(hair,behind,.44*fade(599.,616.,y)*fade(1.,6.,delta));
      auto under=mix(silk,hair,fade(-.56,.56,delta));
      under=mix(under,RGB(0x3f2547),ink(abs(delta),1.85));
      auto material=mix(behind,under,amt*fade(-5.3,-1.47,io));
      // The rear silk and both bends share their exact boundary, so
      // the returning stroke ends on the foreground curve at every time.
      double k=fade(a.under.y-8.,a.under.y-1.,y)*fade(a.returnPt.y+4.,a.returnPt.y-1.6,y);
      double sh=ia<0?.195*fade(-5.84,-1.,ia):0;
      material=mix(material,RGB(0x67427b),sh);
      if(ia<0)out=mix(out,material,k);
      if(D(bottom)>0&&x<a.insideCurl.x+36&&y<=a.insideCurl.y+1){
         auto lateral=fade(3.,21.,y-a.under.y)+.08*bell((y-a.under.y-18)/6.7);
         auto silk=mix(RGB(0xbb93d1),RGB(0xfffcff),sat(.22+.68*lateral));
         double s=.30*fade(-7.,-.1,D(edge))+.19*fade(-4.,0.,D(back));
         silk=mix(silk,RGB(0x9f74bc),s);
         out=mix(out,silk,fade(a.under.y-3.,a.under.y+1.6,y)*fade(a.insideCurl.y+1.,a.insideCurl.y-4.,y));
      }
      if(D(back)>-2.27&&ia>=0&&y<a.insideCurl.y&&y>a.under.y+1.){
          out=mix(out,RGB(0xc3a3d8),fade(-2.27,-1.2,D(back))*.57);
      }
      if(D(back)>-2.02){
          double strength=.98*ink(-D(back),1.68);
          out=mix(out,RGB(0x392141),strength);
      }
      if(y>a.insideCurl.y-3 && D(fold)>-2.3){
          double deep=fade(a.lowerCurl.x-26.,a.lowerCurl.x-9.,x);
          double opacity=ink(-D(fold),mix(1.73,1.04,deep));
          out=mix(out,mix(RGB(0x37203e),RGB(0x815b93),deep),opacity*(1-.48*deep));
      }
   }
   if(x>a.drape.x+1&&y>a.drape.y&&y<a.insideCurl.y+1.7&&D(edge)>-5.01){
      double d=-D(edge),s=D(drop),m=fade(a.drape.x+2.3,a.drape.x+14.,x)*fade(a.insideCurl.y+1.,a.insideCurl.y-7.,y);
      double lower=fade(a.elbow.y-3.1,a.elbow.y+6.6,y);
      double a1=fade(a.elbow.x-13.6,a.elbow.x+3.4,x);
      if(s>0&&D(hand)<-2.1){
         RGB c=mix(RGB(0xfffdff),RGB(0xdbc0e9),.43+.4*lower+.03*a1);
         c=mix(c,RGB(0xb78ecc),.28*fade(4.4,.51,d));
         out=mix(out,c,m*fade(5.,1.24,d));
      }
      double tint=fade(a.drape.x+5,a.drape.x+19,x);
      out=mix(out,mix(RGB(0x401e46),RGB(0x613970),tint),m*ink(d,1.43));
   }
   return out;
 }
 RGB draw(RGB rgb,RGB under,Pt q,Pt uv,double ia)const{
    const int i=int(q.x),j=int(q.y);double x=q.x,y=q.y;
    auto D=[&](const Dist& d){return d.at(i,j);};
    auto fade=[](double a,double b,double v){return ::edge(a,b,v);};
    double distArm=D(arm),distHand=D(hand),distRoll=D(roll),dr=D(drop);
    double r=-D(rim),xf=x-a.elbow.x,yf=y-a.elbow.y;
    // The projected cuff has its own continuous wrap coordinates. There
    // are no inherited hand or ink samples on the silk underneath it.
    if(x>461&&y>443&&y<621&&ia>-3.24){
       auto oldHand=ellipse(uv,{525.9,540},28.,33.45);
       auto oldSleeve=ellipse(uv,{509.,507.4},25.0,28.);
       double zone=max(fade(.232,.40,oldHand),fade(.245,.39,oldSleeve));
       double t=a.t;
       double v0=y-rimPath.Y(x);
       double ua=(x-a.crest.x)*.91+.20*v0;
       double gy=clamp(v0,0.,120.);
       double light=bell((ua+6)/20.)*bell((gy-28.)/31.);
       double w=.185+.40*exp(-gy/23.5)+.095*bell((ua-32.)/14.)+.22*bell((ua-12.-.38*gy)/13.2);
       w+=.137*bell((x-a.waist.x+4.)/7.9)*bell((y-a.waist.y)/27.);
       w-=.23*light+.158*fade(27.,72.,gy);
       w+=.112*bell((x-a.lowerCurl.x-2.+.29*(a.lowerCurl.y-y))/5.);
       auto fabric=mix(RGB(0xfffdff),RGB(0x9b69b8),sat(w));
       double cast=fade(-9.,-1.,distHand)*fade(a.wr.y-3.,a.wl.y+15.,y);
       fabric=mix(fabric,RGB(0x835b97),cast*.27);
       fabric=mix(fabric,RGB(0x774788),fade(-6.,-1.,distArm)*.21);
       if(dr>-.3){
         double v=zone*fade(.05,2.1,dr);
         v=max(v,zone*fade(-.28,1.1,dr)*fade(3.,.0,r));
         // Suppress projected colour along the cuff opening only below
         // its single visible lip, not on the front face.
         v*=fade(.76,2.65,-D(edge))*fade(.75,2.6,-D(side));
         rgb=mix(rgb,fabric,v);
       }
       // Keep one thin, even line around the S, including its return
       // behind the palm. Paint a new stroke at the tracked location.
       double farFold=fade(478.,490.,x)*fade(528.-t*1,534.-t*1,y)*fade(580.,566.,y);
       if(farFold>0 && D(edge)>-4.1){
           double dd=D(edge);
           auto shaded=mix(RGB(0xe4d2f3),RGB(0xb794cb),fade(-4.,-.01,dd));
           RGB base=dr>=0?mix(fabric,RGB(0xf8f2fd),.41):shaded;
           base=mix(base,RGB(0x593465),fade(1.51,.13,-dd)*.96);
           rgb=mix(rgb,base,farFold*fade(-4.1,-1.48,dd));
       }
       // The cloth has one soft descending pleat beyond the little finger.
       // Remove the bend of the old stationary fold from this material.
       if(v0>23&&dr>0&&distHand<-1.15&&D(side)<-3.){
          double dx=uv.x-546.9-.52*(uv.y-560.);
          double wgt=fade(12.,3.,abs(dx))*fade(551.,559.,uv.y)*fade(580.,566.,uv.y);
          double form=fade(-2.,5.,dx);
          RGB sheen=mix(RGB(0xfaf3fc),RGB(0xd0aedf),.16+.50*form);
          sheen=mix(sheen,RGB(0xaa83c0),.32*bell((dx-1.)/2.1)*fade(573.,554.,uv.y));
          sheen=mix(sheen,RGB(0x9163a4),fade(-8.,-.8,distHand)*.29);
          rgb=mix(rgb,sheen,wgt);
       }
       if(distArm>-4.15||D(band)>-3.){
          // Wrap the undersleeve in the same moving coordinates as the hand.
          // Its contour terminates exactly on the front rim, never above it.
          double coverage=fade(-.65,.65,distArm)*fade(-.36,.74,v0);
          Pt direction=unit((a.wl+a.wr-a.sleeveL-a.sleeveR)*.5);
          Pt across=perp(direction);
          Pt ref=(a.wl+a.wr)*.5;
          Pt rel=q-ref;
          double offset=rel.dot(across),length=-rel.dot(direction);
          double at=length+.025*(offset*offset);
          double light=.005+.256*bell((offset-11.71)/4.56)+.183*bell((offset+12.6)/5.76);
          light+=.519*fade(4.,35.,at)+.39*fade(14.,0.,v0)+.103*fade(14.,1.4,-D(band))*fade(.1,10.,at);
          light+=.166*bell((at-9.2)/.94)+.187*bell((at-19.37)/1.12)+.135*bell((at-2.27)/.78);
          light-=.092*bell((at-5.7)/1.87);
          auto fabric2=mix(RGB(0xfffdff),RGB(0x9262ad),sat(light));
          auto v=skin.uv(q);
          auto tint=sampleInk(original,v);
          double clean=fade(169.,220.,tint.g)*fade(10.,-3.,tint.r-tint.b)*fade(1.11,4.76,distArm);
          fabric2=mix(fabric2,tint,clean*.39*fade(27.,17.,a.f));
          rgb=mix(rgb,fabric2,coverage);
          double line=fade(.76,-.81,-D(band)-.74)*fade(-.51,1.43,v0);
          rgb=mix(rgb,RGB(0x582e69),.76*line);
       }
    }
    // One thin rim is visible from the inner drape to the rear lip.
    if(D(rim)>-1.6 && y>444 && x>a.drape.x+1. && x<a.lip.x-1.){
       double f=fade(a.drape.x+1.,a.drape.x+4.,x)*fade(a.lip.x-1.,a.lip.x-6.,x);
       double w=fade(1.05,.04,-D(rim))*f*.40;
       if(rgb.g>83)rgb=mix(rgb,RGB(0x623874),w);
    }
    // Single moving boundary against static rear curls, including the
    // point where the serrated armband feeds into the bell sleeve.
    if(x>482&&y>430&&D(crown)>-4.38){
       double w=fade(486.,506.,x)*fade(a.lip.x+2.,a.lip.x-5.,x);
       double distance=-D(crown);
       if(ia<0)rgb=mix(rgb,under,w*fade(.41,1.56,distance));
       double strength=.92-.16*bell((x-a.root.x-10.)/13);
       double wide=1.38+.35*fade(a.root.x+8.,a.lip.x-5.,x);
       rgb=mix(rgb,RGB(0x3c214f),w*fade(wide*.5+.58,wide*.5-.58,distance)*strength);
    }
    return rgb;
 }
};
}
