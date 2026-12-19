#include "finish.h"
using namespace Lift;
int main(int argc,char**argv){
 Session s;Stage stage;setStage(stage);ClothTone color(stage);
 Cel refs(L"front/L/30.png");bool sample=argc==1;
 vector<int> frames;
 if(sample)frames={30,31,34,38,42,46,51,55,59,64,69,74};
 else {int low=atoi(argv[1]),hi=atoi(argv[2]);check(low>=31&&hi<=74&&low<=hi,"range");for(int f=low;f<=hi;++f)frames.push_back(f);}
 if(sample)stage.clean.save(L"check/reach/under.png");
 Cel layout(4*235*2,3*286*2,0xff292239);
 int k=0;
 for(int n:frames){
   Exposure a(n); CanvasShader w(stage,a);
   Cel c=w.paint();color.grade(w,c);
   Finish pass(a);
   c=pass.draw(move(c),stage.original);
   wchar_t file[92];swprintf(file,92,L"check/reach/L%02d.png",n);c.save(file);
   if(sample)showGrid(layout,(n==30?refs:c),k%4*470,k/4*572,428,328,234,285,2);
   if(n%4==0||n==31||n==74){printf("L%02d done\n",n);fflush(stdout);}
   k++;
 }
 if(sample)layout.save(L"check/reach/proof.png");return 0;
}
