#pragma once
#include <array>
#include <cstddef>

namespace oxrmp::coop_menu::layout {
// CoP UI coordinates are always 1024x768, even at 794x596 or 1920x1080.
// Aspect compensation keeps the same readable physical width relative to
// the screen height rather than stretching an already wide modal.
struct Rect { float x{},y{},w{},h{}; };
constexpr float base_w=1024.f,base_h=768.f;
constexpr float clamp(float x,float low,float high){return x<low?low:x>high?high:x;}
constexpr bool inside(Rect a,Rect b){return a.w>0&&a.h>0&&a.x>=b.x&&a.y>=b.y&&a.x+a.w<=b.x+b.w+.01f&&a.y+a.h<=b.y+b.h+.01f;}
constexpr bool overlap(Rect a,Rect b){return a.x<b.x+b.w-.01f&&b.x<a.x+a.w-.01f&&a.y<b.y+b.h-.01f&&b.y<a.y+a.h-.01f;}
struct Geometry {
    Rect panel, title, subtitle, shared, mode, ip_label,port_label,ip,port,nick_label,nick,apply,nick_hint;
    Rect world,aux,map,help,status,admission,admission_buttons,actions,latency,keys;
    float gap{};
    constexpr Rect split(Rect row,unsigned i,unsigned n)const {
        const float width=(row.w-gap*float(n-1))/float(n);
        return {row.x+(width+gap)*float(i),row.y,width,row.h};
    }
};
constexpr Geometry geometry(float width,float height,bool settings,bool auxiliary,bool admission){
    const float aspect=width>0&&height>0?height*base_w/(width*base_h):1.f;
    const float k=clamp(aspect,.78f,1.f);
    const float panel_width=816.f*k, x=(base_w-panel_width)*.5f;
    Geometry g{};g.panel={x,18,panel_width,732};g.gap=12.f*k;
    const float left=x+32.f*k,w=panel_width-64.f*k;
    const auto row=[&](float y,float h){return Rect{left,y,w,h};};
    g.title=row(32,42);g.subtitle=row(78,25);
    float y=109;
    if(settings){g.shared=g.split(row(y,38),0,2);g.mode=g.split(row(y,38),1,2);y+=44;}
    const float right_width=w*.28f;
    const float left_width=w-right_width-g.gap, right_x=left+left_width+g.gap;
    g.ip_label={left,y,left_width,22};g.port_label={right_x,y,right_width,22};y+=27;
    g.ip={left,y,left_width,30};g.port={right_x,y,right_width,30};y+=36;
    g.nick_label={left,y,left_width,22};y+=27;
    g.nick={left,y,left_width,32};g.apply={right_x,y,right_width,32};y+=37;
    g.nick_hint=row(y,28);y+=32;
    g.world=row(y,46);y+=51;
    if(auxiliary){g.aux=row(y,40);y+=45;}
    g.map=row(y,40);y+=45;
    g.help=row(y,52);y+=57;
    g.status=row(y,56);y+=61;
    if(admission){g.admission=row(y,48);y+=53;g.admission_buttons=row(y,40);y+=45;}
    // Footer has its own rows; primary actions never overlap status/help,
    // even with the two live admission approval rows in the host panel.
    g.actions=row(626,42);g.latency=row(673,27);g.keys=row(705,30);
    if(!settings&&!admission){
        g.panel.h-=100.f;g.actions.y-=100.f;g.latency.y-=100.f;g.keys.y-=100.f;
        // Compact ordinary host/guest/continue panels; a new request
        // expands the original-style dialog to fit the comparison row.
        Rect* rows[]={&g.panel,&g.title,&g.subtitle,&g.shared,&g.mode,&g.ip_label,&g.port_label,&g.ip,&g.port,
            &g.nick_label,&g.nick,&g.apply,&g.nick_hint,&g.world,&g.aux,&g.map,&g.help,&g.status,
            &g.admission,&g.admission_buttons,&g.actions,&g.latency,&g.keys};
        for(auto* r:rows)if(r->w)r->y+=50.f;
    }
    return g;
}
constexpr bool valid(const Geometry& g){
    const Rect screen{0,0,base_w,base_h};
    if(!inside(g.panel,screen))return false;
    const std::array<Rect,22> cells{{g.title,g.subtitle,g.shared,g.mode,g.ip_label,g.port_label,g.ip,g.port,g.nick_label,g.nick,g.apply,g.nick_hint,
        g.world,g.aux,g.map,g.help,g.status,g.admission,g.admission_buttons,g.actions,g.latency,g.keys}};
    for(std::size_t n=0;n<cells.size();++n){
        if(!cells[n].w)continue;
        if(!inside(cells[n],g.panel))return false;
        for(std::size_t m=0;m<n;++m)if(cells[m].w&&overlap(cells[n],cells[m]))return false;
    }
    for(unsigned count=1;count<=3;++count)for(unsigned n=0;n<count;++n){
        const auto a=g.split(g.actions,n,count);if(!inside(a,g.actions))return false;
        for(unsigned m=0;m<n;++m)if(overlap(a,g.split(g.actions,m,count)))return false;
    }
    return true;
}
static_assert(valid(geometry(794,596,false,true,true)),"4:3 host approval modal must fit");
static_assert(valid(geometry(794,596,true,true,false)),"4:3 settings + local probe must fit");
static_assert(valid(geometry(1920,1080,false,true,true)),"widescreen host approval modal must fit");
static_assert(valid(geometry(1280,720,false,true,false)),"widescreen guest modal must fit");
static_assert(valid(geometry(640,480,false,false,false)),"legacy 4:3 create modal must fit");
}
