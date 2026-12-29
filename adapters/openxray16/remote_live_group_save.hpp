#pragma once
#include "managed_supply_checkpoint.hpp"
#include "menu_host_loaded_group.hpp"
#include <array>

namespace oxrmp::remote_live_group_save {
using Images=std::vector<managed_supply::MemberImage>;
// A new listener may use an identical immutable checkpoint only after an
// actual listener outage on the SAME real stock scene and load reader.
// A scene/load transition can never borrow this lane, even when save bytes
// and the campaign identity happen to match.
inline bool same_listener_reader(const dropin_local::Manifest& previous,pending_inventory::ReaderWorld before,
        const dropin_local::Manifest& actual,pending_inventory::ReaderWorld current)noexcept{
    try{return before.scene&&before.scene!=UINT64_MAX&&before.load&&before.load!=UINT64_MAX&&before==current&&dropin_local::same(previous,actual);}catch(...){return false;}
}
// Actual Registry-only proof of a real independent pre-role stock kit trial
// and the signed pending member's ACK of the fresh-writer reconnect notice.
class LateTrial final{
    friend class oxrmp::native_guest::Registry;
    personal::CheckpointMember first_;
    std::uint32_t generation_{};
    lifetime::Mark actual_;
    LateTrial(personal::CheckpointMember first,std::uint32_t generation,lifetime::Mark actual):
        first_(std::move(first)),generation_(generation),actual_(actual){}
public:
    const personal::CheckpointMember& first()const noexcept{return first_;}
    std::uint32_t generation()const noexcept{return generation_;}
    bool live()const noexcept{return generation_&&actual_.alive();}
};
struct LateCapture{LateTrial trial;Images images;};
// Each genuine supplemental trial survives its original Registry only as
// immutable new common-key/member provenance. Independent absent members
// may coexist; taking one cannot erase another. This is a fixed local bank,
// never an item/role grant or another first-enrollment source.
struct FirstBank{
private:
    friend class Capture;
    std::array<std::optional<pending_inventory::FirstEnrollment>,bootstrap::max_managed_guests> slots_{};
    personal::CheckpointKey key{};
    std::uint64_t load{};
    void clear()noexcept{for(auto& row:slots_)row.reset();key={};load=0;}
    bool matches_scope(personal::CheckpointKey exact,std::uint64_t history)const noexcept{
        return history&&load==history&&resident_inventory::same_checkpoint(key,exact);
    }
public:
    std::size_t size()const noexcept{return std::count_if(slots_.begin(),slots_.end(),[](const auto& row){return bool(row);});}
    bool empty()const noexcept{return size()==0;}
    bool can_add(personal::CheckpointKey exact,std::uint64_t history)const noexcept{
        return exact.level&&exact.receipt&&checkpoint_size::valid_image(exact.byte_count)&&history&&
            size()<slots_.size()&&(empty()||matches_scope(exact,history));
    }
    bool contains(const personal::Binding& exact)const noexcept{
        return std::any_of(slots_.begin(),slots_.end(),[&](const auto& row){return row&&pending_inventory::same(row->binding(),exact);});
    }
    bool remember(personal::CheckpointKey exact,std::uint64_t history,pending_inventory::FirstEnrollment value)noexcept{
        if(!can_add(exact,history)||contains(value.binding())||!value.matches_unspent(exact,value.member_))return false;
        const auto free=std::find_if(slots_.begin(),slots_.end(),[](const auto& row){return !row;});
        if(free==slots_.end())return false;
        free->emplace(std::move(value));key=exact;load=history;return true;
    }
    // The genuine authenticated pristine first publication may have 1–3
    // actual joined stock kits. Validate all issued receipts against that
    // exact complete immutable group before moving ANY receipt into this
    // bank. Legacy/pristine-looking restored rows cannot use this lane.
    bool remember_cohort(personal::CheckpointKey exact,std::uint64_t history,const pending_inventory::Members& sealed,
            std::vector<std::optional<pending_inventory::FirstEnrollment>>& receipts)noexcept{
        try{
            if(!empty()||!can_add(exact,history)||receipts.empty()||receipts.size()!=sealed.size()||receipts.size()>slots_.size())return false;
            for(const auto& receipt:receipts){
                if(!receipt||!receipt->authenticated_)return false;
                const auto* row=pending_inventory::select_member(sealed,receipt->binding());
                if(!row||row->expected_revision!=1||!(row->state==personal::managed_armed_starter())||
                   !receipt->matches_unspent(exact,*row)||std::count_if(receipts.begin(),receipts.end(),[&](const auto& sibling){
                       return sibling&&pending_inventory::same(sibling->binding(),receipt->binding());
                   })!=1)return false;
            }
            for(std::size_t n=0;n<receipts.size();++n){slots_[n].emplace(std::move(*receipts[n]));receipts[n].reset();}
            key=exact;load=history;return true;
        }catch(...){return false;}
    }
    void discard_older(std::uint64_t history)noexcept{if(!empty()&&history>load)clear();}
    bool ready(const managed_supply::Source& source,std::uint64_t history)const noexcept{
        if(!matches_scope(source.checkpoint,history))return false;
        const auto it=std::find_if(slots_.begin(),slots_.end(),[&](const auto& row){return row&&pending_inventory::same(row->binding(),source.member.key);});
        return it!=slots_.end()&&(*it)->matches_unspent(source.checkpoint,source.member);
    }
    std::optional<pending_inventory::FirstEnrollment> take(const managed_supply::Source& source,std::uint64_t history){
        discard_older(history); // a real newer stock reader, not new socket
        if(!matches_scope(source.checkpoint,history))return {};
        auto it=std::find_if(slots_.begin(),slots_.end(),[&](const auto& row){return row&&pending_inventory::same(row->binding(),source.member.key);});
        if(it==slots_.end()||!(*it)->matches_unspent(source.checkpoint,source.member))return {};
        auto out=std::move(*it);it->reset();if(empty())clear();return out;
    }
};
inline FirstBank& first_bank(){static FirstBank bank;return bank;}

struct Source {
    managed_supply::TransportWorld world;
    personal::CheckpointKey key;
    pending_inventory::Members original;
};
inline bool same(const Source& source,const managed_supply::Source& exact){
    const auto* member=pending_inventory::select_member(source.original,exact.member.key);
    return source.world.valid()&&managed_supply::valid(exact)&&managed_supply::same_profile(source.world.profile,exact.profile)&&
        source.world.campaign==exact.campaign&&resident_inventory::same_checkpoint(source.key,exact.checkpoint)&&
        member&&member->expected_revision==exact.member.expected_revision&&member->state==exact.member.state&&
        (source.original.size()==1?exact.group.empty():pending_inventory::same_members(source.original,exact.group));
}
// Start from the complete immutable roster. Each actual native Handoff can
// replace only its own stable row. An enrolled but absent player without a
// changed retained Handoff stays exactly as in the previous shared save.
inline std::optional<pending_inventory::Members> merge(const Source& source,const Images& images){
    using namespace pending_inventory;
    Roster roster;for(const auto& row:source.original)roster.push_back(row.key);
    if(!source.world.valid()||images.size()>bootstrap::max_managed_guests||
       !exact_group({personal::Status::restored,source.original},roster,true))return {};
    auto group=source.original;Roster seen;
    for(const auto& image:images){
        const auto& durable=image.durable;const auto& cap=image.capture;
        if(!same(source,durable)||!managed_supply::same_stock_world(source.world,image.world)||source.world.epoch!=image.world.epoch||
           cap.state!=personal_checkpoint_native::CaptureState::captured||!managed_supply::same_profile(cap.profile,durable.profile)||
           cap.campaign!=durable.campaign||cap.members.size()!=group.size()||
           std::any_of(seen.begin(),seen.end(),[&](const auto& key){return pending_inventory::same(key,durable.member.key);}))return {};
        for(const auto& original:source.original){
            const auto* row=select_member(cap.members,original.key);
            if(!row||row->expected_revision!=original.expected_revision||!managed_checkpoint_state(row->state)||
               (!pending_inventory::same(original.key,durable.member.key)&&!(row->state==original.state)))return {};
        }
        const auto* owned=select_member(cap.members,durable.member.key);
        auto dest=std::find_if(group.begin(),group.end(),[&](const auto& row){return pending_inventory::same(row.key,durable.member.key);});
        if(!owned||dest==group.end())return {};
        dest->state=owned->state;seen.push_back(durable.member.key);
    }
    return group;
}
inline bool same_images(const Source& source,const Images& a,const Images& b){
    if(a.size()!=b.size()||!merge(source,a)||!merge(source,b))return false;
    for(const auto& image:a){
        const auto it=std::find_if(b.begin(),b.end(),[&](const auto& x){return managed_supply::same(image.durable,x.durable);});
        if(it==b.end()||!pending_inventory::same_members(image.capture.members,it->capture.members))return false;
    }
    return true;
}
class Capture final {
    std::thread::id thread_=std::this_thread::get_id();
    Source source_;
    save_world_witness::Scope owner_;
    std::filesystem::path transfer_;
    std::vector<personal::Guid> approved_;
    Images images_;
    pending_inventory::Members merged_;
    bool attempted_{},sealed_{};
    std::optional<personal::CheckpointMember> first_;
    std::uint32_t first_generation_{};
    std::optional<personal::CheckpointKey> sealed_key_;
    Capture(Source source,save_world_witness::Scope owner,std::filesystem::path transfer,std::vector<personal::Guid> approved,
        Images images,pending_inventory::Members merged):source_(std::move(source)),owner_(std::move(owner)),transfer_(std::move(transfer)),
        approved_(std::move(approved)),images_(std::move(images)),merged_(std::move(merged)){}
    static bool first_row(const personal::CheckpointMember* row)noexcept{
        try{return row&&row->expected_revision==1&&row->state==personal::managed_armed_starter();}catch(...){return false;}
    }
    template<class Find>
    static bool forward_first(personal::CheckpointKey source,std::uint64_t before,
            personal::CheckpointKey destination,std::uint64_t after,Find&& find)noexcept{
        try{
            auto& bank=first_bank();bank.discard_older(before);
            if(bank.empty())return true;
            if(!bank.matches_scope(source,before)||!after||!destination.level||!destination.receipt||
               !checkpoint_size::valid_image(destination.byte_count))return false;
            // Validate every exact member's original unspent proof and
            // destination row BEFORE changing any key. No callback or
            // fallible operation may run during the all-row key commit.
            for(const auto& receipt:bank.slots_)if(receipt){
                const auto* row=find(receipt->binding());
                if(!first_row(row)||!receipt->matches_unspent(source,*row))return false;
            }
            for(auto& receipt:bank.slots_)if(receipt)receipt->key_=destination;
            bank.key=destination;bank.load=after;return true;
        }catch(...){return false;}
    }
    // All existing one-use trials must belong to this exact previous group
    // and be byte-for-byte unchanged, not already active/captured profiles.
    bool first_receipt_current()const noexcept{
        const auto& bank=first_bank();if(bank.empty())return true;
        if(!bank.matches_scope(source_.key,source_.world.stock_load))return false;
        for(const auto& receipt:bank.slots_)if(receipt){
            const auto* old=pending_inventory::select_member(source_.original,receipt->binding());
            const auto* next=pending_inventory::select_member(merged_,receipt->binding());
            if(!first_row(old)||!first_row(next)||!(old->state==next->state)||!receipt->matches_unspent(source_.key,*old)||
               std::any_of(images_.begin(),images_.end(),[&](const auto& image){return pending_inventory::same(image.durable.member.key,old->key);}))return false;
        }
        return true;
    }
public:
    static std::optional<Capture> begin(Source source,save_world_witness::Scope owner,std::filesystem::path transfer,
        std::vector<personal::Guid> approved,Images images){
        if(!owner.valid()||owner.members.size()!=1||owner.actor!=0||owner.epoch!=source.world.epoch||owner.level!=source.key.level||
           !(owner.world==source.world.world)||transfer.parent_path()!=source.world.root)return {};
        auto merged=merge(source,images);if(!merged)return {};
        first_bank().discard_older(source.world.stock_load);
        Capture out(std::move(source),std::move(owner),std::move(transfer),std::move(approved),std::move(images),std::move(*merged));
        return out.first_receipt_current()?std::optional<Capture>(std::move(out)):std::nullopt;
    }
    static std::optional<Capture> begin_late(Source source,save_world_witness::Scope owner,std::filesystem::path transfer,
        std::vector<personal::Guid> approved,LateCapture actual){
        const auto first=actual.trial.first();
        first_bank().discard_older(source.world.stock_load);
        if(!actual.trial.live()||source.original.empty()||source.original.size()>=bootstrap::max_managed_guests||
           !first_bank().can_add(source.key,source.world.stock_load)||first_bank().contains(first.key)||
           first.key.campaign()!=source.world.campaign||first.key.manifest()!=source.world.profile.manifest||
           first.expected_revision!=1||!(first.state==personal::managed_armed_starter())||
           pending_inventory::select_member(source.original,first.key)||!std::binary_search(approved.begin(),approved.end(),first.key.player()))return {};
        auto out=begin(std::move(source),std::move(owner),std::move(transfer),std::move(approved),std::move(actual.images));
        if(!out)return {};
        out->first_=first;out->first_generation_=actual.trial.generation();return out;
    }
    bool late()const noexcept{return bool(first_);}
    // If a normal shared save happens before this previously first member
    // finishes its new native activation, preserve the unconsumed fresh
    // confirmation only across the exact audited unchanged starter row.
    bool carry_first_receipt(personal::CheckpointKey destination)noexcept{
        if(!sealed_||!sealed_key_||!resident_inventory::same_checkpoint(*sealed_key_,destination)||!first_receipt_current())return false;
        return forward_first(source_.key,source_.world.stock_load,destination,source_.world.stock_load,
            [&](const auto& member){return pending_inventory::select_member(merged_,member);});
    }
    // A verified, dormant-group follow-up stock writer may publish the
    // already carried first member before that absent guest reconnects.
    // Its exact same reader, sealed key and unchanged row are mandatory.
    static bool carry_closed_first(const menu_host_loaded_group::Capture& saved,const menu_host_loaded_group::Scope& exact,
            personal::CheckpointKey destination)noexcept{
        auto& bank=first_bank();bank.discard_older(exact.reader.reader.load);
        if(bank.empty())return true;
        return forward_first(exact.reader.key,exact.reader.reader.load,destination,exact.reader.reader.load,
            [&](const auto& member){return saved.verified_member(exact,destination,member);});
    }
    static bool carry_dormant_arrival_first(const menu_host_loaded_group::Travel& route,
            const pending_inventory::LoadedCheckpoint& actual)noexcept{
        auto& bank=first_bank();const auto& old=route.source_reader();bank.discard_older(old.reader.load);
        if(bank.empty())return true;
        return forward_first(old.key,old.reader.load,actual.key,actual.reader.load,
            [&](const auto& member){return route.verified_arrival_member(actual,member);});
    }

