#pragma once
#include "rig.h"
namespace Dance {
inline double smooth(double u){u=clamp(u,0.,1.);return u*u*(3-2*u);}
inline double ramp(double t,double a,double b){return smooth((t-a)/(b-a));}
inline Controls only(Params p){return Controls(p);}
inline Params visible(const Controls &c){
 if(c.mix<=0)return c.from;
 if(c.mix>=1)return c;
 bool swap=c.mix<.5f;
 Params result=swap?c.from:static_cast<const Params&>(c);
 auto second=make_shared<Params>(swap?static_cast<const Params&>(c):c.from);
 second->residue.reset();
 result.residue=second;result.reverse=swap;
 result.residualWeight=swap?c.mix:1-c.mix;
 return result;
}
inline Mark mark(const Params& p){
 // Midpoint and inclination of the two illustrated eyes. All lengths are
 // measured on the 820-unit canvas after fixed uniform placement.
 auto xy=gaze[p.pose];Mark a{xy[0],xy[1],xy[2]};
 a.y-=(p.pose==2?5.4f:6.4f)*p.breath;
 if(p.pose==4)a.y-=7.32f*p.lower;
 if(p.pose==5)a.y+=12.2f*max(0.f,p.lower);
 if(p.pose==6){a.x+=7.24f*p.sway;a.y+=11*p.reach+4.21f*p.sway;a.roll+=.015f*p.sway;}
 if(p.pose==3){a.x+=20.2f*p.sway;a.y+=4.2f*abs(p.sway);a.roll+=.07f*p.sway;}
 return a;
}
inline void aim(Params& p,const Mark& target){p.joints={mark(p),target};}
inline Mark posed(const Params &p){return p.joints.active()?p.joints.b:mark(p);}
inline Params tween(Params a,Params b,double u){
 auto v=[u](float x,float y){return float(x+(y-x)*u);};
 auto p=a;
 p.breath=v(a.breath,b.breath);p.tuft=v(a.tuft,b.tuft);p.wing=v(a.wing,b.wing);
 p.tail=v(a.tail,b.tail);p.blink=v(a.blink,b.blink);p.page=v(a.page,b.page);
 p.sway=v(a.sway,b.sway);p.cover=v(a.cover,b.cover);p.lower=v(a.lower,b.lower);
 p.wrist=v(a.wrist,b.wrist);p.bell=v(a.bell,b.bell);p.clapper=v(a.clapper,b.clapper);
 p.foot=v(a.foot,b.foot);p.reach=v(a.reach,b.reach);
 // On take-off collapse the light against the same palm, then lower the
 // sleeve. Interpolating the handedness would slide it across the face.
 if(a.hand||b.hand){
   bool out=bool(a.hand);
   auto& source=out?a:b;
   double phase=out?1-u:u;
   p.hand=source.hand;
   p.summon=source.summon*ramp(phase,0,.72);
   p.orbSize=source.orbSize*ramp(phase,.56,1);
   p.glint=source.glint*ramp(phase,.52,.9);
   p.orbit=source.orbit;p.floatY=source.floatY;
 }
 if(a.joints.active()||b.joints.active())aim(p,between(posed(a),posed(b),u));
 return p;
}
// A short opacity handoff, centred inside a longer shift of balance. The
// artist's hands and sleeves stay in the same authored mesh at all times.
inline Controls join(Params p,Params q,double t,double start=.356,double end=.644,double dip=0){
 if(t<=0)return only(p);
 if(t>=1)return only(q);
 double w=smooth(t);
 p.residualWeight*=1-ramp(t,0,.24);
 q.residualWeight*=ramp(t,.76,1);
 if(p.pose==q.pose)return only(tween(p,q,w));
 auto m=between(posed(p),posed(q),w);
 float arc=sin(3.141592654*t);m.y+=float(dip)*arc*arc;
 aim(p,m);aim(q,m);
 double f=ramp(t,start,end);
 if(f<=0)return only(p);
 if(f>=1)return only(q);
 Controls c(q);c.from=p;c.mix=float(f);
 return c;
}
inline Controls shut(double u,float breath){
 Params read{1,breath},held{4,breath};
 read.cover=ramp(u,0,.86);
 return join(read,held,u,.522,.866,3.8);
}
inline Controls look(double u,float breath){
 Params held{4,breath},lap{5,breath};
 held.lower=ramp(u,0,.62);
 lap.lower=1-ramp(u,.39,1);
 return join(held,lap,u,.35,.664);
}
inline bool seat(int pose){return pose==1||pose==2||pose==4||pose==5;}
inline Controls rise(Params a,Params b,double u){
 if(u<=0)return only(a);
 if(u>=1)return only(b);
 if(a.pose==5)a.lower=-ramp(u,.06,.55);
 if(b.pose==6){
   b.reach=1-ramp(u,.409,.98);
   b.wing=-.23*sin(3.14159*ramp(u,.24,.89));
   b.bell=.33*sin(6.28318*ramp(u,.36,1));
   b.clapper=-.38*sin(6.28318*ramp(u,.47,1));
   b.foot=-.42*sin(3.14159*ramp(u,.27,.87));
 }
 if(b.pose==0){
   b.wing=-.093*sin(3.14159*u);
   b.blink=max<double>(b.blink,ramp(u,.19,.38)*(1-ramp(u,.54,.79)));
 }
 auto k=join(a,b,(u-.05)/.95,.342,.648);
 float prep=6.f*ramp(u,0,.16)*(1-ramp(u,.16,.46));
 if(prep>0){
   auto sit=[prep](Params& v){if(!v.joints.active())aim(v,mark(v));v.joints.b.y+=prep;};
   sit(k);if(k.mix<1)sit(k.from);
 }
 return k;
}
inline Controls lowerBell(Params bell,Params target,double u){
 if(u<=0)return only(bell);
 if(u>=1)return only(target);
 bell.reach=ramp(u,.0,.58);
 bell.bell=-.28*sin(6.28318*ramp(u,.065,.69));
 bell.clapper=.37*sin(6.28318*ramp(u,.095,.73));
 bell.foot=-.24*sin(3.14159*ramp(u,.05,.69));
 bell.wing=-.24*sin(3.14159*ramp(u,.0,.65));
 if(target.pose==5)target.lower=-1+ramp(u,.5,1);
 if(target.pose==0)target.wing+=.08*sin(3.14159*ramp(u,.55,1));
 return join(bell,target,u,.335,.638,5);
}
// Four seconds, three groups of strokes. The hand leads the bowl; the
// shorter pendulum strikes on the return swing. Continuous phase across
// the rests prevents the wings, tail and airborne shoe freezing together.
inline Params chime(double u,float breath){
 Params p{6,breath};
 constexpr double tau=6.283185307179586;
 double w=ramp(u,0,.29)*(1-ramp(u,3.54,4));
 auto beat=[](double t,double center,double spread){
   double d=(t-center)/spread;return exp(-d*d);
 };
 double energy=.54+.41*beat(u,.51,.37)+.46*beat(u,1.94,.39)+.44*beat(u,3.22,.325);
 double r=tau*(1.97*u+.049*sin(4.54*u-.46))-.35;
 double balance=tau*.868*u-.83;
 p.wrist=w*(.27+energy*(.636*sin(r)+.088*sin(2*r-.82)));
 p.bell=w*energy*(-.91*sin(r-.82)+.08*sin(2*r+.12));
 p.clapper=w*energy*(.96*sin(r-1.56)+.037*sin(2*r-1.31));
 p.sway=w*(.67*sin(balance)+.123*sin(r-.96));
 p.wing=w*(.083+.677*sin(tau*1.41*u-.96)+.149*sin(2*balance-.4));
 p.foot=w*(.75*sin(tau*1.135*u-1.3)+.163*sin(r-2.5));
 p.tail=w*(.71*sin(balance-1.34)+.18*sin(r-2.3));
 return p;
}
inline Controls pat(Params prev,Params happy,double t){
 if(t<=0)return only(prev);
 if(t>=1)return only(happy);
 if(prev.pose==0&&!prev.joints.active()){
   if(prev.hand){
     prev.orbSize*=1-ramp(t,0,.29);
     prev.glint*=1-ramp(t,.09,.32);
     prev.summon*=1-ramp(t,.12,.58);
   }
   prev.blink=max<double>(prev.blink,ramp(t,.035,.373));
   prev.wing+=.067*ramp(t,0,.52);
 }
 // Touching the head while the page is in flight lets it lie back down.
 if(prev.pose==1&&prev.page>0)prev.page+=float(1-prev.page)*ramp(t,0,.45);
 return join(prev,happy,t,.335,.638,prev.pose==2?1:6);
}
inline Controls openBook(Params standing,Params read,double u){
 if(u<=0)return only(standing);
 if(u>=1)return only(read);
 float b=standing.breath+float(smooth(u))*(read.breath-standing.breath);
 standing.breath=b;
 if(u<.407)return rise(Params{5,b},standing,1-u/.407);
 if(u<.675)return look(1-(u-.407)/.268,b);
 if(u<.965){
   auto f=shut(1-(u-.675)/.29,b);
   if(f.pose==1&&f.cover<.02)f.page=read.page;
   return f;
 }
 return only(read);
}
inline Controls settle(Params old,Params dst,double t){
 if(old.pose==6&&dst.pose!=6&&!old.joints.active())return lowerBell(old,dst,t);
 if(old.pose==0&&dst.pose==2){
   old.blink=max<double>(old.blink,ramp(t,.125,.413));old.wing-=.072*sin(3.14159*t);
 }
 if(old.pose==2&&dst.pose==0)dst.blink=max<double>(dst.blink,1-ramp(t,.6,.87));
 if(old.pose==6&&dst.pose==6)return join(old,dst,t);
 return join(old,dst,t,.38,.62,seat(old.pose)!=seat(dst.pose)?6:0);
}
} // namespace Dance
