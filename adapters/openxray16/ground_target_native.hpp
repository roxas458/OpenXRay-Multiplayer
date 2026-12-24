#pragma once
#include "ground_target.hpp"
#include "peer_identity_transport.hpp"
#include "dialogue_hud.hpp"
#include "oxrmp/ground_loot.hpp"
#include "oxrmp/snapshot_slot.hpp"
namespace oxrmp::ground_target_native {
using Clock=std::chrono::steady_clock;
struct Visible : ground_target::Row { std::uint64_t section{}; };
struct Label : ground_target::Row { std::string name,nickname; };
struct Frame {Clock::time_point at{};bool ru=false;std::vector<Label> rows;};
// No game objects, mesh pointers, stock IDs or interactive commands enter the HUD.
struct Pick {std::shared_ptr<const Frame> seen;std::size_t index;};
inline SnapshotSlot<Frame>& frame(){static SnapshotSlot<Frame> s;return s;}
inline SnapshotSlot<Pick>& pick(){static SnapshotSlot<Pick> s;return s;}
inline void clear(){frame().store({});pick().store({});}
inline void publish(const std::vector<Visible>& meshes,Clock::time_point now){
    if(meshes.empty()){clear();return;}
    auto f=std::make_shared<Frame>();f->at=now;f->ru=dialogue_hud::russian();
    f->rows.reserve(meshes.size());
    for(const auto& v:meshes){
        const char* section=ground_loot::local_section(v.section);if(!section)continue;
        Label row;static_cast<ground_target::Row&>(row)=v;row.name=section;
        if(pSettings&&pSettings->section_exist(section)&&pSettings->line_exist(section,"inv_name")){
            auto key=pSettings->r_string(section,"inv_name");if(key&&*key){
                const auto localized=StringTable().translate(key);
                auto name=dialogue_view::label(localized.c_str(),f->ru,96);
                if(!name.empty()&&name!=key)row.name=std::move(name);
            }
        }
        row.nickname=native::peer_name(v.owner);if(row.nickname.empty())row.nickname="P"+std::to_string(v.owner);
        f->rows.push_back(std::move(row));
    }
    frame().store(std::move(f));
}
inline void choose(float stock_range){
    auto f=frame().load();if(!f||Clock::now()-f->at>std::chrono::milliseconds(350)||
       !g_pGameLevel||!g_actor||Level().CurrentEntity()!=g_actor){pick().store({});return;}
    const auto eye=Device.vCameraPosition,dir=Device.vCameraDirection;
    auto h=ground_target::nearest(f->rows,{eye.x,eye.y,eye.z},{dir.x,dir.y,dir.z},stock_range);
    if(h){collide::rq_result block{};
        if(!Level().ObjectSpace.RayPick(eye,dir,h->distance+.01f,collide::rqtBoth,block,g_actor)){
            pick().store(std::make_shared<Pick>(Pick{std::move(f),h->index}));return;
        }
    }
    pick().store({});
}
inline bool draw(CGameFont* font,std::uint32_t color){
    auto p=pick().load();if(!font||!p||!p->seen||p->seen!=frame().load()||
       Device.Paused()||Clock::now()-p->seen->at>std::chrono::milliseconds(350))return false;
    const auto& row=p->seen->rows[p->index];const bool ru=p->seen->ru;
    auto item=dialogue_view::for_font(row.name,font->IsMultibyte(),ru);
    auto owner=dialogue_view::for_font(row.nickname,font->IsMultibyte(),true);
    auto tip=dialogue_view::for_font(ru?"\xd0\xa7\xd1\x83\xd0\xb6\xd0\xbe\xd0\xb9\x20\xd0\xbf\xd1\x80\xd0\xb5\xd0\xb4\xd0\xbc\xd0\xb5\xd1\x82\x20\xc2\xb7\x20\xd0\xbf\xd0\xbe\xd0\xb4\xd0\xb1\xd0\xbe\xd1\x80\x20\xd0\xbd\xd0\xb5\xd0\xb4\xd0\xbe\xd1\x81\xd1\x82\xd1\x83\xd0\xbf\xd0\xb5\xd0\xbd":"Other player's item - cannot pick up",font->IsMultibyte(),ru);
    font->SetColor(subst_alpha(color,255));font->OutNext("%s (%s)",item.c_str(),owner.c_str());font->OutNext("%s",tip.c_str());return true;
}
}