    // Called only after a genuine local verified common-load receipt (voted
    // manual or actual death rollback). The historical selected group may
    // precede a later ordinary save, but must contain the same still-unused
    // first member, independently verified against the previous current
    // group and the full exact closed profile census. No ordinary load can
    // create/refresh an old trial, even if a starter happens to look alike.
    static bool carry_rollback_first(const dropin_local::Manifest& source,const dropin_local::Manifest& target,
            const std::filesystem::path& transfer,pending_inventory::ReaderWorld before,const pending_inventory::LoadedCheckpoint& actual)noexcept{
        try{
            auto& bank=first_bank();bank.discard_older(before.load);if(bank.empty())return true;
            const personal::CheckpointKey old{source.base.level,source.base.receipt,source.base.byte_count};
            const personal::CheckpointKey next{target.base.level,target.base.receipt,target.base.byte_count};
            if(!before.scene||!before.load||before.load==UINT64_MAX||!actual.reader.scene||actual.reader.scene<before.scene||
               actual.reader.load!=before.load+1||!bank.matches_scope(old,before.load)||
               !dropin_local::valid(source)||!dropin_local::valid(target)||source.campaign!=target.campaign||
               !(source.world==target.world)||!bootstrap::compatible_world(source.target,target.target)||
               actual.campaign!=target.campaign||!(actual.world==target.world)||actual.actor!=0||!resident_inventory::same_checkpoint(actual.key,next)||
               !dropin_local::seeded(transfer)||dropin_local::marker(transfer)!=target.campaign)return false;
            const auto prior_approved=remote_member_auth::members(remote_member_auth::Role::host,source.target,source.campaign,true);
            const auto approved=remote_member_auth::members(remote_member_auth::Role::host,target.target,target.campaign,true);
            if(!prior_approved||!approved||*prior_approved!=*approved)return false;
            const personal::Store store(transfer.parent_path());
            const auto prior=store.load_closed_checkpoint(source.target,source.campaign,old,*approved);
            const auto restored=store.load_closed_checkpoint(target.target,target.campaign,next,*approved);
            if(prior.status!=personal::Status::restored||restored.status!=personal::Status::restored)return false;
            return forward_first(old,before.load,next,actual.reader.load,[&](const auto& member)->const personal::CheckpointMember*{
                const auto* original=pending_inventory::select_member(prior.members,member);
                const auto* chosen=pending_inventory::select_member(restored.members,member);
                if(!first_row(original)||!first_row(chosen)||!pending_inventory::same(original->key,chosen->key)||
                   original->expected_revision!=chosen->expected_revision||!(original->state==chosen->state))return nullptr;
                return chosen; // forward_first checks every exact unspent proof before any move
            });
        }catch(...){return false;}
    }

