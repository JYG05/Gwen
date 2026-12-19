#pragma once
#include "motion.h"
#include "../sky-data.h"

// UI thread only. Keep the existing Motion state machine in charge of all
// priorities (drag, pat, explicit choices, the current page and bell).
struct CodexMotion{
 Sky::Activity seen;
 int active=0;
 unsigned revision=0;
 double lastGood=0;
 void apply(const Sky::View& view,double now,Motion& motion,bool localBusy){
   const auto& feed=view.activity;
   if(!feed.session)return;
   if(seen.session!=feed.session){
     if(active&&!localBusy)motion.lastTouch=now;
     active=0;seen={feed.session,0,0};revision=0;
   }
   if(view.listState!=Sky::Fetch::ready||revision==view.serial){
     // A locked database, quota refresh or missing snapshot isn't a task
     // result. Keep short outages invisible, then quietly release reading.
     if(active&&now-lastGood>=20.){
       active=0;if(!localBusy)motion.lastTouch=now;
     }
     return;
   }
   revision=view.serial;lastGood=now;
   const bool hadWork=active!=0;
   active=int(view.jobs[0].size());
   const bool remaining=active||localBusy;
   if(feed.finished>seen.finished){
     // A counter survives intervening UI publications. Keep a second
     // completion during a celebration queued behind the first one.
     for(auto n=seen.finished;n<feed.finished;++n)motion.finish(now,true,remaining);
   }else if(hadWork&&!remaining){
     if(feed.stopped>seen.stopped&&(motion.scene==Reading||motion.locked()))
       motion.finish(now,false,false);
     else motion.lastTouch=now;
   }
   seen=feed;
 }
};
