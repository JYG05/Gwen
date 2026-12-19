// Inside Player. The standing surface below the tuft consists entirely of
// parallel strips: x and u don't move and all vertices in a row share y.
// Evaluate the horizontal half of bilinear filtering once per display size,
// then use the live (breathing) keyform rows to evaluate v each frame.
struct StandingRows {
 int width=0,level=0,pose=0;
 vector<Pixel> color;
 vector<int> left,right,u,f;
} standing;

void standRows(Pixel* buf,int size,const unsigned short* ix,int& count){
 const int cols=int(lround((verts.back().u-verts[0].u)/(verts[1].u-verts[0].u)))+1;
 const int rows=int(verts.size())/cols;
 int start=0;
 while(start+1<rows&&verts[start*cols].v*2048<124*res)start++;
 auto& s=standing;
 int height=int(ceil(verts.back().v))+2;
 auto sub=[](float v){return int(v*16+.5f);};
 bool allocate=s.width!=size||s.level!=res;
 auto& u=s.u;auto& f=s.f;
 if(allocate){
   s.width=size;s.level=res;
   s.color.resize(size*height);
   s.left.assign(height,size);s.right.assign(height,0);
   u.assign(size,0);f.assign(size,0);
   for(int i=1;i<cols;i++){
     auto a=verts[start*cols+i-1],b=verts[start*cols+i];
     int x0=sub(a.x),x1=sub(b.x);
     for(int x=max(0,(x0+7)/16);x<min(size,(x1+7)/16);x++){
       float q=max(0.f,a.u+(b.u-a.u)*float(16*x+8-x0)/(x1-x0)-.5f);
       u[x]=int(q);f[x]=int((q-u[x])*256+.5f);
     }
   }
 }
 // UV addressing and deformation are shared across the full sequence.
 // Update only rows whose horizontal prefilter actually sees a new texel.
 if(allocate||s.pose!=strip.current){
   int l=0,r=size,t=0,b=height;
   if(!allocate && s.pose*strip.current>=0){
     auto& a=strip.side[(s.pose?s.pose:strip.current)<0];
     l=int(lower_bound(u.begin(),u.end(),a.x-1)-u.begin());
     r=int(lower_bound(u.begin(),u.end(),a.x+a.w)-u.begin());
     t=a.y;b=min(height,t+a.h);
   }
   s.pose=strip.current;
   for(int y=t;y<b;y++)for(int x=l;x<r;x++){
     auto* a=tex+y*res+u[x];
     Pixel p=lerpPx(a[0],a[1],f[x]);s.color[y*size+x]=p;
     if(p>>24){s.left[y]=min(x,s.left[y]);s.right[y]=max(s.right[y],x+1);}
   }
 }
 for(int j=start;j<rows-1;++j){
   const auto &a=verts[j*cols],&b=verts[(j+1)*cols];
   int y0=sub(a.y),y1=sub(b.y);
   int from=max(0,(y0+7)/16),to=min(size,(y1+7)/16);
   for(int y=from;y<to;y++){
     float v=a.v+(b.v-a.v)*float(16*y+8-y0)/(y1-y0)-.5f;
     int iy=int(v);unsigned f=unsigned((v-iy)*256+.5f);
     int l=min(s.left[iy],s.left[iy+1]),r=max(s.right[iy],s.right[iy+1]);
     auto* row=s.color.data()+iy*size;auto* dst=buf+y*size;
     for(int x=l;x<r;++x){
       Pixel p=lerpPx(row[x],row[x+size],f);
       unsigned alpha=p>>24;
       if(alpha)dst[x]=alpha==255?p:p+lerpPx(dst[x],0,alpha+1);
     }
   }
 }
 // Remaining triangles are the forelock and horns. Their x coordinates
 // can vary, so they still use the general mesh sampler above the seam.
 int keep=0;
 while(keep<count&&ix[keep]<start*cols)keep+=3;
 count=keep;
}

// The spell is an affine quad in unregistered standing space. Sample it
// directly in a circular footprint, avoiding a large rotated scratch tile.
// Four taps per pixel retain metal edge coverage at desktop densities.
void dial(Pixel* buf,int size,float alpha){
 const auto &a=verts[0],&b=verts[1],&c=verts[2],&d=verts[3];
 float x0=(a.x+d.x)*.5f,y0=(a.y+d.y)*.5f;
 float det=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
 if(det<.04f)return;
 float du=(b.u-a.u)/det,dv=(c.v-a.v)/det;
 float ux=(c.y-a.y)*du,uy=(a.x-c.x)*du;
 float vx=(a.y-b.y)*dv,vy=(b.x-a.x)*dv;
 float radius=.5f*sqrtf(det)+1;
 int top=max(0,int(y0-radius)),bottom=min(size,int(ceil(y0+radius)));
 float u0=(a.u+d.u)*.5f,v0=(a.v+d.v)*.5f;
 const float ua=(ux+uy)*.25f,va=(vx+vy)*.25f,ub=(ux-uy)*.25f,vb=(vx-vy)*.25f;
 for(int y=top;y<bottom;y++){
   float dy=y+.5f-y0,half=sqrtf(max(0.f,radius*radius-dy*dy));
   int l=max(0,int(x0-half)),r=min(size,int(ceil(x0+half)));
   for(int x=l;x<r;x++){
     float dx=x+.5f-x0;
     float u=u0+ux*dx+uy*dy,v=v0+vx*dx+vy*dy;
     // Keep the outside AA taps within the instrument's transparent
     // padding. The adjacent garment island may be only a few texels away.
     if(u<a.u||u>b.u||v<a.v||v>c.v)continue;
     auto p0=sample(u+ua,v+va),p1=sample(u-ua,v-va);
     auto p2=sample(u+ub,v+vb),p3=sample(u-ub,v-vb);
     auto avg=[](Pixel a,Pixel b,Pixel c,Pixel d){
       constexpr unsigned m=0xff00ff;
       return ((((a&m)+(b&m)+(c&m)+(d&m)+0x20002)>>2)&m);
     };
     Pixel p=avg(p0,p1,p2,p3)|(avg(p0>>8,p1>>8,p2>>8,p3>>8)<<8);
     if(alpha<.999f)p=lerpPx(0,p,unsigned(alpha*256+.5f));
     unsigned q=p>>24;
     if(q){auto& dst=buf[y*size+x];dst=q==255?p:p+lerpPx(dst,0,q+1);}
   }
 }
}
