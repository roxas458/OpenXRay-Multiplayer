#pragma once
#include "journal_view.hpp"
#include "oxrmp/snapshot_slot.hpp"
#include "xrEngine/GameFont.h"
#include "xrEngine/xr_input.h"
#include "xrUICore/ui_base.h"
#include <atomic>
#include <cmath>

namespace oxrmp::journal_view_native {

// Only the update/input owner mutates Writer. No engine object survives a draw.
// In particular an HUD reset does not leave us holding a shader or font pointer.
struct Writer { journal_view::Model model;bool hint=false,ru=false; };
inline Writer& state(){ static Writer w;return w; }
inline SnapshotSlot<Writer>& slot(){ static SnapshotSlot<Writer> s;return s; }
inline std::atomic_uint32_t& nav(){ static std::atomic_uint32_t v{6};return v; }
inline void publish(){
    if(!state().model.open()&&!state().hint){slot().store({});return;}
    slot().store(std::make_shared<const Writer>(state()));
}
inline bool visible(){return state().model.open();}
inline void clear(){
    auto& s=state();if(!s.model.book()&&!s.model.open()&&!s.hint)return;
    s=Writer{};nav().store(6,std::memory_order_relaxed);slot().store({});
}
inline void update(const JournalBook& b,bool russian){
    auto& s=state();const bool changed=s.model.update(b);
    if(changed||s.ru!=russian){s.ru=russian;publish();}
}
inline void hint(bool show,bool russian){
    auto& s=state();if(s.hint==show&&s.ru==russian)return;
    s.hint=show;s.ru=russian;publish();
}
inline journal_view::Action action(int key,bool alt){
    if(alt && key==SDL_SCANCODE_J)return journal_view::Action::toggle;
    switch(key){
        case SDL_SCANCODE_ESCAPE:return journal_view::Action::back;
        case SDL_SCANCODE_UP:return journal_view::Action::previous;
        case SDL_SCANCODE_DOWN:return journal_view::Action::next;
        case SDL_SCANCODE_PAGEUP:return journal_view::Action::page_up;
        case SDL_SCANCODE_PAGEDOWN:return journal_view::Action::page_down;
        case SDL_SCANCODE_HOME:return journal_view::Action::first;
        case SDL_SCANCODE_END:return journal_view::Action::last;
        case SDL_SCANCODE_RETURN:case SDL_SCANCODE_KP_ENTER:return journal_view::Action::details;
        default:return journal_view::Action::none;
    }
}
inline bool key(int keycode,bool alt){
    auto v=nav().load(std::memory_order_relaxed);
    if(!state().model.press(action(keycode,alt),v&0xffffu,v>>16))return false;
    publish();return true;
}
inline u32 color(journal_view::Ink ink){
    switch(ink){
        case journal_view::Ink::heading:return 0xfff0d7a1;
        case journal_view::Ink::meta:return 0xffa4bbb8;
        case journal_view::Ink::warning:return 0xfff3be8c;
        case journal_view::Ink::task:return 0xffe6e9dd;
        case journal_view::Ink::objective:return 0xffc7d4ca;
        case journal_view::Ink::focus:return 0xfff9f4dc;
        case journal_view::Ink::detail:return 0xffd0dbd9;
        case journal_view::Ink::hint:return 0xffb3c2b9;
    }
    return 0xffffffff;
}
// OXRMP_Alignment is an ADL-found free friend, not an imported engine
// member. Even an unoptimized xrGame build uses no new xrEngine.dll symbol.
// The read-only inline accessor returns the pinned
// font state. If inspected against an unpatched SDK, never guess or change it.
template<class F> auto alignment(F& f,int)->decltype(OXRMP_Alignment(f),int()) { return int(OXRMP_Alignment(f)); }
template<class F> int alignment(F&,long){return -1;}

inline void draw(IUIShader& shader){
    const auto data=slot().load();if(!data)return;
    CGameFont* f=UI().Font().pFontLetterica16Russian;
    if(!f||Device.dwWidth<160||Device.dwHeight<100||!GEnv.UIRender||!shader.inited())return;
    const bool open=data->model.open(),multi=f->IsMultibyte();const auto ru=data->ru;
    const float w=float(Device.dwWidth),h=float(Device.dwHeight);
    const float lh=std::max(11.f,f->CurrentHeight_()+3.f),pad=std::max(5.f,std::min(w,h)*.019f);
    const auto oldAlign=alignment(*f,0);const auto oldColor=f->GetColor();
    auto width=[&](std::string_view text){const auto bytes=journal_view::font_bytes(text,multi,ru);return f->SizeOf_(bytes.c_str());};
    float left=open?w*.11f:w*.12f, right=open?w*.89f:w*.75f;
    float top=open?h*.10f:h*.86f, bottom=open?h*.90f:std::min(h,top+lh+pad*2);
    const float available=(right-left-pad*2)*(oldAlign<0?.48f:1.f);
    const auto lines=std::size_t(std::max(1.f,std::floor((bottom-top-pad*2)/lh)));
    // Cache measured rows for stable frames. A weak owner cannot extend a
    // session or an old book. Reflow on font metrics, size or selection change.
    struct Layout {
        std::weak_ptr<const Writer> owner;float area=0,space=0,height=0;std::size_t rows=0;
        bool mb=false;journal_view::Page page;std::vector<std::string> bytes;
    };
    static thread_local Layout cache;
    float space=f->SizeOf_(" ");
    if(cache.owner.lock()!=data||cache.area!=available||cache.height!=lh||
       cache.rows!=lines||cache.space!=space||cache.mb!=multi){
        cache=Layout{};cache.owner=data;cache.area=available;cache.height=lh;cache.rows=lines;
        cache.space=space;cache.mb=multi;
        if(open)cache.page=journal_view::page(data->model,ru,available,lines,width);
        else if(data->hint){
            auto text=journal_view::fit(journal_view::tr(ru,"Alt+J: Host quest journal",u8"Alt+J: Журнал заданий хоста"),available,width);
            if(!text.empty())cache.page.lines.push_back({std::move(text),journal_view::Ink::hint});
        }
        for(const auto& l:cache.page.lines)cache.bytes.push_back(journal_view::font_bytes(l.text,multi,ru));
    }
    const auto& pg=cache.page;
    if(open)
        nav().store(std::uint32_t(std::min<std::size_t>(pg.nav_step,0xffff))|
                    (std::uint32_t(std::min<std::size_t>(pg.detail_last,0xffff))<<16),std::memory_order_relaxed);
    else if(!cache.bytes.empty()&&oldAlign>=0)
        right=std::min(right,left+pad*2+f->SizeOf_(cache.bytes[0].c_str()));
    if(pg.lines.empty())return;
    if(!open || !data->model.item())bottom=std::min(bottom,top+pad*2+lh*float(pg.lines.size()));
    const float x=oldAlign<0?(left+right)*.5f:left+pad;
    auto& render=*GEnv.UIRender;
    render.SetShader(shader);
    render.StartPrimitive(18,IUIRender::ptTriList,UI().m_currentPointType);
    auto quad=[&](float x1,float y1,float x2,float y2,u32 c){
        if(y2<=y1||x2<=x1)return;
        auto p=[&](float a,float b){render.PushPoint(a,b,0,c,0,0);};
        p(x1,y1);p(x2,y2);p(x1,y2);p(x1,y1);p(x2,y1);p(x2,y2);
    };
    quad(left,top,right,bottom,0xf013211f);
    quad(left,top,left+std::max(2.f,pad*.18f),bottom,0xffbda66f);
    float y=top+pad;
    for(const auto& l:pg.lines){
        if(l.ink==journal_view::Ink::focus){quad(left+pad*.65f,y-1,right-pad*.65f,y+lh-1,0xff405346);break;}
        y+=lh;
    }
    render.FlushPrimitive();
    if(oldAlign>=0)f->SetAligment(CGameFont::alLeft);
    y=top+pad;
    for(std::size_t i=0;i<pg.lines.size();++i){
        f->SetColor(color(pg.lines[i].ink));f->Out(x,y,"%s",cache.bytes[i].c_str());y+=lh;
    }
    // Called after UI().RenderFont(): native PDA text has already been
    // flushed below the panel. Submit our own font queue before returning.
    f->OnRender();
    if(oldAlign>=0)f->SetAligment(static_cast<CGameFont::EAligment>(oldAlign));
    f->SetColor(oldColor);
}
}
