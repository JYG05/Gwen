// The complete face, hair, both arms, hands and sleeves stay in the same
// drawing. Only the metal beneath the handle, the shoe, wings and tail have
// their own texture islands. Read / closed / lap are three intact drawings.
namespace Celebration{
constexpr int N=1254;
using Plane=vector<Pixel>;
using Outline=vector<POINT>;
static Pixel sheet[W*W];
Plane loadCel(const wchar_t* name){
 Bitmap b(name);Rect area(0,0,N,N);BitmapData data;
 if(b.GetWidth()!=N||b.GetHeight()!=N||b.LockBits(&area,ImageLockModeRead,PixelFormat32bppARGB,&data)!=Ok)exit(21);
 Plane out(N*N);
 for(int y=0;y<N;y++){
  auto row=(Pixel*)((BYTE*)data.Scan0+y*data.Stride);
  copy_n(row,N,out.data()+y*N);
 }
 b.UnlockBits(&data);return out;
}
void stamp(const Plane& image,int ax,int ay,int x0=0,int y0=0,int w=N,int h=N){
 if(ax<0||ay<0||ax+w>W||ay+h>W||x0<0||y0<0||x0+w>N||y0+h>N)exit(22);
 for(int y=0;y<h;++y)for(int x=0;x<w;++x){
  auto& slot=sheet[(ay+y)*W+ax+x];
  if(slot){fprintf(stderr,"UV overlap at %d,%d\n",ax+x,ay+y);exit(23);}
  slot=image[(y+y0)*N+x+x0];
 }
}
// Trim disconnected bits outside a joint (e.g. the adjacent wing scallop
// near the extended fingers). No thinning of the main ink outline.
void island(Plane& plane){
 vector<unsigned char> mark(N*N);vector<int> best,active;
 for(int k=0;k<N*N;k++)if(!mark[k]&&(plane[k]>>24)>18){
   active.clear();active.push_back(k);mark[k]=1;
   for(size_t j=0;j<active.size();++j){
     int i=active[j];
     for(int d:{-1,1,-N,N,-N-1,-N+1,N-1,N+1}){
       int h=i+d;if(h<0||h>=N*N||mark[h]||(plane[h]>>24)<19)continue;
       mark[h]=1;active.push_back(h);
     }
   }
   if(active.size()>best.size())best.swap(active);
 }
 for(int id:best)mark[id]=2;
 for(int k=0;k<N*N;k++)if(mark[k]!=2)plane[k]=0;
}
// A coincident edge remains beneath joints for two samples so a moving
// attachment never exposes the alpha outside its neighbouring mesh.
template<class Fill>
void extract(Plane& base,Plane& part,const Outline& points,Fill revealed){
 HRGN r=CreatePolygonRgn(points.data(),int(points.size()),WINDING);RECT b;
 if(!r||GetRgnBox(r,&b)==ERROR)exit(24);
 for(int y=max(0L,b.top);y<min(LONG(N),b.bottom);++y)
 for(int x=max(0L,b.left);x<min(LONG(N),b.right);++x)if(PtInRegion(r,x,y)){
   int i=y*N+x;part[i]=base[i];
   bool edge=!PtInRegion(r,x-3,y)||!PtInRegion(r,x+3,y)||!PtInRegion(r,x,y-3)||!PtInRegion(r,x,y+3);
   base[i]=revealed(x,y,base[i],edge);
 }
 DeleteObject(r);
}
void ring(){
 Plane base=loadCel(L"assets/Ring.png"),behind=loadCel(L"assets/RingBacking.png"),part(N*N);
 auto flush=[&](int a,int b,int x,int y,int w,int h){
   // Connected brass and silhouette fragments, without islands of adjacent hair.
   island(part);stamp(part,a,b,x,y,w,h);fill(part.begin(),part.end(),0);
 };
 extract(base,part,{{282,409},{297,413},{294,421},{299,427},{298,437},{294,443},
   {287,447},{279,446},{273,443},{268,438},{268,429},{271,423},{276,420},{280,419}},
   [&](int x,int y,Pixel,bool){
     // The brass under the swinging clapper is shaded by both walls
     // of the bowl. Continue the colour across the hidden interval.
     int l=265,r=300,v=x-l;
     auto a=base[y*N+l],b=base[y*N+r];
     unsigned colour=0xff000000;
     for(int sh:{0,8,16})colour|=((((a>>sh)&255)*(r-x)+((b>>sh)&255)*v)/(r-l))<<sh;
     return colour;});
 flush(190,1270,260,404,48,53);
 extract(base,part,{{208,404},{242,353},{278,344},{290,343},{294,338},{302,335},
     {312,336},{321,340},{329,348},{354,369},{356,418},{351,455},{345,460},{324,461},
     {296,462},{274,460},{224,449},{208,432}},
   [](int x,int y,Pixel p,bool edge){return y<340&&x>297&&x<321&&edge?p:0u;});
 flush(8,1270,200,326,163,148);
 // Only a shoe and a short section of stocking can move under the hem.
 extract(base,part,{{399,1014},{401,1000},{405,989},{411,978},{420,968},{429,953},{437,945},
      {445,939},{458,935},{466,935},{473,938},{483,927},{495,939},{523,975},
      {505,981},{496,983},{486,989},{476,998},{468,1007},{458,1018},{446,1031},
      {435,1040},{422,1047},{406,1044},{399,1033}},
   [&](int x,int y,Pixel p,bool edge){return y<932&&edge?p:behind[y*N+x];});
 flush(258,1270,380,900,172,170);
 Plane original=loadCel(L"assets/Ring.png");
 extract(original,part,{{397,892},{441,854},{522,844},{542,915},{554,980},{543,988},
     {526,978},{511,959},{495,940},{479,924},{460,912},{441,905},{424,904},{403,928}},
     [](int,int,Pixel,bool){return 0u;});
 flush(454,1270,380,822,192,196);
 // Keep the roots welded behind the hair. In particular do not break
 // the contour of the raised sleeve to extract a whole spar.
 extract(base,part,{{64,499},{177,458},{317,450},{366,451},{384,464},{393,490},
    {391,513},{380,548},{374,570},{384,604},{396,632},{390,662},{376,683},
    {353,646},{335,641},{302,634},{244,665},{201,643},{74,670}},
   [](int x,int y,Pixel p,bool e){return e&&x>312&&y>463&&y<679?p:0u;});
 flush(664,1270,52,436,380,300);
 extract(base,part,{{868,452},{881,447},{893,447},{908,445},{923,441},{946,434},{1140,472},{1199,621},{1042,638},
    {975,636},{930,635},{919,639},{905,629},{883,621},{850,617},{829,605},
    {819,593},{829,573},{847,556},{857,537},{871,523},{878,496}},
   [](int x,int y,Pixel p,bool e){return e&&x<930&&y>445&&y<639?p:0u;});
 flush(1064,1270,796,416,416,250);
 extract(base,part,{{60,802},{128,677},{215,655},{244,659},{291,666},{308,712},
    {251,738},{233,778},{240,810},{264,831},{276,837},{292,843},{318,850},{334,851},
    {340,864},{355,881},{338,901},{336,911},{344,922},{363,943},{351,957},
    {352,971},{310,976},{278,981},{73,934}},
   [](int x,int y,Pixel p,bool e){return e&&x>260&&y>824?p:0u;});
 flush(1510,1270,36,636,344,368);
 stamp(base,0,0);
}
void build(){
 ring();
 for(int i=0;i<2;++i){
   Sheet original(i?L"assets/LookUp.png":L"assets/CloseBook.png",627,627);
   for(int y=0;y<627;y++)copy_n(original.p.data()+627*y,627,sheet+W*(y+640*i)+1280);
 }
 Bitmap tex(W,W,W*4,PixelFormat32bppARGB,(BYTE*)sheet);
 save(tex,L"dist/model/Celebration.png");
 Bitmap preview(1024,1024,PixelFormat32bppARGB);
 {Graphics g(&preview);g.Clear(Color(255,60,55,72));g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
   g.DrawImage(&tex,0,0,1024,1024);}
 save(preview,L"check/layers.png");
}
}
