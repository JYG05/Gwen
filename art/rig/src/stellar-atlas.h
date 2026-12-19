#pragma once
// Texture islands for the two-handed standing gesture. The sleeve, wrist,
// fingers, bodice and shoulder share one uninterrupted surface from the
// original open-palm illustration. No separately drawn limb or mirror of
// the whole dragon, her hairpin, wings, insignia, tail or the instrument.
namespace StellarAtlas {
static Pixel sheet[W*W];
using Contour=vector<POINT>;
static float saturate(float t){return clamp(t,0.f,1.f);}
static Pixel ink(float a,int r,int g,int b){
 return (unsigned(saturate(a)*255+.5f)<<24)|(r<<16)|(g<<8)|b;
}
void garment(){
 Sheet cel(L"assets/dragon-open-palm.png");
 if(cel.w!=1254||cel.h!=1254)exit(24);
 // Neck edge, curls over the shoulder, scalloped cuff, palm outline,
 // lower wrist, outside of the bell sleeve and the pleats at the waist.
 // Coordinates are sampling boundaries in the 1254 px source.
 Contour contour={
  {665,584},{682,585},{685,591},{691,597},{699,601},{702,609},{706,607},
  {713,601},{721,598},{729,600},{739,608},{748,609},{755,611},{758,613},
  {766,609},{777,604},{785,603},{792,605},{801,599},{810,595},{820,594},
  {830,588},{841,581},{852,577},{860,576},{868,578},{872,580},
  {877,574},{883,573},{896,565},{903,559},{908,557},{925,536},{973,528},
  {1013,536},{1030,550},{1024,572},{986,589},{950,590},{932,586},
  {926,589},{923,595},{916,598},{901,608},{898,613},{893,616},{888,616},
  {854,641},{844,648},{844,657},{841,665},{836,674},{826,688},{809,700},
  {821,734},{831,761},{834,782},{828,798},{815,811},{840,847},{862,883},
  {880,915},{885,947},{902,1009},{872,1011},{794,1011},{746,984},
  {710,926},{694,880},{689,833},{695,769},{691,744},
  {685,722},{681,703},{684,677},{682,653},{669,632},{650,606}};
 HRGN outline=CreatePolygonRgn(contour.data(),int(contour.size()),WINDING);
 if(!outline)exit(25);
 // Continue all the way to the common pleat. Match its taper to the
 // underlying skirt rather than cutting across the middle of the hem.
 for(int y=518;y<1014;++y)for(int x=640;x<1040;++x){
   if(!PtInRegion(outline,x,y))continue;
   Pixel p=cel.at(x,y);
   if(!(p>>24))continue;
   float hem=saturate((994-y)/86.f);
   float neck=saturate((x-649.f)/15);
   sheet[(y-518+4)*W+x-640+4]=(p&0xffffff)|(unsigned(hem*neck*(p>>24)+.5f)<<24);
 }
 DeleteObject(outline);
 // The lining is visible only underneath the raised fold. Use the same
 // garment's shaded back fold from the reference, with its vertical grain
 // continuing into the skirt. The standing fingers are behind this cloth.
 Contour lining={{694,642},{728,646},{798,654},{850,646},{876,626},{883,651},
  {883,667},{880,682},{872,695},{861,707},{882,738},{890,780},{884,803},{866,828},{850,855},
  {865,885},{879,911},{880,955},{792,974},{729,941},{693,888},{687,832},{691,718}};
 outline=CreatePolygonRgn(lining.data(),int(lining.size()),WINDING);
 for(int y=633;y<980;y++)for(int x=681;x<900;x++){
   if(!PtInRegion(outline,x,y))continue;
   Pixel p=cel.at(x,y);
   // Follow the standing curl as it crosses the shoulder. A rectangular
   // cut would make the back of the fabric show above the arm on lift.
   float start=642+.535f*max(0,x-719)+.0015f*max(0,x-757)*max(0,x-757);
   float a=saturate((950-y)/61.f)*saturate((y-start)/28.f)*saturate((x-688)/18.f);
   a*=saturate((895-x)/24.f);
   sheet[(y-633+528)*W+x-681+4]=(p&0xffffff)|(unsigned(a*(p>>24)+.5f)<<24);
 }
 DeleteObject(outline);
}
void light(){
 // A soft violet field behind the three rings, much dimmer than the
 // galaxy core. Give the open spaces in the metal an actual hit surface.
 Sheet orb(L"assets/instrument-392.png");
 if(orb.w!=392||orb.h!=392)exit(26);
 for(int j=0;j<392;j++)for(int i=0;i<392;i++){
   float r=hypotf(i-195.5f,j-195.5f)/196;
   float f=saturate(1-r*r);
   Pixel p=orb.at(i,j);
   float a=(p>>24)/255.f,b=(.128f*f*f+.022f*saturate(f*7))*(1-a);
   auto channel=[&](int n,int value){
     return int((a*((p>>n)&255)+b*value)/max(a+b,.0001f)+.5f);
   };
   sheet[(4+j)*W+424+i]=ink(a+b,channel(16,186),channel(8,141),channel(0,255));
 }
 // Palm haze and a small four-point star. These are native texture
 // coordinates, so both lights obey the same breathing / placement rig.
 for(int j=0;j<128;j++)for(int i=0;i<256;i++){
   float x=(i-127.5f)/128,y=(j-63.5f)/64;
   float d=hypotf(x,y),f=saturate(1-d*d);
   sheet[(12+j)*W+844+i]=ink(.43f*f*f,224,160,254);
 }
 for(int j=0;j<192;j++)for(int i=0;i<192;i++){
   float x=abs(i-95.5f)/96,y=abs(j-95.5f)/96;
   float d=hypotf(x,y),f=saturate(1-d);
   float core=sqrtf(x/.255f)+sqrtf(y/.347f);
   float a=saturate((1.1f-core)*11),b=saturate((1.f-core)*16);
   float fog=.82f*f*f;
   sheet[(176+j)*W+844+i]=ink(max(fog,a),int(179+44*f+32*b),int(106+63*f+84*b),255);
 }
}
void build(){
 garment();light();
 Bitmap texture(W,W,W*4,PixelFormat32bppARGB,(BYTE*)sheet);
 save(texture,L"dist/model/Stellar.png");
}
}
