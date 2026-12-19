#include "finish.h"
using namespace Lift;
static double section(const Stroke& s,const Bones& b,double r){
  double begin=0,end=1;
  for(int j=0;j<28;j++){
     double pos=.5*(begin+end);
     if((s.parts.front().at(pos)-b.W).dot(b.F)<r)begin=pos;
     else end=pos;
  }
  return (s.parts.front().at(.5*(begin+end))-b.W).dot(b.A);
}
struct Rail{const char* title;int mode;vector<Cubic> parts;};
static vector<Rail> rails(const Rise& a){
 return {
  {"rear fold",0,{a.back.parts[0]}},{"under rim",0,{a.back.parts[2]}},
  {"outer rear",0,a.side.parts},{"small roll",0,a.rolled.parts},
  {"covered lining",1,a.hiddenA.parts},{"covered roll",1,a.hiddenB.parts},
  {"upper ridge",2,a.crown.parts},{"inner seam",2,a.throat.parts},
  {"mouth",2,a.upperRim.parts},{"back lip",0,a.belowArm.parts},
  {"front fold",2,a.edge.parts},{"lower return",2,a.fold.parts},
  {"turned lining",2,a.lining.parts},{"hem",2,a.rollHem.parts},
  {"curl lining",3,a.curlTip.parts},
  {"arm underside",4,a.braceA.parts},{"arm upper",4,a.braceB.parts},
  {"deltoid upper",5,a.upper.parts},{"underarm",5,a.armpit.parts},{"band",5,a.cap.parts},
  {"scallops",5,a.armhole.parts},{"band inner",5,a.arcs.parts},{"band outer",5,a.crestBand.parts}
 };
}
static bool crossed(const Path& p){
 const auto& v=p.pts;size_t n=v.size();
 for(size_t i=1;i<n;i++)for(size_t j=i+2;j<n;j++){
    auto a=v[i-1],b=v[i],c=v[j-1],d=v[j];
    if(max(a.x,b.x)<min(c.x,d.x)||max(c.x,d.x)<min(a.x,b.x)||max(a.y,b.y)<min(c.y,d.y)||max(c.y,d.y)<min(a.y,b.y))continue;
    auto u=cross(b-a,c-a)*cross(b-a,d-a),w=cross(d-c,b-c)*cross(d-c,a-c);
    if(u< -1e-12&&w< -1e-12)return true;
 }
 return false;
}
int main(){
 Session session;
 Cel stand(L"source/standing.png");Cel anchor(L"front/L/30.png");Cel prev=anchor;
 FILE* cf=fopen("inspect/reach/curves.csv","wb"),*ff=fopen("inspect/reach/fingers.csv","wb"),
     *qa=fopen("inspect/reach/check.csv","wb"),*wf=fopen("check/reach/weak.log","wb");
 check(cf&&ff&&qa&&wf,"tracking logs");
 fputs("frame,stroke,depth,segment,x0,y0,x1,y1,x2,y2,x3,y3\n",cf);
 fputs("frame,finger,visibility,base_x,base_y,joint_x,joint_y,pad_x,pad_y,radius,bone_length,travel,radial_depth,ink_clearance\n",ff);
 fputs("frame,wrist_x,wrist_y,wrist_step,skin_area,skin_centre_x,skin_centre_y,original_x,original_y,centre_offset,ink_samples,weak_samples,curve_step,curve_acceleration,tip_step,changed_outside,alpha_changes,previous_delta,return_sep,outer_x,waist_x,hidden,fore_min,fore_max,inside_length\n",qa);
 FILE* m=fopen("inspect/reach/joints.csv","wb"),*joints=fopen("inspect/reach/kinematics.csv","wb");
 check(m&&joints,"tracking joints");
 fprintf(m,"frame,shoulder_x,shoulder_y,elbow_x,elbow_y,wrist_x,wrist_y,band_x,band_y,exit_x,exit_y,upper_length_xy,fore_length_xy,upper_deg_from_down,fore_deg_from_down,elbow_angle_deg\n");
 fprintf(joints,"frame,elbow_step,wrist_step,upper_delta,fore_delta,aperture_to_elbow,fore_axis_max_dev,exposed_arm_min_G,skin_at_fingers,mesh_faults,thumb_local_gap,palm_roll,hand_mask_changes\n");
 int bad=0,weakTotal=0,hits=0,total=0;
 double worst=0,vel=0,acc=0,motion=0,minArea=1e9,maxArea=0,maxDelta=0,minTip=50,minChord=1000;
 vector<Pt> last,steps;double separation=100;
 for(int f=30;f<=74;++f){
   Exposure a(f);Drawing b=f==30?Drawing(29):Drawing(Exposure(f-1));wchar_t file[64];swprintf(file,64,L"check/reach/L%02d.png",f);
   auto orig=Pose(false,f);
   check((a.wrist-orig.wrist).len()<=1.e-6&&(a.shoulder-orig.shoulder).len()<=1.e-6,"joint coordinates");
   Cel c=f==30?anchor:Cel(file);
   // Compare the painted hand to the current approved full-size cel.
   swprintf(file,64,L"approved/%02d.png",f);
   Cel ref(file);check(c.w==820&&c.h==820,"dimension");
   auto outline=silkShape(a),fore=armShape(a),hand=Path(a.knuckle.path()).join(a.wristline.path());
   auto lip=a.rim.path();auto outer=Path(a.side.path()).join(a.rolled.path()).join(a.rollHem.path(),true);
   for(auto item:{pair<const char*,Path>{"silk",outline},{"fore",fore},{"hand",hand},{"opening",lip},{"outside",outer},{"mouth",belowRim(a)},{"facade",upperFlap(a)},{"band",bandShape(a)}}){
     if(crossed(item.second)){printf("L%02d intersects %s\n",f,item.first);++hits;}
   }
   Yoke joint(a);Bones previous(b);
   auto flap=upperFlap(a);
   double dist=1e6;
   for(auto q:flap.pts)dist=min(dist,(joint.E-q).len());
   int fault=!inside(flap,joint.E);
   auto shell=a.throat.path();shell.join(a.rim.path()).join(a.crown.path(),true).join(joint.outer.path(),true).join(joint.skinOut.path(),true);
   fault+=crossed(shell)||crossed(joint.skin);
   for(double s=0;s<joint.length;s+=.2){
      Pt p=joint.at(s); if(!inside(flap,p)&&!inside(joint.skin,p)&&!inside(joint.band,p))fault++;
   }
   for(double s=.1;s<(joint.W-joint.E).len()-.2;s+=.23){
      Pt p=joint.E+joint.F*s;if(!inside(flap,p)&&!inside(fore,p)&&!inside(hand,p))fault++;
   }
   double offset=0,skin=255;
   for(int j=2;j<=18;++j){
      double s=-j*min((joint.W-a.sleeveL).dot(joint.F),(joint.W-a.sleeveR).dot(joint.F))/20.;
      auto l=section(a.braceA,joint,s),h=section(a.braceB,joint,s);
      if(!(l>6.&&h< -6.))fault++;
      offset=max(offset,abs(.5*(l+h)));
   }
   for(int j=0;j<=18;j++)for(int i=-5;i<=2;i++){
      Pt p=joint.at(double(j),double(i));
      if(p.x<Finish::xLine(p.y)+2.5)continue;
      auto q=c.sample(p.x,p.y);skin=min(skin,q.g);
   }
   Pt band=joint.at(joint.center);
   check(abs(cross(joint.E-joint.O,band-joint.O))<1e-8&&abs(cross(joint.W-joint.E,joint.exit-joint.E))<1e-8,"axis kink");
   fprintf(m,"L%02d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n",f,joint.O.x,joint.O.y,joint.E.x,joint.E.y,joint.W.x,joint.W.y,band.x,band.y,joint.exit.x,joint.exit.y,(joint.E-joint.O).len(),(joint.W-joint.E).len(),joint.angle,joint.fore,180.-(joint.fore-joint.angle));
   bool rising=joint.angle>previous.angle&&joint.fore>previous.fore&&joint.E.x>previous.E.x&&joint.E.y<previous.E.y&&joint.W.y<previous.W.y;
   if(!rising||skin<171.||offset>3.||fault||dist<8){
     printf("L%d motion %d skin %.2f axis %.2f fault %d clearance %.2f\n",f,rising,skin,offset,fault,dist);
     bad++;
   }
   PixelField hf{hand,6},sf{fore,4},dress{outline,6};
   int outside=0,alpha=0;double change=0;
   int stray=0,handDiff=0;
   for(int y=0;y<820;y++)for(int x=0;x<820;x++){
     Pixel p=c.get(x,y),q=stand.get(x,y),r=prev.get(x,y);
     bool elsewhere=x<439||y<331||x>=670||y>=632;
     if(x>=432&&x<675&&y>=321&&y<637&&hf.at(x,y)>=1.84&&p!=ref.get(x,y))handDiff++;
     outside+=elsewhere&&p!=q;
     alpha+=A(q)!=A(p);
     if(A(p)!=A(q)&&(elsewhere||(((hf.at(x,y)<-1.6&&sf.at(x,y)<-1.8&&dress.at(x,y)<-2.0)&&(x>=576||x<460||y<420||y>606))||A(p)+1<A(q)))){
        ++stray;if(stray<3)fprintf(wf,"alpha L%02d (%d %d) %d reference %d\n",f,x,y,A(p),A(q));
     }
     if(p!=r)change+=abs(G(p)*(A(p)/255.)-G(r)*(A(r)/255.));
   }
   if(stray||outside){printf("L%02d changed alpha %d outside %d\n",f,stray,outside);bad++;}
   Pt centers[2]={};int sizes[2]={};
   for(int k=0;k<2;k++){
      for(int y=int(a.wrist.y)-33;y<int(a.wrist.y)+42;y++)for(int x=int(a.wrist.x)-21;x<int(a.wrist.x)+65;x++){
        Pixel p=(k?ref:c).get(x,y);
        if(R(p)-B(p)>14&&R(p)>116&&R(p)-G(p)>18&&A(p)>120){++sizes[k];centers[k]=centers[k]+Pt{x+.5,y+.5};}
      }
      check(sizes[k]>480,"palm pixels");centers[k]=centers[k]*(1./sizes[k]);
   }
   double off=(centers[0]-centers[1]).len();worst=max(worst,off);
   maxArea=max(maxArea,double(sizes[0]));minArea=min(minArea,double(sizes[0]));
   double maxTip=0,maxTravel=0,maxAccel=0;const char* names[]={"thumb","index","middle","ring","little"};
   double prevPad=-100.;
   for(int k=0;k<5;k++){
       auto& t=a.finger[k];auto p=t.pad;double travel=(p-b.finger[k].pad).len();maxTip=max(maxTip,travel);
       double len=(t.base-t.knuckle).len()+(t.knuckle-p).len();
       double dist=1.e6;
       for(auto pt:hand.pts)dist=min(dist,(p-pt).len());
       double pos=a.local(p).y;
       if(pos<prevPad){printf("Order L%d %d %.2f %.2f\n",f,k,pos,prevPad);bad++;}prevPad=pos;
       if(!inside(hand,p)||!inside(hand,t.knuckle)||!inside(hand,t.base)){
          printf("L%d pad %s outside %d,%d,%d\n",f,names[k],inside(hand,p),inside(hand,t.knuckle),inside(hand,t.base));bad++;
       }
       minTip=min(minTip,dist);
       fprintf(ff,"L%02d,%s,%s,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.2f,%.4f,%.4f,%.2f,%.3f\n",f,names[k],t.hidden?"occluded":"visible",t.base.x,t.base.y,t.knuckle.x,t.knuckle.y,t.pad.x,t.pad.y,t.radius,len,travel,t.depth,dist);
   }
   int pigment=0;
   for(auto fpt:a.finger){
       auto pad=c.sample(fpt.pad.x,fpt.pad.y);
       pigment+=int(pad.r>pad.b+9 && pad.r>pad.g+9);
   }
   double thumbGap=a.local(a.finger[1].pad).y-a.local(a.finger[0].pad).y;
   fprintf(joints,"L%02d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.3f,%d,%d,%.5f,%.4f,%d\n",f,(joint.E-previous.E).len(),(joint.W-previous.W).len(),joint.angle-previous.angle,joint.fore-previous.fore,dist,offset,skin,pigment,fault,thumbGap,a.orient*180/pi,handDiff);
   if(pigment!=5||thumbGap<=0||handDiff){printf("L%02d tips %d thumb %.2f hand changed %d\n",f,pigment,thumbGap,handDiff);++bad;}
   motion=max(motion,maxTip);
   vector<Pt> now,deltas;
   int count=0,weak=0,hidden=0;
   for(auto z:rails(a)){
      int part=0;for(auto u:z.parts){
        fprintf(cf,"L%02d,%s,%s,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n",f,z.title,z.mode==0?"back":z.mode==2?"front":z.mode==1?"hidden":z.mode==3?"uncurl":z.mode==4?"arm":"shoulder",part++,u.a.x,u.a.y,u.b.x,u.b.y,u.c.x,u.c.y,u.d.x,u.d.y);
        for(int i=0;i<=24;++i){
           auto q=u.at(i/24.);int n=int(now.size());now.push_back(q);
           Pt dv=f>30?q-last[n]:Pt{0,0};deltas.push_back(dv);maxTravel=max(maxTravel,dv.len());
           if(f>=32)maxAccel=max(maxAccel,(dv-steps[n]).len());
           if(i==0&&part>1)continue;
           if(z.mode==1||f==30||(z.mode==3&&a.curlScale<.73))continue;
           if(z.mode==5&&q.x<Finish::xLine(q.y)+.94)continue;
           if((z.mode<4&&inside(fore,q)&&z.title!=string("mouth"))||inside(hand,q)){++hidden;continue;}
           double lowest=255;Pt N=perp(unit(u.tan(i/24.)));
           for(int j=-7;j<=7;++j){auto w=q+N*(.25*j);lowest=min(lowest,c.sample(w.x,w.y).g);}
           count++;if(lowest>156.){
              weak++;fprintf(wf,"L%02d | %s %.1f %.1f G=%.0f\n",f,z.title,q.x,q.y,lowest);
           }
        }
      }
   }
   last=now;steps=deltas;weakTotal+=weak;total+=count;
   vel=max(vel,maxTravel);acc=max(acc,maxAccel);
   double gap=0,foremin=1e5,foremax=0.;
   for(int i=0;i<=48;i++){
      double t=i/48.;double w=(a.rolled.parts[0].at(t)-a.curlTip.parts[0].at(1.-t)).len();
      gap=max(gap,w);
      double d=(a.braceA.parts[0].at(t)-a.braceB.parts[0].at(t)).len();
      foremin=min(foremin,d);foremax=max(foremax,d);
   }
   minChord=min(minChord,foremin);
   if(gap>separation+.0001||a.toe.x>b.toe.x+.00001||a.waist.x>b.waist.x+.001){
     printf("L%d springback %.2f to %.2f, %.2f %.2f\n",f,separation,gap,a.toe.x,a.waist.x);bad++;
   }
   separation=gap;
   maxDelta=max(maxDelta,change/16000.);
   fprintf(qa,"L%02d,%.4f,%.4f,%.4f,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%.4f,%.4f,%.4f,%d,%d,%.4f,%.4f,%.4f,%.4f,%d,%.4f,%.4f,%.4f\n",f,a.wrist.x,a.wrist.y,(a.wrist-b.wrist).len(),sizes[0],centers[0].x,centers[0].y,centers[1].x,centers[1].y,off,count,weak,maxTravel,maxAccel,maxTip,outside,alpha,change/16000.,gap,a.toe.x,a.waist.x,hidden,foremin,foremax,(a.wrist-(a.sleeveL+a.sleeveR)*.5).len());
   if(f%5==1||f==74)printf("L%02d hand %d px, delta %.2f, ink %d/%d, accel %.3f, diff %.1f, roll %.3f\n",f,sizes[0],off,weak,count,maxAccel,change/16000.,gap);
   prev=move(c);
 }
 for(auto f:{cf,ff,qa,wf,m,joints})fclose(f);
 printf("Max hand offset %.3fpx, skin %.1f..%.1f, contour step %.3f, accel %.3f, fingertip %.3f, bad %d, crosses %d\n",worst,minArea,maxArea,vel,acc,motion,bad,hits);
 printf("Min projected arm %.3f, fingertip margin %.3f, ink %d/%d weak, maximum interframe %.4f\n",minChord,minTip,weakTotal,total,maxDelta);
 return (bad||hits||weakTotal||acc>.86||motion>8.)?1:0;
}
