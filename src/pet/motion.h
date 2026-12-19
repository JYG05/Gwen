#pragma once
#include "dance.h"
#include "stellar.h"
#include <deque>
#include <random>
#include <limits>
enum Scene{Stand,Reading,Sleeping,Happy,Flying,Landing,Closing,Looking,Raising,Ringing,Returning};

// The automatic cadence and the currently visible leaf use independent
// deadlines. Sampling the clock never changes it, even after skipped frames.
struct PageClock{
 static constexpr double first=1.7,interval=6.5,length=1.16;
 static constexpr double never=numeric_limits<double>::infinity();
 double began=-never,queued=never,automaticAt=never;
 void open(double t){began=-never;queued=never;automaticAt=t+first;}
 double latest(double t)const{
   if(t>=automaticAt)return automaticAt+interval*floor((t-automaticAt)/interval);
   return t>=queued?queued:began;
 }
 bool turning(double t)const{
   double d=t-latest(t);
   return d>=0 && d<length;
 }
 void turn(double t){
   // Finish a sheet already in the air. Coalesce clicks during that sheet
   // into one pending turn. The next auto deadline is always the last click.
   double start=latest(t);
   if(t>=start && t-start<length){
     began=start;queued=start+length;
   }else{
     began=t;queued=never;
   }
   automaticAt=t+interval;
 }
};
enum class Cue{None,Done,Cancelled,Sample};
struct Motion{
 static constexpr double enter=.79,leave=.78,patLength=3.,choiceLength=5.;
 static constexpr double idleToRead=15.,turnLength=PageClock::length;
 static constexpr double chimeTime=4.,closeTime=.68,lookTime=.72,riseTime=1.05,downTime=1.01;
 PageClock book;
 Stellar stellar;
 double lastTouch=0,patUntil=0,patStart=0,patClock=0,fallEnd=0,startScene=0,nextBlink=2.2;
 double choiceUntil=0,blendFor=0;
 bool dragging=false,taskActive=false;
 static constexpr int defaultSleepDelay=15;
 int restAfter=defaultSleepDelay;
 Scene scene=Stand,choice=Stand;
 Params previous,interruptPose;
 bool useInterrupted=false;
 void preserve(double now){
   if((scene==Happy&&now<patUntil)||stellar.active()){
     interruptPose=Dance::visible(frame(now));useInterrupted=true;
   }
   stellar=Stellar{};
 }
 mt19937 rng{random_device{}()};
 static double smooth(double t){return Dance::smooth(t);}
 double travel(double t)const{return clamp(min((t-patStart)/enter,(patUntil-t)/leave),0.,1.);}
 bool selected(double t)const{return t<choiceUntil;}
 Scene automatic(double t)const{
   if(taskActive)return t>=lastTouch+idleToRead?Reading:Stand;
   return restAfter>0&&t>=lastTouch+restAfter?Sleeping:Stand;
 }
 // Only terminal task signals create cues. A change to the idle timer, PID
 // or preview pose cannot synthesize a completion. Don't interrupt an active
 // cue even if the remaining task count changes under it.
 deque<Cue> pending;
 Cue cue=Cue::None;
 double cueAt=0,closeAt=0,lookAt=0,liftAt=0,ringAt=0,returnAt=0,endAt=0;
 double fallFrom=1;
 bool waitLeaf=false,returnFixed=false;
 Scene back=Stand;
 Params origin;
 bool locked()const{return cue!=Cue::None;}
 bool chiming(double t)const{return locked()&&cue!=Cue::Cancelled&&t>=ringAt&&t<returnAt;}
 bool quick(double t)const{return locked()||stellar.quick(t)||t<startScene+blendFor||scene==Happy||scene==Flying||
     scene==Landing||(scene==Reading&&book.turning(t))||(t>nextBlink-.14&&t<nextBlink+.24);}
 static float inhale(double t,bool sleeping=false){return float(.5-.5*cos(t*(sleeping?1.18:1.75)));}
 Params body(Scene s,double t,bool turn=true)const{
   Params c(s==Reading?1:s==Sleeping?2:s==Happy?3:0);
   c.breath=inhale(t,s==Sleeping);
   double hop=fmod(t+4,6.45);
   c.tuft=.14*sin(3.2*t)+.96*Dance::ramp(hop,0,.135)*exp(-2.8*hop)*sin(hop*18.0);
   c.tail=.75*sin(t*1.65)+.19*sin(t*3.3-.6);
   double dt=t-nextBlink;
   if(dt>=0&&dt<.2)c.blink=min(smooth(dt/.073),smooth((.2-dt)/.094));
   if(s==Flying||s==Landing){
     double amount=s==Flying?smooth((t-startScene)/.15):falling(t);
     c.wing=amount*(.18+.82*sin(16.6*t));c.tuft+=amount*.30*sin(16.6*t-1);
     c.tail=c.tail*(1-.45*amount)-amount*.34;
   }
   if(s==Reading&&turn&&book.turning(t))c.page=smooth((t-book.latest(t))/turnLength);
   return c;
 }
 Controls activeFrame(double t)const{
   using namespace Dance;
   float b=inhale(t);
   if(cue!=Cue::Sample){
     if(t<closeAt){
       if(waitLeaf)return only(body(Reading,t));
       return settle(origin,body(Reading,t,false),clamp((t-cueAt)/.64,0.,1.));
     }
     if(t<lookAt)return shut((t-closeAt)/closeTime,b);
     if(t<liftAt)return look(min(1.,(t-lookAt)/(lookTime-.11)),b);
   }
   Params up{5,b},bell{6,b};
   if(cue==Cue::Cancelled)return rise(up,body(Stand,t),min(1.,(t-liftAt)/downTime));
   if(t<ringAt){
     Params start=cue==Cue::Sample?origin:up;
     if(cue==Cue::Sample)start.breath+=(inhale(t,origin.pose==2)-start.breath)*ramp(t,liftAt,liftAt+.36);
     return rise(start,bell,(t-liftAt)/(ringAt-liftAt));
   }
   if(t<returnAt)return only(chime(t-ringAt,b));
   double r=t-returnAt;
   if(back==Reading){
     if(r<downTime)return lowerBell(bell,up,r/downTime);
     r-=downTime;
     if(r<.52)return look(1-r/.52,b);
     r-=.52;
     return shut(max(0.,1-r/.54),b);
   }
   return lowerBell(bell,body(back,t,false),min(1.,r/downTime));
 }
 void startCue(Cue kind,double t){
   origin=Dance::visible(frame(t));
   stellar=Stellar{};
   cue=kind;cueAt=t;returnFixed=false;
   bool seated=scene==Reading&&t>=startScene+blendFor;
   waitLeaf=seated&&book.turning(t);
   // Finish just the page already in the air; discard future automatic and
   // coalesced turns once closure has started.
   closeAt=waitLeaf?book.latest(t)+turnLength:seated?t:t+.75;
   // If the event arrives as the covers are opening, reverse the hinge
   // from its current angle. Never flash the fully open drawing for a frame.
   if(!seated&&scene==Reading&&blendFor>1&&previous.pose==0){
     double u=(t-startScene)/blendFor;
     if(u>=.675)closeAt=t-closeTime*clamp(1-(u-.675)/.29,0.,1.);
   }
   lookAt=closeAt+closeTime;
   liftAt=kind==Cue::Sample?t:lookAt+lookTime;
   ringAt=liftAt+(kind==Cue::Sample?.92:riseTime);
   returnAt=kind==Cue::Cancelled?liftAt:ringAt+chimeTime;
   back=kind==Cue::Sample?automatic(returnAt):taskActive?Reading:Stand;
   if(kind==Cue::Cancelled)back=Stand;
   endAt=returnAt+downTime+(back==Reading?1.06:0.);
   blendFor=0;
 }
 void finish(double t,bool success,bool remaining){
   taskActive=remaining;
   if(success)pending.push_back(Cue::Done);
   else if(!remaining&&pending.empty()&&!((cue==Cue::Done||cue==Cue::Cancelled)&&!returnFixed))
     pending.push_back(Cue::Cancelled);
   // A final cancellation during a celebration only changes its return
   // destination. The book has already been closed once for those jobs.
   if(!remaining)lastTouch=t;
 }
 void wake(double now){preserve(now);lastTouch=now;choiceUntil=patUntil=fallEnd=0;}
 void startPat(double now,double duration){
   if(scene==Happy&&now<patUntil){
     if(patUntil-now<leave){
       previous=body(automatic(patUntil),now,false);
       patStart=now-enter*travel(now);
     }
   }else{
     previous=Dance::visible(frame(now));patStart=patClock=now;
   }
   stellar=Stellar{};patUntil=now+duration;
 }
 bool pet(double now){
   if(locked()||dragging||now<fallEnd)return false;
   // A pat on the reader is temporary. Only a body click leaves the book
   // and starts a fresh interval in which the user can summon the dial.
   const bool resume=taskActive&&(scene==Reading||(scene==Happy&&automatic(patUntil)==Reading));
   startPat(now,patLength);lastTouch=resume?now-idleToRead:now;choiceUntil=0;
   return true;
 }
 bool choose(Scene requested,double now){
   if(locked()||dragging||now<fallEnd)return false;
   switch(requested){
    case Happy:startPat(now,choiceLength);break;
    case Stand:case Reading:case Sleeping:
      if(requested==Stand&&stellar.active())stellar.recall(now);
      else preserve(now);
      patUntil=0;break;
    case Ringing:
     startCue(Cue::Sample,now);patUntil=0;choice=Ringing;
     choiceUntil=returnAt;return true;
    default:return false;
   }
   choice=requested;choiceUntil=now+choiceLength;
   return true;
 }
 bool page(double now){
   if(locked()||scene!=Reading)return false;
   book.turn(now);return true;
 }
 bool touchBody(double t,int side){
   if(scene!=Stand||locked()||dragging||t<fallEnd)return false;
   choiceUntil=patUntil=0;lastTouch=t;
   stellar.toggle(t,side);return true;
 }
 void drag(double now){if(!locked()){wake(now);dragging=true;}}
 void drop(double now){if(dragging){fallFrom=smooth((now-startScene)/.15);dragging=false;wake(now);fallEnd=now+1.15;}}
 double falling(double t)const{return fallFrom*smooth((fallEnd-t)/1.15);}
 void arrive(Scene next,double now){
   if(scene==next)return;
   bool fromPat=scene==Happy&&now>=patUntil&&next==automatic(patUntil)&&patUntil>0;
   if(next!=Happy)previous=useInterrupted?interruptPose:Dance::visible(frame(now));
   useInterrupted=false;
   scene=next;startScene=now;
   blendFor=next==Happy||fromPat?0.:next==Landing?.33:next==Flying?.38:
      next==Sleeping||previous.pose==2?(previous.pose==1||previous.pose==4||previous.pose==5||next==Reading?1.46:1.17):
      next==Reading&&previous.pose==0?1.48:previous.pose==3?.78:previous.pose==1||next==Reading?.75:.32;
   if(next==Reading)book.open(now);
 }
 // Set up a demo without changing the user clock, current selection or
 // real task IDs. This is also the starting point for deterministic replays.
 void resetAt(Scene first,double t,Params from,bool fade){
   stellar=Stellar{};
   cue=Cue::None;pending.clear();patUntil=choiceUntil=fallEnd=0;useInterrupted=false;
   taskActive=first==Reading;dragging=false;scene=first;startScene=t;
   lastTouch=t-(first==Reading?idleToRead+.01:first==Sleeping?restAfter+.01:0.);
   previous=from;
   blendFor=!fade?0:first==Reading&&from.pose==0?1.38:
     first==Sleeping||from.pose==2?(from.pose==1||from.pose==4||from.pose==5||first==Reading?1.46:1.17):.83;
   book.open(t);nextBlink=t+2.2;
 }
 Scene update(double now,bool task,bool holding=false,bool allowCue=true){
   taskActive=task;
   if(now>nextBlink+.2)nextBlink=now+uniform_real_distribution<double>(2.4,6.1)(rng);
   if(stellar.active()){
     double returned=stellar.tick(now,holding,allowCue&&!pending.empty());
     if(returned<0)return scene=Stand;
     lastTouch=max(lastTouch,returned);
   }
   if(allowCue&&!locked()&&!pending.empty()&&!holding&&!dragging&&now>=fallEnd&&now>=patUntil&&!selected(now)){
     auto kind=pending.front();pending.pop_front();startCue(kind,now);
   }
   if(locked()){
     // Evaluate remaining tasks at the end of the last stroke, not on the
     // first one. A task may have started or been cancelled meanwhile.
     if(!returnFixed&&now>=returnAt){
       returnFixed=true;
       back=cue==Cue::Sample?automatic(returnAt):cue==Cue::Cancelled?Stand:task?Reading:Stand;
       endAt=returnAt+downTime+(back==Reading?1.06:0.);
     }
     if(now<endAt){
       if(now<closeAt&&cue!=Cue::Sample)return scene=Reading;
       if(now<lookAt&&cue!=Cue::Sample)return scene=Closing;
       if(now<liftAt)return scene=Looking;
       if(now>=returnAt)return scene=Returning;
       if(now<ringAt)return scene=Raising;
       return scene=Ringing;
     }
     if(cue!=Cue::Sample)lastTouch=endAt-(task?idleToRead:0.);
     scene=back;startScene=endAt;blendFor=0;cue=Cue::None;
     if(scene==Reading)book.open(endAt);
   }
   Scene next=automatic(now);
   if(dragging)next=Flying;
   else if(now<fallEnd)next=Landing;
   else if(selected(now))next=choice;
   else if(now<patUntil)next=Happy;
   else if(holding&&scene==Stand)next=Stand;
   arrive(next,now);
   return scene;
 }
 Controls frame(double t)const{
   if(locked())return activeFrame(t);
   Params c=body(scene,t);
   if(scene==Stand)stellar.apply(c,t);
   if(scene==Happy){
     double p=travel(t),v=max(0.,t-patClock),arch=smooth((p-.49)/.51);
     c.sway=arch*(.90*sin(5.55*v-1.10)+.08*sin(11.10*v-.9));
     c.wing=arch*(.16+.62*sin(8.10*v-2.0)+.16*sin(16.2*v-3.1));
     c.tail=arch*(.83*sin(5.55*v-2.5)+.13*sin(11.10*v-4.1));
     c.breath=clamp(c.breath+.21*arch*sin(11.1*v+.4),0.,1.);
     Params from=t>patUntil-leave?body(automatic(patUntil),t,false):previous;
     return Dance::pat(from,c,p);
   }
   if(blendFor>0&&t<startScene+blendFor){
     double u=clamp((t-startScene)/blendFor,0.,1.);
     if(scene==Reading&&previous.pose==0&&blendFor>1)
       return Dance::openBook(previous,c,u);
     auto p=Dance::settle(previous,c,u);
     // A transition may start in the requested scene. Keep the existing
     // oscillation moving while correcting only the phase difference.
     if(previous.pose==c.pose){
       auto initial=body(scene,startScene,false);
       float phase=float(1-smooth(u));
       p.tail=clamp(c.tail+phase*(previous.tail-initial.tail),-1.f,1.f);
       p.tuft=clamp(c.tuft+phase*(previous.tuft-initial.tuft),-1.f,1.f);
       p.breath=clamp(c.breath+phase*(previous.breath-initial.breath),0.f,1.f);
     }
     return p;
   }
   return Dance::only(c);
 }
};
