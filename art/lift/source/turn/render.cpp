#include "sculpt.h"
using namespace Lift;
int main(){
    Session session;
    Study study;
    for(int n=16;n<=30;++n){
        auto image=study.draw(n);
        wchar_t file[64]; swprintf(file,64,L"check/L%02d.png",n);
        image.save(file);
    }
}
