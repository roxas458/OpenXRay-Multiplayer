// Included exactly once from Level.cpp AFTER pending_resident_actor.hpp. All
// native CSEs live here on the game-owner thread; no Lua, stock CInventory,
// engine item ID, shared physics shell, or frontend object is ever registered.
#include "pending_inventory_hooks.hpp"
#include "managed_supply_hooks.hpp"
#include "pending_inventory_activation.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
#include "managed_pstor_source.hpp"
#endif
#include "pending_inventory_actions.hpp"
#include "pending_inventory_startup.hpp"
#include "managed_scripted_emission.hpp"
#include "resident_medkit.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "managed_stock_jacket.hpp"
#include "managed_stock_echo.hpp"
#include "managed_stock_medusa.hpp"
#endif
#include "dropin_member_binding.hpp"
#include "personal_checkpoint_native.hpp"
#include "party_rollback_hooks.hpp"
#include "private_route_hooks.hpp"
#include "typed_stock_native.hpp"
#include "oxrmp/appearance.hpp"
#include <type_traits>
#include <atomic>
#include <utility>
#include <array>

namespace oxrmp::pending_inventory {
bool managed_requested() noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    const auto* v=std::getenv("OXRMP_HOST_OBSERVER_ITEMS");
    return v&&(managed_first_kit().has_value()||!std::strcmp(v,"managed-returning"));
#else
    return false;
#endif
}
std::optional<personal::StarterKit> managed_first_kit() noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    const auto* v=std::getenv("OXRMP_HOST_OBSERVER_ITEMS");
    if(v&&!std::strcmp(v,"managed-first"))return personal::StarterKit::managed_supplies;
    if(v&&!std::strcmp(v,"managed-first-armed"))return personal::StarterKit::managed_armed;
