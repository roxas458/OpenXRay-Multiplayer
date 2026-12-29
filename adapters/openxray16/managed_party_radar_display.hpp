#pragma once
#include "bounded_format.hpp"
#include "managed_party_radar.hpp"
#include "observer_action_display.hpp"
#include "oxrmp/endpoint.hpp"
#include <cstdio>

namespace oxrmp::managed_party_radar {
struct Row{Point point;bool host{};std::string nickname,marker;std::optional<std::array<std::int32_t,3>> world;};
using Rows=std::vector<Row>;
// Called only from the actual current managed Viewer owner frame, using the
// locally installed native body/ACK. Read the endpoint's fresh same-offer
// host and companion scenes; they are already scoped/withdrawable receipts.
// Do not use the interpolated visual model as a gameplay target or fall back
// to an ordinary roster player, local NPC or predicted position.
inline Rows capture(const Endpoint& peer,const bootstrap::Offer& verified,
                    const native_guest_actor::View& own,const native_guest_role::Frame& role,
                    const Fbox& bounds){
    namespace ng=native_guest_actor;namespace nr=native_guest_role;
    Rows rows;
    if(!ng::valid(own)||!own.body.health||!nr::valid(role)||role.op!=nr::Op::grant||
       !(verified.token==own.offer)||!(role.scope.token==own.offer)||role.scope.grant!=own.grant||
       role.scope.world!=own.world||role.scope.actor_sequence>own.sequence||
       !(role.scope.identity==ng::game_identity(own)))return rows;
    const auto inside=[&](const std::array<std::int32_t,3>& cm){
        return bounds.contains(Fvector().set(cm[0]*.01f,cm[1]*.01f,cm[2]*.01f));
    };
    if(!inside(own.body.position))return rows;
    const auto host=peer.npc_host_view(verified);
    if(host&&npc_scene::valid_host(host->actor)&&inside(host->actor.cm))
        rows.push_back({project(own.body.position,own.body.yaw,host->actor.cm),true,
                        peer.native_player_name(verified,0,host->actor.model),"H"});
    const auto others=peer.observer_scene_view(verified);
    if(others&&observer_scene::valid(*others)&&others->token==own.offer&&others->grant==own.grant)
        for(const auto& row:others->rows)if(row.visual!=own.grant&&inside(row.cm)){
            const auto rank=companion_rank(own.grant,others->rows,row.visual);
            rows.push_back({project(own.body.position,own.body.yaw,row.cm),false,
                            peer.native_player_name(verified,row.visual,row.model),"P"+std::to_string(rank)});
        }
    return rows;
}
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
// The real cross-computer checkpoint frontend does not consume any legacy
// ON scene packets. Reuse its exact per-role signed scene/party mirrors
// and actual acknowledged private body. A roster slot is a label, never
// a query target, and stays unchanged when another guest leaves.
inline Rows capture_checkpoint(const Endpoint& peer,const native_guest_role::LocalSource& owner,
                               const remote_native_motion::Feedback& own,const Fbox& bounds){
    namespace rm=remote_native_motion;namespace nr=native_guest_role;
    Rows rows;
    if(!owner.alive()||!rm::valid(own)||!own.body.sample||!own.body.sample->body.health)return rows;
    const auto fresh=peer.checkpoint_native_motion_view(owner);
    if(!fresh||!rm::same(*fresh,own))return rows;
    const auto& body=own.body.sample->body;const auto& scope=own.grant.scope;
    const auto inside=[&](const std::array<std::int32_t,3>& cm){
        return bounds.contains(Fvector().set(cm[0]*.01f,cm[1]*.01f,cm[2]*.01f));
    };
    if(!inside(body.position))return rows;
    const auto scene=peer.checkpoint_native_scene_view(owner);
    const auto party=peer.checkpoint_native_party_view(owner);
    const auto names=party?party->names:native_player_names::View{};
    const auto name=[&](std::uint64_t visual,std::uint64_t model){
        const auto* row=native_player_names::match(names,visual,model);
        return row?row->nickname:std::string{};
    };
    // OY host and OG other-role images have independent expiry. A missing
    // NPC/host page must not hide an otherwise fresh, independently signed
    // companion roster.
    if(scene&&scene->host&&npc_scene::valid_host(scene->host->actor)&&inside(scene->host->actor.cm)){
        const auto& actor=scene->host->actor;
        rows.push_back({project(body.position,body.yaw,actor.cm),true,name(0,actor.model),"H",actor.cm});
    }
    if(!party||!party->poses||!names)return rows;
    const auto& image=party->poses->frame;
    if(!observer_scene::valid(image)||!(image.token==scope.token)||image.grant!=scope.grant||
       !nr::follows(names->ack.scope,scope)||names->ack.solved.role!=own.grant.solved.role||
       names->ack.solved.step>own.grant.solved.step)return rows;
    for(const auto& row:image.rows){
        if(row.visual==scope.grant||!inside(row.cm))continue;
        const auto stamp=party->stamps.find(row.visual);const auto slot=party->slots.find(row.visual);
        if(stamp==party->stamps.end()||slot==party->slots.end()||slot->second!=stamp->second.slot||
           slot->second<2||slot->second>bootstrap::max_managed_guests+1)continue;
        rows.push_back({project(body.position,body.yaw,row.cm),false,name(row.visual,row.model),
                        "P"+std::to_string(slot->second),row.cm});
    }
    std::stable_sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.marker<b.marker;});
    return rows;
}
#endif
// Font-only radar: no persistent renderer resources or stock PDA/MapManager.
// Forward is up, right is right, distant points clamp to the circle edge.
// Only current observed party points, not nearby NPCs or safe route claims.
inline float radius(){return std::clamp(float(Device.dwHeight)*.1f,38.f,64.f);}
inline float reserve_right(const Rows& rows) {
    return !rows.empty()&&Device.dwWidth>=900&&Device.dwHeight>=600?2*radius()+80.f:0.f;
}
inline void draw(CGameFont* font,const Rows& rows,float bottom_margin=78.f){
    if(!font||reserve_right(rows)==0.f)return;
    const bool ru=observer_action_display::russian(),multi=font->IsMultibyte();
    const float r=radius();
    const float cx=float(Device.dwWidth)-r-35.f;
    const auto old=font->GetColor();const auto align=OXRMP_Alignment(*font);
    const auto height=std::max(12.f,std::max(font->GetHeight(),font->CurrentHeight_()));
    const auto legend_limit=std::min<std::size_t>(3,rows.size());
    const float legend_step=height+3.f;
    const float cy=float(Device.dwHeight)-r-bottom_margin-(float(legend_limit)+.5f)*legend_step;
    if(cy-r-height*1.5f<0.f)return;
    font->SetAligment(CGameFont::alLeft);
    auto label=[&](float x,float y,std::string_view text,u32 color){
        const auto bytes=journal_view::font_bytes(text,multi,ru);
        if(bytes.empty())return;
        font->SetColor(color);font->Out(x-font->SizeOf_(bytes.c_str())*.5f,y-height*.5f,"%s",bytes.c_str());
    };
    // Small perimeter points and actual body orientation reference.
    constexpr double pi=3.14159265358979323846;
    for(unsigned i=0;i<16;++i){
        const double a=double(i)*pi/8.;
        label(cx+r*float(std::sin(a)),cy-r*float(std::cos(a)),".",0xff8e948a);
    }
    label(cx,cy,"+",0xffe6d9ba);
    label(cx,cy-r-height*.7f,journal_view::tr(ru,"Party | 40 m",u8"Группа | 40 м"),0xffe6d9ba);
    for(const auto& row:rows){
        const auto x=cx+r*row.point.x,y=cy+r*row.point.y;
        const auto marker=row.marker+elevation_hint(row.point)+(row.point.beyond?">":"");
        label(x,y,marker,row.host?0xfff0d47a:0xff9ad7d0);
    }
    // Host + up to two other guests fit in the reserved lower margin of a
    // four-player view. Legacy observer scenes may contain more; draw the
    // actual dots, but never let their legend spill beyond the viewport.
    for(std::size_t i=0;i<legend_limit;++i){
        const auto& row=rows[i];const auto line_y=cy+r+legend_step*float(i+1);
        if(line_y+height*.5f>=float(Device.dwHeight))break;
        char distance[32]{};
        bounded_format(distance,"%.0f",row.point.distance_m);
        const auto range=std::string(distance)+journal_view::tr(ru," m",u8" м");
        const auto role=row.marker+elevation_hint(row.point);
        const auto name=row.nickname.empty()&&row.host?std::string(journal_view::tr(ru,"Host",u8"Хост")):
            dialogue_view::wire(row.nickname,28);
        auto width=[&](std::string_view t){const auto bytes=journal_view::font_bytes(t,multi,ru);return font->SizeOf_(bytes.c_str());};
        auto fit=[&](std::string_view t,float limit){return journal_view::fit(t,limit,width);};
        label(cx,line_y,legend(role,name,range,2*r+40,width,fit),row.host?0xfff0d47a:0xff9ad7d0);
    }
    font->SetAligment(align);font->SetColor(old);
}
}
