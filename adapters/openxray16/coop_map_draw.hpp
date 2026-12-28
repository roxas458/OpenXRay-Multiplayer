#pragma once
// Included from pinned UIMap.cpp. No MapManager registration, actor ID, retail
// texture or global font queue. Draw above this map but below overlapping UI.
#include "coop_peer_view.hpp"
#include "host_checkpoint_map.hpp"
#include "shelter_map.hpp"
#include <charconv>
namespace oxrmp::coop_map {
using peer_view::Clip;
inline void draw(CUICustomMap& map,ui_shader& shader,bool round,bool pda) {
    auto f=peer_view::mailbox().read();
    const auto* level=map.MapName().c_str();
    if(!level||!Device.dwWidth||!Device.dwHeight||!GEnv.UIRender)return;
    const bool ordinary=peer_view::current(f,level);
    const auto marks=host_checkpoint_map::view(level,Device.dwFrame);
    if(ordinary)draw_shelter(map,shader,f,round,pda);
    if((!ordinary||!f.count)&&std::none_of(marks.begin(),marks.end(),[](const auto& m){return m.has_value();}))return;
    const Frect clip=map.WorkingArea();
    Clip c{clip.x1,clip.y1,clip.x2,clip.y2};
    Fvector2 origin;map.GetAbsolutePos(origin);
    Frect abs;map.GetAbsoluteRect(abs);
    const float k=UI().get_current_kx();
    const float sx=float(Device.dwWidth)/UI_BASE_WIDTH,sy=float(Device.dwHeight)/UI_BASE_HEIGHT;
    if(!(k>0.f && sx>0.f && sy>0.f))return;
    if(pda){c.x1=std::max(c.x1,abs.x1);c.y1=std::max(c.y1,abs.y1);c.x2=std::min(c.x2,abs.x2);c.y2=std::min(c.y2,abs.y2);}
    auto now=peer_view::Clock::now();
    const auto draw_peer=[&](const peer_view::Peer& peer){
        if(!peer_view::fresh(peer,now,2000))return;
        const auto uv=map.ConvertRealToLocal({peer.pos[0],peer.pos[2]},true);
        const float x=uv.x+origin.x,y=uv.y+origin.y;
        if(!peer_view::inside(c,round,k,x,y,4.f*k,4.f))return;
        if(!shader->inited())shader->create("hud" DELIMITER "crosshair");
        if(!shader->inited())return;
        GEnv.UIRender->SetShader(*shader);
        // Up to 21 little 3x5 glyphs plus two diamonds, one draw per peer.
        GEnv.UIRender->StartPrimitive(21*15*6+30,IUIRender::ptTriList,UI().m_currentPointType);
        auto point=[&](float a,float b,u32 col){GEnv.UIRender->PushPoint(a*sx,b*sy,0,col,0,0);};
        auto quad=[&](float l,float t,float r,float b,u32 col){
            point(l,t,col);point(r,t,col);point(l,b,col);point(r,t,col);point(r,b,col);point(l,b,col);
        };
        auto diamond=[&](float size,u32 col){
            point(x,y-size,col);point(x+size*k,y,col);point(x,y+size,col);
            point(x,y-size,col);point(x,y+size,col);point(x-size*k,y,col);
        };
        const u32 col=peer_view::color(peer.id);
        diamond(4.f,0xff172427u); diamond(2.8f,col);
        char digits[24]={'P'};
        const auto end=std::to_chars(digits+1,digits+sizeof(digits),peer.id).ptr;
        const auto n=static_cast<int>(end-digits);
        const float cell=1.35f,w=(4.f*float(n)-1.f)*cell*k,h=5.f*cell;
        float start=x+5.f*k,top=y-h*.5f;
        auto fits=[&](){return peer_view::inside(c,round,k,start+w*.5f,top+h*.5f,w*.5f+k,h*.5f+1.f);};
        if(!fits())start=x-5.f*k-w;
        if(fits()){
            quad(start-k,top-1.f,start+w+k,top+h+1.f,0xc2182327u);
            constexpr unsigned glyphs[][5]={{7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
                                           {7,4,7,1,7},{7,4,7,5,7},{7,1,2,2,2},{7,5,7,5,7},{7,5,7,1,7},{7,5,7,4,4}};
            for(int j=0;j<n;++j){const auto& glyph=glyphs[j==0?10:digits[j]-'0'];
                for(int row=0;row<5;++row)for(int bit=0;bit<3;++bit)if(glyph[row]&(4u>>bit)){
                    const float l=start+float(j*4+bit)*cell*k,t=top+float(row)*cell;
                    quad(l,t,l+cell*k,t+cell,col);
                }
            }
        }
        GEnv.UIRender->FlushPrimitive();
    };
    if(ordinary)for(std::size_t i=0;i<f.count;++i)draw_peer(f.peers[i]);
    for(const auto& mark:marks)if(mark)draw_peer(*mark);
}
}
