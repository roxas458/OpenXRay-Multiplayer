#pragma once
#include "host_only_rollback.hpp"

namespace oxrmp::host_only_rollback {
// No paths or commands are received from the network. The stock load slot is
// generated from the actual native writer receipt, in the engine's save dir.
inline std::string slot_name(const bootstrap::BaselineId& b){
    if(!b.epoch||!b.generation||!b.receipt)return {};
    return "oxrmp_cp_152_"+std::to_string(b.epoch)+"_"+std::to_string(b.generation)+"_"+std::to_string(b.receipt);
}
struct Context {Owner owner;Profile target;std::filesystem::path transfer;bool managed_supplies=false;
    std::optional<personal::StarterKit> first_kit{}; // explicit local provisioning mode, never supplied by a peer
    bool authenticated_remote=false;
};
struct StockFacts {party_profile::World world;personal::Guid campaign;personal::CheckpointKey key;std::uint16_t actor=UINT16_MAX;};
struct Command {std::string slot;std::uint64_t ticket{};};
// A second, single-purpose receipt: the pinned original stock load really
// completed and the new living native actor matched its independent group.
// Only Recovery::finish creates it. This permits exactly one new private
// stock *writer*, not a second load, not a peer Ready, nor a guessed save.
class Resume final {
    friend class Recovery;
    Candidate source_;
    personal::CheckpointMember member_;
    pending_inventory::Members party_;
    Owner restored_;
    std::uint32_t previous_world_;
    std::string slot_;
    bool attempted_{},entered_{};
    Resume(Candidate source,personal::CheckpointMember member,pending_inventory::Members party,Owner restored,std::uint32_t previous)
        :source_(std::move(source)),member_(std::move(member)),party_(std::move(party)),restored_(restored),previous_world_(previous){}
public:
    Resume(Resume&&)=default;Resume& operator=(Resume&&)=default;
    Resume(const Resume&)=delete;Resume& operator=(const Resume&)=delete;
    bool authenticated_remote()const noexcept{return source_.authenticated_remote;}
    // Actual Recovery::finish alone creates Resume, after the exact pinned
    // bytes, complete durable group and replacement living actor agree.
    const dropin_local::Manifest& restored_package()const noexcept{return source_.package;}
    const std::filesystem::path& restored_transfer()const noexcept{return source_.transfer;}
    bool current(const Context& live,const StockFacts& actual)const noexcept{
        try{
            auto expected=restored_;expected.world_epoch=live.owner.world_epoch;
            const auto& m=source_.package;
            if(!live.owner.same(expected)||live.owner.world_epoch<=previous_world_||
                live.managed_supplies!=source_.managed_supplies||live.authenticated_remote!=source_.authenticated_remote||live.transfer!=source_.transfer||
                live.target.game!=m.target.game||live.target.protocol!=m.target.protocol||
                live.target.adapter!=m.target.adapter||live.target.manifest!=m.target.manifest||
                !(actual.world==m.world)||actual.campaign!=m.campaign||actual.actor!=restored_.actor_id||
                !resident_inventory::same_checkpoint(actual.key,key(m)))return false;
            pending_inventory::Members party;const auto group=local_checkpoint(source_,&party);
            return group&&matching_member(member_,*group)&&pending_inventory::same_members(party_,party);
        }catch(...){return false;}
    }
    std::optional<std::string> prepare(const Context& live,const StockFacts& actual,std::uint32_t next) noexcept {
        try{
            if(!next||!slot_.empty()||attempted_||!current(live,actual))return {};
            // Separate from the prior pinned recovery slot and all stock
            // autosave/user basenames. Disk creation must still be exclusive.
            slot_="oxrmp_cp_153_"+std::to_string(live.owner.epoch)+"_"+std::to_string(next)+"_"+std::to_string(actual.key.receipt);
            return checkpoint_file::valid_slot(slot_)?std::optional<std::string>(slot_):std::nullopt;
        }catch(...){return {};}
    }
    bool enter(const char* slot,const Context& live,const StockFacts& actual) noexcept {
        if(attempted_||slot_.empty()||!slot||slot_!=slot)return false;
        attempted_=true;
        return entered_=current(live,actual);
    }
    bool entered()const noexcept{return entered_;}
};
class Recovery final {
    enum class Phase {idle,offered,queued,authorized,reader,input,stock,returned,failed};
    Phase phase_=Phase::idle;
    bool engine_event_=false,fenced_=false;
    std::optional<ConfirmedDeath> death_;
    std::optional<Resume> resume_;
    std::optional<Command> command_;
    std::filesystem::path saves_;
    std::uint64_t queued_at_{};
    static constexpr std::uint64_t queue_ms=5000;
    bool fail()noexcept{
        phase_=Phase::failed;
        // If native destruction has begun, retain the fence until a separate
        // actual ordinary load/new game/teardown rather than guessing success.
        if(!fenced_)clear();
        return false;
    }
    bool profile_matches(const Context& live)const{
        const auto& c=death_->candidate_;
        const auto& a=live.target;const auto& b=c.package.target;
        return live.managed_supplies==c.managed_supplies&&live.authenticated_remote==c.authenticated_remote&&live.transfer==c.transfer&&a.game==b.game&&a.adapter==b.adapter&&a.manifest==b.manifest&&a.protocol==b.protocol;
    }
    bool group_exact()const{
        pending_inventory::Members party;const auto group=local_checkpoint(death_->candidate_,&party);
        return group&&matching_member(death_->member_,*group)&&pending_inventory::same_members(death_->party_,party);
    }
    bool cause_matches(Life story)const noexcept{
        // A managed edge was already checked against the exact actor, role,
        // personal binding and native image before retirement. The host can
        // still be alive (or die in the same frame). Never kill actor0 to load.
        return death_&&(story==Life::dead||(death_->managed_&&story==Life::alive));
    }
    bool exact_dead(const Context& live,Life life)const{
        return cause_matches(life)&&live.owner.same(death_->owner_)&&profile_matches(live)&&
            native_source(live.owner,death_->candidate_)&&group_exact();
    }
    bool disk_exact()const{
        const auto& c=death_->candidate_;const auto file=saves_/(command_->slot+".scop");
        return dropin_local::io::safe_dir(saves_)&&dropin_local::io::ordinary(file,false)&&
            std::filesystem::hard_link_count(file)==1&&dropin_local::io::equal_bytes(file,c.image->bytes);
    }
    bool exact_stock(const StockFacts& f)const noexcept{
        const auto& c=death_->candidate_;
        return f.world==c.package.world&&f.campaign==c.package.campaign&&f.actor==death_->owner_.actor_id&&
            f.key.level==c.package.base.level&&f.key.receipt==c.package.base.receipt&&f.key.byte_count==c.package.base.byte_count;
    }
    bool after_scope(const Context& live,Life life)const{
        // A stock QuickLoad reconstructs ALife and CActor, but not the owning
        // same-level server/scene. The network generation MUST still be closed.
        const auto& a=live.owner;const auto& b=death_->owner_;
        return life==Life::alive&&a.server==b.server&&a.scene==b.scene&&a.story&&a.actor&&
            a.world==b.world&&a.epoch==b.epoch&&a.level==b.level&&a.actor_id==b.actor_id&&
            !a.ready_guests&&!a.world_epoch&&profile_matches(live);
    }
public:
    Recovery()=default;Recovery(const Recovery&)=delete;Recovery& operator=(const Recovery&)=delete;
    void clear()noexcept{
        phase_=Phase::idle;engine_event_=fenced_=false;death_.reset();resume_.reset();command_.reset();saves_.clear();queued_at_=0;
    }
    std::optional<Resume> take_resume() noexcept {auto value=std::move(resume_);resume_.reset();return value;}
    bool authenticated_remote()const noexcept{return death_&&death_->candidate_.authenticated_remote;}
    bool automatic()const noexcept{return death_&&death_->automatic_;}
    bool managed()const noexcept{return death_&&death_->managed_;}
    bool offered()const noexcept{return phase_==Phase::offered;}
    bool queued()const noexcept{return phase_==Phase::queued;}
    std::string proposed_slot()const{return offered()?slot_name(death_->candidate_.package.base):std::string{};}
    bool awaiting_live()const noexcept{return phase_==Phase::returned;}
    bool requires_pinned()const noexcept{return engine_event_;}
    // Until the stock reader actually consumes our one-use pin, the native
    // loader may not tear down the living scene or ALife registry.
    bool input_consumed()const noexcept{return engine_event_&&phase_==Phase::input;}
    bool fenced()const noexcept{return fenced_;}
    bool offer(ConfirmedDeath&& proof)noexcept{
        try{
            if(phase_!=Phase::idle||!native_source(proof.owner_,proof.candidate_))return false;
            death_=std::move(proof);phase_=Phase::offered;return true;
        }catch(...){clear();return false;}
    }
    // Cheap owner checks every frame. Large byte/group comparisons occur only
    // at the actual explicit confirmation, authorization and verified load.
    bool current_dead(const Context& live,Life life,std::uint64_t now)const noexcept{
        try{return death_&&(offered()||(queued()&&now>=queued_at_&&now-queued_at_<queue_ms))&&
            cause_matches(life)&&live.owner.same(death_->owner_)&&profile_matches(live);}
        catch(...){return false;}
    }
    void invalidate()noexcept{(void)fail();}
    std::optional<Command> prepare(const Context& live,Life life,const std::filesystem::path& saves,
                                  std::uint64_t ticket,std::uint64_t now)noexcept{
        if(!offered())return {};
        try{
            if(!ticket||!exact_dead(live,life)||!dropin_local::io::separate(saves,death_->candidate_.transfer)){fail();return {};}
            const auto& c=death_->candidate_;const auto slot=slot_name(c.package.base);
            if(!checkpoint_file::valid_slot(slot)){fail();return {};}
            saves_=saves;command_=Command{slot,ticket};queued_at_=now;
            const auto file=saves_/(slot+".scop");
            // A cold host may serialize identical prior checkpoint bytes
            // under the same process-local epoch/generation again. The
            // reserved recovery filename can therefore already exist from
            // a former process. Only this newly verified death + exact
            // durable group may reuse the byte-identical ordinary single
            // link file. Do NOT overwrite or repair an occupied name.
            if(std::filesystem::exists(std::filesystem::symlink_status(file))){
                if(!disk_exact()){fail();return {};}
            }else{
                checkpoint_file::Header h{};std::memcpy(h.data(),c.image->bytes.data(),sizeof(h));
                if(!checkpoint_file::publish(saves,slot,h,c.image->bytes.data()+sizeof(h),c.image->bytes.size()-sizeof(h))){fail();return {};}
            }
            if(!disk_exact()){fail();return {};}
            phase_=Phase::queued;return command_;
        }catch(...){fail();return {};}
    }
    bool authorize(const Context& live,Life life,const std::string& slot,std::uint64_t ticket,std::uint64_t now)noexcept{
        if(!queued())return false;
        try{
            if(!command_||command_->slot!=slot||command_->ticket!=ticket||now<queued_at_||now-queued_at_>=queue_ms||
               !exact_dead(live,life)||!disk_exact())return fail();
            phase_=Phase::authorized;engine_event_=fenced_=true;return true;
        }catch(...){return fail();}
    }
    party_disk::Pinned loading(const char* slot)noexcept{
        if(phase_!=Phase::authorized||!slot||!command_||command_->slot!=slot){fail();return {};}
        phase_=Phase::reader;return death_->candidate_.image;
    }
    bool input(const char* slot,const void* bytes,std::size_t n,bool tagged)noexcept{
        if(phase_!=Phase::reader||!slot||command_->slot!=slot||!tagged||!bytes||n!=death_->candidate_.image->bytes.size()||
           std::memcmp(bytes,death_->candidate_.image->bytes.data(),n))return fail();
        phase_=Phase::input;return true;
    }
    bool stock_loaded(const char* slot,const party_disk::Pinned& image,const StockFacts& facts)noexcept{
        if(phase_!=Phase::input||!slot||command_->slot!=slot||image!=death_->candidate_.image||!exact_stock(facts))return fail();
        phase_=Phase::stock;return true;
    }
    bool event_ended(std::uint64_t ticket)noexcept{
        engine_event_=false;
        if(phase_!=Phase::stock||!command_||command_->ticket!=ticket)return fail();
        phase_=Phase::returned;return true;
    }
    bool finish(const Context& live,Life life)noexcept{
        if(!awaiting_live())return false;
        try{
            if(!after_scope(live,life)||!group_exact()||!disk_exact())return fail();
            std::optional<Resume> resume;
            if(death_->candidate_.managed_supplies)
                resume=Resume(death_->candidate_,death_->member_,death_->party_,live.owner,death_->owner_.world_epoch);
            clear();resume_=std::move(resume);return true;
        }catch(...){return fail();}
    }
};
}
