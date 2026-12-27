bool Endpoint::listen_dropin(std::uint16_t port,const Profile& p,std::uint64_t session,const char* ip){
    if(!ip||std::strcmp(ip,"127.0.0.1")||!session||!bootstrap::campaign_profile(p)||!listen(port,p,ip))return false;
    p_->dropin=true;p_->probe_host.emplace(session);return true;
}
bool Endpoint::connect_dropin(std::uint16_t port,const Profile& p,const char* ip,bool observe_scene,bool control_observer,bool action_observer,bool visual_observer,bool native_actor_observer,bool corpse_observer){
    if(native_actor_observer&&(!action_observer||visual_observer))return false;
    if(action_observer&&!control_observer)return false;
    if(visual_observer&&(!control_observer||action_observer))return false;
    if(corpse_observer&&!visual_observer)return false;
    if(control_observer&&!observe_scene)return false;
    if(!ip||std::strcmp(ip,"127.0.0.1")||!bootstrap::campaign_profile(p)||!connect_with_data(port,p,ip,
       native_actor_observer?native_guest_actor::capability:corpse_observer?corpse_pose::capability:visual_observer?visual_overlay::capability:action_observer?observer_action::capability:control_observer?observer_scene::capability:observe_scene?observer_journal::camera_capability:0))return false;
    p_->native_guest_actor_requested=native_actor_observer;p_->scene_requested=observe_scene;p_->visual_requested=visual_observer;p_->corpse_requested=corpse_observer;p_->observer_guest_enabled=control_observer;p_->companion_scene_requested=control_observer;p_->observer_actions_guest=action_observer;p_->host_preview_requested=observe_scene;p_->journal_requested=observe_scene;
    try{p_->observer_link.emplace();}catch(...){close();return false;}
    p_->dropin=true;return true;
}
lifetime::Mark Endpoint::dropin_link_lifetime()const noexcept{
    return active()&&p_->dropin&&!p_->server&&p_->observer_link?p_->observer_link->mark():lifetime::Mark{};
}
void Endpoint::fence_dropin(){if(p_->checkpoint_only){fence_checkpoint_transfer();return;}p_->invalidate_probe();}
std::optional<bootstrap::Offer> Endpoint::dropin_offer()const{
    if(!active()||!p_->dropin||p_->server||!p_->remote_offer||
       Clock::now()-p_->last_probe_frame>=Impl::probe_ttl)return {};
    return p_->remote_offer;
}
bool Endpoint::dropin_snapshot_complete()const{
    return active()&&!p_->server&&p_->remote_offer&&p_->probe_guest&&p_->probe_guest->complete()&&
        p_->live_confirmed&&Clock::now()-p_->probe_confirmed<Impl::probe_ttl;
}
bool Endpoint::publish_dropin(const Profile& target,party_profile::Guid campaign,const bootstrap::BaselineId& base){
    if(!p_->probe_host||!is_ready()||p_->travel_frozen||!ground_generation()||
       !bootstrap::compatible_world(target,p_->profile)||target.adapter!=p_->profile.adapter||
       !bootstrap::valid_base(target,base)||!agent_scan_verified())return false;
    const auto sky=environment();const auto journal=campaign_quest_baseline(target,ground_generation());
    if(!sky||!journal)return false;
    bootstrap::Snapshot snap;snap.sky=*sky;
    // The verified roster is a COMPLETE online census, not the previously
    // observed/retired actors which also exist in the backing dictionary.
    for(const auto& row:p_->agent_roster_host.rows)snap.agents.push_back(p_->campaign.agents().at(row.first));
    // Compact Free Play quest telemetry is intentionally turned OFF in Shared
    // Campaign. Project the complete current host journal, not that empty list.
    std::map<JournalKey,QuestState> tasks;
    for(const auto& row:journal->rows){
        if(!row.objective){
            if(tasks.size()>=max_campaign_quests)return false;
            QuestState q;q.revision=journal->revision;q.phase=row.phase;q.task=row.key.task;
            if(!tasks.emplace(row.key,std::move(q)).second)return false;
        }else{
            auto i=tasks.find(row.key);
            if(i==tasks.end()||row.objective!=i->second.objectives.size()+1||row.objective>max_campaign_objectives)return false;
            i->second.objectives.push_back(row.phase);
        }
    }
    // Snapshot-scoped, deterministic ordinal for repeated grants; never a
    // quest command, engine object id, or identity transferred to another era.
    for(auto& task:tasks){task.second.id=snap.quests.size()+1;snap.quests.push_back(std::move(task.second));}
    if(!p_->probe_host->publish(target,base,snap,campaign,bootstrap::Basis::live_after_save))return false;
    p_->revoke_probes();p_->entity_base=base;p_->entity_campaign=campaign;return true;
}

#include "entity_probe_endpoint.inc"
#include "npc_scene_endpoint.inc"

#include "observer_control_endpoint.inc"
#include "observer_journal_endpoint.inc"

#include "observer_action_endpoint.inc"

#include "native_guest_actor_endpoint.inc"

#include "native_guest_dialogue_endpoint.inc"
#include "native_guest_action_endpoint.inc"
