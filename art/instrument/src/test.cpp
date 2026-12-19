#include <iostream>
#include <cassert>
#include "geometry.h"
using namespace Orb;
using namespace std;
int main(){
    double worst=0;
    for(int i=0;i<3;i++)for(int k=0;k<7200;k++)for(int p=-4;p<=4;p++){
        double t=k*pi/3600.,q=p/4.;
        double x=(axisX+q*width)*sin(t),y=-(axisY+q*widthY)*cos(t);
        Band b(x*cr[i]-y*sr[i],x*sr[i]+y*cr[i],i);
        worst=max(worst,abs(b.q-q));
    }
    cout<<"max ellipse field error "<<worst<<endl;
    assert(worst<1e-10);
    // Count sign changes of the projected radii, independently of the depth test.
    auto radius=[](double t,int i){return 1/sqrt(sq(sin(t-i*pi/3)/axisX)+sq(cos(t-i*pi/3)/axisY));};
    for(int i=0;i<3;i++){
        int j=(i+1)%3,changes=0;
        auto diff=[&](int k){
            double t=(k+.5)*pi/3600.;
            return radius(t,i)-radius(t,j);
        };
        for(int p=0;p<7200;p++)changes+=diff(p)*diff(p+1)<0;
        assert(changes==4);
    }
    double minGap=10; unsigned long long pairs=0; int triple=0;
    for(int y=0;y<3600;y++)for(int x=0;x<3600;x++){
        const double X=(x+.5)/800.-2.25,Y=(y+.5)/800.-2.25;
        Band v[3]={{X,Y,0},{X,Y,1},{X,Y,2}};
        if(v[0].inside()&&v[1].inside()&&v[2].inside())triple++;
        for(int i=0;i<3;i++){
            int j=(i+1)%3;
            if(!v[i].inside()||!v[j].inside())continue;
            pairs++;minGap=min(minGap,abs(v[j].z-v[i].z)-v[i].h-v[j].h);
        }
    }
    cout<<"overlap samples "<<pairs<<" triple overlap "<<triple<<" smallest z gap "<<minGap<<" min orb clearance "<<axisX-width-jewelR<<endl;
    assert(pairs>0 && minGap>0 && triple==0 && (axisX-width)>jewelR);
    // The original clockwise A4 order is front then back. A=Astra, B=Sol, C=Luna.
    const char* known[]={"BC","BA","CA","CB","AB","AC"};
    for(int k=1;k<=12;k++){
        double t=k*pi/6, r=radius(t,known[k%6][0]-65), X=r*sin(t),Y=-r*cos(t);
        Band v[3]={{X,Y,0},{X,Y,1},{X,Y,2}};
        int front=nearest(v),back=-1;assert(front>=0);
        for(int i=0;i<3;i++)if(i!=front&&v[i].inside())back=i;
        assert(back>=0&&abs(v[front].q)<1e-8&&abs(v[back].q)<1e-8);
        assert(v[front].bottom>v[back].top);
        assert(abs(v[front].z-v[back].z-r3*lift)<1e-10);
        cout<<k<<"h  "<<(k%2?"outer":"inner")<<"  "<<char(65+front)<<" > "<<char(65+back)<<endl;
        assert(front==known[k%6][0]-65&&back==known[k%6][1]-65);
    }
    cout<<"all crossings OK"<<endl;
}
