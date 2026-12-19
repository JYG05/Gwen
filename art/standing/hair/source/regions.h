#pragma once
#include "inspect.h"
struct Exposure {
 Mask region;
 double blend;
 Exposure(initializer_list<Pt> contour,double radius):region(contour),blend(radius){}
 double w(Pt p)const{return region.weight(p,blend);}
};
// Regions of interest are inside the approved hair or existing alpha gaps.

const Exposure rear({
 {234,153},{263,135},{295,118},{329,128},{338,166},{344,211},
 {363,233},{338,279},{320,305},{296,313},{231,272},{215,223},{217,185}},8.5);
const Exposure upperL({
 {326,303},{362,262},{392,258},{404,279},{426,344},
 {445,365},{469,385},{500,390},{510,420},{509,470},{449,500},
 {388,543},{350,581},{327,614},{313,648},{301,674},{278,684},
 {254,658},{232,632},{198,611},{180,561},{188,496},{223,448},{274,402},{308,363}},9.5);
const Exposure lowerL({
 {94,718},{142,681},{160,644},{206,641},{229,680},{257,711},
 {269,781},{259,813},{225,841},{207,854},{183,871},{150,894},
 {105,881},{76,851},{68,780}},9);
const Exposure right({
 {1097,340},{1134,345},{1171,370},{1210,402},{1240,425},
 {1278,436},{1298,459},{1322,483},{1343,521},{1358,566},{1378,589},
 {1427,682},{1418,767},{1382,806},{1353,842},{1349,881},
 {1308,884},{1289,865},{1264,835},{1223,793},{1195,761},{1166,734},{1169,706},
 {1191,660},{1183,613},{1146,578},{1107,541},
 {1073,511},{1031,489},{1007,470},{1004,458},{1023,425},{1059,401},{1080,379}},8);
static double clipLimit(double h,initializer_list<Pt> pts){
  Pt a=*pts.begin();
  if(h<a.x)return a.y;
  for(Pt b:pts){if(h<=b.x&&b.x>a.x)return mix(a.y,b.y,(h-a.x)/(b.x-a.x));a=b;}
  return a.y;
}
// Stop at the original sleeve outlines, never within the sleeve.
static double cuffDist(Pt p){
   if(p.y<421)return 150.;
   if(p.x<590){
     double bound=clipLimit(p.y,{{421,553},{445,529},{465,500},{485,462},{505,424},{525,390},{545,365},{565,347},{585,330},{605,316},{625,304},{645,300},{665,304},{685,320},{705,338},{745,350},{785,336},{825,312},{860,283}});
     return bound-p.x;
   }
   if(p.x<940)return 0.;
   return p.x-clipLimit(p.y,{{421,976},{445,1001},{455,1014},{465,1025},{485,1060},{505,1092},{525,1119},{545,1142},{565,1161},{585,1180},{605,1195},{625,1207},{645,1210},{655,1208},{665,1205},{675,1199},{685,1191},{695,1182},{705,1172},{715,1165},{725,1159},{735,1156},{745,1157},{755,1161},{765,1168},{775,1177},{785,1188},{795,1199},{810,1214},{825,1224},{840,1232},{855,1238},{870,1235}});
}
static double tailDist(Pt p){
  if(p.x>275||p.y<800)return 100.;
  return clipLimit(p.x,{{80,898},{118,902},{144,896},{161,892},{176,887},{191,877},{200,872},{212,862},{225,852},{234,837},{245,834},{270,840}})-p.y;
}
static double exposure(Pt p){
   if(p.x>965&&p.x<1450&&p.y>304&&p.y<920)return right.w(p)*edge(1.3,6.1,cuffDist(p));
   double z=0.;
   if(p.x<530&&p.y<655){
     double a=p.y<330?rear.w(p):0.;
     z=p.y<230?a:max(a,upperL.w(p));
   }
   if(p.x<317&&p.y>612&&p.y<930)z=max(z,lowerL.w(p));
   return z*edge(1.3,6.5,cuffDist(p))*edge(2.,11.,tailDist(p));
}
static Pt mapArt(Pt p){
  if(p.x>800){
    double inner=(1.-edge(1165.,1300.,p.x))*edge(418.,645.,p.y);
    double outer=edge(1180.,1270.,p.x)*edge(686.,829.,p.y);
    double dx=2.5+3.5*inner+(-15.0+6.6*edge(810.,860.,p.y))*outer;
    return {p.x+dx,p.y+edge(340.,520.,p.y)*.5};
  }
  if(p.y<284)return {p.x+1.6,p.y-.5};
  if(p.y>630&&p.x<270){
    double lower=edge(791.,848.,p.y);
    double dx=lower*(3.6*edge(129.,210.,p.x)-1.);
    return {p.x+dx,p.y-.2};
  }
  double a=edge(295.,370.,p.y)*(1.-edge(402.,474.,p.y));
  double b=1.-edge(274.,360.,p.x);
  return {p.x+1.8+a*b*9.-1.8*edge(548.,620.,p.y),p.y};
}
