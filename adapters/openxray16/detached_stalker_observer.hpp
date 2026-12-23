#pragma once
#include "detached_stalker.hpp"
#include "oxrmp/endpoint.hpp"

namespace oxrmp::detached_stalker {
// Opt-in engine-thread diagnostic; NOT called by the retail game. The independent
// local permit comes from verified checkpoint identity and installed game data,
// never the incoming row itself. Only a typed, pending read-only peer can visit.
class Observer {
    std::optional<Detached> current_;
    std::optional<bootstrap::Token> token_;
    std::uint32_t sequence_=0;
    bool empty(){current_.reset();return false;}
public:
    template<class Read> bool visit(const Endpoint& peer,const CGameGraph& graph,const Profile& local,
        const Permit& p,Read&& read){
        const auto offer=peer.dropin_offer(); const auto frame=peer.entity_view();
        if(!peer.dropin_snapshot_complete()||peer.is_ready()||peer.id()||!offer||!frame)return empty();
        const auto& s=p.origin.scope;const auto& k=p.origin.origin;
        if(!token_||!(*token_==offer->token)){
            current_.reset();token_=offer->token;sequence_=0;
        }
        const auto split=local.manifest.rfind(':');
        if(!s.valid()||split==std::string::npos||!bootstrap::valid_base(local,s.base)||
            party_profile::manifest(s.world,std::string_view(local.manifest).substr(split+1))!=local.manifest||
            !bootstrap::compatible_world(offer->target,local)||offer->target.adapter!=local.adapter||
            !(offer->base==s.base)||s.campaign!=offer->campaign||p.revision!=s.base.generation||
            !(frame->token==offer->token)||!frame->sequence||frame->sequence<sequence_)return empty();
        const auto& x=frame->row;
        if(!entity_probe::valid(x)||x.ordinal!=k.ordinal||x.spawn!=k.spawn||x.entity!=k.server||
            x.class_id!=k.class_id||k.kind!=AgentKind::stalker||x.section!=k.section)return empty();
        host_stalker::Record r{};
        r.source={s.base.epoch,s.base.generation,s.world.graph,x.level};
        r.entity=x.entity;r.graph=x.graph;r.node=x.node;std::copy(x.section.begin(),x.section.end(),r.section.begin());
        r.x=x.values[0];r.y=x.values[1];r.z=x.values[2];r.body_yaw=x.values[3];r.look_yaw=x.values[4];
        r.look_pitch=x.values[5];r.look_roll=x.values[6];r.health=x.values[7];
        if(!current_){
            // entity_view() is the Endpoint's accepted latest row, NOT an
            // arbitrary wire decode. If polling skipped the create, its update
            // already passed Mirror's exact-ticket create-before-update
            // contract. The local native ID and registry never become live.
            if(frame->sequence<=sequence_||(frame->op!=entity_probe::Op::create&&frame->op!=entity_probe::Op::update))return false;
            current_=prepare(graph,p.origin,r,p);
            if(!current_)return false;
        }else if(frame->sequence>sequence_){
            if(frame->op!=entity_probe::Op::update||!current_->refresh(graph,p.origin,r,p))return empty();
        }else if(!detail::valid(graph,p.origin,r,p))return empty();
        sequence_=frame->sequence;
        const auto* npc=current_->inspect(p.origin,p.revision);if(!npc)return empty();
        read(*npc);return true;
    }
};
}
