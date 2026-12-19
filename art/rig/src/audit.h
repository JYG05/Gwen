#pragma once
#include "review.h"
// These tests exercise the supplied model and the real desktop state machine.
// They do not sample a pre-rendered video.
static void checkSchedules(){
  {
    Motion m;Tasks tasks;
    require(m.update(14.999,false)==Stand&&m.update(15,false)==Sleeping,"15s after startup");
    require(tasks.start(1,m,16)&&tasks.start(2,m,16),"two active tasks");
    require(m.update(16,true)==Stand&&m.update(19,true)==Reading,"new task wakes sleeping pet");
    require(tasks.finish(1,false,m,33)&&m.update(49,true)==Reading,"one live task prevents sleep");
    require(tasks.finish(2,false,m,50),"cancel final task");m.update(50,false);
    double idle=m.endAt;
    require(m.update(idle,false)==Stand&&m.update(idle+14.999,false)==Stand,"finish returning to stand");
    require(m.update(idle+15,false)==Sleeping,"fresh 15s after cancellation");
    m.drag(idle+16);
    require(m.update(idle+40,false)==Flying,"held for longer than the delay");
    m.drop(idle+41);
    double release=m.lastTouch;
    require(m.update(release,false)==Landing&&m.update(release+14.999,false)==Stand,"idle after release");
    require(tasks.start(3,m,release+15)&&m.update(release+15,true)==Stand,"task wins at sleep boundary");
    require(m.update(release+30,true)==Reading,"ongoing task cannot auto-sleep");
    puts("Sleep tests passed: 15s idle, task priority, wake, drag, cancellation and partial completion.");
  }
  for(int id=1;id<=8;++id){
    Review r;r.start(id,0,{},false,false);
    int bells=0;bool closed=false,looking=false,turn=false,pet=false,started=false;
    Scene expected[]={Reading,Stand,Stand,Reading,Sleeping,Stand,Stand,Reading};
    for(int f=0;f<lround(Review::span(id)*120);++f){
      double t=(f+.5)/120.;auto c=r.render(t,{});
      const Motion& m=r.stage;require(r.index==id,"whole scenario");
      if(id==5)require(m.scene==(t<15?Stand:Sleeping),"demo 5 uses actual 15s idle");
      if(m.scene==Closing)closed=true;
      if(m.scene==Looking){require(closed,"look after closing");looking=true;}
      if(m.scene==Ringing){
        require(looking&&c.pose==6&&c.mix==1&&m.chiming(t),"bell follows lifted gaze");
        ++bells;
      }
      turn|=c.pose==1&&c.page>0;
      if(m.scene==Happy)pet=true;
      if(id==4&&m.scene==Reading&&!started){
        require(t>=Review::signal(4)+3&&t<Review::signal(4)+3.01,"three idle seconds");
        started=true;
      }
    }
    require(bells==(id<=2?480:0),"four net seconds of bell only on success");
    require(looking==(id<=3)&&closed==(id<=3)&&pet==(id>=6),"event order");
    if(id==4||id==1)require(turn,"live page schedule");
    require(r.stage.scene==expected[id-1],"final scene");
  }
  Motion m;m.resetAt(Reading,0,{},false);Tasks jobs;
  jobs.live={14,18,23};
  require(!jobs.finish(7,true,m,1)&&jobs.finish(14,false,m,1),"only registered tasks end");
  require(m.update(1,true)==Reading&&!m.locked(),"partial cancel keeps reading");
  require(jobs.finish(18,true,m,1.3)&&!jobs.finish(18,true,m,1.3),"deduplicate");
  require(m.update(1.3,true)==Closing,"first task accepted");
  double r=m.ringAt;
  m.update(r+.2,true);require(jobs.finish(23,true,m,r+.2),"accept second signal");
  require(m.update(r+2,false)==Ringing&&m.pending.size()==1,"queue one more, do not restart");
  require(m.update(r+4,false)==Returning&&m.back==Stand,"refresh remaining count");
  double end=m.endAt;
  require(m.update(end,false)==Stand&&m.update(end+.01,false)==Reading,"next signal starts after landing");
  require(m.cue==Cue::Done&&m.pending.empty(),"queued event not lost");
  require(jobs.start(87,m,m.ringAt+1),"new job during celebration");
  require(m.update(m.returnAt,true)==Returning&&m.back==Reading,"new task changes post-ring target");
  require(m.update(m.endAt,true)==Reading&&m.frame(m.endAt).pose==1,"read after new job");
  Motion cancel;cancel.resetAt(Reading,0,{},false);
  cancel.finish(.5,true,true);cancel.update(.5,true);
  cancel.finish(cancel.ringAt+1,false,false);
  require(cancel.update(cancel.ringAt+1.3,false)==Ringing&&cancel.pending.empty(),"coalesce shared closure");
  require(cancel.update(cancel.returnAt,false)==Returning&&cancel.back==Stand,"late cancellation destination");
  require(cancel.update(cancel.endAt+.01,false)==Stand&&!cancel.locked(),"no phantom second book");
  puts("8 event timelines at 120 Hz, task IDs, late changes and duplicates passed.");
}
static void checkChime(Player &p){
  constexpr int s=320;require(p.load(s),"bell scale");
  vector<Pixel> a(s*s),b(s*s);
  const char* names[]={"wrist","bell","clapper","wings","airborne shoe","tail","balance","book closing","lap"};
  for(int i=0;i<9;++i){
    Controls x(i==7?1:i==8?5:6),y=x;
    if(i==0){x.wrist=-1;y.wrist=1;}if(i==1){x.bell=-1;y.bell=1;}
    if(i==2){x.clapper=-1;y.clapper=1;}if(i==3){x.wing=-1;y.wing=1;}
    if(i==4){x.foot=-1;y.foot=1;}if(i==5){x.tail=-1;y.tail=1;}
    if(i==6){x.sway=-1;y.sway=1;}if(i==7)y.cover=1;
    if(i==8)y.lower=1;
    p.draw(a.data(),s,x);p.draw(b.data(),s,y);
    int different=0,ground=0;
    for(int j=0;j<s*s;j++)if(a[j]!=b[j]){++different;if(j/s>302)++ground;}
    printf("Control %s: %d pixels, %d in foot contact band.\n",names[i],different,ground);
    require(different>(i==2?10:i==1||i==4?150:350),"separate movement channel");
    if(i<6)require(!ground,"planted shoe locked during secondary motion");
  }
  for(int size:{96,130,180,232,320,460,540}){
    require(p.load(size),"chime scale");
    vector<Pixel> pix(size*size);
    for(int n=0;n<65;++n){
      auto c=Dance::only(Dance::chime(n/16.,Motion::inhale(n/16.)));
      p.draw(pix.data(),size,c);
      for(int j=0;j<size;j++)
        require((pix[j]|pix[j+size*(size-1)]|pix[j*size]|pix[j*size+size-1])>>24<80,"uncropped chime");
    }
  }
}
static void checkPlayback(Player& p){
  constexpr int s=320;require(p.load(s),"playback scale");
  vector<Pixel> a(s*s),b(s*s);
  auto log=fopen("check/frame-audit.csv","w");
  require(!!log,"frame audit");
  fputs("scenario,frame,scene,pose,blend,area,alpha_change,colour_change,centre_shift,render_ms\n",log);
  int total=0;double overall=0;
  for(int id=1;id<=8;id++){
    Review r;r.start(id,0,{},false,true);
    double maxAlpha=0,maxDelta=0,maxDist=0,tx=0,ty=0;
    int still=0,most=0,where=0;
    int n=lround((Review::span(id)+1)*60);
    vector<double> costs;
    for(int j=0;j<n;++j){
      double t=j/60.;
      Controls c=r.render(t,Controls(0,Motion::inhale(t)));
      auto start=chrono::steady_clock::now();
      p.draw(b.data(),s,c);
      double ms=chrono::duration<double,milli>(chrono::steady_clock::now()-start).count();
      costs.push_back(ms);
      if(j%53==0){
        vector<Pixel> full(s*s);p.useActive=false;
        p.draw(full.data(),s,c);p.useActive=true;
        require(full==b,"transparent-triangle culling is pixel exact");
      }
      long long sum=0,sx=0,sy=0,ad=0,cd=0;
      for(int k=0;k<s*s;k++){
        Pixel old=a[k],now=b[k];
        int alpha=now>>24;
        if(alpha>80)require(k>=s&&k<s*(s-1)&&k%s&&k%s<s-1,"continuous unclipped scene");
        sum+=alpha;sx+=(k%s)*alpha;sy+=(k/s)*alpha;
        if(old!=now){
          ad+=abs(int(old>>24)-alpha);
          for(int shift:{0,8,16})cd+=abs(int((old>>shift)&255)-int((now>>shift)&255));
        }
      }
      require(sum>255*27500,"never blank");
      double mx=double(sx)/sum,my=double(sy)/sum;
      double dist=j?hypot(mx-tx,my-ty):0;
      double alpha=j?double(ad)/sum:0,delta=j?double(cd)/(3*sum):0;
      fprintf(log,"%d,%d,%d,%d,%.4f,%.0f,%.5f,%.5f,%.3f,%.4f\n",id,j,(int)r.stage.scene,int(c.pose),c.mix,sum/255.,alpha,delta,dist,ms);
      tx=mx;ty=my;
      maxAlpha=max(maxAlpha,alpha);maxDist=max(maxDist,dist);
      if(delta>maxDelta){maxDelta=delta;where=j;}
      if(c.pose==6&&r.stage.scene==Ringing){
        still=(a==b)?still+1:0;most=max(most,still);
      }
      a.swap(b);
    }
    sort(costs.begin(),costs.end());
    printf("Scenario %d: %d frames. peak silhouette %.3f, colour %.3f at %.3fs, centre %.2fpx, draw median %.2f p95 %.2f ms.\n",
       id,n,maxAlpha,maxDelta,where/60.,maxDist,costs[n/2],costs[n*95/100]);
    require(maxAlpha<.16&&maxDelta<.21&&maxDist<9.0,"no single-frame cuts");
    require(most<2,"bell never holds a static frame");
    total+=n;overall=max(overall,maxDist);
  }
  fclose(log);
  printf("Continuity checked: %d frames at 60 fps, largest centre displacement %.2fpx.\n",total,overall);
}
#include "tracks.h"
