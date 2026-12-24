// Included exactly once from Level.cpp AFTER pending_resident_actor.hpp. All
// native CSEs live here on the game-owner thread; no Lua, stock CInventory,
// engine item ID, shared physics shell, or frontend object is ever registered.
#include "pending_inventory_hooks.hpp"
#include "pending_inventory_activation.hpp"
#include "pending_inventory_actions.hpp"
#include "pending_inventory_startup.hpp"
#include "resident_medkit.hpp"
#include "dropin_member_binding.hpp"
#include "personal_checkpoint_native.hpp"
#include "party_rollback_hooks.hpp"

namespace oxrmp::pending_inventory {
namespace {
using RI=resident_inventory::NativeBook;
using Key=personal::CheckpointKey;
using Point=resident_inventory::Point;
using Result=observer_action::Result;
using Kind=observer_action::Kind;
using Outcome=observer_action::Outcome;
using CaptureState=personal_checkpoint_native::CaptureState;
using Capture=personal_checkpoint_native::Capture;
namespace fs=std::filesystem;
struct Anchor {
    dropin_local::Manifest package;
    personal::Binding binding;
    fs::path root;
    companion::Authority authority;
    Key key()const noexcept{return {package.base.level,package.base.receipt,package.base.byte_count};}
    resident_inventory::Scope scope()const{return {package.target,package.campaign,authority.session,authority.world};}
};
bool equal(const Anchor& a,const Anchor& b){
    return dropin_local::same(a.package,b.package)&&same(a.binding,b.binding)&&a.root==b.root&&a.authority==b.authority;
}
Approval approval()noexcept{
    const auto* e=std::getenv("OXRMP_HOST_OBSERVER_ITEMS");
    if(!e)return Approval::off;
    if(!std::strcmp(e,"first"))return Approval::first;
    if(!std::strcmp(e,"returning"))return Approval::returning;
    return Approval::off;
}
// This is an actual completed host native writer proof, not idle network
// presence or the client's downloaded baseline claim. This first mode has
// precisely one pending locally paired guest, not mixed stock Ready peers.
std::optional<Anchor> current_anchor(){
    if(approval()==Approval::off||!dropin_local::opt_in()||!resident::observer_walk_enabled()||
       !native::is_host()||!native::shared_campaign()||!native::sync_members().empty())return {};
    auto m=party_rollback::host_local_package();const auto proof=party_rollback::host_world_proof();
    const auto authority=native::companion_authority();
    if(!m||!proof||!proof->data||!authority.open()||m->base.epoch!=authority.session||
       !(proof->base==m->base)||proof->campaign!=m->campaign||!(proof->data->party.world==m->world)||
       proof->data->party.members!=std::vector<std::uint64_t>{1}||proof->data->party.epoch!=m->base.epoch||
       proof->data->party.level!=m->base.level)return {};
    const auto dir=dropin_local::configured();
    if(dir.empty()||!dropin_local::io::private_dir(dir)||!dropin_local::io::private_dir(dir.parent_path()))return {};
    auto binding=dropin_member::binding(dir,m->target,m->campaign);
    if(!binding)return {};
    return Anchor{std::move(*m),std::move(*binding),dir.parent_path(),authority};
}
// Only actual loaded native save data may seed a returning host's first
// group before any pending observer connects. No candidate.bin or latest
// sidecar guess, nor ordinary individual-profile restoration.
std::optional<StartupSource> startup_source(){
    if(auto now=current_anchor())return StartupSource{now->package.target,now->package.campaign,now->key(),now->binding,now->root};
    // A current package whose proof or binding was rejected is never a reason
    // to silently choose an older loaded receipt.
    if(party_rollback::host_local_package())return {};
    const auto loaded=party_rollback::host_loaded_checkpoint();
    if(!loaded||!g_pGameLevel||!native::is_host()||!native::shared_campaign()||!native::sync_members().empty())return {};
    const auto dir=dropin_local::configured();
    if(dir.empty()||!dropin_local::io::private_dir(dir)||!dropin_local::io::private_dir(dir.parent_path()))return {};
    const Profile profile{Game::call_of_pripyat,std::string("openxray16:")+g_pGameLevel->name().c_str(),native::campaign_manifest(),wire_version};
    if(loaded->key.level!=campaign_level_id(profile.adapter))return {};
    auto binding=dropin_member::binding(dir,profile,loaded->campaign);
    if(!binding)return {};
    return StartupSource{profile,loaded->campaign,loaded->key,*binding,dir.parent_path()};
}
bool pristine_namespace(){
    const auto dir=dropin_local::configured();
    if(dir.empty()||!dropin_local::io::private_dir(dir.parent_path()))return false;
    std::error_code ec;const auto state=fs::symlink_status(dir.parent_path()/"oxrmp-personal-v1",ec);
    return state.type()==fs::file_type::not_found&&(!ec||ec==std::errc::no_such_file_or_directory);
}
bool matches_offer(const Anchor& a,const observer_control::Lease& lease,const personal::Binding& key){
    const auto& o=lease.offer();
    return lease.alive()&&lease.session()==a.authority.session&&lease.world()==a.authority.world&&
        same(a.binding,key)&&observer_action::matches(key,o)&&o.base==a.package.base&&o.campaign==a.package.campaign&&
        o.target.game==a.package.target.game&&o.target.protocol==a.package.target.protocol&&
        o.target.adapter==a.package.target.adapter&&o.target.manifest==a.package.target.manifest;
}
Point point(const Fvector& p){return {p.x,p.y,p.z};}
Fvector vector(const Point& p){Fvector v;v.set(p[0],p[1],p[2]);return v;}
Capture capture_for_save();void finish_save(bool published);
class Runtime final {
    std::optional<Anchor> anchor_;
    // Retain already enrolled durable member metadata even if the body/socket
    // reconnects or the newly sealed group has no live native book yet.
    std::optional<personal::Binding> known_;
    std::unique_ptr<RI> book_;
    std::optional<observer_control::Lease> action_lease_;
    bool frozen_=false,installed_=false,capture_pending_=false,failed_=false;
    bool current()const{
        const auto now=current_anchor();return anchor_&&now&&equal(*anchor_,*now);
    }
    bool same_scope(const resident_inventory::Scope& s)const{
        return anchor_&&s.session==anchor_->authority.session&&s.world==anchor_->authority.world&&s.campaign==anchor_->package.campaign&&
            s.target.game==anchor_->package.target.game&&s.target.protocol==anchor_->package.target.protocol&&
            s.target.adapter==anchor_->package.target.adapter&&s.target.manifest==anchor_->package.target.manifest;
    }
    bool verified_pair(const observer_control::Lease& lease,const personal::Binding& binding)const{
        if(!anchor_||!matches_offer(*anchor_,lease,binding)||!native::observer_control_active(lease))return false;
        const auto paired=native::observer_action_binding(lease);
        const auto local=resident::pending_residents().current_lease(lease.offer().token);
        return paired&&same(*paired,binding)&&local&&local->same_lifetime(lease)&&resident::pending_residents().custody_link(lease).has_value();
    }
    std::optional<Point> position(const resident::Link& link)const{
        if(!action_lease_||!anchor_||!verified_pair(*action_lease_,anchor_->binding))return {};
        auto& bodies=resident::pending_residents();const auto current=bodies.custody_link(*action_lease_);
        const auto at=bodies.walk_position(*action_lease_);
        if(!current||current->id!=link.id||!current->socket.same(link.socket)||!at)return {};
        const auto p=point(*at);return resident_inventory::finite(p)?std::optional<Point>{p}:std::nullopt;
    }
    bool reach(const Point& from,const Point& target)const{
        if(!action_lease_||!anchor_||!verified_pair(*action_lease_,anchor_->binding)||!resident_inventory::finite(target))return false;
        const auto at=resident::pending_residents().walk_position(*action_lease_);
        return at&&point(*at)==from&&resident::pending_residents().reach(*action_lease_,vector(target));
    }
    bool prepare_book(const Anchor& a,const observer_control::Lease& lease,const personal::Binding& key){
        if(failed_)return false;
        if(book_)return anchor_&&equal(*anchor_,a)&&!frozen_&&verified_pair(lease,key);
        // If a former native world ended without a successful seal, never
        // import its uncommitted state or guess another checkout from a name.
        if(known_&&!same(*known_,a.binding))return false;
        anchor_=a;
        if(!verified_pair(lease,key)){anchor_.reset();return false;}
        // current_anchor is sourced only from the actual completed native
        // writer proof and its published (byte-verified) host package. No
        // export bytes are installed from this action. Re-reading a large
        // save here would stall the owner frame past the paired action TTL;
        // the local spectator separately verified its own input package.
        auto witness=[&](){return current()&&verified_pair(lease,key);};
        personal::Store store(a.root);
        auto group=prepare(store,a.package.target,a.package.campaign,a.key(),a.binding,approval(),witness);
        if(!group){anchor_.reset();return false;}
        known_=a.binding; // an exact immutable group now exists, even if a native CSE fails to materialize
        if(!install()){anchor_.reset();return false;}
        frozen_=true;
        auto book=std::make_unique<RI>(a.scope(),
            [this](const auto& s){return same_scope(s)&&current();},
            [this](const auto& s){return same_scope(s)&&!frozen_&&!party_rollback::actions_blocked()&&!Device.Paused();},
            [this](const auto& link){return position(link);},[this](const auto& from,const auto& target){return reach(from,target);},
            resident_inventory::Origin::returning_checkpoint);
        if(!book->restore_checkpoint(store,a.key(),{a.binding},[&](const auto& scope,Key k){
            return same_scope(scope)&&resident_inventory::same_checkpoint(k,a.key())&&witness();})){
            anchor_.reset();frozen_=false;return false;
        }
        book_=std::move(book);frozen_=false;return true;
    }
public:
    bool install(){
        if(installed_)return true;
        if(!personal_checkpoint_native::install(&capture_for_save,&finish_save))return false;
        installed_=true;return true;
    }
    Outcome handle(const observer_control::Lease& lease,const personal::Binding& key,Kind kind){
        if(kind!=Kind::inspect&&kind!=Kind::drop_medkit&&kind!=Kind::pickup_medkit)return Result::denied;
        if(frozen_||failed_||party_rollback::actions_blocked()||Device.Paused())return Result::busy;
        auto a=current_anchor();if(!a||!matches_offer(*a,lease,key))return Result::denied;
        if(!prepare_book(*a,lease,key)||!book_||!verified_pair(lease,key))return Result::denied;
        action_lease_=lease;struct Reset{std::optional<observer_control::Lease>& l;~Reset(){l.reset();}}reset{action_lease_};
        const auto link=resident::pending_residents().custody_link(lease);if(!link||!position(*link))return Result::denied;
        auto member=book_->enroll_restored(*link,key,[&](const auto& s,const auto& offered,const auto& bound){
            return same_scope(s)&&offered.id==link->id&&offered.socket.same(link->socket)&&verified_pair(lease,bound);
        });
        if(!member)return Result::denied;
        const auto at=position(*link);if(!at)return Result::denied;
        return action(*book_,*member,kind,[&](const Point& target){return reach(*at,target);});
    }
    Capture capture(){
        if(approval()==Approval::off&&!book_&&!known_)return {CaptureState::unused,{},{},{}};
        // Every attempted native save fences writes before any proof/read,
        // even if the package or group is no longer available.
        frozen_=true;capture_pending_=true;
        if(failed_)return {CaptureState::blocked,{},{},{}};
        if(!book_){
            // Startup or a disconnected member after an earlier seal. The
            // exact group must be restored/captured BEFORE new package export.
            auto captured=capture_startup(approval(),pristine_namespace(),startup_source(),known_);
            if(captured.state==CaptureState::captured)known_=captured.members.front().key;
            if(captured.state==CaptureState::unused){frozen_=false;capture_pending_=false;}
            return captured;
        }
        auto a=current_anchor();
        if(!a||!known_||!same(a->binding,*known_))return {CaptureState::blocked,{},{},{}};
        if(book_){
            if(!anchor_||!equal(*anchor_,*a))return {CaptureState::blocked,{},{},{}};
            const auto snapshot=book_->snapshot();
            if(!snapshot)return {CaptureState::blocked,{},{},{}}; // includes a private kit still on the ground
            auto rows=book_->checkpoint_members<personal::CheckpointMember>(*snapshot);
            if(!rows||rows->size()!=1||!same(rows->front().key,a->binding)||medkit_count(rows->front().state)>1)return {CaptureState::blocked,{},{},{}};
            return {CaptureState::captured,a->package.target,a->package.campaign,std::move(*rows)};
        }
        return {CaptureState::blocked,{},{},{}};
    }
    void finish(bool published){
        if(!capture_pending_)return;
        capture_pending_=false;
        if(!published){failed_=true;Msg("OXRMP: private inventory save not sealed; custody fenced, last confirmed group retained");return;}
        // Only the native writer has confirmed atomic publication. Old native
        // objects are released before any new exact group is read/instantiated.
        action_lease_.reset();book_.reset();anchor_.reset();frozen_=false;
    }
    void shutdown(){
        action_lease_.reset();
        // Actual native shutdown can destroy configuration/engine state. A
        // mere pending observer reconnect doesn't call this hook. The last
        // durable group remains; unsaved CSE state is not auto-applied elsewhere.
        if(book_){Msg("OXRMP: private inventory native world ended; unsealed changes not carried into another world");book_.reset();}
        anchor_.reset();frozen_=false;capture_pending_=false;failed_=false;
        // The next actual native world must prove its loaded exact group;
        // no authorization or unsaved snapshot crosses a native teardown.
        known_.reset();
    }
};
Runtime& runtime(){static Runtime instance;return instance;}
Capture capture_for_save(){try{return runtime().capture();}catch(...){return {CaptureState::blocked,{},{},{}};}}
void finish_save(bool published){try{runtime().finish(published);}catch(...){}}
}
Outcome handle(const observer_control::Lease& lease,const personal::Binding& key,Kind kind)noexcept{
    try{return runtime().handle(lease,key,kind);}catch(...){return Result::denied;}
}
void native_shutdown()noexcept{try{runtime().shutdown();}catch(...){}}
bool prepare_save_provider()noexcept{
    try{return approval()==Approval::off||runtime().install();}catch(...){return false;}
}
}
