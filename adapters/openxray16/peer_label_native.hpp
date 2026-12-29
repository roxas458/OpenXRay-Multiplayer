#pragma once
#include "peer_identity_native.hpp"
#include "peer_aim.hpp"
#include "oxrmp/snapshot_slot.hpp"
#include "oxrmp/observer_control.hpp"
#include "visual_proxy.hpp"
#include "character_community.h"
#include "character_info.h"
#include "npc_community_native.hpp"

namespace oxrmp::peer_label {
using Clock=std::chrono::steady_clock;
// id is a frame-local pick index, never a native grant or ordinary player ID.
struct Row {std::uint64_t id{};ActorBounds bounds{};std::string nick,role;std::optional<observer_control::Lease> lease;lifetime::Mark native_role;};
struct ManagedLabel{observer_control::Lease lease;lifetime::Mark role;ActorBounds bounds;std::string nick;std::uint64_t community{};};
inline bool live(const Row& row){return !row.lease||(row.lease->alive()&&row.native_role.alive());}
struct Frame {std::vector<Row> rows;std::uint64_t epoch{};Clock::time_point at{};bool ru=false;};
struct Pick{std::uint64_t id{},epoch{};std::shared_ptr<const Frame> source;};
inline SnapshotSlot<Frame>& frame(){static SnapshotSlot<Frame> s;return s;}
inline SnapshotSlot<Pick>& pick(){static SnapshotSlot<Pick> s;return s;}
struct Catalog{std::uint64_t epoch{};bool ru=false;std::map<std::uint64_t,std::string> labels;};
inline Catalog& catalog(){static Catalog c;return c;}
inline void clear(){frame().store({});pick().store({});catalog()={};}
inline std::uint64_t local_faction(CActor& a){
    auto index=a.CharacterInfo().Community().index();if(index<0)return 0;
    const auto* row=CHARACTER_COMMUNITY::GetByIndex(index,true);
    return row&&row->id.c_str()?section_id(row->id.c_str()):0;
}
inline void capture(CActor& actor,const std::vector<ManagedLabel>& managed={}){
    const auto epoch=native::connection_epoch();const bool ru=dialogue_hud::russian();
    native::publish_identity({identity_native::desired(),local_faction(actor)});
    auto f=std::make_shared<Frame>();f->epoch=epoch;f->ru=ru;f->at=Clock::now();
    auto& cat=catalog();
    if(cat.epoch!=epoch||cat.ru!=ru){
        cat=Catalog{};cat.epoch=epoch;cat.ru=ru;
        // Only use our own installed/localized community table as display data.
        if(actor.CharacterInfo().Community().index()>=0)for(int i=0;i<256;++i){
            const auto* row=CHARACTER_COMMUNITY::GetByIndex(i,true);if(!row)break;
            if(!row->id.c_str())continue;
            const auto key=section_id(row->id.c_str());auto raw=StringTable().translate(row->id);
            if(!key||!raw.c_str()||!xr_strcmp(raw.c_str(),row->id.c_str()))continue;
            std::string text=dialogue_view::label(raw.c_str(),ru,96);
            if(!cat.labels.emplace(key,std::move(text)).second)cat.labels[key].clear();
        }
    }
    const auto identities=native::peer_identities();
    const auto& actors=visual::actors().entries();
    for(const auto& v:native::visible()){
        const auto i=actors.find(v.id);
        if(!v.id||!std::isfinite(v.pose_age_s)||v.pose_age_s<0||v.pose_age_s>0.6||!v.health||
            i==actors.end()||!i->second.actor->has_visual())continue;
        Row row{f->rows.size()+1,i->second.actor->bounds(),native::peer_name(v.id),{}};
        auto id=identities.find(v.id);
        if(id!=identities.end()){auto it=cat.labels.find(id->second.faction);if(it!=cat.labels.end())row.role=it->second;}
        if(row.role.empty())row.role=ru?"\xD0\x98\xD0\xB3\xD1\x80\xD0\xBE\xD0\xBA":"Player";
        f->rows.push_back(std::move(row));
    }
    // Separate actual native managed bodies, not ordinary Ready roster
    // identities. Caller proves same current step and rendered mesh first.
    for(const auto& actual:managed){
        if(!actual.lease.alive()||!actual.role.alive()||!actual.bounds.valid())continue;
        const std::string companion=ru?"\xd0\x9d\xd0\xb0\xd0\xbf\xd0\xb0\xd1\x80\xd0\xbd\xd0\xb8\xd0\xba":"Companion";
        const auto faction=npc_community_native::label(actual.community,ru);
        Row row{f->rows.size()+1,actual.bounds,actual.nick,faction.empty()?companion:faction,actual.lease,actual.role};
        if(row.nick.empty()){row.nick=companion;if(faction.empty())row.role.clear();}
        f->rows.push_back(std::move(row));
    }
    frame().store(std::move(f));
}
inline void choose(float stock_range){
    auto f=frame().load();
    if(!f||f->rows.empty()||Clock::now()-f->at>std::chrono::milliseconds(400)||!g_actor||Level().CurrentEntity()!=g_actor){
        pick().store({});return;
    }
    const auto eye=Device.vCameraPosition,dir=Device.vCameraDirection;
    std::vector<Row> active;active.reserve(f->rows.size());for(const auto& row:f->rows)if(live(row))active.push_back(row);
    auto h=peer_aim::nearest(active,{eye.x,eye.y,eye.z},{dir.x,dir.y,dir.z},stock_range);
    if(h.id){
        // HUD's transparent-material ray may skip fences/glass; the label must
        // never act like a through-wall marker. Include moving doors/NPCs.
        collide::rq_result blocker{};
        if(Level().ObjectSpace.RayPick(eye,dir,float(h.distance)+0.01f,collide::rqtBoth,blocker,g_actor))h={};
    }
    if(h.id)pick().store(std::make_shared<Pick>(Pick{h.id,f->epoch,f}));else pick().store({});
}
inline bool draw(CGameFont* font,std::uint32_t color){
    auto f=frame().load();auto p=pick().load();
    if(!font||!f||!p||p->source!=f||f->epoch!=p->epoch||Device.Paused()||Clock::now()-f->at>std::chrono::milliseconds(400))return false;
    for(const auto& r:f->rows)if(r.id==p->id&&live(r)){
        auto name=dialogue_view::for_font(r.nick,font->IsMultibyte(),true);
        auto role=dialogue_view::for_font(r.role,font->IsMultibyte(),f->ru);
        font->SetColor(subst_alpha(color,255));
        font->OutNext("%s",name.c_str());if(!role.empty())font->OutNext("%s",role.c_str());return true;
    }
    return false;
}
}
