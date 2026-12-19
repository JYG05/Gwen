#pragma once
#include "menu-art.h"
#include "codex-menu.h"

// Keep item availability, check marks, commands and labels in App::buildMenu.
// Every popup (including the tray) uses exactly the same HMENU snapshot.
namespace GwenMenu {
struct Entry {
    HMENU child=nullptr;
    int id=0;
    bool separator=false,checked=false,enabled=false;
    std::wstring name,hint;
    MenuGlyph mark=MenuGlyph::None;
    float y=0,height=0;
    bool selectable()const{return !separator&&enabled&&(child||id>0);}
    float center()const{return y+height*.5f;}
};
inline MenuGlyph iconFor(int id,bool hidden){
    if(projectRow(id))return MenuGlyph::Folder;
    if(threadRow(id))return MenuGlyph::Working;
    if(id>=Sequence1&&id<Sequence1+Review::count)return MenuGlyph::Number;
    switch(id){
    case StandStill:return MenuGlyph::Stand;
    case Pet:return MenuGlyph::Face;
    case ReadNow:return MenuGlyph::Book;
    case Doze:return MenuGlyph::Moon;
    case Ring:return MenuGlyph::Bell;
    case PlayAll:return MenuGlyph::Play;
    case EndDemo:return MenuGlyph::Stop;
    case Pin:return MenuGlyph::Pin;
    case Reset:return MenuGlyph::Reset;
    case Hide:return hidden?MenuGlyph::Eye:MenuGlyph::Hide;
    case Quit:return MenuGlyph::Quit;
    case AddTask:return MenuGlyph::Plus;
    case Done:return MenuGlyph::Done;
    case Stop:return MenuGlyph::Cancel;
    case ChoosePid:return MenuGlyph::Pulse;
    case Timer25:case Timer50:return MenuGlyph::Timer;
    case Clear:return MenuGlyph::Clear;
    case RefreshSky:return MenuGlyph::Refresh;
    case RaiseSky:return MenuGlyph::Orb;
    case 0:return MenuGlyph::Info;
    default:return MenuGlyph::None;
    }
}
inline MenuGlyph branchIcon(UINT first){
    switch(first){
    case Sequence1:return MenuGlyph::Play;
    case StandStill:return MenuGlyph::Face;
    case PinsHeading:return MenuGlyph::Jobs;
    case Size1:return MenuGlyph::Size;
    case Delay10:return MenuGlyph::Moon;
    case Sky01:return MenuGlyph::Stars;
    default:return MenuGlyph::None;
    }
}

struct Panel {
    std::vector<Entry> rows;
    std::wstring status;
    float width=292,height=0,scale=1;
    int hot=-1,x=0,y=0;
    bool main=false;
    // Shadow is outside the clickable area and never captures a menu action.
    static constexpr int shadow=16;
    int px(float dp)const{return int(std::lround(dp*scale));}
    int w()const{return px(width);}
    int h()const{return px(height);}
    int pad()const{return px(shadow);}
    RECT bounds()const{return RECT{x,y,x+w(),y+h()};}
    POINT origin()const{return POINT{x-pad(),y-pad()};}
    bool inside(POINT p)const{
        auto b=bounds();if(!PtInRect(&b,p))return false;
        int r=px(main?19.f:17.f);
        int dx=std::max({0,int(b.left+r-p.x),int(p.x-b.right+r)});
        int dy=std::max({0,int(b.top+r-p.y),int(p.y-b.bottom+r)});
        return dx*dx+dy*dy<=r*r;
    }
    int find(POINT p)const{
        if(!inside(p))return -1;
        for(int i=0;i<int(rows.size());++i){
            auto& e=rows[i];
            if(p.y-y>=px(e.y)&&p.y-y<px(e.y+e.height))
                return e.selectable()?i:-1;
        }
        return -1;
    }
    int next(int from,int step)const{
        int n=int(rows.size());
        if(from<0&&step<0)from=0;
        for(int k=0;k<n;++k){
            from=(from+step+n)%n;
            if(rows[from].selectable())return from;
        }
        return -1;
    }
    bool read(HMENU menu,bool top,bool hidden,const std::wstring& subhead=L""){
        if(!menu)return false;
        rows.clear();hot=-1;main=top;status=subhead;
        int count=GetMenuItemCount(menu);
        auto first=GetMenuItemID(menu,0);
        width=top?292.f:(first==Size1||first==Delay10?174.f:
              first==PinsHeading?306.f:first==Sky01?258.f:first==StandStill?208.f:228.f);
        float at=top?69.f:7.f;
        for(int i=0;i<count;++i){
            // The disabled title and its divider are painted by the profile header.
            if(top&&i<2)continue;
            MENUITEMINFOW info{sizeof(info)};wchar_t text[512]{};
            info.fMask=MIIM_FTYPE|MIIM_STRING|MIIM_ID|MIIM_STATE|MIIM_SUBMENU;
            info.dwTypeData=text;info.cch=511;
            if(!GetMenuItemInfoW(menu,i,TRUE,&info))return false;
            Entry e;
            e.child=info.hSubMenu;e.id=e.child?0:int(info.wID);
            e.enabled=!(info.fState&(MFS_GRAYED|MFS_DISABLED));
            e.checked=bool(info.fState&MFS_CHECKED);
            e.separator=bool(info.fType&MFT_SEPARATOR);
            e.y=at;e.height=e.separator?11.f:heading(e.id)?28.f:e.id==NewChat?37.f:34.f;
            at+=e.height;
            if(!e.separator){
                e.name=text;
                auto tab=e.name.find(L'\t');
                if(tab!=std::wstring::npos){e.hint=e.name.substr(tab+1);e.name.resize(tab);}
                if(projectRow(e.id)||threadRow(e.id)){
                    size_t amp=0;
                    while((amp=e.name.find(L"&&",amp))!=std::wstring::npos)e.name.erase(amp++,1);
                }
                if(!top&&first==StandStill){
                    auto n=e.name.find(L"    ");
                    if(n!=std::wstring::npos)e.name.erase(0,n+4);
                }
                e.mark=e.child?branchIcon(GetMenuItemID(e.child,0)):iconFor(e.id,hidden);
            }
            rows.push_back(std::move(e));
        }
        height=at+(top?8.f:7.f);
        return !rows.empty();
    }
    void position(POINT p,const RECT& work,float dpiScale){
        float sw=float(work.right-work.left),sh=float(work.bottom-work.top);
        // Reserve room for the widest submenu. Close to mid-screen on
        // narrow displays neither side of the cursor always has enough room.
        constexpr float widestChild=306.f;
        scale=std::min({dpiScale,(sw-12)/(width+widestChild+3.f),(sh-8)/height});
        x=p.x+w()+4<=work.right?p.x:p.x-w();
        y=p.y+h()+4<=work.bottom?p.y:p.y-h();
        x=std::clamp(x,int(work.left+4),int(work.right-4)-w());
        int leftLimit=int(work.left)+4+px(widestChild)+px(3.f);
        int rightLimit=int(work.right)-4-w()-px(widestChild)-px(3.f);
        if(x>rightLimit&&x<leftLimit)x=x-rightLimit<leftLimit-x?rightLimit:leftLimit;
        y=std::clamp(y,int(work.top+4),int(work.bottom-4)-h());
    }
    void beside(const Panel& parent,int row,const RECT& work){
        scale=parent.scale;
        int gap=px(3);
        int right=parent.x+parent.w()+gap,left=parent.x-gap-w();
        bool useRight=right+w()<=work.right-4||
                      (left<work.left+4&&work.right-right>parent.x-work.left);
        x=std::clamp(useRight?right:left,int(work.left+4),int(work.right-4)-w());
        y=parent.y+px(parent.rows[row].y-7.f);
        y=std::clamp(y,int(work.top+4),int(work.bottom-4)-h());
    }
    void paint(G::Graphics& g,const Typography& fonts,const Avatar& avatar)const{
        g.SetSmoothingMode(G::SmoothingModeAntiAlias);
        g.SetInterpolationMode(G::InterpolationModeHighQualityBicubic);
        g.SetTextRenderingHint(G::TextRenderingHintAntiAliasGridFit);
        g.SetPixelOffsetMode(G::PixelOffsetModeHalf);
        g.TranslateTransform(float(pad()),float(pad()));
        g.ScaleTransform(scale,scale);
        float radius=main?19.f:17.f;
        for(int i=12;i>=1;--i){
            float spread=float(i);
            unsigned a=i>=8?1:i>=4?2:3;
            rounded(g,-spread,3-spread,width+spread*2,height+spread*2,
                    radius+spread,(a<<24)|0x00181a20);
        }
        rounded(g,0,0,width,height,radius,panelFace);
        rounded(g,.38f,.38f,width-.76f,height-.76f,radius-.38f,0xffd9dade,.76f);
        auto rule=[&](float cy){
            G::SolidBrush b{G::Color(divider)};
            float line=std::max(1,px(.85f))/scale;
            g.FillRectangle(&b,17.f,px(cy)/scale,width-34.f,line);
        };
        if(main){
            if(avatar.image)g.DrawImage(avatar.image.get(),G::RectF(14.f,19.f,26.f,26.f));
            else drawMark(g,MenuGlyph::Stars,27,32,stroke);
            fonts.draw(g,L"Gwen",44,23,width-64,15.2f,ink,false,true);
            fonts.draw(g,status,44,41,width-60,12.9f,secondary);
            rule(62);
        }
        for(int i=0;i<int(rows.size());++i){
            const auto& e=rows[i];
            const float cy=e.center();
            if(e.separator){rule(cy);continue;}
            const bool over=hot==i&&e.selectable();
            if(over)rounded(g,8,e.y+.25f,width-16,e.height-.5f,14.f,hover);
            if(heading(e.id)){
                unsigned label=over?ink:0xff6e7076;
                fonts.draw(g,e.name,17,cy,width-86,12.7f,label);
                fonts.draw(g,e.hint,width-(e.enabled?92:71),cy,54,12.5f,label,true);
                if(e.enabled)drawMark(g,MenuGlyph::Arrow,width-24,cy,label);
                continue;
            }
            if(e.id==EmptyPins||e.id==EmptyLive){
                fonts.draw(g,e.name,17,cy,width-34,13.5f,secondary);
                continue;
            }
            if(e.id==NewChat){
                fonts.draw(g,e.name,17,cy,width-64,14.5f,ink);
                drawMark(g,MenuGlyph::Compose,width-26.5f,cy,over?ink:stroke);
                continue;
            }
            const bool note=!e.child&&e.id==0;
            const auto symbol=!e.enabled?muted:over?ink:stroke;
            const auto label=!e.enabled?muted:ink;
            bool selectRow=e.mark==MenuGlyph::None;
            float left=selectRow?37.f:44.f;
            float right=width-17.f;
            if(e.mark==MenuGlyph::Number){
                fonts.draw(g,std::to_wstring(e.id-Sequence1+1),22.3f,cy,17,14.4f,secondary);
            }else if(selectRow){
                if(e.checked)drawMark(g,MenuGlyph::Check,22.5f,cy,ink);
            }else{
                drawMark(g,e.mark,26.5f,cy,symbol);
            }
            if(e.child||(!selectRow&&e.checked)){
                drawMark(g,e.child?MenuGlyph::Arrow:MenuGlyph::Check,width-26.5f,cy,
                         e.child?secondary:label);
                right-=24;
            }
            if(!e.hint.empty()){
                float hintWidth=std::min(104.f,std::max(43.f,float(e.hint.size())*13.4f+5.f));
                fonts.draw(g,e.hint,right-hintWidth,cy,hintWidth,13.2f,secondary,true);
                right-=hintWidth+6;
            }
            fonts.draw(g,e.name,left,cy,right-left,note?12.4f:14.5f,label);
        }
    }
};
}