    std::optional<pending_inventory::FirstEnrollment> take_first_receipt(personal::CheckpointKey key){
        if(!sealed_||!first_||!sealed_key_||!resident_inventory::same_checkpoint(*sealed_key_,key))return {};
        pending_inventory::FirstEnrollment receipt(key,*first_,true,true);first_.reset();return std::optional<pending_inventory::FirstEnrollment>(std::move(receipt));
    }
    const Source& source()const noexcept{return source_;}
    const Images& images()const noexcept{return images_;}
    bool current(const save_world_witness::Scope& owner,const std::filesystem::path& transfer,const Images& retired)const{
        if(thread_!=std::this_thread::get_id()||!(owner==owner_)||transfer!=transfer_||!same_images(source_,images_,retired))return false;
        const auto approved=remote_member_auth::members(remote_member_auth::Role::host,source_.world.profile,source_.world.campaign,true);
        const auto group=personal::Store(source_.world.root).load_closed_checkpoint(source_.world.profile,source_.world.campaign,source_.key,approved_);
        return approved&&*approved==approved_&&group.status==personal::Status::restored&&pending_inventory::same_members(group.members,source_.original);
    }
    // This is a deliberately different source-only check from a successful
    // arrival writer. A route cancelled BEFORE entering native change_level
    // may recover the same source, but never consume a writer/shadow receipt.
    // The old listener can have revoked unused, never-exported invitations;
    // all actual enrolled rows and the exact physical inverse must remain.
    bool cancelled_source_current(const dropin_local::Manifest& previous,const dropin_local::Manifest& actual,
            pending_inventory::ReaderWorld read,const save_world_witness::Scope& owner,
            const std::filesystem::path& transfer,const std::vector<personal::Guid>& approved,
            const pending_inventory::Members& group,const Images& retired)const noexcept{
        try{
            const pending_inventory::ReaderWorld before{source_.world.scene_birth,source_.world.stock_load};
            const personal::CheckpointKey key{previous.base.level,previous.base.receipt,previous.base.byte_count};
            if(thread_!=std::this_thread::get_id()||attempted_||sealed_||first_||
               !same_listener_reader(previous,before,actual,read)||!(owner==owner_)||transfer!=transfer_||
               previous.campaign!=source_.world.campaign||!(previous.world==source_.world.world)||
               previous.base.epoch!=source_.world.epoch||!managed_supply::same_profile(previous.target,source_.world.profile)||
               !resident_inventory::same_checkpoint(key,source_.key)||approved.empty()||
               !std::is_sorted(approved.begin(),approved.end())||std::adjacent_find(approved.begin(),approved.end())!=approved.end()||
               !std::includes(approved_.begin(),approved_.end(),approved.begin(),approved.end())||
               !pending_inventory::same_members(group,source_.original)||!same_images(source_,images_,retired)||
               !first_receipt_current())return false;
            return std::all_of(group.begin(),group.end(),[&](const auto& member){
                return std::binary_search(approved.begin(),approved.end(),member.key.player());
            });
        }catch(...){return false;}
    }
    // Distinct stock change_level transaction: the already retired exact
    // live Handoffs are merged into the verified destination graph writer,
    // not the old source key or a copied host group.
    bool seal_arrival(const Profile& target,const std::filesystem::path& transfer,const Images& retired,
        const native_arrival_writer::Proof& proof,std::uint64_t nonce,std::uint64_t changer,std::uint32_t transaction){
        if(attempted_||first_||!first_receipt_current())return false;attempted_=true;
        auto destination=owner_;destination.level=campaign_level_id(target.adapter);
        if(!current(owner_,transfer,retired)||!party_profile::is_campaign(target)||!destination.level||
           destination.level==owner_.level||!bootstrap::compatible_world(target,source_.world.profile)||
           !(proof.source_scope==owner_)||!(proof.scope==destination)||proof.campaign!=source_.world.campaign||
           proof.nonce!=nonce||proof.changer!=changer||proof.transaction!=transaction||!proof.image||
           !proof.image->receipt||!checkpoint_size::valid_image(proof.image->bytes.size())||
           !proof.world||!(proof.world->party==destination)||!proof.world->object_digest||!proof.world->journal.digest)return false;
        const personal::CheckpointKey key{destination.level,proof.image->receipt,proof.image->bytes.size()};
        const personal::Store store(source_.world.root);
        const auto result=store.seal_closed_checkpoint(source_.world.profile,target,source_.world.campaign,source_.key,key,
            approved_,source_.original,merged_);
        if((result.status!=personal::Status::created&&result.status!=personal::Status::restored)||
           !pending_inventory::same_members(result.members,merged_)||!current(owner_,transfer,retired))return false;
        sealed_key_=key;sealed_=true;
        if(!arrival_current(target,transfer,key)){sealed_=false;sealed_key_.reset();return false;}
        return true;
    }
    // Only durable immutable source+destination values cross an actual
    // stock reader/scene birth. No old socket, CActor, role or live Handoff
    // authority can be reused by this arrival receipt.
    bool arrival_current(const Profile& target,const std::filesystem::path& transfer,personal::CheckpointKey key)const noexcept{
        try{
            if(thread_!=std::this_thread::get_id()||!sealed_||!sealed_key_||!resident_inventory::same_checkpoint(*sealed_key_,key)||
               key.level!=campaign_level_id(target.adapter)||transfer!=transfer_||dropin_local::marker(transfer)!=source_.world.campaign)return false;
            const auto prior=remote_member_auth::members(remote_member_auth::Role::host,source_.world.profile,source_.world.campaign,true);
            const auto approval=remote_member_auth::members(remote_member_auth::Role::host,target,source_.world.campaign,true);
            // An unexported unused invitation may be retired by the old
            // listener. Never accept a newly introduced or omitted saved ID.
            if(!prior||!approval||*prior!=*approval||!std::includes(approved_.begin(),approved_.end(),approval->begin(),approval->end()))return false;
            const personal::Store store(source_.world.root);
            const auto old=store.load_closed_checkpoint(source_.world.profile,source_.world.campaign,source_.key,*approval);
            const auto arrived=store.load_closed_checkpoint(target,source_.world.campaign,key,*approval);
            return old.status==personal::Status::restored&&pending_inventory::same_members(old.members,source_.original)&&
                arrived.status==personal::Status::restored&&pending_inventory::same_members(arrived.members,merged_);
        }catch(...){return false;}
    }
    // Only the genuine destination stock load callback may advance the
    // still unused original trial across scene birth; no old role follows.
    bool carry_arrival_first(const Profile& target,const std::filesystem::path& transfer,
            const pending_inventory::LoadedCheckpoint& actual)noexcept{
        auto& bank=first_bank();
        if(bank.empty())return true; // normal established travel has no first provenance
        if(!arrival_current(target,transfer,actual.key)||!first_receipt_current()||!(actual.world==source_.world.world)||
           actual.campaign!=source_.world.campaign||actual.actor!=source_.world.actor||!actual.reader.scene||
           actual.reader.scene==source_.world.scene_birth||source_.world.stock_load==UINT64_MAX||
           actual.reader.load!=source_.world.stock_load+1)return false;
        return forward_first(source_.key,source_.world.stock_load,actual.key,actual.reader.load,
            [&](const auto& member){return pending_inventory::select_member(merged_,member);});
    }
    bool seal(const save_world_witness::Scope& owner,const std::filesystem::path& transfer,const Images& retired,
        personal::CheckpointKey destination,const save_world_witness::Proof& proof){
        if(attempted_||!first_receipt_current())return false;attempted_=true;
        if(!current(owner,transfer,retired)||!proof.data||!(proof.data->party==owner_)||proof.campaign!=source_.world.campaign||
           proof.base.epoch!=owner.epoch||proof.base.level!=owner.level||proof.base.level!=destination.level||proof.base.receipt!=destination.receipt||
           proof.base.byte_count!=destination.byte_count||!proof.base.generation||!proof.data->object_digest||!proof.data->journal.digest)return false;
        const personal::Store store(source_.world.root);
        if(first_){
            if(proof.base.generation!=first_generation_)return false;
            const auto result=store.seal_closed_checkpoint_enroll(source_.world.profile,source_.world.campaign,source_.key,destination,
                approved_,source_.original,merged_,*first_);
            auto complete=merged_;complete.push_back(*first_);
            if((result.status!=personal::Status::created&&result.status!=personal::Status::restored)||!pending_inventory::same_members(result.members,complete))return false;
            const auto old=store.load_checkpoint(source_.world.profile,source_.world.campaign,source_.key);
            const auto read=store.load_closed_checkpoint(source_.world.profile,source_.world.campaign,destination,approved_);
            const auto approved_now=remote_member_auth::members(remote_member_auth::Role::host,source_.world.profile,source_.world.campaign,true);
            if(old.status!=personal::Status::restored||!pending_inventory::same_members(old.members,source_.original)||
               read.status!=personal::Status::restored||!pending_inventory::same_members(read.members,complete)||!approved_now||*approved_now!=approved_)return false;
            sealed_key_=destination;return sealed_=true;
        }
        const auto result=store.seal_closed_checkpoint(source_.world.profile,source_.world.campaign,source_.key,destination,approved_,source_.original,merged_);
        if((result.status!=personal::Status::created&&result.status!=personal::Status::restored)||!pending_inventory::same_members(result.members,merged_))return false;
        const auto read=store.load_closed_checkpoint(source_.world.profile,source_.world.campaign,destination,approved_);
        if(read.status!=personal::Status::restored||!pending_inventory::same_members(read.members,merged_)||!current(owner,transfer,retired))return false;
        sealed_key_=destination;return sealed_=true;
    }
};
class Travel final {
    Capture capture_;
    const Profile target_;
    const std::uint64_t nonce_,changer_;
    const std::uint32_t transaction_;
public:
    Travel(Capture capture,Profile target,std::uint64_t nonce,std::uint64_t changer,std::uint32_t tx):
        capture_(std::move(capture)),target_(std::move(target)),nonce_(nonce),changer_(changer),transaction_(tx){}
    const Source& source()const noexcept{return capture_.source();}
    bool source_reader_current(pending_inventory::ReaderWorld read)const noexcept{
        return read.scene==source().world.scene_birth&&read.load==source().world.stock_load;
    }
    bool cancelled_source_current(const dropin_local::Manifest& previous,const dropin_local::Manifest& actual,
            pending_inventory::ReaderWorld read,const save_world_witness::Scope& owner,
            const std::filesystem::path& transfer,const std::vector<personal::Guid>& approved,
            const pending_inventory::Members& group,const Images& retired)const noexcept{
        return capture_.cancelled_source_current(previous,actual,read,owner,transfer,approved,group,retired);
    }
    bool seal_arrival(const native_arrival_writer::Proof& proof,const std::filesystem::path& transfer,const Images& retired){
        return capture_.seal_arrival(target_,transfer,retired,proof,nonce_,changer_,transaction_);
    }
    bool current(const std::filesystem::path& transfer,personal::CheckpointKey key)const noexcept{
        return capture_.arrival_current(target_,transfer,key);
    }
    bool loaded_first(const std::filesystem::path& transfer,const pending_inventory::LoadedCheckpoint& actual)noexcept{
        return capture_.carry_arrival_first(target_,transfer,actual);
    }
};

}
