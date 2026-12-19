// Bake full character exposures into the same UV grid as the standing model.
// The two shoulder sockets have different offsets and the hair is asymmetric.
// Static wing/tail occlusion uses the tested standing atlas, never flipped.
#include <reach/finish.h>
#include <zlib.h>
#include <fstream>
#include <set>
using namespace Lift;
struct Home{
 wstring home;
 Home(){wchar_t text[1024];GetCurrentDirectoryW(1024,text);home=text;check(SetCurrentDirectoryW(L"lift"),"art directory");}
 ~Home(){SetCurrentDirectoryW(home.c_str());}
};
Cel key(int f){
 wchar_t file[240];swprintf(file,240,L"frames/%02d.png",f);return Cel(file);
}
void proof(Cel& board,const Cel& d,int k){
 for(int y=0;y<588;y++)for(int x=0;x<504;x++){
   auto p=d.get(155+x/2,340+y/2);auto& q=board.p[(y+588*(k/2))*board.w+504*(k%2)+x];
   q=mix(RGB(q),RGB(p),A(p)/255.).pix();
 }
}

static double plane(double u,double y){
 // The axes through the inner collar, wrist line and belt differ.
 return u+11.25*edge(541.,456.,u)*edge(488.,439.,y)-1.9*edge(502.,564.,u)*edge(543.,605.,y);
}
Cel restore(const Back& bg,const Cel& end){
 auto out=bg.whole;
 for(int j=389;j<648;j++){
  const double y=j+.5;
  // A single, continuous lock from the shoulder to the tail. End knots land
  // on the standing camera lines so uncovering it never changes the silhouette.
  double border=spline(y,{{395,376},{404,375},{411,369},{417,363},{427,353},{436,343},{447,323},{454,309},{466,297},{481,279},{491,266},{501,259},{516,257},{533,264},{546,268.2},{557,267.2},{570,262.3},{584,256.2},{594,252.9},{604,251.2},{615,247.8},{627,240.3},{642,229.9}});
  double group=spline(y,{{390,381},{410,384},{419,382.1},{424,381.4},{429,381.78},{436,383.9},{441,386.9},{447,387.8},{454,388.43},{461,386.75},{471,381.31},{481,378.21},{495,375.5},{511,373.66},{523,372.58},{534,370.77},{545,366.06},{557,360.32},{568,354.1},{578,347.55},{591,338.7},{606,328.46},{618,319.25},{628,310.36},{643,300.15}});
  double div=spline(y,{{414,361},{437,358.3},{451,356.3},{466,347.1},{484,319.1},{493,306.1},{510,296.5},{531,295},{554,301.7},{569,298.3},{581,283.1},{595,272.3},{605,268.8},{614,267.4},{624,265.98},{630,265.2},{640,259.2},{649,251}});
  double edgeLock=spline(y,{{445,345},{477,299},{507,265},{527,272.1},{543,279.45},{555,279.62},{564,276.6},{574,272.09},{589,261.91},{603,256.21},{609,254.86},{618,248.2},{629,238.2},{641,229.1}});
  for(int x=224;x<396;x++){
    double p=x+.5;
    Pixel normal=bg.whole.get(x,j);
    if(p<border-1.6||p>group+44.)continue;
    double v=group-p,d=p-div;
    double light=edge(415,509,y)*edge(659,576,y);
    RGB dark(0x70448b),pale(0xfffbff);
    auto lum=[&](double z){return bell(z);};
    double l=.32+.22*light+.21*lum((d+12.)/9.3)+.09*lum((d+4.)/4.15)+.09*lum((d+23.)/6.11);
    l-=.22*lum((d+2.)/5.45)+.17*lum((v-3.)/7.8);
    double L=.18+.24*light+.25*lum((d-28.)/12.3)+.12*lum((d-33.)/4.43)+.055*lum((d-12.)/6.71);
    L-=.28*lum((v-3.)/6.)+.08*lum((v-13.)/4.);
    L+=.21*edge(520.,600.,y)+.105*lum((d-22.-.09*(y-524.))/6.);
    l+=.10*edge(519.,594.,y);
    auto c=mix(dark,pale,sat(mix(l,L,edge(-.32,.56,d))));
    auto base=RGB(bg.quiet[1].get(x,j));
    c=mix(c,base,edge(492.,455.,y)*edge(421.,439.,y)*edge(2.,11.,v)*edge(border,border+12.,p));
    c=mix(c,RGB(0x683e84),edge(1.48,.21,abs(d))*.76*edge(461.,492.,y));
    double dl=p-edgeLock;
    if(y>=471.&&y<633){
       auto lo=mix(RGB(0xe4c6f4),RGB(0xa982c0),.37+.39*edge(15.,1.,-dl));
       c=mix(c,lo,edge(0.,-2.,dl));
       c=mix(c,RGB(0x764689),.96*edge(1.45,.08,abs(dl))*edge(478.,505.,y));
    }
    c=mix(c,RGB(0x361843),edge(1.66,.47,abs(v)));
    if(v<-.96&&y>494.){
        auto silk=mix(RGB(0xbc94cd),RGB(0xf4ddfc),edge(0.,14.,-v));
        c=mix(c,silk,edge(-1.,-2.,v));
    }
    double reach=spline(y,{{480,0.},{532,1.},{560,10.},{575,19.5},{590,18.3},{604,17.},{621,8.},{642,0.}});
    if(v< -1.96&&reach>.1) {
       double t=edge(15.,-3.,-v);
       c=mix(RGB(0xfdfaff),RGB(0x9a73b5),t*.41+.14*bell((v+4.)/3.));
    }
    double weight=edge(border-1.,border+6.,p)*edge(-reach-2.2,-reach-1.,v)*edge(405.,413.,y)*edge(638.,612.,y);
    out.p[j*820+x]=mix(RGB(normal),c,weight).pix(A(normal));
  }
 }
 return out;
}
struct Track {
 Yoke yoke;
 PixelField drape,wrap,palm,skin,band;
 Track(const Drawing& a,const Rise *r):yoke(a),drape(r?silkShape(*r):boundary(a),9),
 wrap(r?armShape(*r):Path(a.braceA.path()).join(a.wristline.path(),true).join(a.braceB.path(),true),9),
 palm(Path(a.knuckle.path()).join(a.wristline.path()),9),skin(yoke.skin,7),band(yoke.band,7){}
 double at(int i,int j)const{
   if(i<434||i>672||j<322||j>633)return -20.;
   return max({drape.at(i,j),wrap.at(i,j),palm.at(i,j),skin.at(i,j),band.at(i,j)});
 }
};
Cel reverseSide(const Cel& raw,const Cel& ground,const Cel& orig,int f){
 Drawing early(min(30,f)); Exposure late(max(f,30));
 const Drawing& a=f>30?(const Drawing&)late:early;
 Track trace(a,f>30?&late:nullptr);
 Cel out=orig;
 for(int y=330;y<=633;++y)for(int x=163;x<=400;++x){
  double u=831.5-x,q=plane(u,y+.5);
  double h=trace.at(int(q),y);
  Pixel base=ground.get(x,y);
  double alpha=A(base);
  auto col=RGB(base);
  if(h>-6.&&q>446.){
   auto p=raw.get(int(q),y);
   RGB facing=raw.sample(q,y+.5);
   double k=edge(-1.51,-.47,h);
   if(y<461.&&q<480.) {
      double base=Finish::xLine(y+.5);
      k=max(k,edge(base-1.1,base+.25,q)*edge(382,386,y)*edge(455.,425.,y)*edge(479.,471.,q));
      k*=edge(base-.50,base+.61,q);
      if(y<=401)k*=edge(388.,382.,x);
      if(y>404&&y<431&&q<480&&h<-.8&&G(p)>188&&R(p)-B(p)<4&&trace.skin.at(int(q),y)<-.75)
        k*=edge(-1.37,-.81,h);
   }
   if(A(p)<249)k*=A(p)/255.;
   double old=(1-k)*alpha/255.,cover=old+k;
   if(cover>1.e-6)col=mix(col,facing,k/cover);
   alpha=cover*255;
  }
  out.p[y*820+x]=col.pix(byteval(alpha));
 }
 return out;
}
int earlier(){
 Session session;
 Cel board(2*504,3*588,0xff292239);
 { Home h;Back bg;
   auto ground=restore(bg,key(74));
   proof(board,ground,0);
   int n=1;
   for(int f:{1,24,31,53,74}){
     auto r=reverseSide(key(f),ground,bg.whole,f);
     proof(board,r,n++);
   }
 }
 board.save(L"check/sides.png");return 0;
}
// Byte reversible compressed UV updates. All mesh deformations, including
// breathing, are applied AFTER resolving the whole body key on the CPU.
int main(int argc,char** argv){
 if(argc>1)return earlier();
 Session session;
 Cel atlas(L"model/Dragon.png");
 ofstream out("runtime/lift.wd",ios::binary),log("check/keyframes.csv");
 constexpr int X[]={432,156},Y=328,W=248,H=320;
 auto word=[&](uint32_t x){out.write(reinterpret_cast<const char*>(&x),4);};
 out.write("WDSKY001",8); word(W);word(H);word(Y);word(X[0]);word(X[1]);word(74);
 constexpr unsigned bytes=W*H*4;
 log<<"direction,frame,original_full_crc,atlas_crc,changed,largest_delta,bytes\n";
 vector<Pixel> previous[2],frame(W*H),delta(W*H);
 for(auto &d:previous)d.resize(W*H);
 vector<BYTE> packed(compressBound(bytes));set<unsigned> ids[2];
 vector<Cel> rolls;for(int z=0;z<3;z++)rolls.emplace_back(4*248,7*320,0xff292239);
 Cel right;
 { Home dir;Back bg;auto ground=restore(bg,key(74));
  for(int n=1;n<=74;n++){
    Cel l=key(n);right=reverseSide(l,ground,bg.whole,n);
    for(int side=0;side<2;side++){
     const Cel& img=side?right:l;
     check(img.w==820&&img.h==820,"master");
     auto id=crc32(0,(const Bytef*)img.p.data(),img.p.size()*4);
     check(ids[side].insert(id).second,"same pose");
     int changed=0,large=0;
     for(int y=0;y<820;y++)for(int x=0;x<820;x++){
       Pixel original=bg.whole.get(x,y),p=img.get(x,y);bool clean=(original==p);
       if(x<X[side]||x>=X[side]+W||y<Y||y>=Y+H){check(clean,"outside exposure");continue;}
       int off=(y-Y)*W+x-X[side];
       Pixel a=atlas.get(x,y);
       if(clean||(!A(p)&&!A(a)))p=a;
       frame[off]=p;
       auto prior=previous[side][off];
       auto d=prior^p;delta[off]=d;
       if(d)changed++;if(abs(G(prior)-G(p))>64)large++;
       if(side){
        auto &roll=rolls[(n-1)/28];int cell=(n-1)%28;
        auto& dst=roll.p[(cell/4*H+y-Y)*roll.w+cell%4*W+x-X[side]];
        auto src=img.get(x,y);dst=mix(RGB(dst),RGB(src),A(src)/255.).pix();
       }
     }
     auto hash=crc32(0,(const Bytef*)frame.data(),bytes);
     uLongf len=packed.size();
     check(compress2(packed.data(),&len,(const Bytef*)delta.data(),bytes,6)==Z_OK,"deflate");
     word(hash);word(uint32_t(len));
     out.write((const char*)packed.data(),len);
     log<<(side?"R,":"L,")<<n<<","<<id<<","<<hash<<","<<changed<<","<<large<<","<<len<<"\n";
     previous[side].swap(frame);
    }
    if(n%15==0){printf("poses %02d\n",n);fflush(stdout);}
  }
 }
 for(int z=0;z<3;z++){wchar_t file[240];swprintf(file,240,L"check/right%d.png",z);rolls[z].save(file);}
 right.save(L"check/right.png");printf("148 keys, %lld bytes\n",(long long)out.tellp());out.flush();log.flush();return !out||!log;
}
