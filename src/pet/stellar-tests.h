// Win32 tests run inside the invisible --self-test layered window.
// 5000 + line is reserved for the gesture and instrument assertions.
#undef CHECK
#define CHECK(expr) do{if(!(expr))return 5000+__LINE__;}while(0)
{
 RECT leftOfPrimary={-2560,-130,0,1310};
 CHECK(Stellar::handAt(-1396,232,leftOfPrimary)==1);
 CHECK(Stellar::handAt(-1395,232,leftOfPrimary)==-1);
 CHECK(Stellar::handAt(-2500,128,leftOfPrimary)==1);
 CHECK(Stellar::handAt(2321,232,RECT{1920,0,3840,1080})==1);
 CHECK(action(Delay15)&&!busy()&&at(now()+.5,Stand));
 auto tapOrb=[&](){
    auto a=player.orb;
    LPARAM xy=MAKELPARAM((int)a.x,(int)a.y);
    SendMessage(win,WM_LBUTTONDOWN,MK_LBUTTON,xy);
    bool ok=pressed&&downHit==Hit::Instrument;
    SendMessage(win,WM_LBUTTONUP,0,xy);
    return ok&&!pressed;
 };
 // The centre comes from the same vertices as rendering, including
 // monitor choice, DPI/scale, rotation, vertical bob and breathing.
 for(int n:{96,130,180,232,320,460,540}){
   CHECK(resize(n));auto area=screen({0,0});
   for(int hand:{1,-1}){
     x=hand>0?area.left:area.right-size;fit();
     CHECK(at(now()+.1,Stand));
     int expected=Stellar::handAt(x,size,area);
     CHECK(!motion.stellar.active()&&player.orbRadius==0);
     click(416,434);
     CHECK(motion.stellar.hand==expected&&!motion.stellar.closing);
     CHECK(at(now()+Stellar::lift+.02,Stand)&&shown.hand==expected);
     CHECK(hit(pt(415,283))==Hit::Head&&hit(pt(412,482))==Hit::Body);
     CHECK((player.orb.x-n*.5f)*expected>n*.27&&player.orbRadius>n*.07);
     CHECK(hit(pt(expected>0?657:163,325))==Hit::None);
     CHECK(hit(pt(expected>0?618:214,366))==Hit::Body);
     CHECK(closeEnough(shown.orbit,0)&&!motion.selected(now()));
     double beginTurns=now();
     CHECK(tapOrb()&&at(beginTurns+.5*Stellar::step,Stand)&&closeEnough(shown.orbit,1./6));
     CHECK(tapOrb()&&tapOrb()&&closeEnough(motion.stellar.deadline,now()+15.));
     CHECK(at(beginTurns+Stellar::step,Stand)&&closeEnough(shown.orbit,1./3));
     CHECK(at(beginTurns+2*Stellar::step,Stand)&&closeEnough(shown.orbit,2./3));
     CHECK(at(beginTurns+3*Stellar::step+.0001,Stand)&&closeEnough(shown.orbit,0));
     click(413,483);CHECK(motion.stellar.closing);
     CHECK(at(now()+Stellar::fold+.001,Stand)&&!motion.stellar.active()&&player.orbRadius==0);
   }
 }
 CHECK(resize(232)&&action(StandStill));
 click(421,445);CHECK(motion.stellar.active()&&!motion.selected(now()));
 CHECK(at(now()+14.8,Stand)&&tapOrb());double lastSpin=now();
 CHECK(at(lastSpin+14.999,Stand)&&!motion.stellar.closing&&closeEnough(shown.orbit,1./3));
 CHECK(at(lastSpin+15.,Stand)&&motion.stellar.closing);
 CHECK(at(lastSpin+15.+Stellar::fold,Stand)&&!motion.stellar.active());
 CHECK(at(now()+14.999,Stand)&&at(now()+.002,Sleeping));
 CHECK(at(now()+1.3,Sleeping));
 click(277,531);CHECK(!motion.stellar.active()&&at(now()+1.3,Stand));
 click(418,464);CHECK(at(now()+.45,Stand));
 double progress=shown.summon;
 click(418,464);CHECK(motion.stellar.closing&&closeEnough(shown.summon,progress));
 CHECK(at(now()+.12,Stand)&&shown.summon<progress);progress=shown.summon;
 click(418,464);CHECK(!motion.stellar.closing&&closeEnough(shown.summon,progress));
 CHECK(at(now()+1.,Stand));click(415,295);
 CHECK(motion.scene==Happy&&!motion.stellar.active()&&at(now()+3.01,Stand));
 click(418,445);CHECK(at(now()+1.,Stand)&&motion.stellar.active());
 begin(pt(418,426));move(pt(413,387));
 CHECK(motion.dragging&&motion.scene==Flying&&!motion.stellar.active());
 end(true);CHECK(motion.scene==Landing&&at(now()+1.3,Stand));
 CHECK(action(DelayOff));click(416,450);
 CHECK(at(now()+20.,Stand)&&!motion.stellar.active()&&at(now()+40.,Stand));
 // A new task can't take the palm away, a completion waits for the
 // withdrawal then runs exactly once. A task left active can resume reading.
 click(416,433);CHECK(at(now()+1.,Stand)&&action(StartId,501));
 CHECK(at(now()+5.,Stand)&&motion.stellar.active());
 CHECK(action(StartId,502)&&action(DoneId,501)&&motion.stellar.closing);
 CHECK(at(now()+Stellar::fold+.01,Reading)&&motion.cue==Cue::Done);
 CHECK(at(motion.ringAt+.03,Ringing)&&at(motion.endAt+.01,Reading));
 CHECK(motion.pending.empty()&&busy()&&action(CancelId,502));
 CHECK(at(motion.endAt+.01,Stand)&&!busy());
}