#endif
    return {};
}
namespace {
using RI=resident_inventory::NativeBook;
using Key=personal::CheckpointKey;
using Point=resident_inventory::Point;
using Result=observer_action::Result;
using Kind=observer_action::Kind;
using Outcome=observer_action::Outcome;
using CaptureState=personal_checkpoint_native::CaptureState;
using Capture=personal_checkpoint_native::Capture;
namespace wd=managed_supply::world_drop;
namespace wp=managed_supply::world_pickup;
namespace nh=managed_supply::npc_handoff;
namespace rl=managed_supply::reload;
namespace ph=managed_supply::hand;
bool world_busy()noexcept{return wd::journal().blocked()||wp::journal().blocked()||nh::journal().blocked()||rl::journal().blocked();}
namespace fs=std::filesystem;
struct Anchor {
    dropin_local::Manifest package;
    personal::Binding binding;
    Roster party;
    fs::path root;
    companion::Authority authority;
    Key key()const noexcept{return {package.base.level,package.base.receipt,package.base.byte_count};}
    resident_inventory::Scope scope()const{return {package.target,package.campaign,authority.session,authority.world};}
};
bool equal(const Anchor& a,const Anchor& b){
    return dropin_local::same(a.package,b.package)&&same(a.binding,b.binding)&&same_roster(a.party,b.party)&&a.root==b.root&&a.authority==b.authority;
}
Approval approval()noexcept{
    const auto* e=std::getenv("OXRMP_HOST_OBSERVER_ITEMS");
    if(!e)return Approval::off;
    if(!std::strcmp(e,"first")||managed_first_kit())return Approval::first;
    if(!std::strcmp(e,"returning")||(managed_requested()&&!std::strcmp(e,"managed-returning")))return Approval::returning;
    return Approval::off;
}
// This is an actual completed host native writer proof, not idle network
// presence or the client's downloaded baseline claim. This first mode has
// precisely one pending locally paired guest, not mixed stock Ready peers.
std::optional<Anchor> current_anchor(const personal::Binding* selected=nullptr){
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
    auto party=dropin_member::party_bindings(dir,m->target,m->campaign);
    if(!binding||!party||party->size()>managed_party_limit||(!managed_requested()&&party->size()!=1))return {};
    if(selected){
        if(std::none_of(party->begin(),party->end(),[&](const auto& member){return same(member,*selected);}))return {};
        binding=*selected;
    }
    return Anchor{std::move(*m),std::move(*binding),std::move(*party),dir.parent_path(),authority};
}
// Only actual loaded native save data may seed a returning host's first
// group before any pending observer connects. No candidate.bin or latest
// sidecar guess, nor ordinary individual-profile restoration.
std::optional<StartupSource> startup_source(const personal::Binding* selected=nullptr){
    if(auto now=current_anchor(selected))return StartupSource{now->package.target,now->package.campaign,now->key(),now->binding,now->root,now->party};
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
    auto party=dropin_member::party_bindings(dir,profile,loaded->campaign);
    if(!binding||!party||party->size()>managed_party_limit||(!managed_requested()&&party->size()!=1))return {};
    if(selected){
        if(std::none_of(party->begin(),party->end(),[&](const auto& member){return same(member,*selected);}))return {};
        binding=*selected;
    }
    return StartupSource{profile,loaded->campaign,loaded->key,*binding,dir.parent_path(),*party};
}
// Fresh actual stock owner scope, independent of the current probe package.
// The native writer's owner scope supplies exact world, level/actor, current
// epoch and empty Ready roster. Actual native scene birth and marked lineage
// must still resolve; no fake current-anchor/source is constructed here.
std::optional<managed_supply::TransportWorld> live_transport_world(){
    if(!managed_requested()||!dropin_local::opt_in()||!native::is_host()||!native::shared_campaign()||!g_pGameLevel)return {};
    const auto birth=private_route_native::scene_serial(&Level());
    const auto load=managed_scripted_emission::native_load_serial();
    if(!birth||!load)return {};
    const auto live=party_rollback::host_writer_scope();
    if(!live.valid()||live.members!=std::vector<std::uint64_t>{1})return {};
    const auto transfer=dropin_local::configured();
    if(transfer.empty()||!dropin_local::io::private_dir(transfer)||!dropin_local::io::private_dir(transfer.parent_path()))return {};
    const auto campaign=dropin_local::marker(transfer);const auto lineage=party_rollback::local_lineage_for_write(false);
    if(!campaign||!lineage||*lineage!=dropin_lineage::encode(*campaign))return {};
    // Marker/config/owner reads can outlive an old authority. Recheck both
    // the actual native stock-history identities and the complete current
    // writer scope before dereferencing the actual Level again; identical
    // actor ID alone does not distinguish QuickLoad.
    if(!g_pGameLevel||private_route_native::scene_serial(&Level())!=birth||managed_scripted_emission::native_load_serial()!=load||
       !(party_rollback::host_writer_scope()==live))return {};
    const Profile profile{Game::call_of_pripyat,std::string("openxray16:")+g_pGameLevel->name().c_str(),native::campaign_manifest(),wire_version};
    managed_supply::TransportWorld result{profile,live.world,*campaign,transfer.parent_path(),birth,live.epoch,live.actor,load};
    return campaign_level_id(profile.adapter)==live.level&&result.valid()?std::optional<managed_supply::TransportWorld>(std::move(result)):std::nullopt;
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
// Used by writer probes outside the owner-thread inventory bank. The atomic
// failure fence survives native teardown until a different completed reader.
std::atomic<std::uint64_t>& party_fault_load(){static std::atomic<std::uint64_t> failed{0};return failed;}
void mark_party_fault()noexcept{const auto load=managed_scripted_emission::native_load_serial();party_fault_load().store(load?load:UINT64_MAX,std::memory_order_release);}
class PartyRuntime;
class Runtime final {
    friend class PartyRuntime;
    const std::optional<personal::Binding> lane_;

    std::optional<Anchor> anchor_;
    managed_supply::Handoff custody_;
    managed_supply::RetiredBank retired_;
    std::optional<managed_supply::TransportWorld> managed_world_;
    struct PendingFirst{bootstrap::BaselineId base;lifetime::Mark owner;FirstEnrollment receipt;};
    std::optional<PendingFirst> pending_first_;
    lifetime::Mark view_life_,bag_life_;std::optional<guest_story::Scope> view_scope_;
    std::thread::id view_thread_{};
    ManagedView view_;ReloadApply reload_apply_;HandApply hand_apply_;HandApply echo_apply_;EchoReady echo_ready_;DebitRead debit_read_;DebitApply debit_apply_;WorldBegin drop_begin_;WorldPoll drop_poll_;
    std::optional<WorldPromotion> drop_;std::optional<std::uint8_t> drop_count_before_;
    std::optional<personal::Item> drop_jacket_before_,drop_echo_before_;
    PickupBegin pickup_begin_;PickupPoll pickup_poll_;
    std::optional<PickupKey> pickup_;std::optional<personal::State> pickup_before_;
    NpcBegin npc_begin_;NpcPoll npc_poll_;std::optional<NpcHandoffPending> npc_handoff_;
    void clear_view(){pending_first_.reset();view_={};view_life_={};bag_life_={};view_scope_.reset();view_thread_={};reload_apply_={};hand_apply_={};echo_apply_={};echo_ready_={};debit_read_={};debit_apply_={};drop_begin_={};drop_poll_={};pickup_begin_={};pickup_poll_={};npc_begin_={};npc_poll_={};}
    wd::Outcome world_fault()noexcept{wd::journal().fail();wp::journal().fail();nh::journal().fail();rl::journal().fail();mark_capture_failed();frozen_=true;return {wd::Status::recovery};}

    std::optional<Capture> merge_retired(const managed_supply::Source& source,std::optional<Capture> actual,
            const managed_supply::TransportWorld* world=nullptr)const{
        if(!actual)return {};
        if(retired_.empty())return actual;
        if(!world){if(!managed_world_)return {};world=&*managed_world_;}
        return retired_.compose(source,*world,std::move(*actual));
    }
    std::optional<Capture> managed_capture(const managed_supply::Source& source)const{
        if(!custody_.live())return merge_retired(source,custody_.snapshot(source));
        if(!frozen_||!custody_.owns(view_life_)||!view_||!bag_life_.alive())return {};
        const auto read=view_;const auto owner=view_life_;
        auto state=read(nullptr);
        return state?merge_retired(source,custody_.snapshot_live(source,owner,*state)):std::nullopt;
    }
    std::optional<managed_supply::Source> managed_source(const Anchor& a)const {
        const personal::Store store(a.root);
        auto group=store.load_checkpoint(a.package.target,a.package.campaign,a.key());
        if(!exact_group(group,a.party,true))return {};
        const auto* member=select_member(group.members,a.binding);if(!member)return {};
        return managed_supply::Source{a.package.target,a.package.campaign,a.key(),*member,a.party.size()>1?group.members:Members{}};
    }
    // Retain already enrolled durable member metadata even if the body/socket
    // reconnects or the newly sealed group has no live native book yet.
    std::optional<personal::Binding> known_;
    std::optional<Anchor> active_anchor()const{return current_anchor(known_?&*known_:nullptr);}

    std::unique_ptr<RI> book_;
    std::optional<observer_control::Lease> action_lease_;
    std::optional<Anchor> route_anchor_;
    std::optional<private_route_run::Source> route_source_;
    std::thread::id route_thread_{};
    bool frozen_=false,capture_pending_=false,failed_=false;
    std::atomic<std::uint64_t> managed_failed_load_{0};
    void mark_capture_failed()noexcept{
        failed_=true;
        if(managed_requested()||custody_.engaged()){
            const auto load=managed_scripted_emission::native_load_serial();
            managed_failed_load_.store(load?load:UINT64_MAX,std::memory_order_release);
            if(lane_)mark_party_fault();
        }
    }
    bool current()const{
        const auto now=active_anchor();return anchor_&&now&&equal(*anchor_,*now);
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
    static bool group_available(const Anchor& a){
        const personal::Store store(a.root);const auto group=store.load_checkpoint(a.package.target,a.package.campaign,a.key());
        if(exact_group(group,a.party,true))return select_member(group.members,a.binding)!=nullptr;
        return group.status==personal::Status::missing&&managed_first_kit().has_value()&&pristine_namespace();
    }
    bool admission_ready(const Anchor& a,const managed_supply::TransportWorld& live)const{
        if((lane_&&!same(*lane_,a.binding))||(known_&&!same(*known_,a.binding))||book_||frozen_||failed_||capture_pending_||
           route_source_||custody_.live()||pending_first_||world_busy()||!group_available(a))return false;
        if(!custody_.engaged())return !managed_world_;
        const auto durable=managed_source(a);const auto* base=custody_.retired_source();
        return durable&&base&&managed_supply::same(*base,*durable)&&managed_world_&&
            managed_supply::same_stock_world(*managed_world_,live)&&managed_world_->epoch<=live.epoch&&retired_.can_resume(*durable,live);
    }
    explicit Runtime(std::optional<personal::Binding> member={}):lane_(std::move(member)){}
    std::optional<personal::State> acquire(const observer_control::Lease& lease,const personal::Binding& key,lifetime::Mark owner,const Witness& first_equipment_ready,std::vector<std::optional<FirstEnrollment>>* siblings=nullptr){
        if((lane_&&!same(*lane_,key))||!managed_requested()||!owner.alive()||book_||frozen_||failed_||capture_pending_||route_source_||custody_.live()||pending_first_||world_busy())return {};
        const auto a=current_anchor(&key);if(!a||!matches_offer(*a,lease,key))return {};
        // Prove the actual stock reader incarnation before a first-member
        // durable write, not only after Store::join/seal_checkpoint created a
        // non-repeatable FirstEnrollment receipt. Every paired witness then
        // rechecks that exact stock history during the native acquisition.
        const auto stock=live_transport_world();
        if(!stock||!managed_supply::same_profile(stock->profile,a->package.target)||!(stock->world==a->package.world)||
           stock->campaign!=a->package.campaign||stock->root!=a->root||stock->epoch!=a->authority.session)return {};
        auto witness=[&]{
            const auto now=current_anchor(&key);const auto pair=native::observer_action_binding(lease);
            return now&&equal(*now,*a)&&matches_offer(*now,lease,key)&&owner.alive()&&native::observer_control_active(lease)&&pair&&same(*pair,key)&&
                g_pGameLevel&&private_route_native::scene_serial(&Level())==stock->scene_birth&&managed_scripted_emission::native_load_serial()==stock->stock_load;
        };
        if(!witness()||!install())return {};
        personal::Store store(a->root);
        // Only the original primary may bootstrap a genuinely missing
        // party group. Every other configured guest needs complete durable
        // group evidence; never infer FIRST from an individual profile.
        const auto primary=current_anchor();
        if(!primary||(!same(primary->binding,key)&&
           !exact_group(store.load_checkpoint(a->package.target,a->package.campaign,a->key()),a->party,true)))return {};
        std::optional<FirstEnrollment> first;
        const auto kit=managed_first_kit().value_or(personal::StarterKit::managed_supplies);
        auto fresh_equipment=[&]{return !known_&&pristine_namespace()&&first_equipment_ready&&first_equipment_ready()&&witness()&&pristine_namespace();};
        auto group=prepare(store,a->package.target,a->package.campaign,a->key(),key,approval(),witness,true,&first,kit,fresh_equipment,a->party,siblings);
        if(!group||!witness())return {};
        const auto* selected=select_member(*group,key);if(!selected)return {};
        managed_supply::Source source{a->package.target,a->package.campaign,a->key(),*selected,a->party.size()>1?*group:Members{}};
        auto live=live_transport_world();
        if(!live||!managed_supply::same_stock_world(*stock,*live)||live->epoch!=stock->epoch||!witness())return {};
        // Mutable native callbacks cannot follow the old personal identity.
        // Only its already-audited retired Handoff can be moved to the bank.
        if(!retired_.can_resume(source,*live))return {};
        if(custody_.engaged()&&known_&&!same(*known_,key)){
            const auto* old=custody_.retired_source();
            if(!old||!managed_world_||!managed_supply::same_stock_world(*managed_world_,*live)||
               !resident_inventory::same_checkpoint(old->checkpoint,source.checkpoint)||
               !same_members(old->group,source.group)||!retired_.stash(custody_,*managed_world_))return {};
            clear_view();managed_world_.reset();known_.reset();
        }
        if(!custody_.engaged()&&!retired_.restore(custody_,source,*live))return {};
        if(custody_.engaged()&&managed_world_&&!managed_supply::same_stock_world(*managed_world_,*live))return {};
        known_=key;
        static_assert(std::is_nothrow_move_constructible_v<managed_supply::TransportWorld>);
        auto state=custody_.acquire(source,owner);
        if(state){
            managed_world_.emplace(std::move(*live)); // no old transport pointer or throwing copy after acquire
            if(first)pending_first_.emplace(PendingFirst{a->package.base,owner,std::move(*first)});
        }
        return state;
    }
    bool first_pending(lifetime::Mark owner)const noexcept{
        return owner.alive()&&pending_first_&&pending_first_->owner.same(owner)&&custody_.owns(owner)&&!frozen_&&!failed_;
    }
    bool survival_bound(lifetime::Mark owner,const std::optional<managed_survival::Snapshot>& live)const noexcept{
        return !frozen_&&!failed_&&view_&&view_life_.same(owner)&&custody_.survival_matches(owner,live);
    }
    bool confirm_first(lifetime::Mark owner,const personal::State& audited){
        if(!pending_first_)return custody_.owns(owner)&&bag_life_.alive(); // existing immutable group, no new receipt
        auto pending=std::move(*pending_first_);pending_first_.reset();
        if(!pending.owner.same(owner)||!custody_.owns(owner)||!view_life_.same(owner)||!view_||!bag_life_.alive()||failed_||frozen_)return false;
        const auto a=active_anchor();if(!a||!(a->package.base==pending.base))return false;
        const auto source=managed_source(*a);
        if(!source||!(source->member.state==audited)||!custody_.snapshot_live(*source,owner,audited))return false;
        if(!party_rollback::managed_first_enrolled(pending.base,pending.receipt))return false;
        bool original_pstor=false;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        original_pstor=managed_pstor::installed_functions().has_value();
#endif
        return custody_.expect_first_survival(owner,*source,audited,pending.receipt,original_pstor);
    }
    bool bind_view(lifetime::Mark owner,const guest_story::Scope& scope,ManagedView read){
        if(!custody_.owns(owner)||view_||!read||!known_||!same(*known_,scope.member)||(lane_&&!same(*lane_,scope.member))||scope.role!=guest_story::Role::managed_host_participant||!guest_story::valid(scope))return false;
        view_=std::move(read);view_life_=owner;view_scope_=scope;view_thread_=std::this_thread::get_id();return true;
    }
    bool bind_bag(lifetime::Mark owner,lifetime::Mark bag){
        if(!custody_.owns(owner)||!view_life_.same(owner)||!view_||!view_scope_||bag_life_.alive()||!bag.alive()||
           bag.same(owner)||bag.same(view_scope_->actor_life)||bag.same(view_scope_->owner_life)||bag.same(view_scope_->lease_life))return false;
        bag_life_=bag;return true;
    }
    bool bind_reload(lifetime::Mark owner,ReloadApply apply){
        if(!custody_.owns(owner)||!view_life_.same(owner)||!view_||reload_apply_||!apply)return false;
        reload_apply_=std::move(apply);return true;
    }
    bool reload_context(const guest_story::Scope& exact)const{
        return reload_apply_&&view_scope_&&guest_story::same_owner_scope(*view_scope_,exact)&&custody_.owns(view_life_)&&
            !frozen_&&!failed_&&!world_busy()&&!capture_pending_&&!route_source_&&!Device.Paused()&&!party_rollback::actions_blocked()&&
            !typed_stock_quest::native::transaction_active();
    }
    bool reload_provider_available(const guest_story::Scope& exact)const{
        if(!reload_context(exact))return false;
        const auto actual=view(exact);return actual&&reload_context(exact)&&std::any_of(actual->items.begin(),actual->items.end(),[](const auto& row){return row.kind==personal::Kind::pm;});
    }
    bool reload_available(const guest_story::Scope& exact)const{
        if(!reload_context(exact))return false;
        const auto actual=view(exact);return actual&&rl::project(*actual).has_value()&&reload_context(exact);
    }
    ReloadOutcome reload_fault()noexcept{world_fault();return {rl::Status::recovery,{}};}
    ReloadOutcome reload_pm(const guest_story::Scope& exact){
        if(!reload_context(exact))return {};
        const auto before=view(exact);if(!before||!reload_context(exact))return {};
        const auto plan=rl::project(*before);if(!plan)return {rl::Status::denied,before};
        const auto apply=reload_apply_;const auto owner=view_life_;
        if(!rl::journal().begin(owner))return {};
        try{
            // Single synchronous stock owner action, its own exact fence
            // remains set even while actual readback consults the bag.
            const auto outcome=apply(exact,*before);
            if(outcome.status==rl::Status::recovery||!rl::journal().owns(owner)||!custody_.owns(owner))return reload_fault();
            auto current=view(exact);
            if(!current||!custody_.owns(owner))return reload_fault();
            if(outcome.status==rl::Status::applied){
                if(!outcome.state||!(*outcome.state==*current)||!(*current==plan->after))return reload_fault();
            }else if(outcome.status!=rl::Status::denied||!(*current==*before)||(outcome.state&&!(*outcome.state==*before)))return reload_fault();
            if(!rl::journal().finish(owner))return reload_fault();
            return {outcome.status,std::move(current)};
        }catch(...){return reload_fault();}
    }
    bool bind_hand(lifetime::Mark owner,HandApply apply){
        if(!custody_.owns(owner)||!view_life_.same(owner)||!view_||hand_apply_||!apply)return false;
        hand_apply_=std::move(apply);return true;
    }
    bool hand_context(const guest_story::Scope& exact)const{
        return hand_apply_&&view_scope_&&guest_story::same_owner_scope(*view_scope_,exact)&&custody_.owns(view_life_)&&
            !frozen_&&!failed_&&!world_busy()&&!capture_pending_&&!route_source_&&!Device.Paused()&&!party_rollback::actions_blocked()&&
            !typed_stock_quest::native::transaction_active();
    }
    bool hand_provider_available(const guest_story::Scope& exact)const{
        if(!hand_context(exact))return false;
        const auto actual=view(exact);return actual&&hand_context(exact)&&std::any_of(actual->items.begin(),actual->items.end(),[](const auto& row){return row.kind==personal::Kind::pm;});
    }
    bool hand_available(const guest_story::Scope& exact,bool equip)const{
        if(!hand_context(exact))return false;
        const auto actual=view(exact);return actual&&ph::project(*actual,equip).has_value()&&hand_context(exact);
    }
    HandOutcome hand_pm(const guest_story::Scope& exact,bool equip){
        if(!hand_context(exact))return {};
        const auto before=view(exact);if(!before||!hand_context(exact))return {};
        const auto projected=ph::project(*before,equip);if(!projected)return {ph::Status::denied,before};
        const auto apply=hand_apply_;const auto owner=view_life_;
        // Same exclusive private equipment transaction/fault fence as the
        // real magazine refill; two equipment operations cannot overlap.
        if(!rl::journal().begin(owner))return {};
        try{
            const auto outcome=apply(exact,*before,equip);
            if(outcome.status==ph::Status::recovery||!rl::journal().owns(owner)||!custody_.owns(owner))return reload_fault();
            auto current=view(exact);if(!current||!custody_.owns(owner))return reload_fault();
            if(outcome.status==ph::Status::applied){
                if(!outcome.state||!(*outcome.state==*current)||!(*current==*projected))return reload_fault();
            }else if(outcome.status!=ph::Status::denied||!(*current==*before)||(outcome.state&&!(*outcome.state==*before)))return reload_fault();
            if(!rl::journal().finish(owner))return reload_fault();
            return {outcome.status,std::move(current)};
        }catch(...){return reload_fault();}
    }
    bool bind_echo_active(lifetime::Mark owner,HandApply apply,EchoReady ready){
        if(!custody_.owns(owner)||!view_life_.same(owner)||!view_||echo_apply_||echo_ready_||!apply||!ready)return false;
        echo_apply_=std::move(apply);echo_ready_=std::move(ready);return true;
    }
    bool echo_context(const guest_story::Scope& exact)const{
        return echo_apply_&&echo_ready_&&view_scope_&&guest_story::same_owner_scope(*view_scope_,exact)&&custody_.owns(view_life_)&&
            !frozen_&&!failed_&&!world_busy()&&!capture_pending_&&!route_source_&&!Device.Paused()&&!party_rollback::actions_blocked()&&
            !typed_stock_quest::native::transaction_active();
    }
    bool echo_available(const guest_story::Scope& exact,bool equip)const{
        if(!echo_context(exact))return false;
        const auto actual=view(exact);
        return actual&&custody_.echo_activation_source(view_life_,*actual,equip)&&managed_supply::echo_active::project(*actual,equip)&&echo_context(exact)&&echo_ready_(exact,*actual,equip)&&echo_context(exact);
    }
    HandOutcome activate_echo(const guest_story::Scope& exact,bool equip){
        if(!echo_context(exact))return {};
        const auto before=view(exact);if(!before||!echo_context(exact))return {};
        const auto projected=managed_supply::echo_active::project(*before,equip);
        if(!projected||!custody_.echo_activation_source(view_life_,*before,equip)||!echo_ready_(exact,*before,equip)||!echo_context(exact))return {ph::Status::denied,before};
        const auto apply=echo_apply_;const auto owner=view_life_;
        if(!rl::journal().begin(owner))return {};
        try{
            const auto outcome=apply(exact,*before,equip);
            if(outcome.status==ph::Status::recovery||!rl::journal().owns(owner)||!custody_.owns(owner))return reload_fault();
            auto current=view(exact);if(!current||!custody_.owns(owner))return reload_fault();
            if(outcome.status==ph::Status::applied){
                if(!outcome.state||!(*outcome.state==*current)||!(*current==*projected)||!custody_.note_echo_activation(owner,*before,*current,equip))return reload_fault();
            }else if(outcome.status!=ph::Status::denied||!(*current==*before)||(outcome.state&&!(*outcome.state==*before)))return reload_fault();
            if(!rl::journal().finish(owner))return reload_fault();
            return {outcome.status,std::move(current)};
        }catch(...){return reload_fault();}
    }
    bool worn_checkpoint_audit(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag,
            const personal::State& passive,const personal::State& worn)const{
        // The temporary worn native readback cannot use view_ (ordinary
        // capture intentionally rejects an active outfit). Reborrow exact
        // existing per-owner immutable source and bag, without invoking it.
        return !world_busy()&&medicine_custody_current(exact,owner,bag)&&
            custody_.audit_worn_checkpoint(owner,passive,worn)&&medicine_custody_current(exact,owner,bag);
    }
    bool jacket_activation_source(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag,
            const personal::State& before,bool equip)const{
        return medicine_custody_current(exact,owner,bag)&&custody_.jacket_activation_source(owner,before,equip);
    }
    bool worn_pm_source(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag,const personal::State& before)const{
        return medicine_custody_current(exact,owner,bag)&&custody_.worn_pm_source(owner,before);
    }
    HandOutcome activate_worn_pm(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag,
            const personal::State& before,bool equip,const JacketApply& apply){
        const auto projected=managed_supply::hand::project_worn(before,equip);
        if(!apply||!projected||!worn_pm_source(exact,owner,bag,before)||!rl::journal().begin(owner))return {ph::Status::denied,before};
        try{
            const auto result=apply();
            if(!rl::journal().owns(owner)||!custody_.owns(owner)||!view_life_.same(owner)||!bag_life_.same(bag)||
               !view_scope_||!guest_story::same_owner_scope(*view_scope_,exact)||!result.state||
               !custody_.worn_pm_source(owner,*result.state))return reload_fault();
            if(result.status==ph::Status::applied){if(!(*result.state==*projected))return reload_fault();}
            else if(result.status!=ph::Status::denied||!(*result.state==before))return reload_fault();
            if(!rl::journal().finish(owner)||!medicine_custody_current(exact,owner,bag))return reload_fault();
            return result;
        }catch(...){return reload_fault();}
    }
    HandOutcome activate_jacket(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag,
            const personal::State& before,bool equip,const JacketApply& apply){
        if(!apply||!jacket_activation_source(exact,owner,bag,before,equip)||!rl::journal().begin(owner))return {ph::Status::denied,before};
        try{
            const auto outcome=apply();
            if(!rl::journal().owns(owner)||!custody_.owns(owner)||!view_life_.same(owner)||!bag_life_.same(bag)||
               !view_scope_||!guest_story::same_owner_scope(*view_scope_,exact)||outcome.status==ph::Status::recovery||!outcome.state)return reload_fault();
            if(outcome.status==ph::Status::applied){
                if(!custody_.note_jacket_activation(owner,before,*outcome.state,equip))return reload_fault();
            }else if(outcome.status!=ph::Status::denied||!(*outcome.state==before))return reload_fault();
            if(!rl::journal().finish(owner)||!medicine_custody_current(exact,owner,bag))return reload_fault();
            return outcome;
        }catch(...){return reload_fault();}
    }
    bool jacket_damage_source(const guest_story::Scope& exact,lifetime::Mark owner,const personal::State& before){
        // No peer-authorized gear setter or public profile admission. This
        // private input must already equal the actual held custody row.
        return !frozen_&&!failed_&&!capture_pending_&&!route_source_&&!world_busy()&&guest_story::live(exact)&&
           exact.role==guest_story::Role::managed_host_participant&&view_scope_&&guest_story::same_owner_scope(*view_scope_,exact)&&
           view_life_.same(owner)&&custody_.owns(owner)&&custody_.jacket_damage_source(owner,before);
    }
    bool settle_jacket_damage(const guest_story::Scope& exact,lifetime::Mark owner,const personal::State& before,
            const personal::State& after,managed_supply::armor_wear::Receipt& receipt){
        return jacket_damage_source(exact,owner,before)&&custody_.note_jacket_wear(owner,before,after,receipt);
    }
    bool equipment_postcondition_fault(const guest_story::Scope& exact,lifetime::Mark owner){
        // A callback that lost its native row while checking the result
        // must never poison a replacement scene/participant. The original
        // owner and exact managed view/custody must still be held here.
        // The stored view was already validated at bind_view; exact scope
        // equality plus live marks proves that same binding without allocating
        // or consulting an external/native callback in the fault path.
        if(!guest_story::live(exact)||exact.role!=guest_story::Role::managed_host_participant||!view_scope_||!guest_story::same_owner_scope(*view_scope_,exact)||
           !view_life_.same(owner)||!custody_.owns(owner)||(!reload_apply_&&!hand_apply_&&!echo_apply_))return false;
        if(!rl::journal().fault_after(owner))return false;
        const bool report=!failed_;world_fault();
        if(report)Msg("! OXRMP: private equipment final local readback failed; previous common save retained");
        return true;
    }
    bool bind_debit(lifetime::Mark owner,DebitRead read,DebitApply apply){
        if(!custody_.owns(owner)||!view_life_.same(owner)||!view_||debit_read_||debit_apply_||!read||!apply)return false;
        debit_read_=std::move(read);debit_apply_=std::move(apply);return true;
    }
    bool bind_drop(lifetime::Mark owner,WorldBegin begin,WorldPoll poll){
        if(!custody_.owns(owner)||!view_life_.same(owner)||!view_||drop_begin_||drop_poll_||!begin||!poll)return false;
        drop_begin_=std::move(begin);drop_poll_=std::move(poll);return true;
    }
    bool bind_pickup(lifetime::Mark owner,PickupBegin begin,PickupPoll poll){
        if(!custody_.owns(owner)||!view_life_.same(owner)||!view_||pickup_begin_||pickup_poll_||!begin||!poll)return false;
        pickup_begin_=std::move(begin);pickup_poll_=std::move(poll);return true;
    }
    bool pickup_available(const guest_story::Scope& exact)const{
        return pickup_begin_&&pickup_poll_&&view_scope_&&guest_story::same_owner_scope(*view_scope_,exact)&&custody_.owns(view_life_)&&
            !frozen_&&!failed_;
    }
    bool ordinary_ground_available(const guest_story::Scope& exact,personal::Kind kind)const{
        if(!wd::supported(kind))return false;
        const auto* recipe=resident_inventory::recipe(kind);
        if(!pickup_available(exact)||!recipe||!resident_inventory::NativeSupply::private_recipe(recipe->kind)||
           !pSettings||!pSettings->line_exist(recipe->section,"visual")||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return false;
        const auto* visual=pSettings->r_string(recipe->section,"visual");const auto model=normalize_model(visual?visual:"");
        string_path file;return !model.empty()&&FS.exist(file,"$game_meshes$",(model+".ogf").c_str());
    }
    bool bandage_available(const guest_story::Scope& exact)const{return ordinary_ground_available(exact,personal::Kind::bandage);}
    bool antirad_available(const guest_story::Scope& exact)const{return ordinary_ground_available(exact,personal::Kind::antirad);}
    bool food_available(const guest_story::Scope& exact,personal::Kind kind)const{return wd::food(kind)&&ordinary_ground_available(exact,kind);}
    bool jacket_available(const guest_story::Scope& exact)const{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(!pickup_available(exact))return false;
        const auto actual=managed_supply::jacket_native::config();
        // Original script aliases now have a separate exact public removal
        // proof. This readiness is not permission to promote a private CSE.
        return actual&&managed_supply::jacket_native::mesh_exists(*actual);
#else
        (void)exact;return false;
#endif
    }
    bool echo_available(const guest_story::Scope& exact)const{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(!pickup_available(exact))return false;
        const auto actual=managed_supply::echo_native::config();
        return actual&&managed_supply::echo_native::mesh_exists(*actual);
#else
        (void)exact;return false;
#endif
    }
    bool medusa_available(const guest_story::Scope& exact)const{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(!pickup_available(exact))return false;
        const auto actual=managed_supply::medusa_native::config();
        return actual&&managed_supply::medusa_native::mesh_exists(*actual);
#else
        (void)exact;return false;
#endif
    }
    bool jacket_drop_available(const guest_story::Scope& exact)const{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        const auto actual=managed_supply::jacket_native::config();
        return drop_begin_&&drop_poll_&&actual&&actual->class_id==CLSID_EQUIPMENT_STALKER&&jacket_available(exact);
#else
        (void)exact;return false;
#endif
    }
    bool echo_drop_available(const guest_story::Scope& exact)const{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        const auto actual=managed_supply::echo_native::config();
        return drop_begin_&&drop_poll_&&actual&&actual->class_id==CLSID_DETECTOR_SIMPLE&&echo_available(exact);
#else
        (void)exact;return false;
#endif
    }
    bool box_available(const guest_story::Scope& exact)const{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        return pickup_available(exact)&&bandage_available(exact)&&resident_inventory::NativeSupply::private_recipe(personal::Kind::bandage)&&
            resident_inventory::NativeSupply::private_recipe(personal::Kind::medkit)&&resident_inventory::NativeSupply::box_class();
#else
        (void)exact;return false;
#endif
    }
    wd::Outcome begin_pickup(const guest_story::Scope& exact,personal::Kind kind,bool box=false){
        if(!wp::supported(kind)||(kind==personal::Kind::jacket&&(box||!jacket_available(exact)))||(kind==personal::Kind::echo&&(box||!echo_available(exact)))||(kind==personal::Kind::medusa&&(box||!medusa_available(exact)))||(box&&(!wd::box_supported(kind)||!box_available(exact)))||(kind==personal::Kind::bandage&&!bandage_available(exact))||(kind==personal::Kind::antirad&&!antirad_available(exact))||(wd::food(kind)&&!food_available(exact,kind))||!pickup_available(exact)||world_busy()||capture_pending_||route_source_||Device.Paused()||party_rollback::actions_blocked()||
           typed_stock_quest::native::transaction_active())return {};
        const auto before=view(exact);if(!before||!wp::project(*before,kind)||
           (kind==personal::Kind::echo&&!custody_.echo_pickup_source(view_life_,*before))||
           (kind==personal::Kind::medusa&&!custody_.medusa_pickup_source(view_life_,*before)))return {};
        // Retain expected assets before stock callbacks. Health may change
        // during wait; all inventory and currency must still agree.
        auto expected=*before;const auto begin=pickup_begin_;const auto owner=view_life_;
        try{auto key=begin(exact,*before,kind,box);if(!key)return world_busy()?world_fault():wd::Outcome{};
            if(key->kind!=kind||bool(key->box)!=box)return world_fault();
            pickup_=*key;pickup_before_=std::move(expected);
            if(!wp::journal().blocked()||!custody_.owns(owner))return world_fault();
            return {wd::Status::pending};
        }catch(...){return world_busy()?world_fault():wd::Outcome{};}
    }
    wd::Outcome poll_pickup(const guest_story::Scope& exact){
        if(!pickup_||!pickup_before_||!pickup_available(exact)||wp::journal().state(*pickup_,wp::Clock::now())!=wd::Status::pending)return world_fault();
        try{
            const auto key=*pickup_;const auto before=*pickup_before_;const auto owner=view_life_;
            auto current=view(exact);
            if(!current||!custody_.owns(owner)||!pickup_||!wp::same(*pickup_,key)||current->items!=before.items||current->money!=before.money||current->hand!=before.hand||current->outfit!=before.outfit||current->detector!=before.detector)return world_fault();
            const auto expected=wp::project(*current,key.kind);if(!expected)return world_fault();
            const auto poll=pickup_poll_;const auto status=poll(exact,key,*current);
            if(status==wd::Status::pending)return {wd::Status::pending};
            if(status!=wd::Status::applied||!custody_.owns(owner))return world_fault();
            const auto after=view(exact);if(!after||!custody_.owns(owner)||!pickup_||!wp::same(*pickup_,key)||!(*after==*expected))return world_fault();
            const auto receipt=wd::movement_receipt(*after,key.kind,wd::count_kind(before,key.kind),false,bool(key.box));
            if(receipt.status!=wd::Status::applied||!wp::journal().credited(key,wp::Clock::now()))return world_fault();
            if(key.kind==personal::Kind::jacket&&!custody_.note_jacket_world(owner,std::nullopt,*after,receipt))return world_fault();
            if(key.kind==personal::Kind::echo&&!custody_.note_echo_pickup(owner,*after,receipt))return world_fault();
            if(key.kind==personal::Kind::medusa&&!custody_.note_medusa_pickup(owner,*after,receipt))return world_fault();
            pickup_.reset();pickup_before_.reset();return receipt;
        }catch(...){return world_fault();}
    }
    std::optional<PickupKey> ground_pickup_ticket(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag,personal::Kind kind,bool box)const{
        if(!wp::supported(kind)||(box&&!wd::box_supported(kind))||view_thread_!=std::this_thread::get_id()||failed_||frozen_||capture_pending_||route_source_||
           !view_scope_||!guest_story::same_owner_scope(*view_scope_,exact)||!view_life_.same(owner)||!custody_.owns(owner)||!bag_life_.same(bag)||
           !pickup_||!pickup_before_||bool(pickup_->box)!=box||pickup_->kind!=kind||!pickup_->bag.same(bag)||
           wd::journal().blocked()||nh::journal().blocked()||rl::journal().blocked())return {};
        const auto activity=wp::journal().retirement_activity(bag,wp::Clock::now());
        return activity&&*activity&&wp::journal().state(*pickup_,wp::Clock::now())==wd::Status::pending?pickup_:std::nullopt;
    }
    wd::Outcome poll_ground_pickup(const guest_story::Scope& exact,lifetime::Mark owner,const PickupKey& key){
        if(!view_scope_||!guest_story::same_owner_scope(*view_scope_,exact)||!view_life_.same(owner)||!custody_.owns(owner)||
           !pickup_||!wp::same(*pickup_,key)||!wp::supported(key.kind)||(key.box&&!wd::box_supported(key.kind)))return {wd::Status::recovery};
        // This is the exact retained owner operation after actual stock
        // removal, not permission to start any other shared operation.
        const auto retained=ground_pickup_ticket(exact,owner,key.bag,key.kind,bool(key.box));
        if(!retained||!wp::same(*retained,key))return world_fault();
        return poll_pickup(exact);
    }
    bool ordinary_drop_available(const guest_story::Scope& exact,personal::Kind kind)const{
        // Original script aliases cannot be promoted as the private plain
        // CSE. A direct native stock recipe is a separate, exact condition.
        return wd::supported(kind)&&drop_begin_&&drop_poll_&&ordinary_ground_available(exact,kind)&&
            resident_inventory::NativeSupply::config(kind)&&!world_busy();
    }
    std::optional<DropKey> ground_drop_ticket(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag,personal::Kind kind)const{
        if(!wd::supported(kind)||view_thread_!=std::this_thread::get_id()||failed_||frozen_||capture_pending_||route_source_||
           !view_scope_||!guest_story::same_owner_scope(*view_scope_,exact)||!view_life_.same(owner)||!custody_.owns(owner)||!bag_life_.same(bag)||
           !drop_||!drop_count_before_||drop_->key.kind!=kind||!drop_->key.bag.same(bag)||
           wp::journal().blocked()||nh::journal().blocked()||rl::journal().blocked())return {};
        const auto activity=wd::journal().retirement_activity(bag,wd::Clock::now());
        return activity&&*activity&&wd::journal().owns_awaiting(drop_->key)?std::optional<DropKey>{drop_->key}:std::nullopt;
    }
    wd::Outcome poll_ground_drop(const guest_story::Scope& exact,lifetime::Mark owner,const DropKey& key){
        if(!view_scope_||!guest_story::same_owner_scope(*view_scope_,exact)||!view_life_.same(owner)||!custody_.owns(owner)||
           !drop_||!wd::same(drop_->key,key)||!wd::supported(key.kind))return {wd::Status::recovery};
        const auto retained=ground_drop_ticket(exact,owner,key.bag,key.kind);
        if(!retained||!wd::same(*retained,key))return world_fault();
        return poll_drop(exact);
    }
    bool world_readback_fault(const guest_story::Scope& exact,lifetime::Mark owner){
        if(!guest_story::live(exact)||!view_scope_||!guest_story::same_owner_scope(*view_scope_,exact)||
           !view_life_.same(owner)||!custody_.owns(owner)||!drop_begin_||!pickup_begin_)return false;
        world_fault();return true;
    }
    bool bind_npc(lifetime::Mark owner,NpcBegin begin,NpcPoll poll){
        if(!custody_.owns(owner)||!view_life_.same(owner)||!view_||npc_begin_||npc_poll_||!begin||!poll)return false;
        npc_begin_=std::move(begin);npc_poll_=std::move(poll);return true;
    }
    bool npc_available(const guest_story::Scope& exact)const{
        return npc_begin_&&npc_poll_&&view_scope_&&guest_story::same_owner_scope(*view_scope_,exact)&&custody_.owns(view_life_)&&!failed_&&!frozen_;
    }
    NpcHandoffOutcome npc_fault()noexcept{world_fault();return {wd::Status::recovery};}
    NpcHandoffOutcome begin_npc(const guest_story::Scope& exact,CGameObject& npc,const DebitPlan& plan){
        if(!typed_stock_quest::native::npc_handoff_active()||!npc_available(exact)||world_busy()||capture_pending_||route_source_||Device.Paused()||party_rollback::actions_blocked()||
           !managed_supply::debit::valid(plan)||!wd::reviewed_handoff(plan.kind)||plan.count!=1)return {};
        // The native caller resolved this reference in its original contact
        // frame. Pin the stock scene/NETID before any witness may revoke it.
        const auto* scene=g_pGameLevel;const auto npc_id=npc.ID();const auto* npc_object=static_cast<IGameObject*>(&npc);
        if(!scene||npc_id==UINT16_MAX||Level().Objects.net_Find(npc_id)!=npc_object)return {};
        const auto fresh=plan_debit(exact,plan.before,plan.kind,plan.count);
        if(!fresh||!managed_supply::debit::same(*fresh,plan)||g_pGameLevel!=scene||Level().Objects.net_Find(npc_id)!=npc_object)return {};
        const auto begin=npc_begin_;const auto owner=view_life_;
        try{
            auto pending=begin(exact,npc,plan);if(!pending)return world_busy()?npc_fault():NpcHandoffOutcome{};
            npc_handoff_.emplace(std::move(*pending));
            const auto ticket=npc_handoff_->ticket;const auto key=npc_handoff_->promotion.key;
            if(!custody_.owns(owner)||!nh::journal().blocked()||!wd::journal().owns_awaiting(key))return npc_fault();
            const auto after=view(exact);
            if(!npc_available(exact)||!custody_.owns(owner)||!npc_handoff_||!nh::same(ticket,npc_handoff_->ticket)||
               nh::journal().phase(ticket,nh::Clock::now())!=nh::Journal::Phase::promoting||!wd::journal().owns_awaiting(key)||
               g_pGameLevel!=ticket.receiver.scene||Level().Objects.net_Find(ticket.receiver.id)!=ticket.receiver.parent)return npc_fault();
            // A transient ACK gap immediately after actual promotion waits
            // for a fresh exact bag read; no stock NPC take is allowed yet.
            if(after&&!(*after==plan.after))return npc_fault();
            return {wd::Status::pending};
        }catch(...){return world_busy()?npc_fault():NpcHandoffOutcome{};}
    }
    NpcHandoffOutcome poll_npc(const guest_story::Scope& exact,CGameObject& npc,std::optional<std::uint32_t> rewarded_wallet={}){
        if(!typed_stock_quest::native::npc_handoff_active()||!view_scope_||!guest_story::same_owner_scope(*view_scope_,exact))return {};
        if(!npc_handoff_||!npc_available(exact))return npc_fault();
        try{
            const auto ticket=npc_handoff_->ticket;const auto key=npc_handoff_->promotion.key;const auto receipt=nh::receipt(ticket,key);const auto owner=view_life_;
            const auto retained=[&](){
                return npc_available(exact)&&custody_.owns(owner)&&npc_handoff_&&nh::same(ticket,npc_handoff_->ticket)&&
                    nh::journal().phase(ticket,nh::Clock::now())!=nh::Journal::Phase::fault&&g_pGameLevel&&g_pGameLevel==ticket.receiver.scene&&
                    &npc==ticket.receiver.object&&Level().Objects.net_Find(ticket.receiver.id)==ticket.receiver.parent;
            };
            if(!retained())return npc_fault();
            const auto current=view(exact);if(!retained())return npc_fault();
            // The double native read also requires a fresh issued ACK. An
            // unavailable read is not an unequal bag and cannot commit or
            // progress native custody while the witness is missing. Keep
            // only the original receipt until next current frame/deadline.
            if(!current)return {wd::Status::pending};
            const auto& after=npc_handoff_->promotion.after;
            // Only the final committed original reward path may recheck a
            // higher exact wallet. The public pre-reward poll never supplies
            // this witness and an outstanding take may not use it.
            if(rewarded_wallet&&(!after.money||*rewarded_wallet<=*after.money||
               nh::journal().phase(ticket,nh::Clock::now())!=nh::Journal::Phase::delivered))return npc_fault();
            const auto expected_money=rewarded_wallet?rewarded_wallet:after.money;
            if(current->items!=after.items||current->money!=expected_money||current->hand!=after.hand||current->outfit!=after.outfit||current->detector!=after.detector)return npc_fault();
            const auto poll=npc_poll_;const auto status=poll(exact,npc,ticket,key);
            if(!retained())return npc_fault();
            if(status==wd::Status::pending)return {status};
            if(status!=wd::Status::applied||nh::journal().phase(ticket,nh::Clock::now())!=nh::Journal::Phase::delivered)return npc_fault();
            const auto rechecked=view(exact);if(!retained())return npc_fault();
            if(!rechecked)return {wd::Status::pending};
            if(rechecked->items!=current->items||rechecked->money!=current->money||rechecked->hand!=current->hand||
               rechecked->outfit!=current->outfit||rechecked->detector!=current->detector)return npc_fault();
            return {wd::Status::applied,receipt};
        }catch(...){return npc_fault();}
    }
    bool finish_npc(const guest_story::Scope& exact,CGameObject& npc,const NpcHandoffReceipt& receipt,bool committed,std::optional<std::uint32_t> rewarded_wallet){
        if(!typed_stock_quest::native::npc_handoff_active()||!view_scope_||!guest_story::same_owner_scope(*view_scope_,exact)||!npc_handoff_)return false;
        if(!committed){npc_fault();return false;}
        const auto current=poll_npc(exact,npc,rewarded_wallet);
        if(current.status!=wd::Status::applied||!current.receipt||!nh::same(*current.receipt,receipt)||!npc_handoff_||!nh::journal().committed(npc_handoff_->ticket,receipt,nh::Clock::now())){npc_fault();return false;}
        npc_handoff_.reset();return true;
    }
    void abort_npc()noexcept{if(typed_stock_quest::native::npc_handoff_active()&&(npc_handoff_||nh::journal().blocked()))npc_fault();}
    wd::Outcome begin_drop(const guest_story::Scope& exact,personal::Kind kind){
        if((wd::supported(kind)&&!resident_inventory::NativeSupply::config(kind))||!wd::promotion_supported(kind)||(kind==personal::Kind::jacket&&!jacket_drop_available(exact))||(kind==personal::Kind::echo&&!echo_drop_available(exact))||(kind==personal::Kind::bandage&&!bandage_available(exact))||(kind==personal::Kind::antirad&&!antirad_available(exact))||(wd::food(kind)&&!food_available(exact,kind))||!view_scope_||!guest_story::same_owner_scope(*view_scope_,exact)||!custody_.owns(view_life_))return {};
        if(wp::journal().blocked()||nh::journal().blocked())return {};
        if(world_busy()){
            if(!drop_||failed_||frozen_)return {wd::Status::recovery};
            if(drop_->key.kind!=kind)return {};
            return {wd::journal().pending(drop_->key,wd::Clock::now())};
        }
        if(!drop_begin_||!drop_poll_||!custody_.owns(view_life_)||frozen_||failed_||capture_pending_||route_source_||
           Device.Paused()||party_rollback::actions_blocked()||typed_stock_quest::native::transaction_active())return {};
        const auto before=view(exact);const auto count=before?wd::count_kind(*before,kind):0u;
        if(!before||!count||count>personal::capacity)return {};
        std::optional<personal::Item> jacket_before,echo_before;
        if(kind==personal::Kind::jacket){
            const auto row=std::find_if(before->items.begin(),before->items.end(),[](const auto& item){return item.kind==personal::Kind::jacket;});
            if(count!=1||row==before->items.end()||!managed_supply::jacket_recipe::item(*row))return {};
            jacket_before=*row; // exact previous logical identity before any stock callback
        }else if(kind==personal::Kind::echo){
            // Refuse an unrecorded replacement/disappearance before any
            // private checkout or actual native world adoption.
            if(!custody_.echo_drop_source(view_life_,*before))return {};
            const auto row=std::find_if(before->items.begin(),before->items.end(),[](const auto& item){return item.kind==personal::Kind::echo;});
            if(count!=1||row==before->items.end()||!managed_supply::echo_recipe::item(*row))return {};
            echo_before=*row;
        }
        const auto begin=drop_begin_;const auto owner=view_life_;
        try{
            auto adopted=begin(exact,*before,kind);
            if(!adopted)return world_busy()?world_fault():wd::Outcome{};
            // Move ownership of the exact native birth into the awaiting
            // operation. A-Life already owns the actual CSE; this receipt
            // must not delete or respawn it.
            drop_.emplace(std::move(*adopted));drop_count_before_=std::uint8_t(count);drop_jacket_before_=jacket_before;drop_echo_before_=echo_before;
            if(drop_->key.kind!=kind||!wd::journal().owns_awaiting(drop_->key)||!custody_.owns(owner))return world_fault();
            const auto after=view(exact);if(!after||!(*after==drop_->after))return world_fault();
            return {wd::Status::pending};
        }catch(...){return world_busy()?world_fault():wd::Outcome{};}
    }
    wd::Outcome poll_drop(const guest_story::Scope& exact){
        if(!view_scope_||!guest_story::same_owner_scope(*view_scope_,exact))return {};
        if(pickup_)return poll_pickup(exact);
        if(!drop_)return world_busy()?wd::Outcome{wd::Status::recovery}:wd::Outcome{};
        if(!drop_count_before_)return world_fault();
        if(wd::journal().pending(drop_->key,wd::Clock::now())!=wd::Status::pending)return world_fault();
        if(!drop_poll_||!custody_.owns(view_life_)||!view_scope_||failed_||frozen_||
           !guest_story::same_owner_scope(*view_scope_,exact))return world_fault();
        try{
            const auto poll=drop_poll_;const auto stage=poll(exact,drop_->key);
            if(stage==wd::Status::pending)return {wd::Status::pending};
            if(stage!=wd::Status::applied)return world_fault();
            const auto after=view(exact);const auto& expected=drop_->after;
            // Native movement/impact may change HP while waiting for stock
            // A-Life. All personal inventory membership and money must still
            // equal the committed debit before returning public success.
            if(!after||after->items!=expected.items||after->money!=expected.money||after->hand!=expected.hand||
               after->outfit!=expected.outfit||after->detector!=expected.detector)return world_fault();
            const auto receipt=wd::movement_receipt(*after,drop_->key.kind,*drop_count_before_,true);
            if(receipt.status!=wd::Status::applied||!wd::journal().visible(drop_->key,wd::Clock::now()))return world_fault();
            if(drop_->key.kind==personal::Kind::jacket&&!custody_.note_jacket_world(view_life_,drop_jacket_before_,*after,receipt))return world_fault();
            if(drop_->key.kind==personal::Kind::echo&&!custody_.note_echo_drop(view_life_,drop_echo_before_,*after,receipt))return world_fault();
            drop_.reset();drop_count_before_.reset();drop_jacket_before_.reset();drop_echo_before_.reset();return receipt;
        }catch(...){return world_fault();}
    }
    std::optional<DebitPlan> plan_debit(const guest_story::Scope& exact,const personal::State& expected,personal::Kind kind,u16 count) const{
        if(world_busy()||!debit_read_||!debit_apply_||frozen_||failed_||capture_pending_||route_source_||!custody_.owns(view_life_)||
           Device.Paused())return {};
        const auto before=view(exact);if(!before||!(*before==expected))return {};
        const auto read=debit_read_;const auto owner=view_life_;
        auto plan=read(exact,expected,kind,count);
        const auto after=view(exact);
        return plan&&managed_supply::debit::valid(*plan)&&plan->before==expected&&plan->kind==kind&&plan->count==count&&
            custody_.owns(owner)&&!frozen_&&!failed_&&after&&*after==expected?std::move(plan):std::nullopt;
    }
    bool commit_debit(const guest_story::Scope& exact,const DebitPlan& plan){
        if(!typed_stock_quest::native::transaction_active()||!managed_supply::debit::valid(plan))return false;
        const auto fresh=plan_debit(exact,plan.before,plan.kind,plan.count);
        if(!fresh||!managed_supply::debit::same(*fresh,plan)||!debit_apply_||!custody_.owns(view_life_))return false;
        const auto apply=debit_apply_;const auto owner=view_life_;
        try{
            const bool changed=apply(exact,plan);
            const auto after=view(exact);
            if(changed&&custody_.owns(owner)&&!frozen_&&!failed_&&after&&*after==plan.after)return true;
        }catch(...){}
        // A canonical typed quest transition might already have committed.
        // Never seal an uncertain/incomplete item consumption; common
        // recovery retains the previous immutable group.
        mark_capture_failed();frozen_=true;return false;
    }
    std::optional<personal::State> view(const guest_story::Scope& exact) const{
        if(frozen_||failed_||!custody_.owns(view_life_)||!view_||!bag_life_.alive()||!view_scope_||!guest_story::valid(exact)||
           exact.role!=guest_story::Role::managed_host_participant||!guest_story::same_owner_scope(*view_scope_,exact))return {};
        const auto read=view_;const auto owner=view_life_;auto actual=read(&exact);
        return actual&&custody_.owns(owner)&&!frozen_&&!failed_?actual:std::nullopt;
    }
    bool checkpoint_faulted()const noexcept{
        const auto failed=managed_failed_load_.load(std::memory_order_acquire);
        const auto load=managed_scripted_emission::native_load_serial();
        // Zero means the stock reader has not completed (or the serial
        // is exhausted). The sentinel fences that unknown history, not
        // every future genuinely completed nonzero history.
        return failed==UINT64_MAX?!load:failed&&(!load||load<=failed);
    }
    // Actual deferred treatment consumes the next genuine owner solver step
    // before its new motion frame is published. Do not recurse into view_
    // (which independently requires that already-published motion sample).
    // The Registry still verifies the actual native StockRuck/CSE/readback.
    bool medicine_custody_current(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag)const{
        const auto local=[&]{return managed_requested()&&view_thread_==std::this_thread::get_id()&&
            !failed_&&!frozen_&&!capture_pending_&&!route_source_&&!pending_first_&&!world_busy()&&
            !Device.Paused()&&!party_rollback::actions_blocked()&&!typed_stock_quest::native::transaction_active()&&
            owner.alive()&&bag.alive()&&custody_.owns(owner)&&view_life_.same(owner)&&bag_life_.same(bag)&&
            view_&&view_scope_&&guest_story::valid(exact)&&guest_story::same_owner_scope(*view_scope_,exact)&&
            exact.role==guest_story::Role::managed_host_participant&&known_&&same(*known_,exact.member)&&
            (!lane_||same(*lane_,exact.member));};
        if(!local()||!managed_world_||!g_pGameLevel||&Level()!=exact.scene)return false;
        const auto* base=custody_.base_source();const auto authority=native::companion_authority();
        // Handoff already verified its immutable full group on acquisition.
        // Keep this hot read-only witness value-only: no disk reads or native
        // condition callbacks while the next solver step is being consumed.
        return base&&same(base->member.key,exact.member)&&managed_supply::same_profile(base->profile,exact.profile)&&
            base->campaign==exact.member.campaign()&&managed_supply::same_profile(managed_world_->profile,exact.profile)&&
            managed_world_->campaign==base->campaign&&managed_world_->world==exact.world&&managed_world_->epoch==exact.session&&
            private_route_native::scene_serial(&Level())==managed_world_->scene_birth&&
            managed_scripted_emission::native_load_serial()==managed_world_->stock_load&&
            authority.open()&&authority.session==exact.session&&authority.world==exact.generation&&local();
    }
    bool checkpoint_managed(const observer_control::Lease& lease,const personal::Binding& member,lifetime::Mark owner,const personal::State& audited)const{
        // No nested native view/condition capture. The Registry owns the
        // actual readback on this stack; validate its live Handoff and
        // original immutable group before any stock writer/role retirement.
        const auto current=[&]{return managed_requested()&&!failed_&&!frozen_&&!capture_pending_&&!route_source_&&!pending_first_&&!world_busy()&&
            owner.alive()&&view_life_.same(owner)&&custody_.owns(owner)&&view_&&bag_life_.alive()&&view_scope_&&guest_story::live(*view_scope_)&&
            view_scope_->lease_life.same(lease.body_lifetime())&&same(view_scope_->member,member)&&known_&&same(*known_,member);};
        if(!current())return false;
        const auto a=active_anchor();if(!a||!matches_offer(*a,lease,member))return false;
        const auto source=managed_source(*a);
        if(!source||!merge_retired(*source,custody_.snapshot_live(*source,owner,audited)))return false;
        const auto now=active_anchor();return now&&equal(*a,*now)&&matches_offer(*now,lease,member)&&current();
    }
    void abandon(lifetime::Mark owner,bool foreign=false){
        if(custody_.owns(owner)){
            if(world_busy()&&!foreign)world_fault();
            mark_capture_failed();frozen_=true;clear_view();custody_={};managed_world_.reset();
        }
    }
    bool retire(lifetime::Mark owner,const personal::State& audited,bool foreign=false){
        if(!custody_.owns(owner)||!view_life_.same(owner)||!bag_life_.alive())return false;
        // An unconfirmed jacket debit/credit is not a valid new carried
        // identity on disconnect. Fence before any capture or retirement.
        if((drop_&&(drop_->key.kind==personal::Kind::jacket||drop_->key.kind==personal::Kind::echo))||(pickup_&&(pickup_->kind==personal::Kind::jacket||pickup_->kind==personal::Kind::echo||pickup_->kind==personal::Kind::medusa))){world_fault();return false;}
        // The retiring bag itself cannot be captured as a complete profile
        // while any of its own native movement/handoff is unconfirmed.
        if(drop_||pickup_||npc_handoff_){world_fault();return false;}
        if(!custody_.retire(owner,audited))return false;
        // A completely separate still-live party bag may have a genuine
        // outstanding shared journal. Its pending action continues to fence
        // ALL common saves, but this exact unrelated retirement does not
        // turn that other owner's pending transaction into a recovery fault.
        if(world_busy()&&!foreign)world_fault();
        clear_view();return true;
    }
    bool install(){
        static bool installed=false; // one global provider; never install a lane-specific callback
        if(installed)return true;
        if(!personal_checkpoint_native::install(&capture_for_save,&finish_save))return false;
        installed=true;return true;
    }
    Outcome managed_inspect(const observer_control::Lease& lease,const personal::Binding& key)const{
        if(frozen_||failed_||capture_pending_||route_source_||party_rollback::actions_blocked()||Device.Paused())return Result::busy;
        if(!view_scope_||!view_||!custody_.owns(view_life_)||!known_||!same(*known_,key))return Result::denied;
        const auto scope=*view_scope_;const auto owner=view_life_;
        auto witness=[&](){
            const auto anchor=active_anchor();const auto paired=native::observer_action_binding(lease);
            return owner.alive()&&custody_.owns(owner)&&anchor&&matches_offer(*anchor,lease,key)&&
                native::observer_control_active(lease)&&paired&&same(*paired,key)&&scope.peer==lease.peer()&&scope.session==lease.session()&&
                scope.generation==lease.world()&&same(scope.member,key)&&scope.lease_life.same(lease.body_lifetime());
        };
        if(!witness())return Result::denied;
        auto actual=view(scope);if(!actual||!witness())return Result::denied;
        const auto n=medkit_count(*actual);
        return n<=personal::capacity?Outcome{Result::inspected,static_cast<std::uint8_t>(n),true}:Outcome{Result::denied};
    }
    Outcome handle(const observer_control::Lease& lease,const personal::Binding& key,Kind kind){
        if(managed_requested()||custody_.engaged())return kind==Kind::inspect?managed_inspect(lease,key):Outcome{Result::denied};
        if(kind!=Kind::inspect&&kind!=Kind::drop_medkit&&kind!=Kind::pickup_medkit)return Result::denied;
        if(frozen_||failed_||party_rollback::actions_blocked()||Device.Paused())return Result::busy;
        auto a=active_anchor();if(!a||!matches_offer(*a,lease,key))return Result::denied;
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
    // Route freeze is distinct from the ordinary checkpoint provider: an
    // unexpected ordinary save callback inside stock travel must not consume
    // the frozen source rows or complete the route.
    private_route_run::Source prepare_route(){
        using SR=private_route_run::Source;
        const SR blocked{{CaptureState::blocked,{},{},{}},{},{},{}};
        if(approval()==Approval::off)return {{CaptureState::unused,{},{},{}},{},{},{}};
        if((!retired_.empty()&&!custody_.engaged())||world_busy()||!route_enabled()||failed_||frozen_||capture_pending_||route_source_)return blocked;
        if(!book_&&!known_&&approval()==Approval::first&&pristine_namespace())return {{CaptureState::unused,{},{},{}},{},{},{}};
        const auto a=active_anchor();const auto proof=party_rollback::host_world_proof();
        if(!a||!proof||!proof->data||proof->data->party.members!=std::vector<std::uint64_t>{1}||
           (known_&&!same(*known_,a->binding))||(book_&&(!anchor_||!equal(*anchor_,*a))))return blocked;
        frozen_=true;
        try{
            std::vector<personal::CheckpointMember> rows;
            if(custody_.engaged()){
                auto src=managed_source(*a);
                auto capture=src?managed_capture(*src):std::nullopt;
                if(!capture){frozen_=false;return blocked;}rows=std::move(capture->members);
            }else if(book_){
                const auto snapshot=book_->snapshot();if(!snapshot){frozen_=false;return blocked;}
                auto members=book_->checkpoint_members<personal::CheckpointMember>(*snapshot);
                if(!members){frozen_=false;return blocked;}rows=std::move(*members);
            }else{
                const personal::Store store(a->root);
                auto group=store.load_checkpoint(a->package.target,a->package.campaign,a->key());
                if(!exact_group(group,a->party,managed_requested())){frozen_=false;return blocked;}rows=std::move(group.members);
            }
            if(!exact_group({personal::Status::restored,rows},a->party,managed_requested())||!select_member(rows,a->binding)){
                frozen_=false;return blocked;
            }
            const auto& scope=proof->data->party;
            private_route_run::Source src{{CaptureState::captured,a->package.target,a->package.campaign,std::move(rows)},
                personal_route_carry::Owner{a->package.target,a->package.world,a->package.campaign,scope.epoch,a->authority.world,scope.actor,0},
                a->key(),a->root};
            route_anchor_=a;route_source_=src;route_thread_=std::this_thread::get_id();return src;
        }catch(...){route_anchor_.reset();route_source_.reset();route_thread_={};frozen_=false;return blocked;}
    }
    bool route_frozen(const private_route_run::Source& src)const{
        return route_thread_==std::this_thread::get_id()&&route_enabled()&&frozen_&&!failed_&&!capture_pending_&&route_source_&&route_anchor_&&private_route_run::same_source(*route_source_,src);
    }
    bool route_seal_current(const private_route_run::Source& src)const{
        if(!route_frozen(src)||world_busy())return false;
        if(custody_.engaged()){
            // prepare_route sampled the live bag BEFORE transport freeze and
            // the actual native Boundary::travel inverse. That inverse can
            // now retain a different genuine last condition/item snapshot.
            // Never seal the older captured bag merely because the copied
            // source/route IDs still agree. The prior immutable source
            // anchor is retained exactly for this check: the ordinary
            // begin_travel fence already revoked the public join package.
            const auto durable=managed_source(*route_anchor_);
            const auto retired=durable?merge_retired(*durable,custody_.snapshot(*durable)):std::nullopt;
            return retired&&private_route_run::same_capture(src.capture,*retired);
        }
        // Offline/legacy source: the Gate independently rechecks the
        // previous immutable group and existing frozen Book contract.
        return true;
    }
    bool route_current(const private_route_run::Source& src)const{
        if(!route_frozen(src))return false;
        const auto a=active_anchor();if(!a||!equal(*route_anchor_,*a))return false;
        if(custody_.engaged()){
            auto durable=managed_source(*a);
            auto actual=durable?managed_capture(*durable):std::nullopt;
            return actual&&personal_route_carry::exact_members(actual->members,src.capture.members);
        }
        if(book_){
            auto snapshot=book_->snapshot();if(!snapshot)return false;
            auto actual=book_->checkpoint_members<personal::CheckpointMember>(*snapshot);
            return actual&&personal_route_carry::exact_members(*actual,src.capture.members);
        }
        const personal::Store store(a->root);auto actual=store.load_checkpoint(a->package.target,a->package.campaign,a->key());
        return exact_group(actual,a->party,managed_requested())&&personal_route_carry::exact_members(actual.members,src.capture.members);
    }
    bool finish_route(const private_route_run::Source& src,bool sealed,bool unchanged){
        if(route_thread_!=std::this_thread::get_id()||!route_source_||!private_route_run::same_source(*route_source_,src))return false;
        // Never ask Book::active/current after the accepted source base was
        // revoked. A successful exact arrival-group seal is the sole reason
        // to retire those native objects; cancellation must independently
        // prove the original owner still current before any writer attempt.
        const bool ok=sealed?route_seal_current(src):(unchanged&&route_current(src));
        route_source_.reset();route_anchor_.reset();route_thread_={};
        if(!ok){mark_capture_failed();frozen_=true;Msg("! OXRMP: private travel failed; previous checkpoint retained, load a verified common save");return false;}
        if(sealed){action_lease_.reset();book_.reset();anchor_.reset();custody_={};retired_.clear();managed_world_.reset();clear_view();}
        frozen_=false;return true;
    }
    bool accept_capture(const Capture& captured,bool managed){
        const auto dir=dropin_local::configured();
        const auto primary=dropin_member::binding(dir,captured.profile,captured.campaign);
        const auto party=dropin_member::party_bindings(dir,captured.profile,captured.campaign);
        if(captured.state!=CaptureState::captured||!primary||!party||
           !exact_group({personal::Status::restored,captured.members},*party,managed)||
           !select_member(captured.members,*primary))return false;
        if(known_){
            if(!select_member(captured.members,*known_))return false;
        }else known_=*primary;
        return true;
    }
    Capture capture(){
        if(world_busy())return {CaptureState::blocked,{},{},{}};
        if(approval()==Approval::off&&!book_&&!known_)return {CaptureState::unused,{},{},{}};
        if(route_source_)return {CaptureState::blocked,{},{},{}};
        // Every attempted native save fences writes before any proof/read,
        // even if the package or group is no longer available.
        frozen_=true;capture_pending_=true;
        if(failed_||(!retired_.empty()&&!custody_.engaged()))return {CaptureState::blocked,{},{},{}};
        if(auto manual=party_rollback::manual_rejoin_capture()){
            // Only the exact pristine cold-reader Run can supply UNUSED.
            // Never replace live/retired/known custody with an empty group.
            if(manual->state==CaptureState::unused&&managed_first_kit()&&!known_&&!book_&&!custody_.engaged()&&
                manual->members.empty()&&retired_.empty()&&pristine_namespace()){
                frozen_=false;capture_pending_=false;return std::move(*manual);
            }
            if(managed_requested()&&retired_.empty()&&accept_capture(*manual,true)){
                return std::move(*manual);
            }
            return {CaptureState::blocked,{},{},{}};
        }
        if(auto arrived=private_route_native::capture_for_writer()){
            if(retired_.empty()&&accept_capture(*arrived,managed_requested())){
                return std::move(*arrived);
            }
            return {CaptureState::blocked,{},{},{}};
        }
        if(custody_.engaged()){
            const auto a=active_anchor();
            auto durable=a?managed_source(*a):std::nullopt;
            auto actual=durable?managed_capture(*durable):std::nullopt;
            if(!actual&&!a&&!party_rollback::host_local_package()&&managed_world_&&!custody_.live()&&known_){
                // A failed/mismatched newer package must NOT be bypassed.
                // Only an entirely new transport epoch in this exact same
                // native scene, with no newer package yet, may capture the
                // prior audited retired managed bag into the next stock save.
                const auto now=live_transport_world();
                const auto member=now?dropin_member::binding(dropin_local::configured(),now->profile,now->campaign):std::nullopt;
                const auto party=now?dropin_member::party_bindings(dropin_local::configured(),now->profile,now->campaign):std::nullopt;
                if(now&&member&&party&&std::any_of(party->begin(),party->end(),[&](const auto& b){return same(b,*known_);})){
                    auto rebound=managed_supply::transport_rebind_capture(custody_,*managed_world_,*now,*known_,*party);
                    const auto* original=custody_.retired_source();
                    if(rebound&&original)actual=merge_retired(*original,std::move(rebound),&*now);
                }
            }
            return actual?std::move(*actual):Capture{CaptureState::blocked,{},{},{}};
        }
        if(!book_){
            // Startup or a disconnected member after an earlier seal. The
            // exact group must be restored/captured BEFORE new package export.
            auto captured=capture_startup(approval(),pristine_namespace(),startup_source(known_?&*known_:nullptr),known_,managed_requested());
            if(captured.state==CaptureState::captured&&!accept_capture(captured,managed_requested()))return {CaptureState::blocked,{},{},{}};
            if(captured.state==CaptureState::unused){frozen_=false;capture_pending_=false;}
            return captured;
        }
        auto a=active_anchor();
        if(!a||!known_||!same(a->binding,*known_))return {CaptureState::blocked,{},{},{}};
        if(book_){
            if(!anchor_||!equal(*anchor_,*a))return {CaptureState::blocked,{},{},{}};
            const auto snapshot=book_->snapshot();
            if(!snapshot)return {CaptureState::blocked,{},{},{}}; // includes a private kit still on the ground
            auto rows=book_->checkpoint_members<personal::CheckpointMember>(*snapshot);
            if(!rows||rows->size()!=1||!same(rows->front().key,a->binding)||!legacy_state(rows->front().state))return {CaptureState::blocked,{},{},{}};
            return {CaptureState::captured,a->package.target,a->package.campaign,std::move(*rows)};
        }
        return {CaptureState::blocked,{},{},{}};
    }
    void finish(bool published){
        if(!capture_pending_)return;
        capture_pending_=false;
        if(!published){mark_capture_failed();Msg("OXRMP: private inventory save not sealed; custody fenced, last confirmed group retained");return;}
        // Only the native writer has confirmed atomic publication. Old native
        // objects are released before any new exact group is read/instantiated.
        action_lease_.reset();book_.reset();anchor_.reset();custody_={};retired_.clear();managed_world_.reset();clear_view();frozen_=false;
    }
    void shutdown(){
        action_lease_.reset();
        // Actual native shutdown can destroy configuration/engine state. A
        // mere pending observer reconnect doesn't call this hook. The last
        // durable group remains; unsaved CSE state is not auto-applied elsewhere.
        if(book_){Msg("OXRMP: private inventory native world ended; unsealed changes not carried into another world");book_.reset();}
        anchor_.reset();route_anchor_.reset();route_source_.reset();route_thread_={};frozen_=false;capture_pending_=false;failed_=false;
        // The next actual native world must prove its loaded exact group;
        // no authorization or unsaved snapshot crosses a native teardown.
        // Do NOT release managed_failed_load_ here: the actual reader may
        // still refuse. Only a genuinely newer completed stock load makes
        // that prior uncertainty obsolete to the shared writer.
        known_.reset();custody_={};retired_.clear();managed_world_.reset();clear_view();drop_.reset();drop_count_before_.reset();drop_jacket_before_.reset();drop_echo_before_.reset();pickup_.reset();pickup_before_.reset();npc_handoff_.reset();wd::journal().reset_world();wp::journal().reset_world();nh::journal().reset_world();rl::journal().reset_world();
    }
};
// Managed roster configuration is durable membership, not the live cohort.
// A lane exists only after a locally bound observer selects that member. It
// retains its own audited Handoff on disconnect, never another lane's view.
enum class CaptureProvider{none,legacy,party};
CaptureProvider provider=CaptureProvider::none; // owner thread, consumed once
class PartyRuntime final {
    std::array<std::unique_ptr<Runtime>,managed_party_limit> lanes_{};
    bool freezing_{};
    struct Part{Runtime* lane;private_route_run::Source source;};
    std::vector<Part> route_parts_;
    std::vector<managed_supply::MemberImage> save_images_;
    struct FirstSiblings{
        managed_supply::Source source;
        managed_supply::TransportWorld world;
        std::vector<std::optional<FirstEnrollment>> receipts;
    };
    std::optional<FirstSiblings> first_siblings_;
    std::optional<private_route_run::Source> route_;
    Runtime* find(const personal::Binding& b)const{
        for(const auto& lane:lanes_)if(lane&&lane->lane_&&same(*lane->lane_,b))return lane.get();
        return nullptr;
    }
    void fault_all()noexcept{
        mark_party_fault();freezing_=true;
        for(auto& lane:lanes_)if(lane){lane->mark_capture_failed();lane->frozen_=true;}
    }
    // Re-read the same immutable member group and actual stock incarnation
    // before lending another native body independent custody. A different
    // configured roster, stock load, or current authority cannot adopt a
    // retained unsaved lane.
    bool share_base(const Anchor& a,const managed_supply::TransportWorld& live)const{
        const personal::Store store(a.root);
        const auto group=store.load_checkpoint(a.package.target,a.package.campaign,a.key());
        for(const auto& lane:lanes_)if(lane&&lane->custody_.engaged()){
            const auto* base=lane->custody_.base_source();
            if(!base||lane->failed_||lane->frozen_||lane->pending_first_||lane->capture_pending_||lane->route_source_||
               !exact_group(group,a.party,true)||!same_members(base->group,group.members)||
               !resident_inventory::same_checkpoint(base->checkpoint,a.key())||!lane->managed_world_||
               !managed_supply::same_stock_world(*lane->managed_world_,live)||
               (lane->custody_.live()&&lane->managed_world_->epoch!=live.epoch)||lane->managed_world_->epoch>live.epoch)return false;
        }
        return true;
    }
    // Stock writer/Registry also checks actual native physics and ruck. Check
    // the complete currently acknowledged physical cohort independently here:
    // each live Handoff must match one exact socket, native role and mounted
    // resource owner. Offline retained lanes don't manufacture an ACK.
    bool live_quorum()const{
        const auto authority=native::companion_authority();
        if(!authority.open())return false;
        const auto actual=authority.endpoint->native_guest_party_members();
        const auto count=std::count_if(lanes_.begin(),lanes_.end(),[](const auto& lane){return lane&&lane->custody_.live();});
        if(!count)return !actual||actual->empty();
        if(!actual||actual->size()!=static_cast<std::size_t>(count)||actual->size()>managed_party_limit)return false;
        Roster matched;
        for(const auto& row:*actual){
            if(std::any_of(matched.begin(),matched.end(),[&](const auto& member){return same(member,row.binding);}))return false;
            matched.push_back(row.binding);
            const auto* lane=find(row.binding);
            if(!lane||!lane->custody_.live()||!lane->view_scope_||!lane->view_||!lane->bag_life_.alive()||lane->failed_||lane->pending_first_||
               !lane->custody_.owns(lane->view_life_))return false;
            const auto& s=*lane->view_scope_;const auto& ack=row.acknowledged;
            if(!guest_story::valid(s)||!s.managed||!native_guest_role::valid(ack)||!row.lease.alive()||
               !s.lease_life.same(row.lease.body_lifetime())||s.peer!=row.lease.peer()||s.session!=authority.session||
               s.session!=row.lease.session()||s.generation!=authority.world||s.generation!=row.lease.world()||
               !same(s.member,row.binding)||ack.scope.identity.member!=s.member.player()||ack.scope.identity.id!=s.native_actor||
               ack.scope.identity.native_client!=s.native_client||ack.scope.identity.birth!=s.managed->birth||
               ack.scope.grant!=s.managed->grant||ack.solved.role!=s.managed->role)return false;
            for(const auto& other:lanes_)if(other&&other.get()!=lane&&other->custody_.live()&&
                (!other->view_scope_||!other->bag_life_.alive()||lane->bag_life_.same(other->bag_life_)||!guest_story::coexist_managed(s,*other->view_scope_)))return false;
        }
        return native::companion_authority()==authority;
    }
    bool begin_group_capture(){
        if(freezing_||route_||world_busy()||faulted()||!live_quorum())return false;
        for(const auto& lane:lanes_)if(lane&&(lane->failed_||lane->frozen_||lane->capture_pending_||lane->route_source_||lane->pending_first_))return false;
        freezing_=true;
        for(auto& lane:lanes_)if(lane&&lane->custody_.engaged()){lane->frozen_=true;lane->capture_pending_=true;}
        return true;
    }
    std::optional<managed_supply::MemberImage> group_capture(const Runtime& lane)const{
        if(!lane.custody_.engaged()||!lane.capture_pending_||!lane.frozen_||lane.failed_||!lane.managed_world_||!lane.known_)return {};
        const auto current=live_transport_world();const auto a=lane.active_anchor();
        if(!current||!managed_supply::same_stock_world(*lane.managed_world_,*current))return {};
        if(a){
            auto durable=lane.managed_source(*a);
            auto actual=durable?lane.managed_capture(*durable):std::nullopt;
            if(!actual||!durable||lane.managed_world_->epoch!=current->epoch)return {};
            return managed_supply::MemberImage{std::move(*durable),*current,std::move(*actual)};
        }
        if(party_rollback::host_local_package()||lane.custody_.live())return {};
        const auto party=dropin_member::party_bindings(dropin_local::configured(),current->profile,current->campaign);
        const auto* old=lane.custody_.retired_source();
        if(!old||!party)return {};
        auto rebound=managed_supply::transport_rebind_capture(lane.custody_,*lane.managed_world_,*current,*lane.known_,*party);
        if(!rebound)return {};
        return managed_supply::MemberImage{*old,*current,std::move(*rebound)};
    }
public:
    bool active()const noexcept{return std::any_of(lanes_.begin(),lanes_.end(),[](const auto& lane){return lane&&lane->custody_.engaged();});}
    bool selected()const noexcept{return std::any_of(lanes_.begin(),lanes_.end(),[](const auto& lane){return bool(lane);});}
    bool faulted()const noexcept{
        // Never iterate owner-thread pointers from a writer probe.
        const auto failed=party_fault_load().load(std::memory_order_acquire);
        const auto load=managed_scripted_emission::native_load_serial();
        return failed==UINT64_MAX?!load:failed&&(!load||load<=failed);
    }
    Runtime* for_owner(lifetime::Mark owner)const{
        if(!owner.alive())return nullptr;
        Runtime* found=nullptr;
        for(const auto& lane:lanes_)if(lane&&lane->custody_.owns(owner)){if(found)return nullptr;found=lane.get();}
        return found;
    }
    Runtime* for_scope(const guest_story::Scope& exact)const{
        if(freezing_||provider!=CaptureProvider::none||!guest_story::valid(exact))return nullptr;
        auto* lane=find(exact.member);
        return lane&&lane->view_scope_&&lane->custody_.owns(lane->view_life_)&&guest_story::same_owner_scope(*lane->view_scope_,exact)?lane:nullptr;
    }
    bool independent_bag(lifetime::Mark owner,lifetime::Mark bag)const{
        const auto* lane=for_owner(owner);
        if(!lane||!bag.alive()||!lane->view_scope_)return false;
        for(const auto& other:lanes_)if(other&&other.get()!=lane&&other->custody_.live()){
            if(!other->bag_life_.alive()||bag.same(other->bag_life_)||bag.same(other->view_life_)||!other->view_scope_||
               bag.same(other->view_scope_->actor_life)||bag.same(other->view_scope_->owner_life)||bag.same(other->view_scope_->lease_life)||
               other->bag_life_.same(owner)||other->bag_life_.same(lane->view_scope_->actor_life)||
               other->bag_life_.same(lane->view_scope_->owner_life)||other->bag_life_.same(lane->view_scope_->lease_life))return false;
        }
        return true;
    }
    bool foreign_pending(lifetime::Mark owner)const{
        const auto* retiring=for_owner(owner);
        if(!retiring||!retiring->bag_life_.alive()||retiring->drop_||retiring->pickup_||retiring->npc_handoff_||!world_busy())return false;
        const auto now=wd::Clock::now();
        for(const auto& other:lanes_)if(other&&other.get()!=retiring&&other->custody_.owns(other->view_life_)&&
            other->view_scope_&&guest_story::live(*other->view_scope_)&&other->bag_life_.alive()&&
            !other->bag_life_.same(retiring->bag_life_)&&!other->view_life_.same(owner)&&!other->failed_){
            // Every journal says either idle (false), exact live other
            // activity (true), or uncertain/different owner (nullopt).
            const auto drop=wd::journal().retirement_activity(other->bag_life_,now);
            const auto pickup=wp::journal().retirement_activity(other->bag_life_,now);
            const auto npc=nh::journal().retirement_activity(other->bag_life_,now);
            const auto gear=rl::journal().retirement_activity(other->view_life_);
            if(drop&&pickup&&npc&&gear&&(*drop||*pickup||*npc||*gear))return true;
        }
        return false; // unknown, own, expired, faulted or mixed-owner activity is NEVER exempt
    }
    bool independent(lifetime::Mark owner,const guest_story::Scope& scope)const{
        const auto* lane=for_owner(owner);
        if(!lane||!lane->lane_||!same(*lane->lane_,scope.member)||!guest_story::valid(scope)||freezing_)return false;
        for(const auto& other:lanes_)if(other&&other.get()!=lane&&other->custody_.live()&&
            (!other->view_scope_||!guest_story::coexist_managed(scope,*other->view_scope_)))return false;
        return true;
    }
    bool admission_ready(const Anchor& a,const managed_supply::TransportWorld& live)const{
        if(freezing_||provider!=CaptureProvider::none||route_||faulted()||world_busy()||a.party.size()<2||!share_base(a,live))return false;
        const auto* lane=find(a.binding);
        if(lane)return lane->admission_ready(a,live);
        return Runtime::group_available(a)&&std::any_of(lanes_.begin(),lanes_.end(),[](const auto& slot){return !slot;});
    }
    std::optional<personal::State> acquire(const observer_control::Lease& lease,const personal::Binding& binding,lifetime::Mark owner,const Witness& first_equipment){
        if(freezing_||provider!=CaptureProvider::none||route_||faulted()||world_busy()||for_owner(owner))return {};
        const auto a=current_anchor(&binding);const auto live=live_transport_world();
        const auto paired=native::observer_action_binding(lease);
        if(!a||a->party.size()<2||!live||!paired||!same(*paired,binding)||!matches_offer(*a,lease,binding)||!share_base(*a,*live))return {};
        auto* lane=find(binding);
        if(!lane)for(auto& vacant:lanes_)if(!vacant){vacant=std::make_unique<Runtime>(binding);lane=vacant.get();break;}
        if(!lane)return {};
        try{
            std::vector<std::optional<FirstEnrollment>> siblings;
            auto state=lane->acquire(lease,binding,owner,first_equipment,&siblings);
            if(!state)return {};
            const auto* base=lane->custody_.base_source();
            if(!base||!lane->managed_world_||!lane->custody_.owns(owner)){fault_all();return {};}
            if(!siblings.empty()){
                if(first_siblings_||!lane->pending_first_||siblings.size()+1!=a->party.size()){fault_all();return {};}
                first_siblings_.emplace(FirstSiblings{*base,*lane->managed_world_,std::move(siblings)});
            }else if(first_siblings_&&!lane->pending_first_){
                // No reuse after a changed durable checkpoint, stock load,
                // campaign, independently unproven native world or peer role.
                if(!resident_inventory::same_checkpoint(first_siblings_->source.checkpoint,base->checkpoint)||
                   !same_members(first_siblings_->source.group,base->group)||
                   !managed_supply::same_stock_world(first_siblings_->world,*lane->managed_world_)||
                   first_siblings_->world.epoch!=lane->managed_world_->epoch){fault_all();return {};}
                for(auto& receipt:first_siblings_->receipts)if(receipt&&same(receipt->binding(),binding)){
                    if(!receipt->secondary()||!(base->member.state==*state)){fault_all();return {};}
                    lane->pending_first_.emplace(Runtime::PendingFirst{a->package.base,owner,std::move(*receipt)});
                    receipt.reset(); // consumption cannot be repeated after a failed native bind
                    break;
                }
            }
            return state;
        }catch(...){fault_all();return {};}
    }
    Capture capture(){
        const Capture blocked{CaptureState::blocked,{},{},{}};
        if(!begin_group_capture())return blocked;
        try{
            std::vector<managed_supply::MemberImage> images;
            for(const auto& lane:lanes_)if(lane&&lane->custody_.engaged()){
                auto image=group_capture(*lane);if(!image){fault_all();return blocked;}images.push_back(std::move(*image));
            }
            auto result=managed_supply::merge_member_images(images);
            if(result&&live_quorum()&&!world_busy()){save_images_=std::move(images);return std::move(*result);}
        }catch(...){}
        fault_all();return blocked;
    }
    bool checkpoint_capture_current()const{
        // The native writer has retired the old actual CSEs and actors. Its
        // earlier value capture is publishable only if EACH exact Handoff
        // now retains precisely the audited bag sampled before that fence.
        if(!freezing_||faulted()||save_images_.empty()||world_busy())return false;
        std::size_t count=0;
        for(const auto& lane:lanes_)if(lane&&lane->custody_.engaged()){
            if(!lane->lane_||lane->custody_.live()||lane->failed_||!lane->capture_pending_)return false;
            const auto part=std::find_if(save_images_.begin(),save_images_.end(),[&](const auto& image){return same(image.durable.member.key,*lane->lane_);});
            if(part==save_images_.end())return false;
            const personal::Store store(part->world.root);
            auto original=store.load_checkpoint(part->durable.profile,part->durable.campaign,part->durable.checkpoint);
            if(original.status!=personal::Status::restored||!same_members(original.members,part->durable.group))return false;
            const auto actual=lane->custody_.snapshot(part->durable);
            if(!actual||!private_route_run::same_capture(part->capture,*actual))return false;
            ++count;
        }
        return count==save_images_.size();
    }
    void finish(bool published){
        if(!freezing_)return;
        save_images_.clear();
        for(auto& lane:lanes_)if(lane)lane->finish(published);
        if(!published){fault_all();return;}
        // Writer retirement has finished. No old short-lived callback is
        // retained; each stable member re-reads the newly sealed group.
        first_siblings_.reset(); // successful new checkpoint no longer has the original pristine provenance
        for(auto& lane:lanes_)lane.reset();
        freezing_=false;
    }
    private_route_run::Source prepare_route(){
        using SR=private_route_run::Source;
        const SR blocked{{CaptureState::blocked,{},{},{}},{},{},{}};
        if(freezing_||provider!=CaptureProvider::none||route_||faulted()||world_busy()||!live_quorum())return blocked;
        freezing_=true;
        try{
            std::vector<managed_supply::MemberImage> images;
            for(auto& lane:lanes_)if(lane&&lane->custody_.engaged()){
                auto part=lane->prepare_route();
                if(part.capture.state!=CaptureState::captured||!part.owner||!lane->route_anchor_||!lane->managed_world_){fault_all();return blocked;}
                auto durable=lane->managed_source(*lane->route_anchor_);
                if(!durable){fault_all();return blocked;}
                images.push_back({std::move(*durable),*lane->managed_world_,part.capture});
                route_parts_.push_back({lane.get(),std::move(part)});
            }
            auto merged=managed_supply::merge_member_images(images);
            if(!merged||!live_quorum()||route_parts_.empty()){fault_all();return blocked;}
            const auto& first=route_parts_.front().source;
            for(const auto& part:route_parts_)if(!part.source.owner||!personal_route_carry::same_owner(*first.owner,*part.source.owner)||
                !personal_route_carry::same_key(first.baseline,part.source.baseline)||first.root!=part.source.root){fault_all();return blocked;}
            route_=SR{std::move(*merged),first.owner,first.baseline,first.root};
            if(!route_current(*route_)){fault_all();return blocked;}
            return *route_;
        }catch(...){fault_all();return blocked;}
    }
    bool route_current(const private_route_run::Source& source)const{
        if(!route_||!freezing_||faulted()||!private_route_run::same_source(*route_,source)||!live_quorum()||world_busy()||route_parts_.empty())return false;
        for(const auto& part:route_parts_)if(!part.lane->route_current(part.source))return false;
        return live_quorum();
    }
    bool route_seal_current(const private_route_run::Source& source)const{
        if(!route_||!freezing_||faulted()||!private_route_run::same_source(*route_,source)||world_busy()||route_parts_.empty())return false;
        for(const auto& part:route_parts_)if(!part.lane->route_seal_current(part.source))return false;
        return true;
    }
    bool finish_route(const private_route_run::Source& source,bool sealed,bool unchanged){
        const bool current=sealed?route_seal_current(source):(unchanged&&route_current(source));
        if(!current){fault_all();return false;}
        bool ok=true;
        for(const auto& part:route_parts_)if(!part.lane->finish_route(part.source,sealed,unchanged))ok=false;
        route_.reset();route_parts_.clear();
        if(!ok){fault_all();return false;}
        if(sealed){first_siblings_.reset();for(auto& lane:lanes_)lane.reset();}
        freezing_=false;return true;
    }
    bool route_selected()const noexcept{return bool(route_)||!route_parts_.empty();}
    Outcome handle(const observer_control::Lease& lease,const personal::Binding& key,Kind kind){
        if(freezing_||provider!=CaptureProvider::none)return Result::busy;
        auto* lane=find(key);
        return lane?lane->handle(lease,key,kind):Outcome{Result::denied};
    }
    void abort_npc()noexcept{
        if(!typed_stock_quest::native::npc_handoff_active())return;
        for(auto& lane:lanes_)if(lane&&lane->npc_handoff_){lane->abort_npc();return;}
        if(nh::journal().blocked())fault_all();
    }
    void shutdown(){
        route_parts_.clear();route_.reset();save_images_.clear();first_siblings_.reset();freezing_=false;
        for(auto& lane:lanes_)if(lane){lane->shutdown();lane.reset();}
    }
};
Runtime& runtime(){static Runtime instance;return instance;}
PartyRuntime& party_runtime(){static PartyRuntime party;return party;}
Runtime* for_owner(lifetime::Mark owner){return party_runtime().selected()?party_runtime().for_owner(owner):&runtime();}
Runtime* for_scope(const guest_story::Scope& exact){return party_runtime().selected()?party_runtime().for_scope(exact):&runtime();}
Capture capture_for_save(){
    try{
        provider=party_runtime().active()?CaptureProvider::party:CaptureProvider::legacy;
        return provider==CaptureProvider::party?party_runtime().capture():runtime().capture();
    }catch(...){return {CaptureState::blocked,{},{},{}};}
}
void finish_save(bool published){
    try{
        switch(std::exchange(provider,CaptureProvider::none)){
        case CaptureProvider::party:party_runtime().finish(published);break;
        case CaptureProvider::legacy:runtime().finish(published);break;
        case CaptureProvider::none:break;
        }
    }catch(...){}
}
}
bool managed_admission_ready(const observer_control::Lease& lease,const personal::Binding& binding)noexcept{
    try{
        if(!managed_requested()||provider!=CaptureProvider::none||world_busy()||managed_checkpoint_faulted()||Device.Paused())return false;
        const auto a=current_anchor(&binding);const auto live=live_transport_world();const auto paired=native::observer_action_binding(lease);
        if(!a||!live||!paired||!same(*paired,binding)||!native::observer_control_active(lease)||!matches_offer(*a,lease,binding)||
           !managed_supply::same_profile(live->profile,a->package.target)||!(live->world==a->package.world)||live->campaign!=a->package.campaign||
           live->root!=a->root||live->epoch!=a->authority.session||
           !party_rollback::managed_enrollment_ready(binding,lease,managed_first_kit().has_value()&&pristine_namespace()))return false;
        // Unlike checkpoint publication, a pending pre-body role NEED NOT
        // already be present in native_guest_party_members(). The registry
        // verifies every actual existing owner and actual new body itself.
        const bool ready=a->party.size()>1||party_runtime().selected()?party_runtime().admission_ready(*a,*live):runtime().admission_ready(*a,*live);
        const auto now=current_anchor(&binding);const auto stock=live_transport_world();
        return ready&&now&&equal(*a,*now)&&stock&&managed_supply::same_stock_world(*live,*stock)&&live->epoch==stock->epoch&&matches_offer(*now,lease,binding);
    }catch(...){return false;}
}
std::optional<personal::State> acquire_managed(const observer_control::Lease& l,const personal::Binding& b,lifetime::Mark m,const Witness& first_equipment_ready) noexcept {
    try{
        if(provider!=CaptureProvider::none||!managed_admission_ready(l,b))return {};
        const auto anchor=current_anchor(&b);
        if(!anchor)return {};
        if(anchor->party.size()>1||party_runtime().selected())return party_runtime().acquire(l,b,m,first_equipment_ready);
        return runtime().acquire(l,b,m,first_equipment_ready);
    }catch(...){return {};}
}
bool managed_first_pending(lifetime::Mark m) noexcept{
    try{if(auto* lane=for_owner(m))return lane->first_pending(m);return {};}catch(...){return false;}
}
bool managed_survival_bound(lifetime::Mark owner,const std::optional<managed_survival::Snapshot>& live) noexcept{
    try{if(auto* lane=for_owner(owner))return lane->survival_bound(owner,live);return {};}catch(...){return false;}
}
bool confirm_managed_first(lifetime::Mark m,const personal::State& audited) noexcept{
    try{if(auto* lane=for_owner(m))return lane->confirm_first(m,audited);return {};}catch(...){return false;}
}
bool bind_managed_view(lifetime::Mark m,const guest_story::Scope& scope,ManagedView read) noexcept {
    try{
        if(party_runtime().selected()&&!party_runtime().independent(m,scope))return false;
        if(auto* lane=for_owner(m))return lane->bind_view(m,scope,std::move(read));return false;
    }catch(...){return false;}
}
bool bind_managed_bag(lifetime::Mark owner,lifetime::Mark bag)noexcept{
    try{
        if(party_runtime().selected()&&!party_runtime().independent_bag(owner,bag))return false;
        if(auto* lane=for_owner(owner))return lane->bind_bag(owner,bag);
        return false;
    }catch(...){return false;}
}
bool bind_managed_reload(lifetime::Mark m,ReloadApply apply)noexcept{
    try{if(auto* lane=for_owner(m))return lane->bind_reload(m,std::move(apply));return {};}catch(...){return false;}
}
bool managed_reload_pm_available(const guest_story::Scope& exact)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->reload_available(exact);return {};}catch(...){return false;}
}
ReloadOutcome managed_reload_pm(const guest_story::Scope& exact)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->reload_pm(exact);return {};}catch(...){rl::journal().fail();return {rl::Status::recovery,{}};}
}
bool managed_reload_pm_provider_available(const guest_story::Scope& exact)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->reload_provider_available(exact);return {};}catch(...){return false;}
}
bool bind_managed_hand(lifetime::Mark m,HandApply apply)noexcept{
    try{if(auto* lane=for_owner(m))return lane->bind_hand(m,std::move(apply));return {};}catch(...){return false;}
}
bool managed_pm_hand_provider_available(const guest_story::Scope& exact)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->hand_provider_available(exact);return {};}catch(...){return false;}
}
bool managed_pm_hand_available(const guest_story::Scope& exact,bool equip)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->hand_available(exact,equip);return {};}catch(...){return false;}
}
HandOutcome managed_pm_hand(const guest_story::Scope& exact,bool equip)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->hand_pm(exact,equip);return {};}catch(...){rl::journal().fail();return {ph::Status::recovery,{}};}
}
bool bind_managed_echo_active(lifetime::Mark m,HandApply apply,EchoReady ready)noexcept{
    try{if(auto* lane=for_owner(m))return lane->bind_echo_active(m,std::move(apply),std::move(ready));return {};}catch(...){return false;}
}
bool managed_echo_active_available(const guest_story::Scope& exact,bool equip)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->echo_available(exact,equip);return {};}catch(...){return false;}
}
HandOutcome managed_echo_active(const guest_story::Scope& exact,bool equip)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->activate_echo(exact,equip);return {};}catch(...){rl::journal().fail();return {ph::Status::recovery,{}};}
}
bool audit_managed_worn_checkpoint(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag,
        const personal::State& passive,const personal::State& worn)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->worn_checkpoint_audit(exact,owner,bag,passive,worn);return false;}catch(...){return false;}
}
bool managed_jacket_activation_source(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag,const personal::State& before,bool equip)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->jacket_activation_source(exact,owner,bag,before,equip);return false;}catch(...){return false;}
}
bool managed_worn_pm_source(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag,const personal::State& before)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->worn_pm_source(exact,owner,bag,before);return false;}catch(...){return false;}
}
HandOutcome activate_managed_worn_pm(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag,const personal::State& before,bool equip,const JacketApply& apply)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->activate_worn_pm(exact,owner,bag,before,equip,apply);return {ph::Status::denied,before};}catch(...){rl::journal().fail();return {ph::Status::recovery,{}};}
}
HandOutcome activate_managed_jacket(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag,const personal::State& before,bool equip,const JacketApply& apply)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->activate_jacket(exact,owner,bag,before,equip,apply);return {ph::Status::denied,before};}catch(...){rl::journal().fail();return {ph::Status::recovery,{}};}
}
bool managed_jacket_damage_source(const guest_story::Scope& exact,lifetime::Mark owner,const personal::State& before)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->jacket_damage_source(exact,owner,before);return {};}catch(...){return false;}
}
bool settle_managed_jacket_damage(const guest_story::Scope& exact,lifetime::Mark owner,const personal::State& before,
        const personal::State& after,managed_supply::armor_wear::Receipt& receipt)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->settle_jacket_damage(exact,owner,before,after,receipt);return {};}catch(...){return false;}
}
bool managed_equipment_postcondition_fault(const guest_story::Scope& exact,lifetime::Mark owner)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->equipment_postcondition_fault(exact,owner);return {};}catch(...){return false;}
}
bool bind_managed_debit(lifetime::Mark m,DebitRead read,DebitApply apply)noexcept{
    try{if(auto* lane=for_owner(m))return lane->bind_debit(m,std::move(read),std::move(apply));return {};}catch(...){return false;}
}
bool bind_managed_world_drop(lifetime::Mark m,WorldBegin begin,WorldPoll poll)noexcept{
    try{if(auto* lane=for_owner(m))return lane->bind_drop(m,std::move(begin),std::move(poll));return {};}catch(...){return false;}
}
wd::Outcome begin_managed_world_drop(const guest_story::Scope& exact,personal::Kind kind)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->begin_drop(exact,kind);return {};}catch(...){wd::journal().fail();return {wd::Status::recovery};}
}
wd::Outcome poll_managed_world_drop(const guest_story::Scope& exact)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->poll_drop(exact);return {};}catch(...){wd::journal().fail();wp::journal().fail();return {wd::Status::recovery};}
}
bool bind_managed_world_pickup(lifetime::Mark m,PickupBegin begin,PickupPoll poll)noexcept{
    try{if(auto* lane=for_owner(m))return lane->bind_pickup(m,std::move(begin),std::move(poll));return {};}catch(...){return false;}
}
bool managed_world_jacket_available(const guest_story::Scope& exact)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->jacket_available(exact);return {};}catch(...){return false;}
}
bool managed_world_echo_available(const guest_story::Scope& exact)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->echo_available(exact);return {};}catch(...){return false;}
}
bool managed_world_medusa_available(const guest_story::Scope& exact)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->medusa_available(exact);return {};}catch(...){return false;}
}
bool managed_world_jacket_drop_available(const guest_story::Scope& exact)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->jacket_drop_available(exact);return {};}catch(...){return false;}
}
bool managed_world_echo_drop_available(const guest_story::Scope& exact)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->echo_drop_available(exact);return {};}catch(...){return false;}
}
bool managed_world_pickup_available(const guest_story::Scope& exact)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->pickup_available(exact);return {};}catch(...){return false;}
}
wd::Outcome begin_managed_world_pickup(const guest_story::Scope& exact,personal::Kind kind)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->begin_pickup(exact,kind);return {};}catch(...){wp::journal().fail();return {wd::Status::recovery};}
}
bool bind_managed_npc_handoff(lifetime::Mark m,NpcBegin begin,NpcPoll poll)noexcept{
    try{if(auto* lane=for_owner(m))return lane->bind_npc(m,std::move(begin),std::move(poll));return {};}catch(...){return false;}
}
bool managed_world_box_available(const guest_story::Scope& exact)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->box_available(exact);return {};}catch(...){return false;}
}
wd::Outcome begin_managed_box_pickup(const guest_story::Scope& exact,personal::Kind kind)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->begin_pickup(exact,kind,true);return {};}catch(...){wp::journal().fail();return {wd::Status::recovery};}
}
bool managed_world_bandage_available(const guest_story::Scope& exact)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->bandage_available(exact);return {};}catch(...){return false;}
}
// Native ordinary supply readiness; actions require their separately negotiated OV11 operation.
bool managed_world_antirad_available(const guest_story::Scope& exact)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->antirad_available(exact);return {};}catch(...){return false;}
}
// As for antirad: no legacy OV11 command is reinterpreted as a food action.
bool managed_world_food_available(const guest_story::Scope& exact,personal::Kind kind)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->food_available(exact,kind);return {};}catch(...){return false;}
}
bool managed_npc_handoff_available(const guest_story::Scope& exact)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->npc_available(exact);return {};}catch(...){return false;}
}
NpcHandoffOutcome managed_npc_handoff_begin(const guest_story::Scope& exact,CGameObject& npc,const DebitPlan& plan)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->begin_npc(exact,npc,plan);return {};}catch(...){wd::journal().fail();nh::journal().fail();return {wd::Status::recovery};}
}
NpcHandoffOutcome managed_npc_handoff_poll(const guest_story::Scope& exact,CGameObject& npc)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->poll_npc(exact,npc);return {};}catch(...){wd::journal().fail();nh::journal().fail();return {wd::Status::recovery};}
}
bool managed_npc_handoff_finish(const guest_story::Scope& exact,CGameObject& npc,const NpcHandoffReceipt& receipt,bool committed,std::optional<std::uint32_t> rewarded_wallet)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->finish_npc(exact,npc,receipt,committed,rewarded_wallet);return {};}catch(...){wd::journal().fail();nh::journal().fail();return false;}
}
void managed_npc_handoff_abort()noexcept{if(party_runtime().selected())party_runtime().abort_npc();else runtime().abort_npc();}
std::optional<PickupKey> managed_guest_ground_pickup_ticket(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag,personal::Kind kind,bool box)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->ground_pickup_ticket(exact,owner,bag,kind,box);return {};}catch(...){return {};}
}
wd::Outcome poll_managed_ground_pickup(const guest_story::Scope& exact,lifetime::Mark owner,const PickupKey& key)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->poll_ground_pickup(exact,owner,key);return {wd::Status::recovery};}catch(...){return {wd::Status::recovery};}
}
bool managed_world_postcondition_fault(const guest_story::Scope& exact,lifetime::Mark owner)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->world_readback_fault(exact,owner);return {};}catch(...){return false;}
}
std::optional<DropKey> managed_guest_ground_drop_ticket(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag,personal::Kind kind)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->ground_drop_ticket(exact,owner,bag,kind);return {};}catch(...){return {};}
}
wd::Outcome poll_managed_ground_drop(const guest_story::Scope& exact,lifetime::Mark owner,const DropKey& key)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->poll_ground_drop(exact,owner,key);return {wd::Status::recovery};}catch(...){return {wd::Status::recovery};}
}
bool managed_world_ordinary_drop_available(const guest_story::Scope& exact,personal::Kind kind)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->ordinary_drop_available(exact,kind);return false;}catch(...){return false;}
}
bool managed_world_drop_blocked()noexcept{return world_busy();}
bool managed_checkpoint_faulted()noexcept{return runtime().checkpoint_faulted()||party_runtime().faulted();}
bool managed_medicine_custody_current(const guest_story::Scope& exact,lifetime::Mark owner,lifetime::Mark bag)noexcept{
    try{
        if(provider!=CaptureProvider::none||managed_checkpoint_faulted())return false;
        if(auto* lane=for_scope(exact))return lane->medicine_custody_current(exact,owner,bag);
        return false;
    }catch(...){return false;}
}
bool checkpoint_managed(const observer_control::Lease& lease,const personal::Binding& member,lifetime::Mark owner,const personal::State& audited)noexcept{
    try{if(auto* lane=for_owner(owner))return lane->checkpoint_managed(lease,member,owner,audited);return {};}catch(...){return false;}
}
bool managed_discharge_custody_current(const lifetime::Mark& transaction)noexcept{
    using namespace managed_supply;
    return transaction.alive()&&reload::journal().owns(transaction)&&!world_drop::journal().blocked()&&
        !world_pickup::journal().blocked()&&!npc_handoff::journal().blocked();
}
std::optional<DebitPlan> managed_debit_plan(const guest_story::Scope& exact,const personal::State& expected,personal::Kind kind,u16 count)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->plan_debit(exact,expected,kind,count);return {};}catch(...){return {};}
}
bool managed_debit_commit(const guest_story::Scope& exact,const DebitPlan& plan)noexcept{
    try{if(auto* lane=for_scope(exact))return lane->commit_debit(exact,plan);return {};}catch(...){return false;}
}
std::optional<personal::State> sample_managed(const guest_story::Scope& expected) noexcept {
    try{if(auto* lane=for_scope(expected))return lane->view(expected);return {};}catch(...){return {};}
}
void abandon_managed(lifetime::Mark m) noexcept {if(auto* lane=for_owner(m))lane->abandon(m,party_runtime().foreign_pending(m));}
bool retire_managed(lifetime::Mark m,const personal::State& s) noexcept {
    try{if(auto* lane=for_owner(m))return lane->retire(m,s,party_runtime().foreign_pending(m));return {};}catch(...){return false;}
}
Outcome handle(const observer_control::Lease& lease,const personal::Binding& key,Kind kind)noexcept{
    try{
        if(party_runtime().selected())return party_runtime().handle(lease,key,kind);
        return runtime().handle(lease,key,kind);
    }catch(...){return Result::denied;}
}
void native_shutdown()noexcept{try{party_runtime().shutdown();runtime().shutdown();provider=CaptureProvider::none;}catch(...){}}
bool checkpoint_capture_current()noexcept{
    try{return provider!=CaptureProvider::party||party_runtime().checkpoint_capture_current();}catch(...){return false;}
}
bool prepare_save_provider()noexcept{
    try{return !managed_world_drop_blocked()&&(approval()==Approval::off||runtime().install());}catch(...){return false;}
}
bool route_enabled()noexcept{
    try{return approval()!=Approval::off&&dropin_local::opt_in()&&resident::observer_walk_enabled()&&native::is_host()&&native::shared_campaign();}
    catch(...){return false;}
}
private_route_run::Source prepare_route_source()noexcept{
    try{return party_runtime().active()?party_runtime().prepare_route():runtime().prepare_route();}catch(...){return {{CaptureState::blocked,{},{},{}},{},{},{}};}
}
bool route_source_current(const private_route_run::Source& source)noexcept{try{return party_runtime().route_selected()?party_runtime().route_current(source):runtime().route_current(source);}catch(...){return false;}}
bool route_source_frozen(const private_route_run::Source& source)noexcept{try{return party_runtime().route_selected()?party_runtime().route_seal_current(source):runtime().route_seal_current(source);}catch(...){return false;}}
bool finish_route_source(const private_route_run::Source& source,bool sealed,bool unchanged)noexcept{
    try{return party_runtime().route_selected()?party_runtime().finish_route(source,sealed,unchanged):runtime().finish_route(source,sealed,unchanged);}catch(...){return false;}
}
}
