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
// A cold FIRST mode may export an actual marked stock checkpoint before
// any guest has ever enrolled. This is the same strict absence proof as the
// native first writer, not a way to restore a missing/corrupt personal row.
inline bool pristine_private_namespace(const std::filesystem::path& transfer)noexcept{
    try{
        namespace fs=std::filesystem;
        if(!dropin_local::seeded(transfer)||!dropin_local::io::private_dir(transfer.parent_path()))return false;
        std::error_code ec;
        const auto state=fs::symlink_status(transfer.parent_path()/"oxrmp-personal-v1",ec);
        return state.type()==fs::file_type::not_found&&(!ec||ec==std::errc::no_such_file_or_directory);
    }catch(...){return false;}
}
inline bool pristine_first_checkpoint(const Profile& profile,personal::Guid campaign,const personal::CheckpointKey& key,
    const personal::Binding& member,const std::filesystem::path& transfer)noexcept{
    try{
        if(!pristine_private_namespace(transfer))return false;
        const auto selected=dropin_member::binding(transfer,profile,campaign);
        if(!selected||!host_only_rollback::matching_binding(*selected,member))return false;
        const personal::Store store(transfer.parent_path());
        const auto group=store.load_checkpoint(profile,campaign,key);
        return group.status==personal::Status::missing&&pristine_private_namespace(transfer);
    }catch(...){return false;}
}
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
    std::optional<pending_inventory::Members> saved_;
    std::optional<Owner> restored_;
    std::thread::id thread_=std::this_thread::get_id();
    std::uint64_t started_{};
    std::uint32_t cross_generation_{}; // actual new open owner after stock scene replacement
    std::uint64_t cold_nonce_{}; // native process restart may reuse sequence values on disk
    std::optional<personal::StarterKit> pristine_first_kit_; // cold-only; absent durable namespace, no actual guest state
    static constexpr auto restore_ms=managed_rejoin_timing::native_load_ms;
    Run(Context source,personal::Guid campaign,personal::Binding member,std::string slot,std::uint64_t now)
        :source_(std::move(source)),campaign_(campaign),member_(std::move(member)),source_slot_(std::move(slot)),started_(now){}
    bool owner()const noexcept{return thread_==std::this_thread::get_id();}
    bool fail()noexcept{phase_=Phase::failed;return false;}
    bool profile_matches(const Context& live)const noexcept{
        return live.managed_supplies&&(!pristine_first_kit_||live.first_kit==pristine_first_kit_)&&
            live.transfer==source_.transfer&&live.target.game==source_.target.game&&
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
    std::optional<pending_inventory::Members> group(const StockFacts& f)const noexcept{
        try{
            if(!exact_facts(f))return {};
            const auto binding=dropin_member::binding(source_.transfer,source_.target,campaign_);
            if(!binding||!host_only_rollback::matching_binding(*binding,member_))return {};
            const personal::Store store(source_.transfer.parent_path());
            auto rows=store.load_checkpoint(source_.target,campaign_,f.key);
            const auto party=dropin_member::party_bindings(source_.transfer,source_.target,campaign_);
            if(!party||!pending_inventory::exact_group(rows,*party,true)||!pending_inventory::select_member(rows.members,member_))return {};
            return std::move(rows.members);
        }catch(...){return {};}
    }
    bool group_exact(const StockFacts& actual)const noexcept{
        if(pristine_first_kit_)return !saved_&&exact_facts(actual)&&
            pristine_first_checkpoint(source_.target,campaign_,actual.key,member_,source_.transfer);
        const auto row=group(actual);
        return row&&saved_&&pending_inventory::same_members(*row,*saved_);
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
            // The new stock writer may publish only an UNUSED private
            // capture in the strictly pristine first case. Actual native
            // enrollment and initial inventory creation still happen after
            // the new exact package, pairing and native resource witness.
            Capture capture=pristine_first_kit_?Capture{personal_checkpoint_native::CaptureState::unused,live.target,campaign_,{}}:
                Capture{personal_checkpoint_native::CaptureState::captured,live.target,campaign_,*saved_};
            phase_=Phase::captured;return capture;
        }catch(...){fail();return {};}
    }
    bool enter(const char* slot,const Context& live,const StockFacts& actual)noexcept{
        if(!owner()||phase_!=Phase::captured||!slot||writer_slot_!=slot)return false;
        if(!current(live,actual))return fail();
        phase_=Phase::entered;return true;
    }
    bool entered()const noexcept{return owner()&&phase_==Phase::entered;}
    bool pristine_first()const noexcept{return pristine_first_kit_.has_value();}
    bool publication_current(const Context& live,const StockFacts& actual)const noexcept{
        return entered()&&current(live,actual);
    }
};
}
