#pragma once
// Regression checks on the final embedded moc, not a second anatomical rig.
namespace RegistrationTests {
constexpr int cels[]={RigStand,RigRead,RigSleep,RigHappy,RigBookClosed,RigHeadUp,RigChime};
struct Location {float cx,scale,bottom;};
static constexpr Location position[]={{410,1,792},{320,1.22f,587},{626,.587f,1222},
  {349,1.216f,596},{320,1.22f,587},{314,1.22f,576},{654,.623f,1223}};
inline float distance(XY a,XY b){return hypotf(a.x-b.x,a.y-b.y);}
struct Surface {
 Player& p;Channels keys;PoseGrid grid;
 int pose;
 Surface(Player& p,const Params& c):p(p),keys(channels(c)),pose(c.pose){
   p.parent(grid,pose,keys.data());
 }
 XY at(int m,float u,float v)const{
   int count=p.I(artMeshes_vertexCounts,m);
   auto uv=(const XY*)(p.field<float>(uvs_uvs)+p.I(artMeshes_uvSourcesBeginIndices,m));
   int nx=lround((uv[count-1].x-uv[0].x)/(uv[1].x-uv[0].x));
   int ny=count/(nx+1)-1;
   float x=u/(2048*(uv[1].x-uv[0].x)),y=v/(2048*(uv[nx+1].y-uv[0].y));
   require(x>=0&&y>=0&&x<nx&&y<ny,"landmark on original UV surface");
   int col=int(x),row=int(y);
   int a=row*(nx+1)+col,b=a+nx+1;x-=col;y-=row;
   int t[3]={a,a+1,b};if(x+y>1){t[0]=b+1;t[1]=b;t[2]=a+1;x=1-x;y=1-y;}
   Player::Weight w[128];int n=p.compose(p.I(artMeshes_keyformBindingSourcesIndices,m),
       p.I(artMeshes_keyformSourcesBeginIndices,m),keys.data(),w);
   XY world{};
   for(int i=0;i<3;i++){
     XY loc{};
     for(int k=0;k<n;k++){
       auto pts=(const XY*)(p.field<float>(keyformPositions_xys)+p.I(artMeshKeyforms_keyformPositionSourcesBeginIndices,w[k].idx));
       loc.x+=w[k].weight*pts[t[i]].x;loc.y+=w[k].weight*pts[t[i]].y;
     }
     auto vtx=grid.point(loc.x,loc.y);
     float f=i==0?1-x-y:i==1?x:y;
     world.x+=f*410*(1+vtx.x);world.y+=f*410*(1-vtx.y);
   }
   return world;
 }
 XY face(float x,float y)const{
   auto b=position[pose];
   return at(cels[pose],b.cx+(x+gaze[pose][0]-410)/b.scale,b.bottom+(y+gaze[pose][1]-792)/b.scale);
 }
};
static void audit(Player& p){
 int count=0;double worst=0,height=0,aim=0,pin=0;
 for(int m=0;m<RigMeshCount;m++){
   require(p.I(artMeshes_parentDeformerIndices,m)==modelPose[m],"every mesh belongs to its whole drawing");
   require(p.I(artMeshes_textureNos,m)==(m>=RigLiningL?2:int(modelPose[m]>=4)),"original atlas index");
 }
 for(int id=1;id<=8;id++){
   Review r;r.start(id,0,{},false,true);
   for(int i=0;i<int(ceil(Review::span(id)*120));i++){
     auto k=r.render(i/120.,{});
     auto audit=[&](const Params& a){
       Surface s(p,a);
       auto l=s.face(-45,0),r=s.face(45,0),t=s.face(0,-29),b=s.face(0,29);
       double e=abs(distance(l,r)-90.);
       worst=max(worst,e);
       height=max(height,abs(distance(t,b)-58.));
       Mark mark=Dance::posed(a);
       if(a.joints.active())aim=max(aim,double(distance(s.face(0,0),{mark.x,mark.y})));
       if(a.pose==6)pin=max(pin,double(distance(s.at(RigChime,307,337),s.at(RigBell,107,11))));
       ++count;
     };
     audit(k);if(k.mix<1)audit(k.from);
   }
 }
 double sleep=0;
 Surface rest(p,Params(2));
 for(int i=1;i<=60;i++){
   Surface q(p,Params(2,i/60.f));
   for(auto a:vector<XY>{{496,643},{443,666},{426,687},{595,758},{567,797},{610,815}}){
     auto r=rest.at(RigSleep,a.x,a.y),v=q.at(RigSleep,a.x,a.y);
     v.y+=5.4f*i/60;
     sleep=max(sleep,double(distance(r,v)));
   }
 }
 printf("MOC3: %d landmark checks; max variation eye span %.4f, vertical span %.4f, target error %.4f, bell pin %.4f, sleep contact %.4f (820 units).\n",
    count,worst,height,aim,pin,sleep);
 require(worst<.15&&height<.15,"rigid face during playback");
 require(aim<2.0,"gaze agreement during handoff");
 require(pin<1.6,"bell fixed under the fist");
 require(sleep<.18,"cheek, fingers and tail breathing together");
 // No sampled skin or fabric comes from a replacement hand or arm layer.
 require(p.load(820),"native artwork density");
 long total=0,mismatch=0,ink=0;
 auto sampleArt=[&](const wchar_t* name,int atlas,int sx,int sy,initializer_list<RECT> areas){
   Gdiplus::Bitmap b(name);require(b.GetLastStatus()==Gdiplus::Ok,"native source");
   Gdiplus::BitmapData data;
   Gdiplus::Rect rc(0,0,b.GetWidth(),b.GetHeight());
   require(b.LockBits(&rc,Gdiplus::ImageLockModeRead,PixelFormat32bppPARGB,&data)==Gdiplus::Ok,"check native colours");
   long before=total,change=mismatch;
   for(auto r:areas)for(int y=r.top;y<r.bottom;y++)for(int x=r.left;x<r.right;x++){
     auto color=((Pixel*)((BYTE*)data.Scan0+y*data.Stride))[x];
     if((color>>24)<246)continue;
     auto pixel=p.maps[atlas][(y+sy)*2048+x+sx];
     if(pixel!=color){
       if(atlas==0&&((x>=281&&x<=330)||(x>=503&&x<=551))&&y>=516&&y<=564)
         ink++;
       else mismatch++;
     }
     total++;
   }
   printf("  sheet %d [%d,%d] checked %ld, differences %ld\n",atlas,sx,sy,total-before,mismatch-change);
   b.UnlockBits(&data);
 };
 sampleArt(L"assets/Standing-soft.png",0,0,0,{{271,377,399,570},{441,377,556,570}});
 sampleArt(L"assets/pat.png",0,834,0,{{311,246,411,348}});
 sampleArt(L"assets/read.png",0,1280,890,{{234,311,407,414}});
 sampleArt(L"assets/Sleep-01.png",2,0,794,{{381,616,663,840},{659,650,784,839}});
 sampleArt(L"assets/Ring.png",3,0,0,{{286,271,441,334},{362,337,545,452},{496,438,688,576},{889,646,990,694}});
 printf("Source check: %ld solid samples, %ld visible hand outline pixels, %ld unexpected colour changes.\n",total,ink,mismatch);
 require(total>170000&&ink>20&&ink<1600&&mismatch==0,"approved hands and integrated shoulder artwork");
}
}
