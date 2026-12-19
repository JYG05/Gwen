#pragma once
namespace Lift {
inline Stage::Stage(){
 // The exposed locks are registered to the existing skirt and silhouette
 // exactly once. Their coordinates never change when the sleeve lifts.
 for(int j=389;j<630;++j)for(int i=450;i<620;++i){
   const int idx=j*820+i;
   const double x=i+.5,y=j+.5;
   double d=exposure.at(i,j),b=oldCuff.at(i,j);
   double contact=max(d,b),hand=max(oldArm.at(i,j),oldPalm.at(i,j));
   double m=edge(-4.3,-1.32,contact);
   double h=edge(-5.1,-.82,hand);
   double pit=edge(410.,414.,y)*edge(436.,426.,y)*edge(457.,461.3,x)*edge(479.,472.,x);
   if(m==0&&h==0&&!(x>=469&&x<602&&y>=424&&y<=624)&&pit<.001)continue;
   auto fixed=still.get(i,j),standing=original.get(i,j);RGB old(fixed),orig(standing);
   auto dirt=bg.quiet[0].get(i,j);
   RGB under(dirt);
   double seam=spline(y,{{435,455.9},{451,454.47},{462,455.6},{473,460.67},{484,466.66},{493,470.46},{506,475.96},{528,482.62},{539,491.14},{561,497.06},{580,501.01},{592,505.86},{602,510.43},{612,515.2},{625,522.97}});
   // Continue the dark, far tress at the waist behind the scapula.
   double v=x-seam;
   auto opposite=mix(RGB(0x664184),RGB(0xd0a8e7),.15+.56*edge(.7,21.,v)+.091*bell((v-9.11)/3.76));
   opposite=mix(opposite,RGB(0x422153),.38*edge(454.,417.,y)*edge(20.,4.,v));
   under=mix(under,opposite,edge(.04,1.97,v)*edge(38.,22.,v)*edge(537.,506.,y));
   if(y>485.){
      // Painted guide curls have a slightly different width. Match the
      // separation between the two hanging waves with the full-body master.
      double sep=spline(y,{{475,558.9},{497,565.7},{515,564.55},{535,557.1},{553,550.7},{565,549.15},{580,551.87},{592,556.82},{601,559.98},{608,563.96},{616,570.31},{625,580.67}});
      double delta=x-sep;
      double r=spline(y,{{475,845.6},{497,850.1},{515,840.5},{535,827.2},{553,817.6},{565,814.87},{580,815.48},{592,821.56},{601,833.14},{608,842.6},{616,856.2},{625,882.1}});
      double py=1.535*y-1.,px=r+delta*1.526;
      auto wave=sampleInk(bg.plate,{px,py});
      double t=edge(487.,527.,y)*edge(5.,23.,v)*edge(23.,10.,delta);
      double region=edge(482.,515.,y)*edge(594.,566.,x)*edge(-4.,2.,v);
      under=mix(under,wave,t*.85*region);
      double gap=spline(y,{{489,584},{523,581},{548,576},{568,570},{587,561},{595,560},{605,562.68},{615,569.84},{625,580.67}});
      double z=x-gap;double u=spline(y,{{480,555},{523,548},{548,541},{568,538},{587,537},{595,541},{605,546},{615,550},{625,559}});
      double broad=x-u;
      double light=.42+.373*edge(529.,626.,y)+.18*bell((broad-3.)/8.1)+.09*bell((broad+7.26)/6.7);
      light-=.118*bell((broad+9.4)/6.36)+.18*bell((z+2.6)/8.02)+.13*bell((v-5.7)/10.);
      auto lock=mix(RGB(0x875ca1),RGB(0xfffaff),sat(light));
      auto other=mix(RGB(0xb394cf),RGB(0xfffeff),.18+.45*edge(2.,21.,z)+.26*bell((z-17.71)/8.));
      other=mix(other,RGB(0x9463af),.29*bell((z-11.-.66*(y-590.))/2.47)*edge(568.,583.,y));
      lock=mix(lock,other,edge(-.42,.51,z));
      lock=mix(lock,RGB(0x542a64),ink(abs(z),1.66)*(.65+.25*edge(582.,606.,y)));
      under=mix(under,lock,edge(540.,581.,y)*edge(.1,7.2,v)*edge(590.,576.,x));
      auto cloth=mix(RGB(0xfffaff),RGB(0xd0b7e5),.30+.24*bell((v+5.73)/4.21));
      auto together=mix(cloth,under,edge(-1.,1.,v));
      together=mix(together,RGB(0x42224e),ink(abs(v),1.82));
      under=mix(under,together,edge(-11.,-2.,v)*edge(9.,3.,v)*edge(523.,539.,y));
   }
   // The edge of the loose lock always keeps the original alpha and ink.
   double main=m;
   if(y>533&&x>=482&&x<596)
     main=max(m,.92*edge(533.,566.,y)*edge(622.,589.,y)*edge(1.,9.,v)*edge(594.,565.,x));
   double coverage=max(main,h);
   auto pass=mix(old,under,coverage);
   int alpha=byteval(mix(double(A(fixed)),double(A(standing)),coverage));
   if(A(standing)<254&&(h>0||m>0)){alpha=A(standing);pass=orig;}
   if(x>476.&&y>425.&&y<624.){
      // A single smooth wave falls from the existing cheek lock, curves
      // behind the cuff, and continues directly into the two long curls.
      auto outline=[](double y){return spline(y,{{425,528.06},{434,530.32},{442,537.25},{449,546.37},{458,561.58},{469,573.07},{483,581.87},{493,583.18},{507,579.95},{523,570.4},{540,561.37},{558,555.31},{570,554.18},{584,555.64},{599,560.22},{609,565.1},{618,575.4},{625,583.21}});};double divide=outline(y);double ty=outline(y+.5)-outline(y-.5);double nor=sqrt(1.+ty*ty);
      double delta=x-divide;
      double border=spline(y,{{445,562.8},{458,580.32},{471,588.54},{490,595.23},{503,596.18},{513,593.81},{535,583.27},{548,581.17},{560,584.13},{573,592.11},{588,610.84},{601,618.09}});
      double width=border-divide;
      double k=delta/width;
      double zone=edge(432.,454.,y)*edge(619.,596.,y)*edge(-6.,1.,x-seam)*edge(1.02,.52,k);
      double body=spline(y,{{425,496.61},{445,504.38},{463,516.9},{475,537.59},{491,550.84},{508,554.84},{528,545.62},{548,536.14},{566,532.65},{580,533.19},{597,541.32},{611,552.63},{623,567.04}});
      double hz=x-body;
      double bright=.48+.208*edge(483.,588.,y)-.15*bell((hz+23)/10.21);
      bright+=.193*bell((hz+4.)/13.)+.096*bell((hz-6.82)/4.3);
      bright-=.19*bell((delta+4.22)/7.54)+.08*bell((hz+10.2)/2.54)+.167*bell((v-4.81)/8.53);
      RGB strand=mix(RGB(0x885ca3),RGB(0xfffbff),sat(bright));
      auto w1=.09+.84*edge(-.03,.88,k)+.1*bell((k-.45)/.15)-.12*bell((k-.33)/.07);
      RGB shine=mix(RGB(0xb394cf),RGB(0xfffeff),sat(w1));
      double topShade=edge(434.,480.,y)*edge(564.,504.,y);
      auto wave2=mix(strand,shine,edge(-.56,.52,delta));
      wave2=mix(wave2,RGB(0x51255f),ink(abs(delta)/nor,1.46+.33*edge(580.,602.,y))*(.776+.159*edge(546.,611.,y)));
      auto sparkle=mix(RGB(0xc8ace2),RGB(0xfff9ff),edge(-2.,14.,delta));
      wave2=mix(wave2,sparkle,edge(1.,9.,delta)*edge(495.,463.,y)*.95);
      wave2=mix(wave2,opposite,.78*edge(2.,-17.,hz)*edge(570.,508.,y)*edge(.1,6.,v));
      auto overrideMask=max(m,edge(-7.,-1.,x-seam)*edge(432.,463.,y)*edge(601.,576.,y));
      double oldRim=spline(y,{{435,466},{453,502},{468,535},{482,550},{500,566},{513,570.28},{533,560.5},{550,555.5},{575,575.7},{590,580.3},{604,564.04}});
      double cleanEdge=edge(oldRim+7.,oldRim+1.,x);
      double w=max(min(zone,overrideMask),cleanEdge*edge(445.,476.,y)*edge(611.,592.,y)*edge(4.,12.,v));
      double fg=max(edge(-7.,0.,x-seam)*edge(490.,522.,y),edge(525.,540.,x));
      pass=mix(pass,wave2,w*fg*edge(0.,3.9,v));
      if(x>seam+2.&&x<575.&&y>460&&y<603.){
        alpha=255;
        if(A(standing)<254)pass=mix(under,wave2,edge(.3,4.,v));
      }
   }
   if(pit>.0){
     double seam=spline(y,{{405,457.22},{410,459.08},{416,460.64},{422,461.79},{427,461.81},{432,460.39},{437,457.94}});
     double v=x-seam;
     auto dark=mix(RGB(0x482561),RGB(0x9367af),.17+.65*edge(.26,13.,v));
     pass=mix(pass,dark,pit*edge(-.56,.36,v));
     pass=mix(pass,RGB(0x36193f),pit*ink(abs(v),1.68));
   }
   if(y>484&&y<567&&x>466&&x<514){
      double line=spline(y,{{483,466.09},{493,470.56},{506,475.76},{516,479.89},{526,484.23},{536,489.74},{548,493.48},{561,497.06},{580,501.01}});
      double delta=x-line;
      double weight=edge(484.,501.,y)*edge(567.,546.,y)*edge(-8.,-2.,delta)*edge(17.,8.2,delta);
      double t=(y-516.)-(x-462.)*.39;
      double c=.173+.28*bell((delta+5.)/6.1)+.09*bell((delta+2.)/3.3)+.09*bell((t+4.3)/3.3);
      auto textile=mix(RGB(0xfffcff),RGB(0xceabe0),c);
      textile=mix(textile,RGB(0x6a427c),.76*ink(abs(t),1.26));
      auto lock=mix(RGB(0x764f8e),RGB(0xd0abe5),.09+.63*edge(-.61,12.,delta));
      auto joined=mix(textile,lock,edge(-.64,.63,delta));
      joined=mix(joined,RGB(0x46204e),ink(abs(delta),1.89));
      pass=mix(pass,joined,weight);
      if(weight>.14)alpha=255;
   }
   // Preserve the unchanged highlights visible beyond the approved hem.
   if(x>479&&y>500&&y<625){
      double lockWeight=edge(531.,566.,y)*edge(-.76,-6.8,d)*edge(2.,11.,x-seam)*edge(0.,-5.,hand);
      if(y>574)pass=mix(pass,old,lockWeight*.82*edge(574.,603.,y));
   }
   clean.p[idx]=pass.pix(alpha);
 }
}
}
