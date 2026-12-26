// Actual protected native CActor's independent INFO_DATA owner. The stock
// registry wrapper remains unbound; never initialize its global ALife key,
// borrow g_actor records, call TransferInfo or invoke Lua info callbacks.
#include "alife_registry_wrappers.h"
#include "managed_pstor_native.hpp"
#include "oxrmp/managed_survival.hpp"
namespace oxrmp::native_guest {
std::optional<std::optional<managed_survival::Snapshot>> HostParticipant::capture_survival_info(u64 step)const noexcept{
    namespace si=managed_survival;
    try{
        u64 actual{};if(thread_!=std::this_thread::get_id()||!actor_||actor_==g_actor||!g_actor||!active_role_.alive()||
           !body_native_exact(actual)||actual!=step||actor_->ID()!=identity_.id||!actor_->m_known_info_registry||
           actor_->m_known_info_registry==g_actor->m_known_info_registry)return {};
        const auto* wrapper=actor_->m_known_info_registry;
        // The native actor has never executed InventoryOwner::net_Spawn.
        // Prove both the original wrapper and canonical reverse registry
        // still exclude this exact protected temporary CSE/native ID.
        if(!wrapper->registry().OXRMP_UnboundRegistry()||!g_ai_space||!ai().get_alife()||
           ai().alife().registry(static_cast<CInfoPortionRegistry*>(nullptr)).object(identity_.id,true))return {};
        const auto& rows=wrapper->oxrmp_survival_infos;
        if(!wrapper->oxrmp_survival_owner){
            if(wrapper->oxrmp_survival_id!=UINT16_MAX||!rows.empty()||survival_pstor_)return {};
            return std::optional<std::optional<si::Snapshot>>{std::in_place,std::nullopt};
        }
        if(wrapper->oxrmp_survival_owner!=actor_||wrapper->oxrmp_survival_id!=identity_.id||rows.size()>2)return {};
        si::Snapshot snapshot;const auto now=Level().GetGameTime();
        for(const auto& row:rows){
            if(!row.info_id.c_str()||!row.receive_time||row.receive_time>now)return {};
            if(row.info_id=="actor_marked_by_zone_3_times"){
                if(snapshot.marked)return {};
                snapshot.marked=row.receive_time;
            }else if(row.info_id=="anabiotic_in_process"){
                if(snapshot.anabiotic)return {};
                snapshot.anabiotic=row.receive_time;
            }else return {};
        }
        // An older V8 owner can know flags but not this Lua value. Do not
        // change absent knowledge into zero merely by rejoining a campaign.
        if(survival_pstor_){
            snapshot.counter=survival_pstor_->capture(*actor_,active_role_);
            if(!snapshot.counter)return {};
        }
        if(!si::valid(snapshot))return {};
        return std::optional<std::optional<si::Snapshot>>{std::in_place,snapshot};
    }catch(...){return {};}
}
bool HostParticipant::bind_survival_info(u64 step,const std::optional<managed_survival::Snapshot>& saved,bool fresh)noexcept{
    namespace si=managed_survival;
    try{
        const auto before=capture_survival_info(step);
        if(!before||before->has_value()||(fresh&&saved))return false;
        // A returning V1-V7 unknown profile remains unknown; a newly
        // allocated actor is not evidence that an earlier owner had no flags.
        if(!fresh&&!saved)return true;
        si::Snapshot expected=saved?*saved:si::Snapshot{};
        const auto now=Level().GetGameTime();
        if(!si::valid(expected)||!si::checkpointable(saved)||(expected.marked&&*expected.marked>now))return false;
        // Only a verified original group snapshot may restore positive rows.
        // No public or gameplay setter exists. First enrollment observes
        // the actual native empty vector, not the host actor's campaign flags.
        std::unique_ptr<managed_pstor::Store> pstor;
        if(fresh||expected.counter){
            const auto code=managed_pstor::installed_functions();
            if(expected.counter&&!code)return false; // never lose known data on a mod mismatch
            if(code){
                pstor=managed_pstor::Store::bind(*actor_,active_role_,*code,expected.counter);
                if(!pstor)return false;
                if(fresh)expected.counter=0; // original default, already read back
            }
        }
        KNOWN_INFO_VECTOR staged;
        if(expected.marked)staged.emplace_back(shared_str("actor_marked_by_zone_3_times"),*expected.marked);
        // No active drug row can be reconstructed without its actual callback life.
        auto* wrapper=actor_->m_known_info_registry;
        survival_pstor_=std::move(pstor);
        wrapper->oxrmp_survival_infos.swap(staged);wrapper->oxrmp_survival_id=identity_.id;wrapper->oxrmp_survival_owner=actor_;
        const auto readback=capture_survival_info(step);
        if(!readback||!readback->has_value()||**readback!=expected){
            reset_survival_info();return false;
        }
        return true;
    }catch(...){return false;}
}
void HostParticipant::reset_survival_info()noexcept{
    // Called after exact native body retirement. The stock registry remains
    // untouched; wrapper release cannot leave a transient ALife info row.
    survival_pstor_.reset();
    if(!actor_||!actor_->m_known_info_registry)return;
    auto* wrapper=actor_->m_known_info_registry;
    if(wrapper->oxrmp_survival_owner==actor_&&wrapper->oxrmp_survival_id==identity_.id){
        wrapper->oxrmp_survival_infos.clear();
        wrapper->oxrmp_survival_owner=nullptr;wrapper->oxrmp_survival_id=UINT16_MAX;
    }
}
}
