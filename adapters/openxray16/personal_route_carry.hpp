#pragma once
#include "personal_checkpoint_native.hpp"
#include "party_rollback_file.hpp"
#include "dropin_local_files.hpp"
#include "oxrmp/campaign.hpp"
#include <array>
#include <cmath>
#include <functional>
#include <thread>

namespace oxrmp::personal_route_carry {
// Portable owner-thread contract, not a network route or admission provider.
// The explicit private-observer integration must supply actual native
// route/scene/writer witnesses from the stock hooks. No Ready bypass.
using Key=personal::CheckpointKey;
using Capture=personal_checkpoint_native::Capture;
using Member=personal::CheckpointMember;
using Point=std::array<float,3>;
namespace fs=std::filesystem;
struct Owner {Profile profile;party_profile::World world;personal::Guid campaign;std::uint64_t session{};std::uint32_t generation{};std::uint16_t actor=UINT16_MAX;unsigned ready{};};
struct Target {Profile profile;std::uint32_t graph=UINT32_MAX,node=UINT32_MAX;Point position{},angle{};};
struct Route {Owner source;Key baseline;Target target;std::uint64_t nonce{},changer{};std::uint32_t transaction{};};
struct Arrival {Route route;std::string slot;party_disk::Pinned image;};
// Actual stock post-load facts, not an expected map name or a connected peer's claim.
struct Loaded {Profile profile;party_profile::World world;personal::Guid campaign;Key key;std::uint16_t actor=UINT16_MAX;std::uint32_t graph=UINT32_MAX,node=UINT32_MAX;};
using SourceWitness=std::function<bool(const Route&,const Capture&)>;
using ArrivalWitness=std::function<bool(const Route&,const Arrival&)>;
using LoadedWitness=std::function<bool(const Route&,const Loaded&)>;
using SceneWitness=std::function<bool(const Route&,const Owner&)>;
inline bool same_profile(const Profile& a,const Profile& b){return a.game==b.game&&a.adapter==b.adapter&&a.manifest==b.manifest&&a.protocol==b.protocol;}
inline bool same_key(Key a,Key b){return a.level==b.level&&a.receipt==b.receipt&&a.byte_count==b.byte_count;}
inline bool same_owner(const Owner& a,const Owner& b){return same_profile(a.profile,b.profile)&&a.world==b.world&&a.campaign==b.campaign&&
    a.session==b.session&&a.generation==b.generation&&a.actor==b.actor&&a.ready==b.ready;}
inline bool same_target(const Target& a,const Target& b){return same_profile(a.profile,b.profile)&&a.graph==b.graph&&a.node==b.node&&a.position==b.position&&a.angle==b.angle;}
inline bool same_route(const Route& a,const Route& b){return same_owner(a.source,b.source)&&same_key(a.baseline,b.baseline)&&same_target(a.target,b.target)&&
    a.nonce==b.nonce&&a.changer==b.changer&&a.transaction==b.transaction;}
inline bool finite(const Point& p){return std::all_of(p.begin(),p.end(),[](float v){return std::isfinite(v)&&std::abs(v)<=1000000.f;});}
inline bool owner_valid(const Owner& o){
    if(!party_profile::is_campaign(o.profile)||!o.world.valid()||o.campaign==personal::Guid{}||!o.session||!(o.generation&1u)||o.actor==UINT16_MAX||o.ready)return false;
    const auto at=o.profile.manifest.rfind(':');
    return at!=std::string::npos&&party_profile::manifest(o.world,o.profile.manifest.substr(at+1))==o.profile.manifest;
}
inline std::string slot_name(const Route& r){
    if(!r.nonce||!r.transaction)return {};
    // Same exact local slot recipe as the empty-Ready host travel path. No
    // caller-selected path or participant ID; host is always the stock owner.
    return "oxrmp_tr_"+std::to_string(r.nonce)+"_"+std::to_string(r.transaction)+"_1";
}
inline bool valid(const Route& r){
    const auto& a=r.source.profile;const auto& b=r.target.profile;
    const auto old=campaign_level_id(a.adapter),next=campaign_level_id(b.adapter);
    return owner_valid(r.source)&&party_profile::is_campaign(b)&&a.game==b.game&&a.protocol==b.protocol&&a.manifest==b.manifest&&
        old&&next&&old!=next&&r.baseline.level==old&&r.baseline.receipt&&checkpoint_size::valid_image(r.baseline.byte_count)&&
        r.target.graph!=UINT32_MAX&&r.target.node!=UINT32_MAX&&finite(r.target.position)&&finite(r.target.angle)&&
        r.changer&&checkpoint_file::valid_slot(slot_name(r));
}
inline bool key_equal(const personal::Binding& a,const personal::Binding& b){return a.manifest()==b.manifest()&&a.campaign()==b.campaign()&&a.player()==b.player();}
inline bool member_equal(const Member& a,const Member& b){return key_equal(a.key,b.key)&&a.expected_revision==b.expected_revision&&a.state==b.state;}
inline bool exact_members(const std::vector<Member>& a,const std::vector<Member>& b){return a.size()==b.size()&&std::equal(a.begin(),a.end(),b.begin(),member_equal);}
// Check the ENTIRE frozen live roster against the previously sealed source.
// States may have legitimately changed during play; identities/revisions may
// not. Offline members are included. No fallback to individual starter rows.
inline bool canonical_capture(const Route& r,Capture& captured,const personal::CheckpointResult& old){
    using State=personal_checkpoint_native::CaptureState;
    if(captured.state!=State::captured||!same_profile(captured.profile,r.source.profile)||captured.campaign!=r.source.campaign||
       old.status!=personal::Status::restored||captured.members.empty()||captured.members.size()>7||captured.members.size()!=old.members.size())return false;
    std::sort(captured.members.begin(),captured.members.end(),[](const Member& a,const Member& b){return a.key.player()<b.key.player();});
    for(std::size_t n=0;n<captured.members.size();++n){
        const auto& x=captured.members[n];const auto& y=old.members[n];
        if(!key_equal(x.key,y.key)||x.key.player()==personal::Guid{}||x.key.campaign()!=r.source.campaign||x.key.manifest()!=r.source.profile.manifest||
           !x.expected_revision||x.expected_revision!=y.expected_revision||!personal::valid(x.state)||
           !managed_survival::checkpointable(x.state.survival)||!managed_survival::checkpointable(y.state.survival)||
           // No live native survival producer exists yet. A known flag's
           // complete receive timestamp must survive route capture, not
           // merely the fact that its optional snapshot still exists.
           (y.state.survival&&x.state.survival!=y.state.survival)||(y.state.money&&!x.state.money)||!personal::retains_wound_knowledge(y.state,x.state)||
           !personal::retains_condition_knowledge(y.state,x.state)||!personal::retains_metabolism_knowledge(y.state,x.state))return false;
    }
    return true;
}
inline bool image_valid(const party_disk::Pinned& image){
    if(!image||!checkpoint_size::valid_image(image->bytes.size())||!image->receipt||
       checkpoint_file::fingerprint(image->bytes.data(),image->bytes.size())!=image->receipt)return false;
    checkpoint_file::Header h{};std::memcpy(h.data(),image->bytes.data(),sizeof(h));
    return h[0]==UINT32_MAX&&h[1]==7&&h[2]&&h[2]<=512u*1024u*1024u;
}
class Gate final{
    using Tag=unsigned char;
    enum class Phase {idle,prepared,failed,sealed,read,loaded,finished};
public:
    class Ticket final{
        friend class Gate;
        std::weak_ptr<Tag> tag_;
        explicit Ticket(const std::shared_ptr<Tag>& t)noexcept:tag_(t){}
    };
private:
    const fs::path profiles_,saves_;
    const std::thread::id thread_=std::this_thread::get_id();
    Phase phase_=Phase::idle;
    bool busy_=false,reader_pinned_=false;
    std::shared_ptr<Tag> tag_;
    std::optional<Route> route_;
    Capture capture_;
    std::vector<Member> source_group_;
    party_disk::Pinned image_;
    Key arrival_key_{};
    struct Busy {bool& flag;explicit Busy(bool& b):flag(b){flag=true;}~Busy(){flag=false;}};
    bool owner()const noexcept{return thread_==std::this_thread::get_id()&&!busy_;}
    bool knows(const Ticket& t)const noexcept{return owner()&&tag_&&t.tag_.lock()==tag_;}
    bool paths()const{return dropin_local::io::private_dir(profiles_)&&dropin_local::io::safe_dir(saves_)&&dropin_local::io::separate(profiles_,saves_);}
    bool empty_slot(const Route& r)const{
        std::error_code e;auto status=fs::symlink_status(saves_/(slot_name(r)+".scop"),e);
        return status.type()==fs::file_type::not_found&&(!e||e==std::errc::no_such_file_or_directory);
    }
    bool prior_current(const personal::Store& store)const{
        auto source=store.load_checkpoint(route_->source.profile,route_->source.campaign,route_->baseline);
        return source.status==personal::Status::restored&&exact_members(source_group_,source.members);
    }
    bool target_current(const personal::Store& store)const{
        auto group=store.load_checkpoint(route_->target.profile,route_->source.campaign,arrival_key_);
        return group.status==personal::Status::restored&&exact_members(capture_.members,group.members);
    }
    bool exact_arrival_file(const Arrival& a)const{
        const auto file=saves_/(a.slot+".scop");
        if(!paths()||!dropin_local::io::ordinary(file,false)||fs::hard_link_count(file)!=1||!image_valid(a.image))return false;
        checkpoint_file::Header h{};std::memcpy(h.data(),a.image->bytes.data(),sizeof(h));
        return checkpoint_file::verify(file,h,a.image->bytes.data()+sizeof(h),a.image->bytes.size()-sizeof(h));
    }
    void clear()noexcept{phase_=Phase::idle;tag_.reset();route_.reset();capture_={};source_group_.clear();image_.reset();arrival_key_={};reader_pinned_=false;}
public:
    explicit Gate(fs::path private_root,fs::path stock_saves):profiles_(std::move(private_root)),saves_(std::move(stock_saves)){}
    Gate(const Gate&)=delete;Gate& operator=(const Gate&)=delete;
    // An unrelated native load/new game, unexpected teardown or actual route
    // failure burns the in-process permit. Already immutable destination
    // checkpoints remain on disk for deliberate exact-save recovery only.
    bool invalidate()noexcept{
        if(!owner())return false;
        clear();phase_=Phase::failed;return true;
    }
    // Source witness must attest actual host-approved route, full native owner
    // capture and WRITE FENCE before source authority is revoked. No network
    // caller may supply it or choose a route/profile/roster here.
    std::optional<Ticket> prepare(const Route& r,Capture captured,const SourceWitness& witness)noexcept{
        if(!owner()||phase_!=Phase::idle||!witness)return {};
        Busy held(busy_);
        try{
            if(!valid(r)||captured.state!=personal_checkpoint_native::CaptureState::captured||captured.members.empty()||captured.members.size()>7||
               !same_profile(captured.profile,r.source.profile)||captured.campaign!=r.source.campaign||!paths()||!empty_slot(r)||!witness(r,captured))return {};
            const personal::Store store(profiles_);auto prior=store.load_checkpoint(r.source.profile,r.source.campaign,r.baseline);
            if(!canonical_capture(r,captured,prior)||!witness(r,captured)||!empty_slot(r))return {};
            auto tag=std::make_shared<Tag>(0);route_=r;capture_=std::move(captured);source_group_=std::move(prior.members);tag_=std::move(tag);
            phase_=Phase::prepared;return Ticket(tag_);
        }catch(...){clear();return {};}
    }
    // Only BEFORE any exclusive writer attempt and with independently verified
    // unchanged original native owner/route. Does not thaw or mutate inventory.
    bool cancel_before_writer(const Ticket& t,const SourceWitness& unchanged)noexcept{
        if(!knows(t)||phase_!=Phase::prepared||!unchanged)return false;
        Busy held(busy_);
        try{
            const personal::Store store(profiles_);
            if(!empty_slot(*route_)||!prior_current(store)||!unchanged(*route_,capture_))return false;
            clear();return true;
        }catch(...){return false;}
    }
    // The real stock writer must attest the exclusive arrival's exact saved
    // target graph/node/pose and story actor, under the same accepted native
    // route. Call AFTER the verified native write, BEFORE irreversible travel
    // authorization. Return false must refuse that stock departure.
    bool seal_arrival(const Ticket& t,const Arrival& a,const ArrivalWitness& witness)noexcept{
        if(!knows(t)||phase_!=Phase::prepared)return false;
        Busy held(busy_);phase_=Phase::failed; // every submitted writer attempt is one-use
        try{
            if(!witness||!same_route(*route_,a.route)||a.slot!=slot_name(*route_)||!a.image||!witness(*route_,a)||!exact_arrival_file(a))return false;
            const personal::Store store(profiles_);
            if(!prior_current(store)||!witness(*route_,a))return false;
            const Key key{campaign_level_id(route_->target.profile.adapter),a.image->receipt,a.image->bytes.size()};
            // Exactly one immutable whole-group publication, no per-member
            // update, no copy of an earlier destination checkpoint or starter.
            const auto sealed=store.seal_checkpoint(route_->target.profile,route_->source.campaign,key,capture_.members);
            if((sealed.status!=personal::Status::created&&sealed.status!=personal::Status::restored)||!exact_members(capture_.members,sealed.members))return false;
            image_=a.image;arrival_key_=key;phase_=Phase::sealed;return true;
        }catch(...){return false;}
    }
    // The verified exclusive native writer already sealed this exact image
    // and its entire private group. The actual departing Run may borrow the
    // SAME immutable allocation once for its matching stock reader. Do not
    // reopen the generated arrival .scop and accidentally load later changed
    // bytes or fall back to a fresh campaign if that file disappears.
    party_disk::Pinned pin_input(const Ticket& t,const std::string& slot)noexcept{
        try{
            if(!knows(t)||phase_!=Phase::sealed||reader_pinned_||!image_||slot!=slot_name(*route_))return {};
            reader_pinned_=true;return image_;
        }catch(...){return {};}
    }
    // BEFORE native unload, prove this is the actual pinned stock IReader,
    // not equal bytes from an unrelated disk reader. The exact immutable
    // group is checked again after the actual native graph/registry load.
    bool load_input(const Ticket& t,const std::string& slot,const void* bytes,std::size_t size)noexcept{
        if(!knows(t)||phase_!=Phase::sealed)return false;
        phase_=Phase::failed;
        // The stock IReader still owns the same shared allocation. Release
        // the route's reference; no additional large buffer is retained.
        auto image=std::move(image_);
        try{
            if(!image||!reader_pinned_||slot!=slot_name(*route_)||!bytes||
               size!=image->bytes.size()||bytes!=image->bytes.data()||!image_valid(image))return false;
            phase_=Phase::read;return true;
        }catch(...){return false;}
    }
    bool stock_loaded(const Ticket& t,const Loaded& facts,const LoadedWitness& witness)noexcept{
        if(!knows(t)||phase_!=Phase::read)return false;
        Busy held(busy_);phase_=Phase::failed;
        try{
            const auto& r=*route_;
            if(!witness||!same_profile(facts.profile,r.target.profile)||!(facts.world==r.source.world)||facts.campaign!=r.source.campaign||
               !same_key(facts.key,arrival_key_)||facts.actor!=r.source.actor||facts.graph!=r.target.graph||facts.node!=r.target.node||!witness(r,facts))return false;
            const personal::Store store(profiles_);if(!target_current(store))return false;
            phase_=Phase::loaded;return true;
        }catch(...){return false;}
    }
    // Only the ACTUAL ready new stock scene/owner with different session, exact
    // destination and still no Ready guests can carry this frozen group to the
    // next normal native writer. This is data for the existing checkpoint Gate,
    // not a published checkpoint; that writer must seal under its own proof.
    std::optional<Capture> capture_for_writer(const Ticket& t,const Owner& fresh,const SceneWitness& witness)noexcept{
        if(!knows(t)||phase_!=Phase::loaded)return {};
        Busy held(busy_);phase_=Phase::failed;
        // Call only for the actual ready replacement owner. A mismatched
        // replacement or failed witness must not become a later admission.
        try{
            const auto& r=*route_;
            if(!witness||!owner_valid(fresh)||fresh.session==r.source.session||!same_profile(fresh.profile,r.target.profile)||
               !(fresh.world==r.source.world)||fresh.campaign!=r.source.campaign||fresh.actor!=r.source.actor||!witness(r,fresh))return {};
            const personal::Store store(profiles_);if(!target_current(store)||!witness(r,fresh))return {};
            Capture out{personal_checkpoint_native::CaptureState::captured,r.target.profile,r.source.campaign,capture_.members};
            phase_=Phase::finished;tag_.reset();image_.reset();return out;
        }catch(...){return {};}
    }
};
}
