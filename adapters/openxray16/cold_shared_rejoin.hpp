#pragma once
#include "manual_shared_rejoin.hpp"

namespace oxrmp::manual_shared_rejoin {
// The host can load an existing shared save directly from the title/menu
// before an Endpoint or a current-world host owner exists. Keep only the
// local stock reader/scene birth, configured campaign, and actual immutable
// personal group (or an explicitly first, entirely absent namespace).
// Never reconstruct a guest from the most recent export,
// current profile, or old player body left over from another native world.
class ColdLoad final{
    enum class Phase{input,loaded,returned,failed};
    Phase phase_=Phase::input;
    std::filesystem::path transfer_;
    std::string source_slot_;
    personal::Guid campaign_;
    std::uint64_t scene_birth_{},started_{};
    std::thread::id thread_=std::this_thread::get_id();
    std::optional<Profile> target_;
    std::optional<StockFacts> facts_;
    std::optional<pending_inventory::Members> saved_;
    std::optional<personal::StarterKit> first_kit_;
    std::optional<personal::Binding> first_member_,loaded_member_;
    static constexpr auto deadline_ms=managed_rejoin_timing::native_load_ms;
    ColdLoad(std::filesystem::path transfer,std::string slot,personal::Guid campaign,std::uint64_t birth,std::uint64_t now)
        :transfer_(std::move(transfer)),source_slot_(std::move(slot)),campaign_(campaign),scene_birth_(birth),started_(now){}
    bool owner()const noexcept{return thread_==std::this_thread::get_id();}
    bool fail()noexcept{phase_=Phase::failed;return false;}
    static bool stock_map(std::string_view name)noexcept{return name=="openxray16:zaton"||name=="openxray16:jupiter"||name=="openxray16:pripyat";}
    static bool same_profile(const Profile& a,const Profile& b)noexcept{
        return a.game==b.game&&a.adapter==b.adapter&&a.manifest==b.manifest&&a.protocol==b.protocol;
    }
    bool facts_valid(const Profile& p,const StockFacts& f)const noexcept{
        return party_profile::is_campaign(p)&&stock_map(p.adapter)&&f.world.valid()&&f.campaign==campaign_&&f.actor==0&&
            f.key.level==campaign_level_id(p.adapter)&&f.key.receipt&&checkpoint_size::valid_image(f.key.byte_count);
    }
    bool same_facts(const StockFacts& f)const noexcept{
        return facts_&&f.world==facts_->world&&f.campaign==facts_->campaign&&f.actor==facts_->actor&&
            resident_inventory::same_checkpoint(f.key,facts_->key);
    }
    std::optional<personal::Binding> binding(const Profile& p,const StockFacts& f)const noexcept{
        try{
            if(!facts_valid(p,f))return {};
            const auto label=p.manifest.rfind(':');
            if(label==std::string::npos||party_profile::manifest(f.world,p.manifest.substr(label+1))!=p.manifest)return {};
            return dropin_member::binding(transfer_,p,campaign_);
        }catch(...){return {};}
    }
    std::optional<pending_inventory::Members> group(const Profile& p,const StockFacts& f)const noexcept{
        try{
            const auto member=binding(p,f);
            if(!member)return {};
            const personal::Store store(transfer_.parent_path());
            auto rows=store.load_checkpoint(p,campaign_,f.key);
            const auto party=dropin_member::party_bindings(transfer_,p,campaign_);
            if(!party||!pending_inventory::exact_group(rows,*party,true)||!pending_inventory::select_member(rows.members,*member))return {};
            return std::move(rows.members);
        }catch(...){return {};}
    }
public:
    ColdLoad(ColdLoad&&)=default;ColdLoad& operator=(ColdLoad&&)=default;
    ColdLoad(const ColdLoad&)=delete;ColdLoad& operator=(const ColdLoad&)=delete;
    // Actual checked stock reader only, after LoadedWitness::begin. There is
    // no old session owner to preserve. Missing/foreign campaign refuses.
    static std::optional<ColdLoad> input(const char* slot,const std::filesystem::path& transfer,std::uint64_t birth,std::uint64_t now,
        std::optional<personal::StarterKit> first_kit={})noexcept{
        try{
            if(!slot||!birth||!now||!dropin_local::seeded(transfer)||!dropin_local::io::private_dir(transfer.parent_path()))return {};
            const std::string_view name(slot);
            if(name.empty()||name.size()>128||name=="."||name==".."||name.find_first_of("/\\:")!=std::string_view::npos)return {};
            const auto campaign=dropin_local::marker(transfer);if(!campaign)return {};
            ColdLoad result(transfer,std::string(name),*campaign,birth,now);
            // Do NOT infer first mode from a missing group after loading.
            // Record the explicit host selection and genuinely absent
            // namespace at the actual stock reader start, before any load.
            if(first_kit&&personal::managed_kit(*first_kit)&&pristine_private_namespace(transfer))result.first_kit_=first_kit;
            return std::optional<ColdLoad>(std::move(result));
        }catch(...){return {};}
    }
    bool expired(std::uint64_t now)const noexcept{return now<started_||now-started_>=deadline_ms;}
    bool scene(std::uint64_t birth)const noexcept{return owner()&&birth&&scene_birth_==birth;}
    bool loaded(const char* slot,const Profile& target,const StockFacts& actual,std::uint64_t birth,std::uint64_t now)noexcept{
        if(!owner()||phase_!=Phase::input)return false;
        try{
            if(!slot||source_slot_!=slot||!scene(birth)||expired(now))return fail();
            auto row=group(target,actual);
            if(row){if(first_kit_)return fail();saved_=std::move(*row);}
            else{
                if(!first_kit_)return fail();
                const auto selected=binding(target,actual);
                if(!selected||!pristine_first_checkpoint(target,campaign_,actual.key,*selected,transfer_))return fail();
                first_member_=*selected;
            }
            loaded_member_=binding(target,actual);if(!loaded_member_)return fail();
            target_=target;facts_=actual;phase_=Phase::loaded;return true;
        }catch(...){return fail();}
    }
    bool returned(std::uint64_t birth)noexcept{
        if(!scene(birth)||phase_!=Phase::loaded)return fail();
        phase_=Phase::returned;return true;
    }
    bool awaiting_owner()const noexcept{return owner()&&phase_==Phase::returned;}
    std::optional<Run> adopt(const Context& live,const StockFacts& actual,std::uint64_t birth,std::uint64_t now,std::uint64_t nonce)noexcept{
        if(!awaiting_owner())return {};
        try{
            if(!scene(birth)||expired(now)||!nonce||!live.managed_supplies||!live.owner.valid()||
               !target_||(!saved_&&!first_member_)||!same_profile(live.target,*target_)||live.transfer!=transfer_||
               !(live.owner.world==actual.world)||live.owner.actor_id!=actual.actor||live.owner.level!=actual.key.level||
               !same_facts(actual)){fail();return {};}
            if(saved_){
                const auto row=group(live.target,actual);
                if(!row||!pending_inventory::same_members(*row,*saved_)){fail();return {};}
            }else if(!first_kit_||live.first_kit!=first_kit_||!first_member_||
                !pristine_first_checkpoint(live.target,campaign_,actual.key,*first_member_,transfer_)){fail();return {};}
            const auto selected=binding(live.target,actual);
            if(!selected||!loaded_member_||!host_only_rollback::matching_binding(*loaded_member_,*selected)||(saved_?!pending_inventory::select_member(*saved_,*selected):!first_member_||!host_only_rollback::matching_binding(*first_member_,*selected))){fail();return {};}
            Run result(live,campaign_,*selected,source_slot_,now);
            result.facts_=actual;result.saved_=saved_;result.pristine_first_kit_=first_kit_;result.restored_=live.owner;
            result.cross_generation_=live.owner.world_epoch;result.cold_nonce_=nonce;result.phase_=Run::Phase::restored;
            fail();return std::optional<Run>(std::move(result));
        }catch(...){fail();return {};}
    }
};
}
