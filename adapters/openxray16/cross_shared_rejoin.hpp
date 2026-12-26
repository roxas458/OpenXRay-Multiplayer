#pragma once
#include "manual_shared_rejoin.hpp"

namespace oxrmp::manual_shared_rejoin {
// Separate ordinary stock cross-map reconnect. Between old and new CLevel
// we retain ONLY value identities and one exact previously sealed member
// group. No Old Context, Owner, actor, server, scene pointer, network lease,
// live inventory or spawn/handoff authorization crosses that lifetime.
class CrossLoad final {
    enum class Phase {requested,accepted,dispatched,departing,retired,destination,input,loaded,returned,failed};
    Phase phase_=Phase::requested;
    Profile source_,target_;
    party_profile::World world_;
    personal::Guid campaign_;
    personal::Binding member_;
    std::filesystem::path transfer_;
    std::string slot_;
    std::uint64_t tag_{},old_epoch_{},old_level_{},old_birth_{},new_birth_{},started_{};
    std::uint16_t actor_id_=UINT16_MAX;
    personal::CheckpointKey loaded_key_{};
    std::optional<pending_inventory::Members> saved_;
    std::thread::id thread_=std::this_thread::get_id();
    static constexpr auto deadline_ms=managed_rejoin_timing::native_load_ms;
    CrossLoad(const Context& old,personal::Guid campaign,personal::Binding member,std::string slot,std::uint64_t tag,std::uint64_t birth,std::uint64_t now)
        :source_(old.target),world_(old.owner.world),campaign_(campaign),member_(std::move(member)),transfer_(old.transfer),slot_(std::move(slot)),
         tag_(tag),old_epoch_(old.owner.epoch),old_level_(old.owner.level),old_birth_(birth),started_(now),actor_id_(old.owner.actor_id){}
    bool owner()const noexcept{return thread_==std::this_thread::get_id();}
    bool fail()noexcept{phase_=Phase::failed;return false;}
    static bool stock_map(std::string_view name)noexcept{return name=="openxray16:zaton"||name=="openxray16:jupiter"||name=="openxray16:pripyat";}
    bool source_matches(const Context& live,std::uint64_t birth)const noexcept{
        return birth==old_birth_&&live.managed_supplies&&live.owner.valid()&&live.owner.world==world_&&live.owner.epoch==old_epoch_&&
            live.owner.level==old_level_&&live.owner.actor_id==actor_id_&&live.transfer==transfer_&&live.target.game==source_.game&&
            live.target.manifest==source_.manifest&&live.target.adapter==source_.adapter&&live.target.protocol==source_.protocol;
    }
    bool exact_facts(const StockFacts& f)const noexcept{
        return f.world==world_&&f.campaign==campaign_&&f.actor==actor_id_&&resident_inventory::same_checkpoint(f.key,loaded_key_);
    }
    std::optional<pending_inventory::Members> group(const Profile& target,personal::CheckpointKey key)const noexcept{
        try{
            auto binding=dropin_member::binding(transfer_,target,campaign_);
            if(!binding||!host_only_rollback::matching_binding(*binding,member_))return {};
            const personal::Store store(transfer_.parent_path());auto rows=store.load_checkpoint(target,campaign_,key);
            const auto party=dropin_member::party_bindings(transfer_,target,campaign_);
            if(!party||!pending_inventory::exact_group(rows,*party,true)||!pending_inventory::select_member(rows.members,member_))return {};
            return std::move(rows.members);
        }catch(...){return {};}
    }
    bool group_exact()const noexcept{
        const auto row=group(target_,loaded_key_);
        return row&&saved_&&pending_inventory::same_members(*row,*saved_);
    }
public:
    CrossLoad(CrossLoad&&)=default;CrossLoad& operator=(CrossLoad&&)=default;
    CrossLoad(const CrossLoad&)=delete;CrossLoad& operator=(const CrossLoad&)=delete;
    static std::optional<CrossLoad> request(const Context& old,personal::Guid campaign,const char* slot,std::uint64_t tag,
                                            std::uint64_t scene_birth,std::uint64_t now)noexcept{
        try{
            if(!slot||!tag||!scene_birth||!now||!old.managed_supplies||!old.owner.valid()||campaign==personal::Guid{}||
               !party_profile::is_campaign(old.target)||!stock_map(old.target.adapter)||campaign_level_id(old.target.adapter)!=old.owner.level)return {};
            const auto label=old.target.manifest.rfind(':');
            if(label==std::string::npos||party_profile::manifest(old.owner.world,old.target.manifest.substr(label+1))!=old.target.manifest)return {};
            const std::string_view name(slot);
            if(name.empty()||name.size()>128||name.find_first_of("/\\:")!=std::string_view::npos||name=="."||name=="..")return {};
            const auto member=dropin_member::binding(old.transfer,old.target,campaign);if(!member)return {};
            return CrossLoad(old,campaign,*member,std::string(name),tag,scene_birth,now);
        }catch(...){return {};}
    }
    bool expired(std::uint64_t now)const noexcept{return now<started_||now-started_>=deadline_ms;}
    bool accepted(std::uint64_t tag,const char* slot,const Context& old,std::uint64_t birth,std::uint64_t now)noexcept{
        if(!owner()||phase_!=Phase::requested)return false;
        if(tag!=tag_||!slot||slot_!=slot||!source_matches(old,birth)||expired(now))return fail();
        phase_=Phase::accepted;return true;
    }
    bool dispatched(std::uint64_t tag)noexcept{
        if(!owner()||phase_!=Phase::accepted||tag!=tag_)return false;
        phase_=Phase::dispatched;return true;
    }
    bool expecting(const char* slot,const Context& old,std::uint64_t birth,std::uint64_t now)const noexcept{
        return owner()&&phase_==Phase::dispatched&&slot&&slot_==slot&&source_matches(old,birth)&&!expired(now);
    }
    bool depart(const char* slot,const char* options,const Context& old,const Profile& target,personal::CheckpointKey key,
                std::uint64_t birth,std::uint64_t now)noexcept{
        if(!expecting(slot,old,birth,now))return false;
        try{
            const std::string_view server=options?options:"";
            const auto slash=server.find('/');
            if(slash==std::string_view::npos||server.substr(0,slash)!=slot_||!stock_map(target.adapter)||!party_profile::is_campaign(target)||
               target.manifest!=source_.manifest||target.protocol!=source_.protocol||target.game!=source_.game||
               key.level==old_level_||key.level!=campaign_level_id(target.adapter)||!key.receipt||!checkpoint_size::valid_image(key.byte_count))return fail();
            auto row=group(target,key);if(!row)return fail();
            target_=target;loaded_key_=key;saved_=std::move(*row);phase_=Phase::departing;return true;
        }catch(...){return fail();}
    }
    bool retire(std::uint64_t birth,bool retiring)noexcept{
        if(!owner())return false;
        if(!retiring||!birth)return true;
        if(birth==old_birth_&&phase_==Phase::departing){phase_=Phase::retired;return true;}
        return birth==old_birth_&&phase_==Phase::retired?true:fail();
    }
    bool birth(std::uint64_t serial)noexcept{
        if(!owner())return false;
        if(phase_!=Phase::retired||serial<=old_birth_)return fail();
        new_birth_=serial;phase_=Phase::destination;return true;
    }
    bool input(const char* slot,std::uint64_t birth,std::uint64_t receipt,std::uint64_t size,bool tagged,std::uint64_t now)noexcept{
        if(!owner()||phase_!=Phase::destination)return false;
        if(tagged||!slot||slot_!=slot||birth!=new_birth_||receipt!=loaded_key_.receipt||size!=loaded_key_.byte_count||expired(now))return fail();
        phase_=Phase::input;return true;
    }
    bool loaded(const StockFacts& actual,std::uint64_t birth)noexcept{
        if(!owner()||phase_!=Phase::input)return false;
        if(birth!=new_birth_||!exact_facts(actual)||!group_exact())return fail();
        phase_=Phase::loaded;return true;
    }
    bool returned(std::uint64_t birth)noexcept{
        if(!owner()||phase_!=Phase::loaded||birth!=new_birth_)return false;
        phase_=Phase::returned;return true;
    }
    bool awaiting_owner()const noexcept{return owner()&&phase_==Phase::returned;}
    // Only the actual fresh destination owner can turn this pointer-free
    // receipt into the existing one-shot common native writer. No old stock
    // objects, body, ready roster, or network connection survive.
    std::optional<Run> adopt(const Context& live,const StockFacts& actual,std::uint64_t birth,std::uint64_t now)noexcept{
        if(!awaiting_owner())return {};
        try{
            if(expired(now)||birth!=new_birth_||!live.managed_supplies||!live.owner.valid()||live.owner.epoch<=old_epoch_||
               !(live.owner.world==world_)||live.owner.level!=loaded_key_.level||live.owner.actor_id!=actor_id_||live.transfer!=transfer_||
               live.target.game!=target_.game||live.target.adapter!=target_.adapter||live.target.manifest!=target_.manifest||live.target.protocol!=target_.protocol||
               !exact_facts(actual)||!group_exact()){fail();return {};}
            Run result(live,campaign_,member_,slot_,now);
            result.facts_=actual;result.saved_=*saved_;result.restored_=live.owner;
            result.cross_generation_=live.owner.world_epoch;result.phase_=Run::Phase::restored;
            fail();return std::optional<Run>(std::move(result));
        }catch(...){fail();return {};}
    }
};
}
