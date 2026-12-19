#pragma once
// Display-only ink pass. Measured points on the outside of each relaxed
// hand in sixth-pixels. The artwork, fingertips, nail detail and internal
// lines are left in the original texture. Only thicken existing ink.
inline bool accentInk(Gdiplus::Bitmap& image){
 using namespace Gdiplus;
 auto contour=[&](int origin,const vector<POINT>& pts){
    Rect box(origin+18,513,50,54);BitmapData data;
    if(image.LockBits(&box,ImageLockModeRead|ImageLockModeWrite,PixelFormat32bppARGB,&data)!=Ok)return false;
    auto row=[&](int y){return (Pixel*)((BYTE*)data.Scan0+y*data.Stride);};
    Pixel pixels[54][50];
    for(int y=0;y<54;y++)copy_n(row(y),50,pixels[y]);
    for(int y=2;y<52;y++)for(int x=2;x<48;x++){
      float u=(x+18)*6+3,v=(y+37)*6+3,dist=1000;
      for(int i=1;i<int(pts.size());++i){
        auto a=pts[i-1],b=pts[i];
        float dx=b.x-a.x,dy=b.y-a.y;
        float t=clamp(((u-a.x)*dx+(v-a.y)*dy)/(dx*dx+dy*dy),0.f,1.f);
        float px=u-a.x-t*dx,py=v-a.y-t*dy;
        dist=min(dist,px*px+py*py);
      }
      if(dist>148)continue;
      Pixel current=pixels[y][x],ink=current;
      for(int m=-1;m<=1;++m)for(int n=-1;n<=1;++n){
        Pixel p=pixels[y+m][x+n];
        if((p>>24)>=246&&((p>>8)&255)<((ink>>8)&255))ink=p;
      }
      if((current>>24)<246||((ink>>8)&255)>170)continue;
      float w=clamp((12.f-sqrt(dist))*.16f,0.f,1.f);
      row(y)[x]=(current&0xff000000)|(lerpPx(current,ink,unsigned(105*w+.5f))&0x00ffffff);
    }
    return image.UnlockBits(&data)==Ok;
 };
 return contour(263,{{380,306},{377,340},{366,373},{341,404},{281,454},{265,461},
   {254,455},{244,439},{235,466},{230,488},{218,503},{205,509},{188,503},{174,499},
   {161,481},{152,459},{140,422},{141,388},{155,355},{183,319},{223,280},{255,255}})&&
   contour(485,{{267,270},{315,319},{343,358},{358,393},{363,425},{359,454},{347,483},
   {333,503},{319,513},{309,513},{294,518},{282,516},{271,502},{264,471},{253,448},
   {247,460},{238,465},{224,466},{207,457},{168,425},{146,400},{136,373},{131,326}});
}
