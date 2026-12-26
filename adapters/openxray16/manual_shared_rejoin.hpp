#pragma once
#include "host_only_recovery.hpp"
#include "personal_checkpoint_native.hpp"
#include "managed_rejoin_timing.hpp"
#include <thread>
#include <string_view>

namespace oxrmp::manual_shared_rejoin {
class CrossLoad;
class ColdLoad;
// An ordinary local QuickLoad is not a death receipt, a network load command,
// an arrival route, or a request to create a guest. Read the actual stock
// input/loaded group and grant only ONE new exclusive host writer. The old
// world is already fenced by the ordinary-load path before input is read.
using host_only_rollback::Context;
using host_only_rollback::Owner;
using host_only_rollback::StockFacts;
using personal_checkpoint_native::Capture;
class Run final {
    friend class CrossLoad;
    friend class ColdLoad;
    enum class Phase {requested,input,loaded,returned,restored,prepared,captured,entered,failed};
    Phase phase_=Phase::requested;
    Context source_;
    personal::Guid campaign_;
    personal::Binding member_;
    std::string source_slot_,writer_slot_;
    std::optional<StockFacts> facts_;
    std::optional<personal::CheckpointMember> saved_;
    std::optional<Owner> restored_;
    std::thread::id thread_=std::this_thread::get_id();
    std::uint64_t started_{};
    std::uint32_t cross_generation_{}; // actual new open owner after stock scene replacement
    std::uint64_t cold_nonce_{}; // native process restart may reuse sequence values on disk
    static constexpr auto restore_ms=managed_rejoin_timing::native_load_ms;
    Run(Context source,personal::Guid campaign,personal::Binding member,std::string slot,std::uint64_t now)
        :source_(std::move(source)),campaign_(campaign),member_(std::move(member)),source_slot_(std::move(slot)),started_(now){}
    bool owner()const noexcept{return thread_==std::this_thread::get_id();}
    bool fail()noexcept{phase_=Phase::failed;return false;}
    bool profile_matches(const Context& live)const noexcept{
        return live.managed_supplies&&live.transfer==source_.transfer&&live.target.game==source_.target.game&&
            live.target.adapter==source_.target.adapter&&live.target.manifest==source_.target.manifest&&live.target.protocol==source_.target.protocol;
    }
    bool exact_facts(const StockFacts& f)const noexcept{
        return f.world==source_.owner.world&&f.campaign==campaign_&&f.actor==source_.owner.actor_id&&
            f.key.level==source_.owner.level&&f.key.receipt&&checkpoint_size::valid_image(f.key.byte_count);
    }
    bool same_facts(const StockFacts& f)const noexcept{
        return facts_&&exact_facts(f)&&resident_inventory::same_checkpoint(f.key,facts_->key);
    }
    // Never take a current personal profile, the newest export, or starter
    // kit as a substitute for this actual stock save's independent group.
    std::optional<personal::CheckpointMember> group(const StockFacts& f)const noexcept{
        try{
            if(!exact_facts(f))return {};
            const auto binding=dropin_member::binding(source_.transfer,source_.target,campaign_);
            if(!binding||!host_only_rollback::matching_binding(*binding,member_))return {};
            const personal::Store store(source_.transfer.parent_path());
            auto rows=store.load_checkpoint(source_.target,campaign_,f.key);
            if(!pending_inventory::exact_group(rows,member_,true))return {};
            return std::move(rows.members.front());
        }catch(...){return {};}
    }
    bool group_exact(const StockFacts& actual)const noexcept{
        const auto row=group(actual);
        return row&&saved_&&host_only_rollback::matching_member(*row,*saved_);
    }
public:
    Run(Run&&)=default;Run& operator=(Run&&)=default;
    Run(const Run&)=delete;Run& operator=(const Run&)=delete;
    static std::optional<Run> request(const Context& live,personal::Guid campaign,const char* slot,std::uint64_t now)noexcept{
        try{
            if(!slot||!now||!live.managed_supplies||!live.owner.valid()||campaign==personal::Guid{}||
               !party_profile::is_campaign(live.target)||campaign_level_id(live.target.adapter)!=live.owner.level)return {};
            const auto label=live.target.manifest.rfind(':');
            if(label==std::string::npos||party_profile::manifest(live.owner.world,live.target.manifest.substr(label+1))!=live.target.manifest)return {};
            const std::string_view selected(slot);if(selected.empty()||selected.size()>128)return {};
            // No path constructed from the user's stock basename. Only the
            // actual loader's matching receipt can consume this local request.
            const auto member=dropin_member::binding(live.transfer,live.target,campaign);
            if(!member)return {};
            return Run(live,campaign,*member,std::string(selected),now);
        }catch(...){return {};}
    }
    bool expired(std::uint64_t now)const noexcept{return now<started_||now-started_>=restore_ms;}
    bool input(const char* slot,std::uint64_t epoch,std::uint64_t level,const void* scene,const void* server,
               bool closed,bool tagged,std::uint64_t now)noexcept{
        if(!owner()||phase_!=Phase::requested)return false;
        if(!slot||source_slot_!=slot||tagged||!closed||expired(now)||epoch!=source_.owner.epoch||level!=source_.owner.level||
           !scene||scene!=source_.owner.scene||!server||server!=source_.owner.server)return fail();
        phase_=Phase::input;return true;
    }
    bool loaded(const StockFacts& actual)noexcept{
        if(!owner()||phase_!=Phase::input)return false;
        try{
            auto row=group(actual);if(!row)return fail();
            facts_=actual;saved_=std::move(*row);phase_=Phase::loaded;return true;
        }catch(...){return fail();}
    }
    bool event_ended()noexcept{
        if(!owner()||phase_!=Phase::loaded)return false;
        phase_=Phase::returned;return true;
    }
    bool awaiting_live()const noexcept{return owner()&&phase_==Phase::returned;}
    bool restore(const Context& closed,const StockFacts& actual,std::uint64_t now)noexcept{
        if(!awaiting_live())return false;
        const auto& a=closed.owner;const auto& b=source_.owner;
        if(expired(now)||!profile_matches(closed)||a.server!=b.server||a.scene!=b.scene||!a.story||!a.actor||
           !(a.world==b.world)||a.epoch!=b.epoch||a.level!=b.level||a.actor_id!=b.actor_id||a.ready_guests||a.world_epoch||
           !same_facts(actual)||!group_exact(actual))return fail();
        restored_=a;phase_=Phase::restored;return true;
    }
    bool ready()const noexcept{return owner()&&phase_==Phase::restored;}
    bool current(const Context& live,const StockFacts& actual)const noexcept{
        if(!owner()||!restored_||!profile_matches(live))return false;
        if(cross_generation_?live.owner.world_epoch!=cross_generation_:live.owner.world_epoch<=source_.owner.world_epoch)return false;
        auto expected=*restored_;expected.world_epoch=live.owner.world_epoch;
        return live.owner.same(expected)&&same_facts(actual)&&group_exact(actual);
    }
    std::optional<std::string> prepare(const Context& live,const StockFacts& actual,std::uint32_t next)noexcept{
        if(!ready())return {};
        try{
            if(!next||!current(live,actual)){fail();return {};}
            // Stock writer is exclusively created; no copy to, rename of,
            // or overwrite of the user's manually selected original slot.
            writer_slot_="oxrmp_cp_153_"+std::to_string(live.owner.epoch)+"_"+std::to_string(next)+"_"+std::to_string(actual.key.receipt);
            if(cold_nonce_)writer_slot_+="_"+std::to_string(cold_nonce_);
            if(!checkpoint_file::valid_slot(writer_slot_)){fail();return {};}
            phase_=Phase::prepared;return writer_slot_;
        }catch(...){fail();return {};}
    }
    std::optional<Capture> take(const Context& live,const StockFacts& actual)noexcept{
        if(!owner()||phase_!=Phase::prepared)return {};
        try{
            if(!current(live,actual)){fail();return {};}
            Capture capture{personal_checkpoint_native::CaptureState::captured,live.target,campaign_,{*saved_}};
            phase_=Phase::captured;return capture;
        }catch(...){fail();return {};}
    }
    bool enter(const char* slot,const Context& live,const StockFacts& actual)noexcept{
        if(!owner()||phase_!=Phase::captured||!slot||writer_slot_!=slot)return false;
        if(!current(live,actual))return fail();
        phase_=Phase::entered;return true;
    }
    bool entered()const noexcept{return owner()&&phase_==Phase::entered;}
};
}
