#pragma once
// Tracks for a normal model3.json reader. The desktop additionally honours
// frame-accurate interrupts, a slight line emphasis and a spatially feathered
// ink handoff. Export the midpoint of that feather as per-pose visibilities.
static Channels sample(const Controls& k){
 auto b=channels(k);
 if(k.mix>=1)return b;
 auto a=channels(k.from);
 float m=clamp(.5f+1.52f*(k.mix-.5f),0.f,1.f);
 Channels out{};
 for(int i=0;i<7;i++)out[i]=a[i]*(1-m)+b[i]*m;
 for(int i=BaseParams;i<RigParamCount;i++)out[i]=a[i]+b[i];
 // Channels used by just one of the source cels should keep moving as
 // their opacity changes. Do not square the opacity by also fading the key.
 constexpr int drives[]={
   0x7f,1,1+8+64,1+8+64,1,2,8+64,2,16+32,64,64,64,64,64,1,1,1,1,1,1};
 static_assert(size(drives)==BaseParams-7);
 for(int i=7;i<BaseParams;i++){
   bool src=drives[i-7]&(1<<k.from.pose),dst=drives[i-7]&(1<<k.pose);
   out[i]=(src&&dst)?a[i]+m*(b[i]-a[i]):src?a[i]:dst?b[i]:0;
 }
 return out;
}
static void sampleTracks(){
  FILE *f=fopen("check/motions.tsv","w");require(!!f,"motion samples");
  int count=0;
  auto add=[&](const char* name,double duration,auto fn){
    int frames=int(ceil(60*duration-1.e-7));
    for(int j=0;j<=frames;++j){
      double t=min(duration,j/60.);
      Controls c=fn(t,t/duration);
      auto v=sample(c);
      fprintf(f,"%s\t%.8f",name,t);
      for(float x:v)fprintf(f,"\t%.7g",clamp(x,-1.f,1.f));
      fputc('\n',f);
    }
    ++count;
  };
  auto terminal=[&](bool done,bool remaining){
    Motion m;m.resetAt(Reading,0,Params(1),false);
    m.finish(0,done,remaining);m.update(0,remaining);
    auto segment=[&](const char* name,double start,double stop){
      add(name,stop-start,[&](double t,double){return m.activeFrame(start+t);});
    };
    if(remaining){
      segment("CloseBook",0,m.lookAt);
      segment("LowerBook",m.lookAt,m.liftAt);
      segment("LookUp",m.lookAt-.17,m.liftAt);
      segment("FoldBook",0,m.liftAt);
      segment("RaiseBell",m.liftAt,m.ringAt);
      segment("Ring",m.ringAt,m.returnAt);
      segment("LowerBell",m.returnAt,m.returnAt+m.downTime);
      segment("ResumeReading",m.returnAt+m.downTime,m.endAt);
    }else segment(done?"LowerToStand":"StandAfterCancel",m.returnAt,m.endAt);
    segment(!done?"CancelLast":remaining?"CompleteContinue":"CompleteLast",0,m.endAt);
  };
  terminal(true,true);terminal(true,false);terminal(false,false);
  auto loop=[&](const char* name,Scene s,double duration){
    add(name,duration,[=](double t,double u){
      double phase=6.283185307179586*u;
      Params a(s==Sleeping?2:s==Reading?1:0);
      a.breath=.5-.5*cos(phase*(s==Stand||s==Reading?2:1));
      if(s==Flying||s==Stand){
        a.tail=.78*sin(phase*(s==Stand?2:1));
        a.tuft=.14f*sin(2*phase)+.087f*sin(5*phase);
        if(s==Flying){
          a.wing=.18+.82*sin(4*phase);
          a.tuft+=.22*sin(4*phase-1);a.tail=a.tail*.55-.34;
        }else{
          double hop=max(0.,t-2.45);
          a.tuft+=.96*Dance::ramp(hop,0,.135)*exp(-2.8*hop)*sin(hop*18.0)*(1-Dance::ramp(hop,1.9,2.1));
          for(double at:{2.2,5.75})
            a.blink+=Dance::ramp(t,at,at+.073)*(1-Dance::ramp(t,at+.106,at+.2));
        }
      }
      if(s==Reading&&t>PageClock::first)a.page=Dance::smooth((t-PageClock::first)/PageClock::length);
      return Controls(a);
    });
  };
  loop("Idle",Stand,7.2);loop("Sleep",Sleeping,5.3);
  loop("Read",Reading,PageClock::interval);loop("Flight",Flying,1.5);
  add("SitToRead",1.48,[](double t,double u){return Dance::openBook(Params(0),Params(1,Motion::inhale(t)),u);});
  add("HugTail",1.17,[](double t,double u){return Dance::settle(Params(0),Params(2,Motion::inhale(t,true)),u);});
  for(int j=0;j<3;j++){
    Motion m;m.rng.seed(911+j);m.resetAt(j==0?Stand:j==1?Reading:Sleeping,0,Params(j),false);
    m.pet(0);m.update(0,j==1);
    add(j==0?"Pat":j==1?"PatReading":"PatSleeping",Motion::patLength,
      [&](double t,double){m.update(t,j==1);return m.frame(t);});
  }
  for(int side:{1,-1}){
    Motion m;m.rng.seed(913);m.resetAt(Stand,0,{},false);
    m.touchBody(0,side);
    auto part=[&](const char* l,const char* r,double start,double duration,bool wrap=false){
      add(side>0?l:r,duration,[&](double t,double u){
        m.update(t+start,false);
        auto c=m.frame(t+start);
        // 360 and 0 share one drawing. Export the positive endpoint so a
        // standard motion reader never reverses the final 1/60 s of spin.
        if(wrap&&u>=1)c.orbit=1;
        return c;
      });
    };
    part("SummonLeft","SummonRight",0,Stellar::lift);
    double when=Stellar::lift;
    part("HoverLeft","HoverRight",when,3.0);when+=3.;
    const char* left[]={"SolLeft","LunaLeft","AstraLeft"};
    const char* right[]={"SolRight","LunaRight","AstraRight"};
    for(int i=0;i<3;i++){
      m.stellar.spin(when);
      part(left[i],right[i],when,Stellar::step,i==2);when+=Stellar::step;
    }
    m.touchBody(when,side);
    part("RecallLeft","RecallRight",when,Stellar::fold);
  }
  require(fclose(f)==0&&count==34,"all motion tracks");
}
