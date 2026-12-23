#pragma once
#include "environment_view.hpp"
#include "coop_peer_view.hpp"
#include "oxrmp/campaign.hpp"
namespace oxrmp::coop_map {
// Presentation only: never registers a MapManager spot or creates a guest task.
// Draw an amber roof symbol using the existing HUD shader and the map's own transform.
inline void draw_shelter(CUICustomMap& map,ui_shader& shader,const peer_view::Frame& f,bool round,bool pda){
    auto target=environment_view::shelter_target(f.epoch);
    if(!target||target->first!=campaign_level_id(std::string("openxray16:")+map.MapName().c_str()))return;
    const auto& pt=target->second;auto uv=map.ConvertRealToLocal({float(pt[0])*.01f,float(pt[2])*.01f},true);
    Fvector2 origin;map.GetAbsolutePos(origin);const float x=uv.x+origin.x,y=uv.y+origin.y;
    auto bounds=map.WorkingArea();
    if(pda){Frect rect;map.GetAbsoluteRect(rect);bounds.x1=std::max(bounds.x1,rect.x1);bounds.x2=std::min(bounds.x2,rect.x2);
        bounds.y1=std::max(bounds.y1,rect.y1);bounds.y2=std::min(bounds.y2,rect.y2);}
    const float k=UI().get_current_kx();
    if(!peer_view::inside({bounds.x1,bounds.y1,bounds.x2,bounds.y2},round,k,x,y,6*k,6))return;
    if(!shader->inited())shader->create("hud" DELIMITER "crosshair");
    if(!shader->inited()||!GEnv.UIRender)return;
    const float sx=float(Device.dwWidth)/UI_BASE_WIDTH,sy=float(Device.dwHeight)/UI_BASE_HEIGHT;
    auto& renderer=*GEnv.UIRender;renderer.SetShader(*shader);
    renderer.StartPrimitive(12,IUIRender::ptTriList,UI().m_currentPointType);
    auto point=[&](float dx,float dy,u32 col){renderer.PushPoint((x+dx*k)*sx,(y+dy)*sy,0,col,0,0);};
    auto triangle=[&](float ax,float ay,float bx,float by,float cx,float cy,u32 c){
        point(ax,ay,c);point(bx,by,c);point(cx,cy,c);
    };
    triangle(-6,1,0,-6,6,1,0xff402710u);triangle(-4.7f,0,0,-4.7f,4.7f,0,0xffffbf58u);
    triangle(-3.5f,1,3.5f,1,-3.5f,5,0xffffbf58u);triangle(3.5f,1,3.5f,5,-3.5f,5,0xffffbf58u);
    renderer.FlushPrimitive();
}
}
