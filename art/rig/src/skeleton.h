#pragma once
// Register two printed poses on the line between their eyes. A registration
// is a rotation + translation in the canvas, never a scale of the skull.
// All vertices in the drawing (including the sleeve roots) share the field.
struct Mark{float x=0,y=0,roll=0;};
inline Mark between(Mark a,Mark b,double t){
 return {a.x+float(t)*(b.x-a.x),a.y+float(t)*(b.y-a.y),a.roll+float(t)*(b.roll-a.roll)};
}
struct Joints {
 Mark a{},b{};
 bool active()const{return a.y>0;}
};
// Express a displacement about the current, breathing gaze as an equivalent
// rotation about the authored rest point. These parameters are also exported
// to the standalone motion files, including on both sides of a transition.
inline void placement(float* values,int pose,Joints j){
 if(!j.active())return;
 float t=j.b.roll-j.a.roll,cs=cos(t)-1,sn=sin(t);
 float x=gaze[pose][0]-j.a.x,y=gaze[pose][1]-j.a.y;
 auto dst=values+BaseParams+pose*3;
 dst[0]=(j.b.x-j.a.x+cs*x-sn*y)/96;
 dst[1]=(j.b.y-j.a.y+sn*x+cs*y)/176;
 dst[2]=t*2;
}
struct PoseGrid{
 XY knots[(GridRows+1)*(GridCols+1)]{};
 inline XY point(float x,float y)const{
   // Children are expressed in local [0,1] coordinates with an 1/8 margin.
   float u=x*GridCols,v=y*GridRows;
   int i=min(GridCols-1,int(u)),j=min(GridRows-1,int(v));
   u-=i;v-=j;
   auto r=knots+i+j*(GridCols+1);
   auto s=r+GridCols+1;
   auto mix=[](XY a,XY b,float t){return XY{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};};
   return mix(mix(r[0],r[1],u),mix(s[0],s[1],u),v);
 }
};
