#pragma once
#include "dropin_member_binding.hpp"
#include "save_world_witness.hpp"
#include "pending_inventory_activation.hpp"
#include "managed_life_edge.hpp"
#include "oxrmp/remote_member_auth.hpp"

namespace oxrmp::host_only_rollback {
// Host-only eligibility, NOT a load ticket or a rescue participant. All four
// pointers describe the actual native owner's incarnation; they are retained
// as opaque identity comparisons, never dereferenced by this gate.
struct Owner {
    const void* server;const void* scene;const void* story;const void* actor;
    party_profile::World world;
    std::uint64_t epoch{},level{};
    std::uint32_t world_epoch{};
    std::uint16_t actor_id=UINT16_MAX;
    unsigned ready_guests{};
    bool valid()const noexcept{return server&&scene&&story&&actor&&world.valid()&&epoch&&level&&
        (world_epoch&1u)&&actor_id!=UINT16_MAX&&ready_guests==0;}
    bool same(const Owner& o)const noexcept{
        return valid()&&o.valid()&&server==o.server&&scene==o.scene&&story==o.story&&actor==o.actor&&
            world==o.world&&epoch==o.epoch&&level==o.level&&world_epoch==o.world_epoch&&actor_id==o.actor_id;
    }
};
enum class Life {unknown,alive,dead};
struct Candidate {
    dropin_local::Manifest package;
    save_world_witness::Proof proof;
    party_disk::Pinned image; // already captured immutable native writer bytes, no second permanent copy
    std::filesystem::path transfer; // trusted locally configured directory only
    bool managed_supplies=false; // local trusted restore format at the actual native writer
    bool authenticated_remote=false; // exact launcherless common native writer, no guest.member fallback
};
// Output is intentionally metadata, not a path, pinned image, authorization
// token or engine load command. It indicates eligibility for a future separate
// owner-thread restore coordinator, not that any restore was executed.
struct Notice {bool eligible{};bootstrap::BaselineId base;};
inline bool matching_binding(const personal::Binding& a,const personal::Binding& b){
    return a.manifest()==b.manifest()&&a.campaign()==b.campaign()&&a.player()==b.player();
}
inline bool matching_member(const personal::CheckpointMember& a,const personal::CheckpointMember& b){
    return matching_binding(a.key,b.key)&&a.expected_revision==b.expected_revision&&a.state==b.state;
}
inline personal::CheckpointKey key(const dropin_local::Manifest& m){
    return {m.base.level,m.base.receipt,m.base.byte_count};
}
inline bool native_source(const Owner& owner,const Candidate& c){
    const auto& m=c.package;const auto& proof=c.proof;
    if(!owner.valid()||!dropin_local::valid(m)||m.base.epoch!=owner.epoch||m.base.level!=owner.level||
       !(m.world==owner.world)||!proof.data||!(proof.base==m.base)||proof.campaign!=m.campaign||
       !proof.journal_revision||!proof.data->object_digest||!proof.data->journal.digest||
       !c.image||c.image->receipt!=m.base.receipt||c.image->bytes.size()!=m.base.byte_count)return false;
    const save_world_witness::Scope expected{owner.world,owner.epoch,owner.level,owner.actor_id,{1}};
    if(!(proof.data->party==expected)||proof.data->objects.empty()||proof.data->objects.size()>65535||
       !checkpoint_size::valid_image(c.image->bytes.size())||
       checkpoint_file::fingerprint(c.image->bytes.data(),c.image->bytes.size())!=m.base.receipt)return false;
    unsigned actors=0;for(const auto& o:proof.data->objects)if(o.id==owner.actor_id){
        if(o.parent!=UINT16_MAX)return false;
        ++actors;
    }
    checkpoint_file::Header h{};std::memcpy(h.data(),c.image->bytes.data(),sizeof(h));
    return actors==1&&h[0]==UINT32_MAX&&h[1]==7&&h[2]&&h[2]<=512u*1024u*1024u;
}
// Recheck the latest exact private export and compare its stock bytes with
// the pinned writer image, not with a fingerprint alone. Read only the
// existing local durable group, never enroll a member or fall back to starter.
inline std::optional<personal::CheckpointMember> local_checkpoint(const Candidate& c,pending_inventory::Members* complete=nullptr)noexcept{
    try{
        const auto& m=c.package;
        if(!dropin_local::seeded(c.transfer))return {};
        dropin_local::io::CacheUseLock lease(c.transfer,false); // entire exact stock-image/group reread
        if(!lease)return {};
        const auto declared=dropin_local::detail::discover_unlocked(c.transfer);
        if(!declared||!dropin_local::same(*declared,m)||!c.image||c.image->bytes.size()!=m.base.byte_count||
           !dropin_local::io::private_dir(c.transfer)||!dropin_local::io::private_dir(c.transfer.parent_path()))return {};
        const auto member=c.authenticated_remote?std::optional<personal::Binding>{}:dropin_member::binding(c.transfer,m.target,m.campaign);
        if(!c.authenticated_remote&&!member)return {};
        const auto file=c.transfer/(m.slot+".scop");
        if(!dropin_local::io::ordinary(file,false)||std::filesystem::hard_link_count(file)!=1||
           c.image->bytes.size()<=sizeof(checkpoint_file::Header))return {};
        checkpoint_file::Header h{};std::memcpy(h.data(),c.image->bytes.data(),sizeof(h));
        if(!checkpoint_file::verify(file,h,c.image->bytes.data()+sizeof(h),c.image->bytes.size()-sizeof(h)))return {};
        const personal::Store store(c.transfer.parent_path());
        if(c.authenticated_remote){
            if(!c.managed_supplies)return {};
            // The approved invitation list is capacity only. The actual
            // complete closed independent saved group is the enrolled party.
            const auto approved=remote_member_auth::members(remote_member_auth::Role::host,m.target,m.campaign,true);
            if(!approved)return {};
            auto group=store.load_closed_checkpoint(m.target,m.campaign,key(m),*approved);
            pending_inventory::Roster roster;for(const auto& row:group.members)roster.push_back(row.key);
            if(!pending_inventory::exact_group(group,roster,true)||group.members.empty())return {};
            // This local representative is only a comparison witness. All
            // independent member rows, including offline ones, are pinned.
            const auto selected=group.members.front();if(complete)*complete=std::move(group.members);return selected;
        }
        auto group=store.load_checkpoint(m.target,m.campaign,key(m));
        // The current recovery route returns to the same single-pair observer
        // inventory runtime as ordinary startup. A generically valid group
        // that this runtime cannot rehydrate must not arm a recovery promise.
        const auto roster=dropin_member::party_bindings(c.transfer,m.target,m.campaign);
        if(!roster||!pending_inventory::exact_group(group,*roster,c.managed_supplies))return {};
        const auto* row=pending_inventory::select_member(group.members,*member);
        if(!row)return {};
        auto selected=*row;
        if(complete)*complete=std::move(group.members);
        return selected;
    }catch(...){return {};}
}
// A one-use in-process receipt of an actual verified life edge. Only Gate
// can construct it; it cannot be serialized or copied into another session.
class ConfirmedDeath final {
    friend class Gate;
    friend class Recovery;
    Owner owner_;
    Candidate candidate_;
    personal::CheckpointMember member_;
    pending_inventory::Members party_;
    bool managed_{},automatic_{};
    ConfirmedDeath(Owner o,Candidate c,personal::CheckpointMember m,pending_inventory::Members party,bool managed=false,bool automatic=false)
        :owner_(o),candidate_(std::move(c)),member_(std::move(m)),party_(std::move(party)),managed_(managed),automatic_(managed||automatic){}
public:
    ConfirmedDeath(ConfirmedDeath&&)=default;
    ConfirmedDeath& operator=(ConfirmedDeath&&)=default;
    ConfirmedDeath(const ConfirmedDeath&)=delete;
    ConfirmedDeath& operator=(const ConfirmedDeath&)=delete;
};
class Gate final {
    struct Armed {Candidate candidate;personal::CheckpointMember member;pending_inventory::Members party;bool pristine_first{};};
    struct First {Candidate candidate;personal::Binding binding;personal::StarterKit kit;pending_inventory::Roster party;};
    std::optional<Owner> owner_;
    std::optional<Armed> armed_;
    std::optional<First> first_;
    std::optional<ConfirmedDeath> confirmed_;
    std::uint32_t greatest_generation_{};
    struct Present {personal::Guid player;native_guest_role::Scope scope;std::uint64_t role_id;lifetime::Mark role,body,link;std::uint64_t at;};
    std::array<std::optional<Present>,pending_inventory::managed_party_limit> present_{};
    void forget_presence()noexcept{for(auto& row:present_)row.reset();}
    bool positive_{};
    bool enrolled(personal::Guid campaign,personal::Guid player)const noexcept{
        if(!armed_||campaign==personal::Guid{}||player==personal::Guid{})return false;
        return std::count_if(armed_->party.begin(),armed_->party.end(),[&](const auto& member){
            return member.expected_revision&&member.key.campaign()==campaign&&member.key.player()==player;
        })==1;
    }
public:
    // A native fence, invalid observation, actor replacement or roster change
    // invalidates both life continuity and the candidate. Keep the generation
    // high water across fences: a used image cannot silently be armed again.
    void fence() noexcept{forget_presence();owner_.reset();armed_.reset();first_.reset();confirmed_.reset();positive_=false;}
    bool arm(const Owner& owner,Life life,const Candidate& c)noexcept{
        try{
            fence();
            if(life!=Life::alive||!native_source(owner,c)||c.package.base.generation<=greatest_generation_)return false;
            // An exact writer generation gets one eligibility attempt, even
            // if its group/disk evidence was missing. A later-created group
            // may not retroactively bless an earlier checkpoint.
            greatest_generation_=c.package.base.generation;
            pending_inventory::Members party;auto member=local_checkpoint(c,&party);if(!member)return false;
            armed_=Armed{c,std::move(*member),std::move(party)};owner_=owner;positive_=true;
            return true;
        }catch(...){fence();return false;}
    }
    // A genuinely pristine managed-first native writer is allowed to
    // reserve this generation for the initial paired member, whose group
    // cannot exist before the host export. This is NOT a second arm attempt.
    // Other missing/unreadable/invalid groups remain permanently ineligible.
    bool await_first(const Owner& owner,Life life,const Candidate& c,personal::StarterKit kit=personal::StarterKit::managed_supplies)noexcept{
        try{
            fence();
            if(life!=Life::alive||!c.managed_supplies||!personal::managed_kit(kit)||!native_source(owner,c)||c.package.base.generation<=greatest_generation_)return false;
            greatest_generation_=c.package.base.generation;
            if(!dropin_local::io::private_dir(c.transfer)||!dropin_local::io::private_dir(c.transfer.parent_path()))return false;
            const auto binding=dropin_member::binding(c.transfer,c.package.target,c.package.campaign);
            std::error_code ec;
            const auto state=std::filesystem::symlink_status(c.transfer.parent_path()/"oxrmp-personal-v1",ec);
            if(!binding||state.type()!=std::filesystem::file_type::not_found||(ec&&ec!=std::errc::no_such_file_or_directory))return false;
            const personal::Store store(c.transfer.parent_path());
            if(store.load_checkpoint(c.package.target,c.package.campaign,key(c.package)).status!=personal::Status::missing)return false;
            auto party=dropin_member::party_bindings(c.transfer,c.package.target,c.package.campaign);
            if(!party||party->empty()||party->size()>pending_inventory::managed_party_limit||(party->size()>1&&kit==personal::StarterKit::managed_armed))return false;
            first_=First{c,*binding,kit,*party};owner_=owner;positive_=true;return true;
        }catch(...){fence();return false;}
    }
    // A sibling receipt was produced by the SAME actual pristine group
    // publication. Its independent pre-body ruck audit may initialize fresh
    // native condition only AFTER the primary has armed that exact common
    // image. This is not a second arm or a recreated receipt from disk.
    bool confirm_secondary_first(const Owner& owner,Life life,const bootstrap::BaselineId& base,pending_inventory::FirstEnrollment& receipt)noexcept{
        // The outstanding native body attempt consumes its own receipt even
        // on a stale/failed gate. No later body may retry the same proof.
        struct Burn{pending_inventory::FirstEnrollment& receipt;bool accepted{};~Burn(){if(!accepted)receipt.invalidate();}} burn{receipt};
        try{
            if(!receipt.secondary()||first_||!armed_||!armed_->pristine_first||!positive_||!owner_||!owner_->same(owner)||life!=Life::alive||
               !(armed_->candidate.package.base==base)||!armed_->candidate.managed_supplies||armed_->party.size()<2||
               matching_binding(receipt.binding(),armed_->member.key)||!native_source(owner,armed_->candidate))return false;
            pending_inventory::Members party;
            const auto group=local_checkpoint(armed_->candidate,&party);
            if(!group||!matching_member(armed_->member,*group)||!pending_inventory::same_members(armed_->party,party))return false;
            const auto* row=pending_inventory::select_member(party,receipt.binding());
            // Every profile was created together in the exact original
            // pristine group, not a later or individually inferred starter.
            if(!row||row->expected_revision!=1||!(row->state==personal::managed_recipe(personal::StarterKit::managed_supplies))||
               std::any_of(party.begin(),party.end(),[](const auto& member){return member.expected_revision!=1||
                   !(member.state==personal::managed_recipe(personal::StarterKit::managed_supplies));}))return false;
            return burn.accepted=receipt.consume(key(armed_->candidate.package),*row);
        }catch(...){return false;}
    }
    bool confirm_first(const Owner& owner,Life life,const bootstrap::BaselineId& base,pending_inventory::FirstEnrollment& receipt)noexcept{
        if(receipt.secondary())return confirm_secondary_first(owner,life,base,receipt);
        if(!first_)return false;
        // A stale native owner, unexpected cohort or failed re-read consumes
        // the one reservation. Do not repair it from a later disk state.
        auto saved=std::move(first_);first_.reset();
        try{
            if(!positive_||!owner_||!owner_->same(owner)||life!=Life::alive||!(saved->candidate.package.base==base)||
               !native_source(owner,saved->candidate))return false;
            pending_inventory::Members party;
            auto group=local_checkpoint(saved->candidate,&party);
            if(!group||!matching_binding(group->key,saved->binding)||group->expected_revision!=1||
                !(group->state==personal::managed_recipe(saved->kit))||
                !pending_inventory::exact_group({personal::Status::restored,party},saved->party,true)||
                std::any_of(party.begin(),party.end(),[&](const auto& member){
                    return member.expected_revision!=1||!(member.state==personal::managed_recipe(saved->kit));})||
                !receipt.consume(key(saved->candidate.package),*group))return false;
            armed_=Armed{std::move(saved->candidate),std::move(*group),std::move(party),true};return true;
        }catch(...){return false;}
    }
    // Read-only owner-frame eligibility for an experimental native action
    // that may require rollback. The candidate/member here were already
    // sealed together and byte-compared by arm() or confirm_first(); a mere
    // pending enrollment or published metadata is not enough. Recovery
    // still independently re-verifies exact on-disk bytes and group at use.
    bool managed_checkpoint_ready(const Owner& owner,const bootstrap::BaselineId& base,const personal::Binding& member)const noexcept{
        const auto* row=armed_?pending_inventory::select_member(armed_->party,member):nullptr;
        return positive_&&owner_&&owner_->same(owner)&&armed_&&row&&row->expected_revision&&armed_->candidate.managed_supplies&&
            armed_->candidate.package.base==base&&armed_->candidate.image&&armed_->candidate.proof.data;
    }
    // Staging is not a game action or a fresh receipt. Only the exact armed
    // durable member, or the explicitly pristine reserved PRIMARY, can
    // start a native managed body. The caller independently attests that
    // the private namespace is still pristine; an interrupted first write
    // may not materialize a restored starter and bypass the reservation.
    bool managed_enrollment_ready(const Owner& owner,const bootstrap::BaselineId& base,
            const personal::Binding& member,bool pristine_first)const noexcept{
        if(managed_checkpoint_ready(owner,base,member))return true;
        return pristine_first&&first_&&!armed_&&positive_&&owner_&&owner_->same(owner)&&
            first_->candidate.managed_supplies&&first_->candidate.package.base==base&&
            matching_binding(first_->binding,member);
    }
    std::optional<ConfirmedDeath> take_death()noexcept{auto out=std::move(confirmed_);confirmed_.reset();return out;}
    bool present(const ManagedLife& life,const lifetime::Mark& link,std::uint64_t now)noexcept{
        // A missing ACK invalidates exactly that independently owned lease.
        // Another guest's still-fresh native life proof must survive.
        const auto forget_link=[&]{for(auto& row:present_)if(row&&row->link.same(link))row.reset();};
        if(!armed_||!owner_||!life.last_||!link.alive()||!now){forget_link();return false;}
        const auto& a=*life.last_;const auto& c=armed_->candidate;
        if(!a.role.alive()||!a.body.alive()||a.role.same(link)||a.body.same(link)||
           !(a.base==c.package.base)||!(a.world==owner_->world)||a.scope.world!=owner_->world_epoch||
           a.scope.token.epoch!=owner_->epoch||a.scope.identity.id==owner_->actor_id||
           !enrolled(a.campaign,a.scope.identity.member)){forget_link();return false;}
        std::optional<Present>* current=nullptr;std::optional<Present>* empty=nullptr;
        for(auto& row:present_){
            if(row&&(!row->role.alive()||!row->body.alive()||!row->link.alive()))row.reset();
            if(!row){if(!empty)empty=&row;continue;}
            if(row->link.same(link)){
                if(row->player!=a.scope.identity.member||!native_guest_role::same_owner(row->scope,a.scope)||row->role_id!=a.role_id||
                    !row->role.same(a.role)||!row->body.same(a.body)||now<row->at){row.reset();return false;}
                current=&row;continue;
            }
            // Duplicate member or any shared resource mark is ambiguous.
            // Do not preserve an automatic recovery authorization from it.
            if(row->player==a.scope.identity.member||row->scope.token.peer==a.scope.token.peer||
               row->scope.identity.id==a.scope.identity.id||row->scope.identity.native_client==a.scope.identity.native_client||
               row->scope.identity.birth==a.scope.identity.birth||row->role_id==a.role_id||
               row->role.same(a.role)||row->role.same(a.body)||row->role.same(link)||
               row->body.same(a.role)||row->body.same(a.body)||row->body.same(link)||
               row->link.same(a.role)||row->link.same(a.body)){
                row.reset();forget_link();return false;
            }
        }
        auto* slot=current?current:empty;
        if(!slot)return false;
        slot->emplace(Present{a.scope.identity.member,a.scope,a.role_id,a.role,a.body,link,now});return true;
    }
    bool confirm_managed(const Owner& owner,Life story,ManagedEdge& edge)noexcept{
        if(std::exchange(edge.spent_,true)||!owner_||!owner_->same(owner)||story==Life::unknown||!armed_||
           !(edge.world_==owner.world)||edge.scope_.world!=owner.world_epoch||edge.scope_.token.epoch!=owner.epoch||
           !edge.role_||!edge.step_||edge.scope_.identity.id==owner.actor_id||
           !(edge.base_==armed_->candidate.package.base)||!enrolled(edge.campaign_,edge.player_)||edge.scope_.identity.member!=edge.player_)return false;
        // An exact death consumes the candidate even if its durable state no
        // longer matches. It cannot be made valid later by restoring files.
        auto saved=std::move(*armed_);armed_.reset();positive_=false;forget_presence();
        try{
            pending_inventory::Members party;
            const auto group=local_checkpoint(saved.candidate,&party);
            if(!native_source(owner,saved.candidate)||!group||!matching_member(saved.member,*group)||
               !pending_inventory::same_members(saved.party,party))return false;
            confirmed_=ConfirmedDeath(owner,std::move(saved.candidate),std::move(saved.member),std::move(saved.party),true);
            return true;
        }catch(...){return false;}
    }
    std::optional<Notice> observe(const Owner& owner,Life life,std::uint64_t now=0)noexcept{
        if(!owner.valid()||life==Life::unknown){fence();return {};}
        if(!owner_||!owner_->same(owner)){fence();owner_=owner;positive_=life==Life::alive;return {};}
        if(life==Life::alive){confirmed_.reset();positive_=true;return {};}
        if(!positive_)return {}; // starting dead, repeated zero, or replay
        positive_=false;first_.reset(); // no enrollment can follow this closed life edge
        // Irrevocably consume before any disk/group checks. A failure cannot
        // later become a valid death transition merely because files change.
        auto saved=std::move(armed_);armed_.reset();
        if(!saved)return Notice{};
        const auto& c=saved->candidate;
        Notice result{false,c.package.base};
        try{
            pending_inventory::Members party;
            const auto group=local_checkpoint(c,&party);
            result.eligible=native_source(owner,c)&&group&&matching_member(saved->member,*group)&&pending_inventory::same_members(saved->party,party);
            const bool automatic=c.authenticated_remote||std::any_of(present_.begin(),present_.end(),[&](const auto& row){return row&&row->role.alive()&&
                row->body.alive()&&row->link.alive()&&now>=row->at&&now-row->at<250;});
            if(result.eligible)confirmed_=ConfirmedDeath(owner,std::move(saved->candidate),std::move(saved->member),std::move(saved->party),false,automatic);
            forget_presence();
        }catch(...){result.eligible=false;}
        return result;
    }
};
}
