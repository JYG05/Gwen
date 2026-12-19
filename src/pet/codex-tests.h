// Included from App::selftest. Only synthetic task counts reach the real
// animation, window renderer and mouse/command handlers in this test.
{
 CHECK(action(Delay15)&&!busy()&&!motion.locked());
 Sky::View view;view.activity.session=1;
 auto sample=[&](int running,unsigned completed,unsigned stopped,Sky::Fetch state=Sky::Fetch::ready){
   ++view.serial;view.jobs[0].resize(running);view.listState=state;
   view.activity.finished=completed;view.activity.stopped=stopped;
   codex.apply(view,now(),motion,count()>0);
   return frame(now());
 };
 // A pre-existing blue dot cannot launch a bell on startup.
 view.jobs[1].resize(2);
 CHECK(sample(0,0,0)&&at(now()+15.001,Sleeping)&&at(now()+1.3,Sleeping));
 CHECK(!motion.locked()&&motion.pending.empty()&&shown.pose==2);
 CHECK(sample(1,0,0)&&busy()&&count()==0&&motion.scene==Reading);
 CHECK(at(now()+1.55,Reading)&&shown.pose==1&&!motion.selected(now()));
 CHECK(status(now()).find(L"Codex")!=wstring::npos);
 CHECK(sample(2,0,0)&&at(now()+.5,Reading)&&shown.page>0);
 view.jobs[1].clear();
 CHECK(sample(1,1,0)&&motion.cue==Cue::Done&&motion.waitLeaf);
 CHECK(at(motion.closeAt,Closing)&&at(motion.lookAt,Looking)&&at(motion.liftAt,Raising));
 CHECK(at(motion.ringAt+.12,Ringing)&&shown.pose==6&&quiet());
 CHECK(sample(1,1,0)&&motion.pending.empty()&&closeEnough(motion.returnAt-motion.ringAt,4.));
 CHECK(at(motion.returnAt-.01,Ringing)&&at(motion.returnAt,Returning));
 CHECK(at(motion.endAt+.01,Reading)&&!motion.locked()&&busy());
 // A temporary query failure and rereading the same result are harmless.
 CHECK(sample(0,1,0,Sky::Fetch::unavailable)&&at(now()+1.1,Reading)&&busy());
 CHECK(sample(1,1,0)&&!motion.locked());
 CHECK(sample(0,2,0)&&motion.cue==Cue::Done&&!busy());
 CHECK(at(motion.ringAt+.07,Ringing)&&quiet()&&at(motion.endAt,Stand));
 CHECK(at(now()+14.999,Stand)&&at(now()+.002,Sleeping));
 // Measure the standing timeout from the last touch, not the latest poll.
 motion.wake(now());
 CHECK(sample(1,2,0)&&at(now()+14.999,Stand)&&at(now()+.003,Reading));
 CHECK(at(now()+1.51,Reading)&&action(StandStill)&&at(now()+4.99,Stand));
 CHECK(at(now()+.02,Reading)&&at(now()+1.51,Reading));
 CHECK(sample(1,2,1)&&!motion.locked()&&busy()); // someone else is still running
 CHECK(sample(0,2,2)&&motion.cue==Cue::Cancelled&&!busy());
 CHECK(at(motion.lookAt,Looking)&&!motion.chiming(now())&&at(motion.endAt,Stand));
 // A local cancellation or clear never consumes the live Codex job.
 CHECK(sample(1,2,2)&&at(now()+15.01,Reading));
 CHECK(action(StartId,91)&&action(CancelId,91)&&busy()&&!motion.locked());
 CHECK(action(Task)&&action(Clear)&&busy()&&count()==0&&!motion.locked());
 // Finishing twice in one conversation with another turn already underway.
 CHECK(sample(1,3,2)&&motion.cue==Cue::Done);
 CHECK(at(motion.ringAt+.4,Ringing)&&sample(0,4,2)&&motion.pending.size()==1);
 CHECK(sample(0,4,2)&&motion.pending.size()==1&&at(motion.endAt,Stand));
 CHECK(at(now()+.02,Reading)&&motion.cue==Cue::Done&&motion.pending.empty());
 CHECK(at(motion.ringAt+.4,Ringing)&&at(motion.endAt,Stand)&&!busy());
 // Losing an account or archiving a thread must never invent a completion.
 CHECK(sample(1,4,2)&&at(now()+15.01,Reading));
 ++view.activity.session;
 CHECK(sample(0,0,0)&&!busy()&&!motion.locked()&&motion.scene==Stand);
 CHECK(sample(1,0,0)&&at(now()+15.01,Reading));
 CHECK(sample(0,0,0)&&!busy()&&motion.pending.empty()&&motion.scene==Stand);
 CHECK(sample(1,0,0)&&at(now()+15.01,Reading));
 CHECK(sample(0,0,0,Sky::Fetch::unavailable)&&busy());
 CHECK(at(now()+20.01,Reading)&&sample(0,0,0,Sky::Fetch::unavailable));
 CHECK(!busy()&&!motion.locked()&&motion.scene==Stand&&motion.pending.empty());
}
