#pragma once
#include "resident_section.hpp"
#include "native_guest_orientation.hpp"
#include "native_guest_lifecycle.hpp"
#include "native_host_participant.hpp"
#include "pending_resident_book.hpp"
#include "oxrmp/observer_action.hpp"
#include "oxrmp/native_guest_actor.hpp"
#include "oxrmp/endpoint.hpp"
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT)
#include "remote_native_owner_startup.hpp"
#include "join_trace.hpp"
#endif
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
#define OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT 1
#include "remote_prepared_ruck.hpp"
#endif
#if defined(OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#define OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT 1
#include "remote_live_group_save.hpp"
#include "remote_common_archive.hpp"
#include "pending_resident_actor.hpp"
#include "managed_pstor_source.hpp"
#include "host_ruck_transfer_ui.hpp"
#include "handoff_transport.hpp"
#include "dialogue_transport.hpp"
#include "journal_view.hpp"
#endif
#include "xrServer.h"
#include "xrServer_Objects_ALife_Monsters.h"
#include "object_factory.h"
#include "managed_ai_attention_hooks.hpp"
#include <atomic>
#include <cmath>
#include <chrono>
#include <functional>
#include <thread>
#include <variant>
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
#include "managed_life_edge.hpp"
#include "Actor_Flags.h"
#include "party_rollback_hooks.hpp"
#include "native_guest_motion_native.hpp"
#include "managed_supply_hooks.hpp"
#include "managed_stock_ruck.hpp"
#include "managed_medkit.hpp"
#include "managed_projectile.hpp"
#include "managed_zone_damage.hpp"
#include "remote_zone_condition.hpp"
#include "managed_zone_geometry.hpp"
#include "managed_zone_hooks.hpp"
#include "managed_scripted_emission.hpp"
#include "managed_clock_change_native.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "managed_sleep_state.hpp"
#include "private_route_hooks.hpp"
#include "oxrmp/native_party_sleep.hpp"
#include "managed_medkit_native.hpp"
#include "managed_consumable_native.hpp"
#include "managed_projectile_hooks.hpp"
#include "host_agent_source.hpp"
#include "campaign_native.hpp"
#include "managed_echo_scan_native.hpp"
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
#include "stock_repair_native.hpp"
#endif
#include "xrServerEntities/clsid_game.h"
#include "ai/stalker/ai_stalker.h"
#include "ai/monsters/boar/boar.h"
#include "managed_melee_species_native.hpp"
#include "managed_gigant_stomp_native.hpp"
#include "managed_npc_fire_stock.hpp"
#include "Weapon.h"
#include "MosquitoBald.h"
#include "managed_zone_damage_native.hpp"
#include "managed_zone_hooks.hpp"
#include "managed_zone_stock_native.hpp"
#include "oxrmp/native_guest_action.hpp"
#endif
#include "alife_simulator.h"
#include "alife_object_registry.h"
#include "alife_graph_registry.h"
#include "alife_level_registry.h"
#include "xrAICore/Navigation/level_graph.h"
#include "xrAICore/Navigation/game_level_cross_table.h"
#include "ground_loot_hooks.hpp"
#include "oxrmp/appearance.hpp"
#include "guest_story_native.hpp"
#if defined(OXRMP_CHECKPOINT_NATIVE_HANDOFF_PRESENT)
#include "remote_member_continuity.hpp"
#endif
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
#include "typed_stock_native.hpp"
#endif
#include "native_guest_seed_gate.hpp"
#include "campaign_world.hpp"
#include "Actor.h"
#endif

namespace oxrmp::native_guest {
// Pre-admission native server transaction, not a gameplay actor/client.
// Requires the exact narrow xrServer friend; currently compiled only in the
// isolated native fixture. No Connect, Process_spawn, Spawn_Write, broadcasts,
// Lua, ALife registration, stock scene spawn or Ready state is involved.
class Registry final {
    using Scope=observer_control::Scope;
    using Lease=observer_control::Lease;
    using BodyPose=companion_input::BodyPose;
    using Gate=native_guest_lifecycle::Gate;
public:
    struct Seed{BodyPose body;std::int16_t pitch{};};
private:
    class Actor final:public CSE_ALifeCreatureActor {
    public:
        explicit Actor(const Seed& seed):CSE_ALifeCreatureActor(resident::stock_actor_section()){
            // Same version stamp as the stock ALife local constructor, not a
            // fabricated Spawn_Read result. Stock verify_entities requires it.
            m_wVersion=SPAWN_VERSION;m_bALifeControl=false;m_bDirectControl=false;m_bOnline=false;
            m_flags.set(flCanSave,false);m_dwMoney=0;
            s_flags.set(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM,false);
            apply(seed);
        }
        void apply_pose(const Seed& seed){
            const auto& p=seed.body;
            o_Position.set(p.position[0]*.01f,p.position[1]*.01f,p.position[2]*.01f);
            const auto look=orientation::to_stock({p.yaw,seed.pitch});
            o_model=look.model_yaw;o_torso.yaw=look.torso_yaw;o_torso.pitch=look.torso_pitch;o_torso.roll=0.f;
            o_Angle.set(look.torso_pitch,look.torso_yaw,0.f); // native CSE STATE_Read seeds the torso from these angles
        }
        void apply(const Seed& seed){apply_pose(seed);set_health(seed.body.health*.001f);} // non-managed observer/bootstrap seed only
        bool apply(const Seed& seed,float actual_hp){
            // A real managed CActor owns binary32 HP, never the projected
            // permille moved through the solver/network. Preserve both proofs.
            const auto word=guest_motion::living_health(actual_hp);
            if(!word||*word!=seed.body.health||get_killer_id()!=UINT16_MAX)return false;
            apply_pose(seed);set_health(actual_hp);return get_health()==actual_hp;
        }
        bool can_save() const override{return false;}
        void spawn_supplies() override{}
        bool clean(bool audited_ruck=false)const{
            return m_wVersion==SPAWN_VERSION&&!m_bALifeControl&&!m_bDirectControl&&!m_bOnline&&!m_alife_simulator&&
                !can_save()&&!m_flags.is(flCanSave)&&!net_Ready&&!s_flags.test(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM)&&
                ID_Parent==UINT16_MAX&&ID_Phantom==UINT16_MAX&&(audited_ruck||children.empty())&&!RespawnTime&&
                m_story_id==INVALID_STORY_ID&&m_spawn_story_id==INVALID_SPAWN_STORY_ID&&m_tSpawnID==ALife::_SPAWN_ID(-1)&&
                client_data.empty()&&!m_ini_string.size()&&(audited_ruck||!m_dwMoney);
        }
        std::optional<Seed> observed()const{
            if(!g_Alive()||!std::isfinite(o_Position.x)||!std::isfinite(o_Position.y)||!std::isfinite(o_Position.z)||
               std::abs(o_Position.x)>100000.f||std::abs(o_Position.y)>100000.f||std::abs(o_Position.z)>100000.f||
               !std::isfinite(get_health())||get_health()>1.f)return {};
            const auto look=orientation::from_stock({o_model,o_torso.yaw,o_torso.pitch});
            if(!look||o_torso.roll!=0.f)return {};
            BodyPose p{{std::int32_t(std::lround(o_Position.x*100)),std::int32_t(std::lround(o_Position.y*100)),
                std::int32_t(std::lround(o_Position.z*100))},
                look->yaw,std::uint16_t(std::lround(get_health()*1000))};
            return companion_input::valid(p)?std::optional<Seed>{{p,look->pitch}}:std::nullopt;
        }
    };
public:
    class Handle final {
        friend class Registry;
        lifetime::Mark book_,actor_;u16 id_;std::uint64_t birth_;
        Handle(lifetime::Mark b,lifetime::Mark a,u16 id,std::uint64_t birth):book_(b),actor_(a),id_(id),birth_(birth){}
    public:
        u16 id()const noexcept{return id_;} // real, host-side stock registry ID
    };
    // Read-only, local evidence from the actual registered CSE. No capability
    // to move it, access a mutable object, or mint a client-side Ready packet.
    using Observation=native_guest_actor::Observation;
    using Current=std::function<bool()>; // exact native Level, story graph and owner-thread world proof
    using Excluded=std::function<bool(u16,const CSE_Abstract*)>; // exact local stock row must be absent from host ALife
    using Pose=std::function<std::optional<Seed>(const Lease&)>; // actual local native Body, not guest packet pose
    using GameRead=std::function<std::optional<native_guest_actor::GameClock>(const Lease&)>; // actual native host Level/Game/ALife, no guest clock
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    // Owner-thread callbacks supplied ONLY by actual host Runtime. Native
    // role proof and body observation are local, never guest pose requests.
    struct ManagedHooks{
        std::function<bool(const Lease&)> available;
        std::function<bool(const Lease&,const lifetime::Mark&)> begin,retire;
        std::function<bool(const Lease&,const lifetime::Mark&,const native_guest_seed::Solved&)> feedback;
        explicit operator bool()const noexcept{return available&&begin&&retire&&feedback;}
    };
#endif
private:
    struct ClientDelete {void operator()(xrClientData* client)const noexcept{xr_delete(client);}};
    using ClientOwner=std::unique_ptr<xrClientData,ClientDelete>;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    struct RemoteActive {
        managed_supply::Source durable;
        managed_supply::TransportWorld world;
        managed_supply::Handoff custody;
        checkpoint_transfer::NativeRequest pending;
        bool approval_sent{};
        struct InventoryMedication{native_guest_action::Accepted accepted;native_guest_action::Outcome before;u64 step;};
        std::optional<InventoryMedication> inventory_medkit;
        struct InventoryPickup{pending_inventory::PickupKey key;personal::State before;bool russian=false;const void* visual{};const void* form{};};
        struct HostMenuTransfer{u16 item;u32 spawned;std::uint64_t cookie,expires;lifetime::Mark role,bag;bool russian;personal::Kind kind{};std::uint8_t slot{};std::optional<personal::OutfitSection> outfit{};std::optional<personal::Item> weapon{},ammo{};};
        std::optional<HostMenuTransfer> host_menu_transfer;
        std::optional<InventoryPickup> inventory_pickup;
        std::optional<personal::State> shared_quest_before;
        std::optional<stock_quest_pickup::Offer> shared_quest_offer;std::uint64_t shared_quest_probe_at{};
        std::optional<ground_native::BoxOffer> box_offer;std::uint64_t box_edition{},box_probe_at{};
        std::optional<stock_repair_native::Offer> repair_offer;u64 repair_probe_at{};
        struct HostCreditPeer{Lease lease;lifetime::Mark role,bag;remote_native_bag::Source source;const void* visual{};const void* form{};};
        struct HostCredit{
            ground_native::HostCreditKey key;managed_supply::StockRuck::Withdrawal withdrawal;
            remote_native_bag::Source before;std::vector<personal::Item> expected;std::vector<HostCreditPeer> others;
            lifetime::Mark role,bag,born;u16 logical{};const void* visual{};const void* form{};
        };
        std::optional<HostCredit> host_credit;
        struct InventoryDropPeer{Lease lease;lifetime::Mark role,bag;personal::State inventory;const void* visual{};const void* form{};};
        struct InventoryDrop{
            managed_supply::world_drop::Key key;managed_supply::StockRuck::Withdrawal withdrawal;
            remote_native_bag::Source before;std::vector<personal::Item> expected;std::vector<InventoryDropPeer> others;
            lifetime::Mark role,bag,born;u16 logical{};const void* visual{};const void* form{};
            std::optional<personal::NativeWornOutfit> worn;const CCustomOutfit* armor{};
            native_guest_action::Verb verb{};std::optional<personal::Item> gear{};
        };
        std::optional<InventoryDrop> inventory_drop;
        std::optional<native_guest_action::Outcome> inventory_receipt;
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT)
        // Actual promoted stock item and exact NPC recipient. This is not
        // a peer item ID or a second local fixture Runtime.
        std::optional<pending_inventory::NpcHandoffPending> quest_handoff;
#endif
        RemoteActive(managed_supply::Source base,managed_supply::TransportWorld live,checkpoint_transfer::NativeRequest request)
            :durable(std::move(base)),world(std::move(live)),pending(std::move(request)){}
    };
    struct RemoteRetired {managed_supply::Handoff custody;managed_supply::TransportWorld world;};
    static inline std::array<std::optional<RemoteRetired>,bootstrap::max_managed_guests> remote_retired_{};
    static inline std::uint64_t remote_fault_load_{};
#if defined(OXRMP_CHECKPOINT_NATIVE_LATE_FIRST_PRESENT)
    struct LateTicket{
        checkpoint_transfer::NativeRequest request;Lease lease;native_guest_role::Scope role;
        lifetime::Mark row,actor,controller,bag;
        std::uint32_t generation{};lifetime::Owner trial;
    };
    std::array<std::optional<LateTicket>,bootstrap::max_managed_guests> late_tickets_{};
#endif
#endif
    struct ManagedState{
        guest_story::Scope exact;lifetime::Owner role_life;
        std::optional<guest_story::Book::Ticket> story;
        std::optional<guest_motion::SolvedBody> solved;
        guest_motion::HostController controller;
        host_only_rollback::ManagedLife native_life;
        std::unique_ptr<managed_supply::StockRuck> ruck;
        // Pre-body inventory proof remains separate from the actual native
        // wound owner. Fresh provenance is the exact first-enrollment receipt.
        std::optional<personal::State> wound_seed;
        bool wound_fresh{},wound_bound{},wound_known{},wound_capture_fault{},metabolism_known{},psy_known{},survival_known{};
        managed_medkit::Restore medkit;
        managed_projectile::Queue projectiles,melee;
        managed_zone_damage::Queue zones;
        u64 damage_order{};
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        std::optional<native_guest_action::Accepted> medkit_request;
        // A staged independent medicine request carries the exact complete
        // physical party identity until the next real solver step. Empty is
        // the original sole-guest action; never reinterpret one as the other.
        std::vector<Endpoint::NativePartyMember> medkit_party;
        struct IndependentGround{
            using Key=std::variant<pending_inventory::PickupKey,pending_inventory::DropKey>;
            Key key;native_guest_action::Verb verb;std::uint8_t before;
            bool same(const IndependentGround& b)const{
                if(verb!=b.verb||before!=b.before||key.index()!=b.key.index())return false;
                if(const auto* p=std::get_if<pending_inventory::PickupKey>(&key))
                    return managed_supply::world_pickup::same(*p,std::get<pending_inventory::PickupKey>(b.key));
                return managed_supply::world_drop::same(std::get<pending_inventory::DropKey>(key),std::get<pending_inventory::DropKey>(b.key));
            }
        };
        std::optional<IndependentGround> independent_ground;
        // A completed temporary worn profile/skin audit is evidence only.
        // It cannot enter ordinary managed profile admission or enable wear.
        struct JacketAudit{personal::Item passive;lifetime::Mark bag;personal::NativeWornOutfit observed;};
        std::optional<JacketAudit> jacket_checkpoint_audit;
        std::optional<native_guest_action::Outcome> action_receipt;
        bool medkit_fault{},drop_pending{},jacket_pending{},jacket_drop_pending{},echo_pending{},echo_drop_pending{},medusa_pending{};
        std::uint8_t box_pending{};
        u64 echo_scan_at{};
#endif
        u64 applied_step{},damage_after{};
        bool damage_armed=false;
        bool held{},started{},closing{};
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
        std::unique_ptr<RemoteActive> remote_active;
#endif
        explicit ManagedState(guest_story::Scope scope):exact(std::move(scope)){}
    };
    ManagedHooks managed_hooks_;bool managed_motion_{};
    static inline std::uint64_t managed_generation_=0;
#endif
#if defined(OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT)
    // Actual pre-admission stock resources and excluded private bag. Its
    // immutable plan has no role grant, persistent first receipt or input.
    struct RemotePrepared{
        remote_prepared_ruck::Plan plan;
        std::unique_ptr<managed_supply::StockRuck> bag;
        explicit RemotePrepared(remote_prepared_ruck::Plan p):plan(std::move(p)){}
    };
#endif
    struct Row{
        Lease lease;personal::Binding member;xrClientData* client;ClientID client_id;lifetime::Mark client_lifetime;
        std::unique_ptr<Actor> actor; lifetime::Owner mark;
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
        std::unique_ptr<HostParticipant> participant;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        std::unique_ptr<ManagedState> managed;
#if defined(OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT)
        std::unique_ptr<RemotePrepared> remote_prepared;
#endif
#endif
#endif
        // Managed only by the explicit closed owner-frame adapter below. The
        // lower-level fixture transaction may still borrow an exact client.
        ClientOwner owned_client;std::optional<lifetime::Owner> owned_client_life;
        std::optional<Gate::CandidateTicket> candidate_ticket;
        std::optional<Gate::RowTicket> row_ticket;
        u16 id=UINT16_MAX;std::uint64_t birth{};
        Row(const Lease& l,const personal::Binding& b,xrClientData& c,lifetime::Mark client_life,std::unique_ptr<Actor> a)
            :lease(l),member(b),client(&c),client_id(c.ID),client_lifetime(client_life),actor(std::move(a)){}
    };
    struct Stage {
        Row row;
        bool client_registered=false,id_reserved=false,row_inserted=false;
        explicit Stage(Row&& r):row(std::move(r)){}
    };
    std::optional<Stage> staging_;
    Gate* gate_{};lifetime::Owner lifecycle_life_;bool lifecycle_used_=false,frame_active_=false;
    bool gate_ready()const noexcept{return gate_&&gate_->accepting(lifecycle_life_.mark());}
    Endpoint& endpoint_;xrServer& server_;CSE_ALifeCreatureActor& story_;xrClientData& host_;
    const Scope scope_;const Current current_;const Excluded excluded_;const Pose pose_;const GameRead game_;
    const std::thread::id thread_=std::this_thread::get_id();
    const CInifile* settings_=pSettings;
    // A native X-Ray process has one active server/scene owner. A new endpoint
    // must not open another Registry while any old staged row can still exist.
    static inline std::atomic<bool> exclusive_{false};
    bool owns_domain_=false;
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
    bool host_participant_fixture_=false;
#if defined(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
    bool host_resources_fixture_=false;
#endif
#endif
    lifetime::Owner life_;bool fault_=false;
    // Process-wide serials and weak lease claims survive Registry replacement.
    // The exclusive owner is their only writer. A prior local grant cannot
    // mint a new CSE just because its previous Registry was torn down.
    static inline std::uint64_t birth_serial_=0;
    // Host-generated local pre-admission IDs, not ENet peer IDs, account IDs,
    // addresses, or stock connected client identities. No packet routes here.
    static inline std::uint32_t prepared_client_serial_=0x60000000u;
    std::array<std::optional<Row>,bootstrap::max_guests> rows_{};
    static inline std::array<std::optional<Lease>,bootstrap::max_guests> claimed_{};
    static inline std::array<std::optional<Lease>,bootstrap::max_managed_guests> frame_attempts_{};
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT)
    struct AuthenticatedPending {checkpoint_transfer::NativeRequest request;Lease lease;};
    std::array<std::optional<AuthenticatedPending>,bootstrap::max_managed_guests> remote_pending_{};
    // Value-only immutable read lane per exact live Body lease. Expensive
    // SHA can outlive a short network stationary ACK. Do not spend the one
    // irreversible constructor attempt until read AND freshly signed native
    // Body proof are current. Rejected/attempted constructors remain spent
    // even across Registry inverse/restart; no repeated physical creation.
    struct RemoteSourceAttempt {
        Lease lease;checkpoint_transfer::NativeRequest request;
        std::optional<remote_native_owner_startup::Source> verified;
        remote_native_owner_startup::CustodyReadRetry retry;
        std::chrono::steady_clock::time_point next_check{};
        bool spent{};
    };
    static inline std::array<std::optional<RemoteSourceAttempt>,bootstrap::max_managed_guests> remote_source_attempts_{};
    RemoteSourceAttempt* remote_source_attempt(const Lease& lease,const checkpoint_transfer::NativeRequest& request){
        std::optional<RemoteSourceAttempt>* slot=nullptr;
        for(auto& old:remote_source_attempts_){
            if(old&&!old->lease.alive())old.reset();
            if(old&&old->lease.same_lifetime(lease)){
                if(!remote_native_owner_startup::same_request(old->request,request)){old->spent=true;old->verified.reset();return nullptr;}
                return old->spent?nullptr:&*old;
            }
            if(!old&&!slot)slot=&old;
        }
        if(!slot||!request.live()||!lease.alive())return nullptr;
        slot->emplace(RemoteSourceAttempt{lease,request});return &**slot;
    }
    lifetime::Mark remote_listener_,remote_writer_;
    bool remote_pending_mode_{};
#if defined(OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)
    bool remote_first_attempted_{};
    std::optional<std::chrono::steady_clock::time_point> remote_first_wait_started_;
#endif
#endif
    bool story_anchor()const{
        return owns_domain_&&thread_==std::this_thread::get_id()&&settings_==pSettings&&scope_.active()&&scope_.server==&server_&&scope_.story==&story_&&
            server_.GetServerClient()==&host_&&host_.server==&server_&&host_.flags.bLocal&&host_.flags.bConnected&&
            host_.owner==&story_&&story_.owner==&host_&&story_.m_bALifeControl&&story_.s_flags.is(M_SPAWN_OBJECT_ASPLAYER)&&
            story_.can_save()&&story_.ID!=UINT16_MAX&&server_.ID_to_entity(story_.ID)==&story_&&server_.ID_to_client(host_.ID)==&host_;
    }
    bool open()const{
        return !fault_&&story_anchor()&&story_.g_Alive()&&endpoint_.ground_generation()==scope_.world&&current_&&current_();
    }
    bool candidate(const xrClientData& c)const{
        return &c!=&host_&&c.server==&server_&&c.ID.value()!=0&&c.ID.value()!=host_.ID.value()&&
            server_.ID_to_client(c.ID)==&c&&!c.flags.bLocal&&!c.flags.bConnected&&!c.net_Ready&&!c.net_Accepted&&!c.net_PassUpdates;
    }
    bool paired(const Lease& l,const personal::Binding& b)const noexcept{
        try{if((lifecycle_used_&&!gate_ready())||!open()||(lifecycle_used_&&!gate_ready())||!l.alive()||
           l.session()!=scope_.session||l.world()!=scope_.world||l.offer().base.level!=scope_.level||
           !observer_action::matches(b,l.offer()))return false;
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT)
        if(remote_pending_mode_){
            if(!remote_listener_.alive()||!remote_writer_.alive()||
               !endpoint_.attached_checkpoint_transfer_listener(remote_listener_))return false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
            // Actual active solver ownership survives consumption/expiry
            // of the one-shot signed pending request, never via that old
            // request. Current() checks the held actual Book owner.
            for(const auto& row:rows_)if(row&&row->lease.same_lifetime(l)&&row->managed&&row->managed->remote_active&&
                row->managed->role_life.mark().alive()&&!row->managed->closing&&observer_action::same(row->member,b)){
                    const auto verified=endpoint_.checkpoint_native_member_binding(l,remote_writer_);
                    return verified&&observer_action::same(*verified,b);
                }
#endif
#if defined(OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)
            // Already created real stock descriptor only. Held setup
            // does not nominate, allocate, arm or activate any member.
            for(const auto& row:rows_)if(row&&row->lease.same_lifetime(l)&&!row->managed&&row->remote_prepared&&
                observer_action::same(row->member,b)&&endpoint_.checkpoint_native_context_hold_current(l,remote_writer_)){
                    const auto verified=endpoint_.checkpoint_native_member_binding(l,remote_writer_);
                    return verified&&observer_action::same(*verified,b);
                }
#endif
            for(const auto& row:remote_pending_)if(row&&row->lease.same_lifetime(l)&&
                observer_action::same(row->request.member(),b)&&
                endpoint_.checkpoint_native_pending_control_current(row->request,l,remote_writer_)){
                    const auto verified=endpoint_.checkpoint_native_member_binding(l,remote_writer_);
                    return verified&&observer_action::same(*verified,b);
                }
            return false; // no legacy observer/action fallback
        }
#endif
        const auto verified=endpoint_.observer_action_binding(l);return verified&&observer_action::same(*verified,b);
        }catch(...){return false;}
    }
    bool exact_client(const Row& r)const{
        return r.client_lifetime.alive()&&r.client&&server_.ID_to_client(r.client_id)==r.client&&candidate(*r.client);
    }
    bool remove_prepared_client(xrClientData& client){
        if(!story_anchor()||!candidate(client)||client.owner)return false;
        // Never use stock client_Destroy: it enters the disconnected-client
        // pool and mutates ordinary delayed gameplay events. This client was
        // never connected, routed or admitted to those systems.
        if(server_.net_players.FindAndEraseClient([&](IClient* c){return c==&client;})!=&client)return false;
        client.server=nullptr;return true;
    }
    bool exact_actor_shape(const Row& r)const{
        if(!r.actor)return false;
#if defined(OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT)
        if(r.remote_prepared&&r.remote_prepared->bag)return remote_pending_mode_&&!r.managed&&r.participant&&
            r.participant->ruck_==r.remote_prepared->bag.get()&&r.remote_prepared->bag->shape(*r.actor)&&r.actor->clean(true);
#endif
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(r.managed&&r.managed->ruck)return r.participant&&r.participant->ruck_==r.managed->ruck.get()&&
            r.managed->ruck->shape(*r.actor)&&r.actor->clean(true);
#endif
        return r.actor->clean();
    }
    bool enrolled_native(const Row& r)const{
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
        if(r.participant&&!r.participant->linked())return false;
#endif
        return exact_client(r)&&r.actor&&r.mark.mark().alive()&&r.id!=UINT16_MAX&&r.id!=story_.ID&&r.actor->ID==r.id&&
            server_.ID_to_entity(r.id)==r.actor.get()&&r.actor->owner==r.client&&r.client->owner==r.actor.get()&&exact_actor_shape(r)&&
            (!r.owned_client||(gate_&&r.candidate_ticket&&r.row_ticket&&r.client==r.owned_client.get()&&
             !r.client->flags.bVerified&&!r.client->ps&&gate_->staged_client(&server_,static_cast<IClient*>(r.client))&&gate_->exclude_connect(&server_,r.id,static_cast<CSE_Abstract*>(r.actor.get()))));
    }
    // One ordinary story client plus only our exact protected prepared
    // clients. Count is a consistency check, not an ownership proof.
    bool prepared_clients_exact(bool include_stage=false)const{
        if(!story_anchor()||!gate_)return false;
        std::size_t n=1;
        for(const auto& row:rows_)if(row){
            if(!row->owned_client||!enrolled_native(*row))return false;
            ++n;
        }
        if(include_stage&&staging_&&staging_->client_registered){
            const auto& row=staging_->row;
            if(!row.owned_client||!exact_client(row)||!gate_->staged_client(&server_,static_cast<IClient*>(row.client)))return false;
            ++n;
        }
        return n<=bootstrap::max_managed_guests+1&&server_.GetClientsCount()==n;
    }
    bool enrolled(const Row& r)const{return enrolled_native(r)&&excluded_&&excluded_(r.id,static_cast<CSE_Abstract*>(r.actor.get()));}
    bool actor_settings()const{return pSettings&&g_object_factory&&pSettings->section_exist("actor")&&
        pSettings->line_exist("actor","class")&&pSettings->line_exist("actor","max_item_mass")&&
        pSettings->line_exist("actor","ef_creature_type")&&pSettings->r_clsid("actor","class")==story_.m_tClassID;}
    static bool valid_seed(const std::optional<Seed>& p){return p&&companion_input::valid(p->body)&&p->pitch>=-8900&&p->pitch<=8900;}

    Row* find(const Handle& h){
        if(!life_.mark().same(h.book_))return nullptr;
        for(auto& row:rows_)if(row&&row->id==h.id_&&row->birth==h.birth_&&row->mark.mark().same(h.actor_))return &*row;
        return nullptr;
    }
    Handle handle(const Row& row)const{return Handle(life_.mark(),row.mark.mark(),row.id,row.birth);}
    bool match(const Row& row,const Lease& lease,const personal::Binding& binding)const{
        return row.lease.same_lifetime(lease)&&observer_action::same(row.member,binding)&&enrolled_native(row);
    }
    // Callback may synchronously hit a stock lifecycle boundary. Never hold a
    // Row/CSE/client reference across current/excluded/pose or Evidence reads.
    bool verify(const Handle& h,const Lease& lease,const personal::Binding& binding){
        auto* row=find(h);if(!row||!row->lease.same_lifetime(lease)||!observer_action::same(row->member,binding)||!excluded_)return false;
        if(!paired(lease,binding))return false;
        row=find(h);if(!row||!match(*row,lease,binding))return false;
        const auto id=row->id;
        const bool absent=excluded_(id,static_cast<CSE_Abstract*>(row->actor.get()));
        row=find(h);return absent&&row&&match(*row,lease,binding)&&(!lifecycle_used_||gate_ready());
    }
    // Only our exact childless, pre-Ready native row. Revoke local handle first
    // and unlink both owner directions before releasing the stock ID/CSE.
    bool erase(Row& r,bool unpublished=false){
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        if(typed_stock_quest::native::transaction_active())return false;
#endif
        if(!story_anchor()||!exact_client(r)||!r.actor||r.id==UINT16_MAX||r.actor->ID!=r.id||
           server_.ID_to_entity(r.id)!=r.actor.get()||r.actor->owner!=r.client||r.client->owner!=r.actor.get()||
           !exact_actor_shape(r)||(!r.owned_client&&!unpublished&&(!excluded_||!excluded_(r.id,static_cast<CSE_Abstract*>(r.actor.get())))))return false;
        if(r.owned_client&&(!gate_||!r.candidate_ticket||!r.row_ticket||!r.owned_client_life||
           !r.owned_client_life->mark().same(r.client_lifetime)||!gate_->staged_client(&server_,static_cast<IClient*>(r.client))||
           !gate_->exclude_connect(&server_,r.id,static_cast<CSE_Abstract*>(r.actor.get()))))return false;
        // The real local CActor must retire while the exact CSE, stock
        // owner and all three native marks still resolve.
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(r.managed&&!close_managed_participant(r))return false;
#if defined(OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT)
        if(r.remote_prepared&&!retire_remote_prepared(r))return false;
#endif
#endif
        if(r.participant){if(!r.participant->close())return false;r.participant.reset();}
#endif
        r.mark.retire();
        r.client->owner=nullptr;r.actor->owner=nullptr;
        server_.entities.erase(r.id);server_.FreeID(r.id,Device.TimerAsync());r.actor->ID=UINT16_MAX;
        if(r.owned_client&&(!gate_->untrack_row(lifecycle_life_.mark(),*r.row_ticket)))std::terminate();
        r.row_ticket.reset();r.actor.reset();
        if(r.owned_client){
            if(!remove_prepared_client(*r.owned_client)||!gate_->untrack_candidate(lifecycle_life_.mark(),*r.candidate_ticket))std::terminate();
            r.candidate_ticket.reset();r.owned_client_life->retire();r.owned_client.reset();r.owned_client_life.reset();r.client=nullptr;
        }
        return true;
    }
    bool attempt_frame(const Lease& lease){
        std::optional<Lease>* slot=nullptr;
        for(auto& old:frame_attempts_){
            if(old&&!old->alive())old.reset();
            if(old&&old->same_lifetime(lease))return false;
            if(!old&&!slot)slot=&old;
        }
        if(!slot)return false;
        slot->emplace(lease);return true;
    }
    bool stage_live(const lifetime::Mark& mark)const noexcept{
        return staging_&&mark.same(staging_->row.mark.mark())&&gate_ready();
    }
    // Candidate-only and reserved-but-unlinked rows are first-class native
    // transaction state. The Gate's synchronous callback can unwind any of
    // them while the original frame is inside a local proof callback.
    bool erase_stage(){
        if(!staging_)return true;
        auto& step=*staging_;auto& r=step.row;
        if(!story_anchor()||!r.owned_client||!r.owned_client_life||!r.actor||!r.actor->clean()||
           !r.owned_client_life->mark().same(r.client_lifetime)||r.client!=r.owned_client.get()||
           (step.client_registered&&!exact_client(r))||
           (r.candidate_ticket&&(!gate_||!gate_->staged_client(&server_,static_cast<IClient*>(r.client))))||
           (r.row_ticket&&(!gate_||!gate_->exclude_connect(&server_,r.id,static_cast<CSE_Abstract*>(r.actor.get())))))return false;
        if(step.row_inserted){
            if(!step.id_reserved||server_.ID_to_entity(r.id)!=r.actor.get()||r.actor->ID!=r.id||
               r.actor->owner!=r.client||r.client->owner!=r.actor.get())return false;
        }else if(r.client->owner||r.actor->owner||(step.id_reserved&&server_.ID_to_entity(r.id)))return false;
        r.mark.retire();
        if(step.row_inserted){r.client->owner=nullptr;r.actor->owner=nullptr;server_.entities.erase(r.id);step.row_inserted=false;}
        if(step.id_reserved){server_.FreeID(r.id,Device.TimerAsync());r.actor->ID=UINT16_MAX;step.id_reserved=false;}
        if(r.row_ticket){if(!gate_->untrack_row(lifecycle_life_.mark(),*r.row_ticket))std::terminate();r.row_ticket.reset();}
        r.actor.reset();
        if(step.client_registered){if(!remove_prepared_client(*r.owned_client))std::terminate();step.client_registered=false;}
        if(r.candidate_ticket){if(!gate_->untrack_candidate(lifecycle_life_.mark(),*r.candidate_ticket))std::terminate();r.candidate_ticket.reset();}
        r.owned_client_life->retire();r.owned_client.reset();staging_.reset();return true;
    }
    std::optional<Handle> stage_prepared(const Lease& lease,const personal::Binding& binding){
        auto fail=[&]()->std::optional<Handle>{if(!erase_stage())fault_=true;return {};};
        try{
            if(!gate_ready()||!paired(lease,binding)||!gate_ready()||staging_||!prepared_clients_exact()||
               prepared_client_serial_==UINT32_MAX||birth_serial_==UINT64_MAX||!excluded_||!pose_||!actor_settings())return {};
            std::size_t slot=rows_.size();
            for(std::size_t i=0;i<rows_.size();++i){
                const auto& row=rows_[i];
                if(row&&(row->lease.peer()==lease.peer()||row->member.player()==binding.player()))return {};
                if(!row&&slot==rows_.size())slot=i;
            }
            if(slot==rows_.size())return {};
            std::optional<Lease>* claim=nullptr;
            for(auto& old:claimed_){if(old&&!old->alive())old.reset();if(old&&old->same_lifetime(lease))return {};if(!old&&!claim)claim=&old;}
            if(!claim)return {};
            std::optional<Lease> prepared_claim(lease);const auto seed=pose_(lease);
            if(!valid_seed(seed)||!gate_ready()||!paired(lease,binding)||!gate_ready())return {};
            // A refused/stale safe preflight is not a native allocation.
            // Consume this exact one-shot only immediately before mutation.
            if(!attempt_frame(lease))return {};
            ClientID id;id.set(++prepared_client_serial_);if(server_.ID_to_client(id,true))return {};
            lifetime::Owner mark;ClientOwner client(xr_new<xrClientData>());if(!client)return {};
            client->ID=id;client->server=&server_;client->flags={};client->net_PassUpdates=FALSE;
            client->net_LastMoveUpdateTime=0;client->m_guid[0]=0;client->m_cAddress.m_data.data=0;
            client->m_dwPort=0;client->process_id=0;client->m_admin_rights.m_dwLoginTime=0;
            client->m_secret_key={};client->m_last_key_sync_request_seed=0;
            Row row(lease,binding,*client,mark.mark(),std::make_unique<Actor>(*seed));
            if(!row.actor->clean()||row.actor->owner||row.actor->ID!=UINT16_MAX||row.actor->m_tClassID!=story_.m_tClassID||
               !row.actor->observed()||!paired(lease,binding)||!gate_ready()||!prepared_clients_exact()||server_.ID_to_client(id,true))return {};
            row.owned_client=std::move(client);row.owned_client_life.emplace(std::move(mark));
            const auto stage_mark=row.mark.mark();staging_.emplace(std::move(row));
            staging_->row.candidate_ticket=gate_->track_candidate(lifecycle_life_.mark(),static_cast<IClient*>(staging_->row.client),staging_->row.client_lifetime);
            if(!staging_->row.candidate_ticket)return fail();
            server_.net_players.AddNewClient(staging_->row.client);staging_->client_registered=true;
            // Deliberate proof boundary while only the tracked client exists.
            if(!paired(lease,binding)||!stage_live(stage_mark)||!exact_client(staging_->row)||!prepared_clients_exact(true))return fail();
            const auto entity=server_.PerformIDgen(u16(-1));
            if(entity==UINT16_MAX||server_.ID_to_entity(entity)){fault_=true;return fail();}
            staging_->row.id=entity;staging_->row.actor->ID=entity;staging_->id_reserved=true;
            staging_->row.row_ticket=gate_->track_row(lifecycle_life_.mark(),*staging_->row.candidate_ticket,entity,
                static_cast<CSE_Abstract*>(staging_->row.actor.get()),staging_->row.mark.mark());
            if(!staging_->row.row_ticket)return fail();
            // The exclusion ticket is already installed, even before the
            // stock map insertion. Callback may synchronously retire us.
            if(!excluded_(entity,static_cast<CSE_Abstract*>(staging_->row.actor.get()))||!stage_live(stage_mark)||!exact_client(staging_->row)||server_.ID_to_entity(entity))return fail();
            if(!server_.entities.emplace(entity,staging_->row.actor.get()).second){fault_=true;return fail();}
            staging_->row.actor->owner=staging_->row.client;staging_->row.client->owner=staging_->row.actor.get();staging_->row_inserted=true;
            if(!paired(lease,binding)||!stage_live(stage_mark)||!enrolled_native(staging_->row)||
               !excluded_(entity,static_cast<CSE_Abstract*>(staging_->row.actor.get()))||!stage_live(stage_mark)||!enrolled_native(staging_->row))return fail();
            staging_->row.birth=++birth_serial_;auto h=handle(staging_->row);
            static_assert(std::is_nothrow_move_constructible_v<Row>);
            static_assert(std::is_nothrow_move_assignable_v<decltype(prepared_claim)>);
            if(rows_[slot]||!prepared_clients_exact(true))return fail();
            rows_[slot].emplace(std::move(staging_->row));*claim=std::move(prepared_claim);staging_.reset();return h;
        }catch(...){return fail();}
    }
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
    std::optional<Observation> native_observation(const Row& row)const{
        const auto actual=row.actor->observed();if(!actual)return {};
        return Observation{row.id,row.client_id.value(),actual->body,actual->pitch,row.birth,row.lease.offer().token,row.member.player(),scope_.world};
    }
    bool host_participant_requested()const noexcept{
#if defined(OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT)
        if(remote_pending_mode_)return true;
#endif
        return host_participant_fixture_;
    }
#if defined(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
    bool host_resources_requested()const noexcept{
#if defined(OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT)
        if(remote_pending_mode_)return true;
#endif
        return host_resources_fixture_;
    }
#endif
    bool sync_participant(const Handle& h){
        if(!host_participant_requested())return true;
        auto* row=find(h);if(!row||!row->owned_client||!gate_ready()||!enrolled_native(*row))return false;
        auto observation=native_observation(*row);if(!observation)return false;
        if(!row->participant){
            // No current/excluded/pose callback while constructing or linking.
            // Save actual ownership in the registered row before map insertion;
            // the Gate's inverse is thus visible before first publication.
            row->participant=HostParticipant::create(scope_,static_cast<CSE_Abstract*>(row->actor.get()),row->client,&host_,
                life_.mark(),row->mark.mark(),row->client_lifetime,*observation);
            if(!row->participant||!row->participant->attach())return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
            if(host_resources_requested()&&!row->participant->prepare_resources())return false;
#endif
        }
        return row->participant->refresh(*observation)&&row->participant->linked();
    }
#endif
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
#include "native_guest_managed_frame.inc"
#endif
#if defined(OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT)
#include "remote_prepared_ruck_registry.inc"
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)
#include "remote_first_enrollment_registry.inc"
#endif
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
#include "remote_active_role_registry.inc"
#endif
#endif
    bool refresh_prepared(const Handle& h,const Lease& lease,const personal::Binding& binding,bool allow_managed=true){
        try{
            if(!gate_ready()||!verify(h,lease,binding)||!prepared_clients_exact()||!pose_)return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
            if(auto* r=find(h);r&&r->managed)return frame_managed(h,lease,binding);
#endif
            const auto seed=pose_(lease);
            if(!valid_seed(seed)||!verify(h,lease,binding))return false;
            auto* row=find(h);if(!row||!row->owned_client)return false;
            row->actor->apply(*seed);
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
            if(!sync_participant(h))return false;
#endif
            auto proof=evidence(h,lease,binding);if(!proof||!gate_ready())return false;
            (void)endpoint_.publish_guest_actor(*proof);
            // A native read callback during publication can synchronously
            // close the Gate. Do not retain a borrowed native/Endpoint ref.
            if(!gate_ready())return false;
            const auto current=endpoint_.native_guest_actor_binding(lease);
            if(!current||!observer_action::same(*current,binding)||!verify(h,lease,binding))return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
            // Additional roles are only staged after real independent
            // custody/Handoff, already-held ACK/solver and prospective
            // physical ownership proof. An unavailable prerequisite leaves
            // this exact dormant descriptor pending, not a failed inverse.
            if(managed_hooks_&&allow_managed){
                if(const auto request=endpoint_.native_guest_role_request(lease)){
                    if(managed_admission_ready(h,lease,binding,*request))return begin_managed(h,lease,binding,*request);
                }
            }
#else
            (void)allow_managed;
#endif
            return true;
        }catch(...){return false;}
    }
    bool erase_prepared(const Handle& h,bool boundary=false){
        auto* row=find(h);if(!row||!row->owned_client)return false;
        if(!boundary){
            if(!excluded_)return false;
            bool absent=false;try{absent=excluded_(h.id(),static_cast<CSE_Abstract*>(row->actor.get()));}catch(...){}
            row=find(h);if(!row)return true; // synchronous Gate inverse already consumed it
            if(!absent)return false;
        }
        if(!erase(*row))return false;
        for(auto& slot:rows_)if(slot&&&*slot==row){slot.reset();return true;}
        return false;
    }
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    // The genuine solved step may not have changed after an original host
    // script changes the ALife clock (sleep is not inferred). The owned
    // condition clock is consumed only on an actual new body step. Do not
    // publish a shared save or retain a retiring bag with a disjoint clock.
    // A small ordinary frame gap remains permitted as before; the stock
    // condition provider owns the exact next advancement, not this query.
    bool checkpoint_clock_clear(const Row& r,u64 step)const noexcept{
        if(!r.managed||!r.participant)return false;
        if(!r.managed->wound_known)return true;
        // Both callers just sampled this exact native body and step.
        // The strengthened clock witness rechecks the owner and live game
        // time without re-entering anchor()/stock virtual can_save() merely
        // to repeat the already verified body resource observation.
        return r.participant->wound_clock_current(step);
    }
#endif
    // This is a separate, non-retiring preflight reached before checkpoint
    // or route capture. A refusal is not a failed inverse: leave both native
    // marks and the previously armed durable image intact for recovery.
    bool managed_checkpoint_clear(){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(thread_!=std::this_thread::get_id()||frame_active_||staging_)return false;
        for(const auto& row:rows_)if(row&&row->managed){
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
            // The common live remote writer must independently capture
            // this Handoff before opening the stock save/route boundary.
            // No legacy fixture capture may publish a partial group.
            if(row->managed->remote_active)return false;
#endif
            // verify() may synchronously invalidate a borrowed row. Copy
            // its exact identity first and resolve it again before reading.
            const auto h=handle(*row);const auto lease=row->lease;const auto binding=row->member;
            if(!gate_ready()||!verify(h,lease,binding))return false;
            auto* r=find(h);u64 step{};
            if(!r||!r->managed||!r->participant||!r->participant->body_native_exact(step)||
               !sample_managed_life(r,lease,binding,step))return false;
            if(!checkpoint_clock_clear(*r,step))return false; // no stale V5 bag after a same-solve native clock jump
            if(r->managed->projectiles.pending()||r->managed->melee.pending()||r->managed->zones.pending()||r->managed->controller.zone_pull_pending())return false; // no new write before genuine pending impact is observed
            if(r->managed->medkit.active()||r->participant->wound_medicine_.active()||r->managed->medkit_fault)return false; // active stock-rate restoration is not durable yet
            // The life preflight may consume a non-terminal stock strike
            // before the usual full pose publication. Keep the native CSE's
            // health projection in agreement for the immediately following
            // stock private-bag capture. No position or input replay.
            const auto native_hp=r->participant->actor_->GetfHealth();
            const auto hp=guest_motion::living_health(native_hp);
            if(!hp||r->actor->get_killer_id()!=UINT16_MAX)return false;
            r->actor->set_health(native_hp);
            if(r->actor->get_health()!=native_hp||guest_motion::living_health(r->actor->get_health())!=hp)return false;
            // Exact whole bag (or the existing no-bag wound witness) wins
            // over a later writer failure. No private active outfit/skin
            // transaction, old item identity or changed V8 flags are sealed.
            if(!checkpoint_managed_ruck(h,lease,binding,step))return false;
        }
#endif
        return true;
    }
    bool close_managed(bool boundary){
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        if(typed_stock_quest::native::transaction_active())return false;
#endif
        if(thread_!=std::this_thread::get_id()||!owns_domain_||!erase_stage())return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(managed_hooks_)endpoint_.disable_native_guest_role_host();
#endif
        for(auto& row:rows_)if(row&&row->owned_client){
            const auto h=handle(*row);
            if(!erase_prepared(h,boundary))return false;
        }
        return true;
    }
    static bool on_boundary(void* context,native_guest_lifecycle::Boundary){
        auto& self=*static_cast<Registry*>(context);
        if(!self.close_managed(true)){self.fault_=true;return false;}
        // Gate::before consumes its own attachment after checking empty
        // tickets. Retire our separate lifecycle mark only AFTER untracking.
        self.gate_=nullptr;self.lifecycle_life_.retire();return true;
    }

public:
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    std::vector<host_transfer_ui::Target> stock_menu_transfer_targets(CInventoryItem& item){
        std::vector<host_transfer_ui::Target> targets;
        if(frame_active_||!remote_inventory_context()||!remote_inventory_new_writes_allowed())return targets;
        const auto source=ground_native::host_ruck_transfer_source(item);if(!source)return targets;
        if(std::any_of(rows_.begin(),rows_.end(),[](const auto& candidate){return candidate&&candidate->managed&&candidate->managed->remote_active&&candidate->managed->remote_active->host_menu_transfer;}))return targets;
        for(auto& row:rows_)if(row&&row->managed&&row->managed->remote_active&&row->participant){
            u64 step{};if(!row->participant->body_native_exact(step)||!remote_host_transfer_target(*row,step,false,source->kind,source->outfit,source->weapon,source->ammo))continue;
            const auto state=remote_inventory_capture(*row,step,false);
            if(!state||!row->managed->ruck->can_pickup(*state,[&](const auto& e){return exact_supply(*row,e);},source->kind,source->weapon,source->outfit,source->ammo))continue;
            const auto slot=endpoint_.checkpoint_native_member_slot(row->lease,row->member);if(!slot)continue;
            targets.push_back({row->lease.peer(),row->managed->role_life.mark(),row->managed->ruck->pickup_bag(),source->kind,*slot,
                endpoint_.checkpoint_native_member_nickname(row->lease,row->member),source->outfit,source->weapon,source->ammo});
        }
        // Exactly the same stable P2-P4 labels as the guest panel, even
        // when an earlier approved member is absent or rejoins on a new peer.
        std::sort(targets.begin(),targets.end(),[](const auto& a,const auto& b){return a.slot<b.slot;});
        if(targets.size()>bootstrap::max_managed_guests||
           std::adjacent_find(targets.begin(),targets.end(),[](const auto& a,const auto& b){return a.slot==b.slot;})!=targets.end())
            targets.clear();
        return targets;
    }
    bool stage_stock_menu_transfer(CInventoryItem& item,const host_transfer_ui::Target& target,std::uint64_t cookie,bool ru){
        if(frame_active_||!cookie||!target.role.alive()||!target.bag.alive()||!native::handoff_same_item(item.object().ID(),cookie))return false;
        const auto offered=stock_menu_transfer_targets(item);
        if(std::count_if(offered.begin(),offered.end(),[&](const auto& candidate){return candidate.peer==target.peer&&candidate.role.same(target.role)&&candidate.bag.same(target.bag)&&candidate.kind==target.kind&&candidate.outfit==target.outfit&&candidate.weapon==target.weapon&&candidate.ammo==target.ammo&&candidate.slot==target.slot;})!=1)return false;
        for(auto& row:rows_)if(row&&row->managed&&row->managed->remote_active&&row->lease.peer()==target.peer&&
           row->managed->role_life.mark().same(target.role)&&row->managed->ruck->pickup_bag().same(target.bag)){
            auto& action=row->managed->remote_active->host_menu_transfer;
            if(action)return false;
            action.emplace(RemoteActive::HostMenuTransfer{item.object().ID(),item.object().spawn_time(),cookie,managed_action_now()+750,target.role,target.bag,ru,target.kind,target.slot,target.outfit,target.weapon,target.ammo});
            return true; // intent only: stock owner-frame does all mutation
        }
        return false;
    }
#endif
    Registry(Endpoint& endpoint,xrServer& server,CSE_ALifeCreatureActor& story,xrClientData& host,
             Scope scope,Current current,Excluded excluded,Pose pose,GameRead game={})
        :endpoint_(endpoint),server_(server),story_(story),host_(host),scope_(scope),current_(std::move(current)),
         excluded_(std::move(excluded)),pose_(std::move(pose)),game_(std::move(game)){
        bool expected=false;owns_domain_=exclusive_.compare_exchange_strong(expected,true);
    }
    Registry(const Registry&)=delete;Registry& operator=(const Registry&)=delete;
    // The owner MUST retire this registry before the native server/client
    // objects are released. In the closed test fixture no other writer can
    // change our row. A violated invariant is not an invitation to erase an
    // unrelated stock ID or leave a dangling pointer in the engine registry.
    ~Registry(){
        if(!owns_domain_){life_.retire();return;}
        if(lifecycle_used_&&!detach_lifecycle())std::terminate();
        life_.retire();
        for(auto& row:rows_)if(row&&!erase(*row))std::terminate();
        exclusive_=false;
    }
    bool attach_lifecycle(Gate& gate,native_guest_lifecycle::Scope gate_scope){
        if(lifecycle_used_||!story_anchor()||staging_||
           std::any_of(rows_.begin(),rows_.end(),[](const auto& r){return bool(r);})||
           gate_scope.server!=&server_||gate_scope.server_base!=static_cast<IPureServer*>(&server_)||gate_scope.level!=scope_.scene||
           gate_scope.host_client!=static_cast<IClient*>(&host_)||gate_scope.story!=static_cast<CSE_Abstract*>(&story_)||gate_scope.story_id!=story_.ID)return false;
        if(!gate.install(gate_scope,lifecycle_life_.mark(),this,on_boundary))return false;
        gate_=&gate;lifecycle_used_=true;return true;
    }
    // Owner teardown wrapper may only destroy a Registry after native rows
    // (including candidate-only staging) are gone. No stock dereference in
    // these queries, and a foreign thread cannot certify emptiness.
    bool has_prepared_native_state()const noexcept{
        return thread_!=std::this_thread::get_id()||bool(staging_)||std::any_of(rows_.begin(),rows_.end(),[](const auto& r){return bool(r);});
    }
    bool has_prepared_native_state(const Lease& lease)const noexcept{
        if(thread_!=std::this_thread::get_id())return false;
        for(const auto& row:rows_)if(row&&row->owned_client&&row->lease.same_lifetime(lease))return true;
        return false;
    }
    bool lifecycle_accepting()const noexcept{return thread_==std::this_thread::get_id()&&gate_ready();}
    bool checkpoint_clear()noexcept{try{return managed_checkpoint_clear();}catch(...){return false;}}
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
#if defined(OXRMP_CHECKPOINT_NATIVE_LATE_FIRST_PRESENT)
    bool supplemental_pending()const noexcept{
        return thread_==std::this_thread::get_id()&&!frame_active_&&std::any_of(rows_.begin(),rows_.end(),[](const auto& row){
            return row&&!row->managed&&row->remote_prepared&&row->remote_prepared->plan.origin==remote_native_owner_startup::Origin::supplemental_trial;
        });
    }
    std::optional<remote_live_group_save::LateCapture> capture_remote_late(const remote_live_group_save::Source& source,
         const checkpoint_transfer::Digest& installed,std::uint32_t generation)noexcept{
        try{return remote_late_checkpoint_images(source,installed,generation);}catch(...){return {};}
    }
#endif
    bool capture_remote_checkpoint(const remote_live_group_save::Source& source,remote_live_group_save::Images& images)noexcept{
        try{return remote_live_checkpoint_images(source,images);}catch(...){return false;}
    }
    static std::optional<remote_live_group_save::Images> detached_remote_checkpoint(const remote_live_group_save::Source& source)noexcept{
        try{return remote_detached_checkpoint_images(source);}catch(...){return {};}
    }
    static bool finish_remote_checkpoint(const remote_live_group_save::Capture& capture)noexcept{
        try{
            const auto actual=remote_detached_checkpoint_images(capture.source());
            if(!actual||!remote_live_group_save::same_images(capture.source(),capture.images(),*actual))return false;
            // New immutable group is already published by the actual writer.
            // Only precisely captured value slots may disappear from memory.
            for(auto& slot:remote_retired_)if(slot&&managed_supply::same_stock_world(slot->world,capture.source().world))slot.reset();
            return true;
        }catch(...){return false;}
    }
#endif

#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT)
    // Separate actual native constructor path for a signed pending role.
    // The local owner supplied the real lifecycle gate and exclusive bridge
    // borrow. We deliberately do not enable the legacy actor/action
    // transports or gameplay role/Ready. Real dormant stock resources and
    // excluded ruck have their own explicit per-member preparation below.
    bool enable_authenticated_pending(const lifetime::Mark& listener,const lifetime::Mark& writer)noexcept{
        if(remote_pending_mode_||has_prepared_native_state()||!story_anchor()||!gate_ready()||
           !listener.alive()||!writer.alive()||listener.same(writer)||
           !endpoint_.attached_checkpoint_transfer_listener(listener))return false;
        remote_listener_=listener;remote_writer_=writer;remote_pending_mode_=true;return true;
    }
    struct AuthenticatedFrameMember {checkpoint_transfer::NativeRequest request;Lease lease;};
    bool finish_authenticated_frame(){
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
        if(!finish_authenticated_admissions())return false;
        drive_authenticated_gifts();
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT) && defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        drive_authenticated_dialogues();
#endif
        return gate_ready();
#else
        return !frame_active_&&gate_ready();
#endif
    }

    bool frame_authenticated_pending(const std::vector<AuthenticatedFrameMember>& desired,
        const checkpoint_transfer::Digest& installed_content){
        if(!remote_pending_mode_||thread_!=std::this_thread::get_id()||!owns_domain_||!gate_ready()||
           staging_||frame_active_||!remote_listener_.alive()||!remote_writer_.alive()||
           !endpoint_.attached_checkpoint_transfer_listener(remote_listener_)||desired.size()>bootstrap::max_managed_guests)return false;
        struct End{bool& flag;~End(){flag=false;}} end{frame_active_};frame_active_=true;
        try{
            std::array<std::optional<AuthenticatedPending>,bootstrap::max_managed_guests> next{};
            unsigned count=0;[[maybe_unused]] bool setup_held=false;
            for(const auto& item:desired){
                const auto& request=item.request;const auto& lease=item.lease;
#if defined(OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)
                if(endpoint_.checkpoint_native_context_hold_current(lease,remote_writer_)){
                    bool retained=false;
                    for(const auto& row:rows_)if(row&&row->lease.same_lifetime(lease)&&!row->managed&&row->remote_prepared&&
                        observer_action::same(row->member,request.member()))retained=true;
                    const auto binding=endpoint_.checkpoint_native_member_binding(lease,remote_writer_);
                    if(!retained||!binding||!observer_action::same(*binding,request.member()))return false;
                    for(unsigned i=0;i<count;++i)if(next[i]->lease.same_lifetime(lease)||next[i]->lease.peer()==lease.peer()||
                        observer_action::same(next[i]->request.member(),request.member()))return false;
                    next[count++]=AuthenticatedPending{request,lease};setup_held=true;continue;
                }
#endif
                if(!request.live()||!lease.alive()||!request.link_lifetime().same(lease.control_lifetime())||
                   !endpoint_.checkpoint_native_pending_control_current(request,lease,remote_writer_)||
                   request.content_digest()!=installed_content)return false;
                const auto binding=endpoint_.checkpoint_native_member_binding(lease,remote_writer_);
                if(!binding||!observer_action::same(*binding,request.member()))return false;
                const auto seed=pose_(lease);
                if(!valid_seed(seed)||!endpoint_.checkpoint_native_pending_feedback_current(request,lease,remote_writer_,seed->body,seed->pitch))return false;
                for(unsigned i=0;i<count;++i)if(next[i]->lease.same_lifetime(lease)||next[i]->lease.peer()==lease.peer()||
                    observer_action::same(next[i]->request.member(),request.member()))return false;
                next[count++]=AuthenticatedPending{request,lease};
            }
            // Retire actual excluded stock rows whose exact native pending
            // control has gone away before allocating any successor IDs.
            for(auto& row:rows_)if(row&&row->owned_client){
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
                if(row->managed&&row->managed->remote_active){
                    const auto h=handle(*row);const auto lease=row->lease;const auto member=row->member;
                    if(verify(h,lease,member))continue; // actual held native role, not pending Request
                    if(!erase_prepared(h))return false;
                    continue;
                }
#endif
                bool keep=false;for(unsigned i=0;i<count;++i)if(next[i]->lease.same_lifetime(row->lease)&&
                    observer_action::same(next[i]->request.member(),row->member))keep=true;
                if(!keep){const auto h=handle(*row);if(!erase_prepared(h))return false;}
                if(!gate_ready())return false;
            }
            remote_pending_=std::move(next);
            bool kept=false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
            for(auto& row:rows_)if(row&&row->managed&&row->managed->remote_active){
                const auto h=handle(*row);const auto lease=row->lease;const auto member=row->member;
                if(!frame_authenticated_managed(h,lease,member)){
                    if(!gate_ready()||!erase_prepared(h))return false;
                    continue;
                }
                kept=true;
            }
#endif
            for(const auto& item:remote_pending_)if(item){
                const auto request=item->request;const auto lease=item->lease;const auto& member=request.member();
                std::optional<Handle> h;
                for(const auto& row:rows_)if(row&&row->owned_client&&row->lease.same_lifetime(lease)){h=handle(*row);break;}
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
                if(h)if(const auto* already=find(*h);already&&already->managed&&already->managed->remote_active)continue;
#endif
#if defined(OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)
                if(endpoint_.checkpoint_native_context_hold_current(lease,remote_writer_)){
                    if(!h||!remote_stock_ready(*h,lease,member))return false;
                    // Continue genuine live stock actor/Game Evidence so
                    // fresh authenticated resume challenge can complete.
                    // No new row, first profile, role or input from hold.
                    if(const auto proof=evidence(*h,lease,member))(void)endpoint_.publish_guest_actor(*proof);
                    if(!gate_ready()||!verify(*h,lease,member))return false;
                    kept=true;continue;
                }
#endif
                if(!h){
                    // Fresh actual private member custody and common writer
                    // bytes at the irreversible stock row boundary. Pristine
                    // is merely permission to later construct verified kit,
                    // never a fabricated personal State in this step.
                    const auto before=pose_(lease);
                    if(!valid_seed(before)||!endpoint_.checkpoint_native_pending_feedback_current(request,lease,remote_writer_,before->body,before->pitch)||
                       !party_rollback::host_source_admission_idle()||!party_rollback::native_custody_clear())continue;
                    auto* attempt=remote_source_attempt(lease,request);const auto now=std::chrono::steady_clock::now();
                    if(!attempt||now<attempt->next_check||!attempt->retry.due(now))continue;
                    bool unavailable=false;
                    auto read=remote_native_owner_startup::inspect(endpoint_,remote_listener_,request,installed_content,true,&unavailable,
                        attempt->verified?&*attempt->verified:nullptr);
                    if(!read){
                        attempt->retry.finish(std::chrono::steady_clock::now(),unavailable);
                        if(!unavailable){attempt->spent=true;attempt->verified.reset();}
                        continue;
                    }
                    attempt->verified=std::move(read);attempt->retry=remote_native_owner_startup::CustodyReadRetry{};
                    const auto seed=pose_(lease);
                    if(!attempt->verified->current(request)||!attempt->verified->image_read_fresh(std::chrono::steady_clock::now())||!valid_seed(seed)||
                       !endpoint_.checkpoint_native_pending_feedback_current(request,lease,remote_writer_,seed->body,seed->pitch)||
                       !paired(lease,member)){
                        // The actual signed ACK expired during a local read.
                        // Await a new real same-lease observation. No native
                        // row or private bag attempted; never refresh the
                        // request or use the old pose as a movement permit.
                        attempt->next_check=std::chrono::steady_clock::now()+std::chrono::milliseconds(100);continue;
                    }
                    attempt->spent=true;auto custody=std::move(attempt->verified);attempt->verified.reset();
                    h=stage_prepared(lease,member); // actual xrClientData/CSE stock constructors and exact ID/Gate registration
                    if(!h){if(fault_||!gate_ready())return false;continue;}
#if defined(OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT)
                    if(!prepare_remote_member(*h,lease,member,request,*custody)){
                        if(!gate_ready()||!erase_prepared(*h))return false;continue;
                    }
#endif
                }
                // Never call legacy refresh_prepared: it refreshes a pending
                // pose over actual private HP and enters a different role
                // admission policy. Only the exact authenticated current
                // actor/resource/private bag is readable on this lane.
                if(!verify(*h,lease,member)||!gate_ready())return false;
#if defined(OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT)
                if(!remote_stock_ready(*h,lease,member))return false;
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)
                // Existing Evidence yields the actual stock CSE, local
                // participant and independent guarded real game clock.
                // Endpoint selects only the signed same-link remote lane.
                if(const auto proof=evidence(*h,lease,member))(void)endpoint_.publish_guest_actor(*proof);
                if(!gate_ready()||!verify(*h,lease,member))return false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
                if(const auto role=endpoint_.native_guest_role_request(lease)){
                    if(!begin_authenticated_managed(*h,lease,member,request,*role,installed_content)){
                        if(!gate_ready()||!erase_prepared(*h))return false;
                        continue;
                    }
                }
#endif
#endif
#endif
                kept=true;
            }
#if defined(OXRMP_REMOTE_PREPARED_NATIVE_RESOURCES_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)
            if(kept&&!setup_held&&!enroll_remote_first(installed_content))return false;
#endif
            // Keep the exact empty/dormant owner while an authenticated
            // request is pending, rather than reopening the same Registry
            // or repeating full source reads after a safe refusal.
            return (kept||count)&&!fault_&&gate_ready();
        }catch(...){return false;}
    }
#endif

#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
    bool enable_host_participant_fixture(bool resources=false)noexcept{
        if(!story_anchor()||!gate_ready()||has_prepared_native_state()||host_participant_fixture_)return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
        host_resources_fixture_=resources;
#else
        if(resources)return false;
#endif
        host_participant_fixture_=true;return true;
    }
#endif
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    bool enable_managed_fixture(ManagedHooks hooks,bool motion=false){
#if !defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(motion)return false;
#endif
        if(!host_participant_fixture_||!host_resources_fixture_||!story_anchor()||!gate_ready()||has_prepared_native_state()||managed_hooks_||!hooks||
           !endpoint_.enable_native_guest_role_host())return false;
        managed_hooks_=std::move(hooks);managed_motion_=motion;return true;
    }
    bool has_managed_role()const noexcept{
        return thread_==std::this_thread::get_id()&&std::any_of(rows_.begin(),rows_.end(),[](const auto& r){return r&&r->managed;});
    }
    bool has_managed_role(const Lease& lease)const noexcept{
        if(thread_!=std::this_thread::get_id())return false;
        for(const auto& row:rows_)if(row&&row->managed&&row->lease.same_lifetime(lease))return true;
        return false;
    }
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
#include "remote_emission_registry.inc"
#endif
    // The attached checkpoint owner has no ordinary Probe roster. Borrow
    // its actual independent stock rows only after a genuine NativeReceipt
    // and current solved/installed motion ACK. No gameplay capability is
    // added; pending/unacknowledged/terminal owners cannot become visuals.
    template<class Visitor>bool visit_remote_visuals(Visitor&& inspect,bool gadgets=false){
        if(thread_!=std::this_thread::get_id()||frame_active_||!remote_pending_mode_||!gate_ready()||
           staging_||!prepared_clients_exact())return false;
        struct End{bool& active;~End(){active=false;}} end{frame_active_};frame_active_=true;
        struct Witness{Handle handle;Lease lease;personal::Binding member;StoryScope exact;lifetime::Mark role;
            native_guest_role::Frame acknowledged;Observation pose;native_solved_body::NativeSample initial;bool gear_admitted;};
        std::vector<Witness> witnessed;
        for(auto& old:rows_)if(old&&old->managed&&old->managed->remote_active){
            const auto h=handle(*old);const auto lease=old->lease;const auto member=old->member;const auto exact=old->managed->exact;
            if(!remote_receipt_current(h,lease,member,exact)||!acknowledged_motion(h,lease,member,exact))continue;
            const auto ack=endpoint_.native_guest_role_current(lease);const auto initial=solved_body_observation(h,lease,member,exact);
            auto* r=find(h);if(!ack||!initial||!r||!r->managed||!r->managed->story||!r->managed->solved||!r->participant||!r->participant->actor_)continue;
            const auto ticket=*r->managed->story;const auto proof=controller_witness(h,lease,member);
            const auto motion=guest_story::native::verified_managed_motion_scope(ticket,proof);
            const bool gear_admitted=guest_story::native::verified_scope(ticket,proof).has_value();
            r=find(h);if(!motion||!guest_story::same_owner_scope(*motion,exact)||!r||!r->managed||!r->participant||
               !r->participant->actor_||!r->participant->actor_->g_Alive())continue;
            const auto pose=native_observation(*r);if(!pose||!(*pose).body.health||
               !(pose->body==initial->sample.body)||pose->pitch!=initial->sample.pitch||
               !(native_guest_actor::game_identity(*pose)==ack->scope.identity)||
               initial->solved.role!=ack->solved.role||initial->solved.step<ack->solved.step)continue;
            for(const auto& seen:witnessed)if(seen.lease.same_lifetime(lease)||observer_action::same(seen.member,member)||
                native_guest_actor::same_party_actor(seen.acknowledged.scope.identity,ack->scope.identity)||
                seen.acknowledged.solved.role==ack->solved.role)return false;
            witnessed.push_back({h,lease,member,exact,r->managed->role_life.mark(),*ack,*pose,*initial,gear_admitted});
        }
        if(witnessed.size()>bootstrap::max_managed_guests)return false;
        const auto current=[&](const Witness& w){
            if(!remote_receipt_current(w.handle,w.lease,w.member,w.exact)||!acknowledged_motion(w.handle,w.lease,w.member,w.exact))return false;
            const auto ack=endpoint_.native_guest_role_current(w.lease);
            const auto actual=solved_body_observation(w.handle,w.lease,w.member,w.exact);
            auto* r=find(w.handle);
            if(!ack||!actual||!r||!r->managed||!r->managed->story||!r->managed->solved||!r->participant||!r->participant->actor_||
               !r->managed->role_life.mark().same(w.role)||!r->participant->actor_->g_Alive()||
               !remote_live_scene::same_grant(*ack,w.acknowledged)||!(actual->solved==w.initial.solved)||!(actual->sample==w.initial.sample))return false;
            const auto pose=native_observation(*r);
            if(!pose||!native_guest_actor::same_identity(*pose,w.pose)||!(pose->body==w.pose.body)||pose->pitch!=w.pose.pitch)return false;
            const auto ticket=*r->managed->story;const auto proof=controller_witness(w.handle,w.lease,w.member);
            const auto motion=guest_story::native::verified_managed_motion_scope(ticket,proof);
            return motion&&guest_story::same_owner_scope(*motion,w.exact)&&
                guest_story::native::verified_scope(ticket,proof).has_value()==w.gear_admitted;
        };
        for(const auto& w:witnessed){
            if(!current(w))return false;
            auto* r=find(w.handle);if(!r||!r->participant||!r->participant->actor_||!r->managed||!r->managed->solved)return false;
            const auto solved=*r->managed->solved;const auto direction=solved_direction(solved);
            party_gadget::Mount detector{};
            if(gadgets&&w.gear_admitted&&r->managed->ruck){
                party_gadget::Mount observed{};
                if(r->managed->ruck->visit_active_echo([&](const auto& e){return exact_supply(*r,e);},
                    [&](const auto& e,const auto& t,const auto& b){return owned_supply(*r,e,t,b);},
                    [&](auto& echo,const auto&,u16){
                        observed=stock_gadget_native::stock_mount(*r->participant->actor_,echo,false);return observed.present();
                    }))detector=observed;
                if(!current(w))return false;
                r=find(w.handle);if(!r||!r->participant||!r->participant->actor_)return false;
            }
            inspect(static_cast<const CActor&>(*r->participant->actor_),w.lease,w.member,w.role,w.acknowledged,
                w.pose,w.initial,solved,direction,w.gear_admitted,r->participant->paid_pm_presentation(),detector);
            if(!current(w))return false;
        }
        return gate_ready()&&prepared_clients_exact()&&std::all_of(witnessed.begin(),witnessed.end(),current);
    }
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    // Independent positive stock streaming evidence ONLY. A newly invited
    // pending row must not revoke another already authenticated resident's
    // A-Life distance. The existing actual visual reader rechecks receipt,
    // native solver/ACK, each role lifetime, and the final Registry fence.
    // No incomplete cohort is exposed to combat, zone, script or inventory.
    template<class Visitor>bool visit_remote_alife_presence(Visitor&& inspect){
        bool malformed=false;
        const bool current=visit_remote_visuals([&](const CActor& actor,const Lease& lease,const personal::Binding& member,
            const lifetime::Mark& role,const native_guest_role::Frame&,const Observation& pose,
            const native_solved_body::NativeSample&,const guest_motion::SolvedBody& solved,Direction,bool,const auto&,const party_gadget::Mount&){
            const Row* exact=nullptr;
            for(const auto& row:rows_)if(row&&row->lease.same_lifetime(lease)){
                if(exact){malformed=true;return;}exact=&*row;
            }
            if(!exact||!observer_action::same(exact->member,member)||!exact->actor||!exact->managed||
               !exact->managed->remote_active||!exact->managed->role_life.mark().same(role)||!role.alive()||
               !exact->participant||exact->participant->actor_!=&actor||exact->actor->ID!=pose.id||!exact->actor->g_Alive()){
                malformed=true;return;
            }
            inspect(actor,static_cast<const CSE_ALifeCreatureActor&>(*exact->actor),lease,member,role,pose,solved);
        }); // no gadget visit or stock action
        return current&&!malformed;
    }
    // The visual visitor intentionally permits partial presentation. AI
    // geometry/nearest body tests cannot: require every actual attached
    // authenticated native role + exact private CSE and same solved ACK.
    // A pending/unacknowledged additional role prevents partial selection.
    template<class Visitor>bool visit_remote_sensory_party(Visitor&& inspect){
        if(!remote_pending_mode_||frame_active_||!gate_ready()||!prepared_clients_exact())return false;
        const auto party=endpoint_.checkpoint_native_sensory_party();
        if(!party||party->empty()||party->size()>bootstrap::max_managed_guests)return false;
        const auto same_party=[&]{
            const auto actual=endpoint_.checkpoint_native_sensory_party();
            if(!actual||actual->size()!=party->size()||
               std::size_t(std::count_if(rows_.begin(),rows_.end(),[](const auto& r){return bool(r);}))!=party->size())return false;
            for(std::size_t n=0;n<party->size();++n){
                const auto& a=(*party)[n];const auto& b=(*actual)[n];
                if(!a.lease.same_lifetime(b.lease)||!observer_action::same(a.binding,b.binding)||
                   !remote_live_scene::same_grant(a.acknowledged,b.acknowledged))return false;
            }return true;
        };
        if(!same_party())return false;
        std::array<bool,bootstrap::max_managed_guests> seen{};bool malformed=false;
        const bool current=visit_remote_visuals([&](const CActor& actor,const Lease& lease,const personal::Binding& member,
            const lifetime::Mark& role,const native_guest_role::Frame& acknowledged,const Observation& pose,
            const native_solved_body::NativeSample&,const guest_motion::SolvedBody& solved,Direction,bool admitted,const auto&,const party_gadget::Mount&){
            std::size_t n=0;while(n<party->size()&&!(*party)[n].lease.same_lifetime(lease))++n;
            if(n>=party->size()||seen[n]||!same_party()||!observer_action::same((*party)[n].binding,member)||
               !remote_live_scene::same_grant((*party)[n].acknowledged,acknowledged)){malformed=true;return;}
            Row* exact=nullptr;
            for(auto& row:rows_)if(row&&row->lease.same_lifetime(lease)){
                if(exact){malformed=true;return;}exact=&*row;
            }
            if(!exact||!exact->actor||!exact->managed||!exact->managed->role_life.mark().same(role)||
               !exact->participant||exact->participant->actor_!=&actor||exact->actor->ID!=pose.id){malformed=true;return;}
            seen[n]=true;
            inspect(actor,static_cast<const CSE_ALifeCreatureActor&>(*exact->actor),lease,pose,solved,admitted);
        });
        if(!current||malformed||!same_party())return false;
        for(std::size_t n=0;n<party->size();++n)if(!seen[n])return false;
        return true;
    }
    // Stock projectile/melee callback borrows only one already proved member
    // after the full read-only nearest-body pass has unwound. Its effect
    // receiver rechecks the exact actual inventory/role/body separately.
    // Keep Registry frame_active_ false here as in the original stock
    // visit_managed_zone_member: queue native effects, never nested writes.
    template<class Visitor>bool visit_remote_ai_member(const Lease& expected,Visitor&& inspect){
        if(!expected.alive()||frame_active_||!remote_pending_mode_)return false;
        const auto party=endpoint_.checkpoint_native_sensory_party();if(!party)return false;
        const auto same_party=[&]{
            const auto actual=endpoint_.checkpoint_native_sensory_party();if(!actual||actual->size()!=party->size())return false;
            for(std::size_t n=0;n<party->size();++n){
                const auto& a=(*party)[n];const auto& b=(*actual)[n];
                if(!a.lease.same_lifetime(b.lease)||!observer_action::same(a.binding,b.binding)||
                   !remote_live_scene::same_grant(a.acknowledged,b.acknowledged))return false;
            }return true;
        };
        struct Pick {Handle handle;Lease lease;personal::Binding member;StoryScope exact;
            lifetime::Mark role;native_guest_role::Frame ack;Observation pose;native_solved_body::NativeSample sample;};
        std::optional<Pick> selected;bool malformed=false;
        const bool complete=visit_remote_sensory_party([&](const CActor& actor,const CSE_ALifeCreatureActor& entity,
            const Lease& lease,const Observation& pose,const guest_motion::SolvedBody& solved,bool){
            if(!lease.same_lifetime(expected))return;
            for(auto& row:rows_)if(row&&row->lease.same_lifetime(lease)&&row->managed&&row->actor.get()==&entity&&
                row->participant&&row->participant->actor_==&actor){
                const auto h=handle(*row);const auto exact=row->managed->exact;const auto member=row->member;
                const auto ack=endpoint_.native_guest_role_current(lease);const auto sample=solved_body_observation(h,lease,member,exact);
                if(selected||!ack||!sample||sample->solved.step!=solved.step){malformed=true;return;}
                selected=Pick{h,lease,member,exact,row->managed->role_life.mark(),*ack,pose,*sample};
            }
        });
        if(!complete||malformed||!selected)return false;
        const auto current=[&]()->Row*{
            const auto& w=*selected;
            if(frame_active_||!remote_receipt_current(w.handle,w.lease,w.member,w.exact)||
               !acknowledged_motion(w.handle,w.lease,w.member,w.exact)||!same_party())return nullptr;
            const auto ack=endpoint_.native_guest_role_current(w.lease);
            const auto actual=solved_body_observation(w.handle,w.lease,w.member,w.exact);auto* r=find(w.handle);
            if(!r||!r->actor||!r->managed||!r->managed->solved||!r->participant||!r->participant->actor_||
               !r->managed->role_life.mark().same(w.role)||!ack||!remote_live_scene::same_grant(*ack,w.ack)||
               !actual||!(actual->solved==w.sample.solved)||!(actual->sample==w.sample.sample))return nullptr;
            const auto pose=native_observation(*r);
            return pose&&native_guest_actor::same_identity(*pose,w.pose)&&pose->body==w.pose.body&&pose->pitch==w.pose.pitch?r:nullptr;
        };
        auto* r=current();if(!r)return false;
        const auto solved=*r->managed->solved;
        inspect(static_cast<const CActor&>(*r->participant->actor_),static_cast<const CSE_ALifeCreatureActor&>(*r->actor),
            selected->lease,selected->pose,solved);
        return current()!=nullptr;
    }
#endif
#endif
    // Synchronous checked READ-ONLY visual observer. No actor pointer can
    // escape into transport callbacks or become another movement owner.
    template<class Visitor>bool visit_managed_solved(Visitor&& inspect){
        if(thread_!=std::this_thread::get_id()||frame_active_||!gate_ready())return false;
        // A legacy bootstrap observation is only one native managed body.
        // Never allow its old first-row return to masquerade as a cohort.
        if(std::count_if(rows_.begin(),rows_.end(),[](const auto& row){return row&&row->managed;})>1)return false;
        for(auto& row:rows_)if(row&&row->managed&&row->managed->solved&&row->managed->story&&row->participant){
            const auto h=handle(*row);const auto lease=row->lease;const auto member=row->member;const auto scope=row->managed->exact;
            const auto ticket=*row->managed->story;const auto witness=controller_witness(h,lease,member);
            const auto initial=solved_body_observation(h,lease,member,scope);if(!initial)return false;
            const bool admitted=guest_story::native::verified_scope(ticket,witness).has_value();
            auto* r=find(h);if(!r||!r->participant||!r->managed||!r->managed->solved)return false;
            const auto pose=native_observation(*r);if(!pose||!(pose->body==initial->sample.body)||pose->pitch!=initial->sample.pitch)return false;
            const auto solved=*r->managed->solved;const auto* actor=r->participant->actor_;if(!actor)return false;
            inspect(*actor,lease,*pose,solved,admitted);
            const auto after=solved_body_observation(h,lease,member,scope);
            return after&&after->solved==initial->solved&&after->sample==initial->sample;
        }return false;
    }
    // Actual motion/current native body is sufficient for a narrow sensory
    // observation, not for admitting stock attacks, memory callbacks or RPCs.
    // Do not widen the full-action verified_scope or expose this actor.
    template<class Visitor>bool visit_managed_attention(Visitor&& inspect){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(thread_!=std::this_thread::get_id()||frame_active_||!gate_ready()||!managed_motion_)return false;
        for(auto& row:rows_)if(row&&row->managed&&row->managed->solved&&row->managed->story&&row->participant){
            const auto h=handle(*row);const auto lease=row->lease;const auto member=row->member;const auto scope=row->managed->exact;
            const auto ticket=*row->managed->story;
            const auto motion=guest_story::native::verified_managed_motion_scope(ticket,controller_witness(h,lease,member));
            if(!motion||!guest_story::same_owner_scope(*motion,scope)||!acknowledged_motion(h,lease,member,*motion))continue;
            const auto initial=solved_body_observation(h,lease,member,scope);if(!initial)continue;
            auto* r=find(h);if(!r||!r->actor||!r->participant||!r->managed||!r->managed->solved)continue;
            const auto pose=native_observation(*r);if(!pose||!(pose->body==initial->sample.body)||pose->pitch!=initial->sample.pitch)continue;
            const auto solved=*r->managed->solved;const auto* actor=r->participant->actor_;if(!actor)continue;
            inspect(*actor,*r->actor,lease,*pose,solved);
            const auto after=solved_body_observation(h,lease,member,scope);
            return after&&after->solved==initial->solved&&after->sample==initial->sample&&acknowledged_motion(h,lease,member,*motion);
        }
#else
        (void)inspect;
#endif
        return false;
    }
    // Actual stock effect callback only (zone or ordinary melee). The Runtime holds its owner borrow
    // while this exact selected body is rechecked, and gives the callback
    // the same Registry for its native condition receipt. No arbitrary
    // actor selection by Lua, wire, or a stale first-owner observation.
    template<class Visitor>bool visit_managed_zone_member(const Lease& expected,Visitor&& inspect){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(thread_!=std::this_thread::get_id()||frame_active_||!gate_ready()||!managed_motion_||!expected.alive())return false;
        for(auto& row:rows_)if(row&&row->lease.same_lifetime(expected)&&row->managed&&row->managed->solved&&row->managed->story&&row->participant){
            const auto h=handle(*row);const auto lease=row->lease;const auto member=row->member;const auto scope=row->managed->exact;
            const auto ticket=*row->managed->story;
            const auto motion=guest_story::native::verified_managed_motion_scope(ticket,controller_witness(h,lease,member));
            if(!motion||!guest_story::same_owner_scope(*motion,scope)||!acknowledged_motion(h,lease,member,*motion))return false;
            const auto initial=solved_body_observation(h,lease,member,scope);if(!initial)return false;
            auto* r=find(h);if(!r||!r->actor||!r->participant||!r->managed||!r->managed->solved)return false;
            const auto pose=native_observation(*r);if(!pose||!(pose->body==initial->sample.body)||pose->pitch!=initial->sample.pitch)return false;
            const auto solved=*r->managed->solved;const auto* actor=r->participant->actor_;if(!actor)return false;
            inspect(static_cast<const CActor&>(*actor),static_cast<const CSE_ALifeCreatureActor&>(*r->actor),lease,*pose,solved);
            const auto after=solved_body_observation(h,lease,member,scope);
            return after&&after->solved==initial->solved&&after->sample==initial->sample&&acknowledged_motion(h,lease,member,*motion);
        }
#else
        (void)expected;(void)inspect;
#endif
        return false;
    }
    // A complete, independently acknowledged sensory cohort. This separate
    // synchronous visitor does not change the first-owner attack visitor or
    // the stricter single-party gameplay/rollback guard. Callback receives
    // only const actor/CSE references and numeric pose/step witnesses.
    template<class Visitor>bool visit_managed_sensory_party(Visitor&& inspect,const managed_scripted_emission::Pulse* cop_final_event=nullptr){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(thread_!=std::this_thread::get_id()||frame_active_||!gate_ready()||!managed_motion_||staging_||!prepared_clients_exact())return false;
        namespace se=managed_scripted_emission;
        if(cop_final_event&&(!se::valid(*cop_final_event)||cop_final_event->kind!=se::Kind::cop_final||
           cop_final_event->guest!=se::CopMember{}||cop_final_event->world.epoch!=scope_.session||
           cop_final_event->world.level!=scope_.level||cop_final_event->world.generation!=scope_.world))return false;
        const auto party=endpoint_.native_guest_party_members();
        if(!party||party->empty()||party->size()>bootstrap::max_managed_guests)return false;
        if(std::size_t(std::count_if(rows_.begin(),rows_.end(),[](const auto& row){return bool(row);}))!=party->size())return false;
        struct FrameExit{bool& active;~FrameExit(){active=false;}} exit{frame_active_};frame_active_=true;
        struct Witness{Handle handle;Lease lease;personal::Binding binding;StoryScope scope;
            Observation pose;native_solved_body::NativeSample initial;bool admitted;std::optional<float> same_step_hp;};
        std::vector<Witness> witnessed;witnessed.reserve(party->size());
        auto same_party=[&]{
            if(!gate_ready()||staging_||!prepared_clients_exact())return false;
            const auto actual=endpoint_.native_guest_party_members();
            if(!actual||actual->size()!=party->size())return false;
            for(std::size_t i=0;i<party->size();++i){
                const auto& a=(*party)[i];const auto& b=(*actual)[i];
                if(!a.lease.same_lifetime(b.lease)||!observer_action::same(a.binding,b.binding)||
                   a.acknowledged.sequence!=b.acknowledged.sequence||!(a.acknowledged.solved==b.acknowledged.solved)||
                   !native_guest_role::same_owner(a.acknowledged.scope,b.acknowledged.scope)||
                   a.acknowledged.scope.actor_sequence!=b.acknowledged.scope.actor_sequence||
                   a.acknowledged.scope.game_sequence!=b.acknowledged.scope.game_sequence)return false;
            }
            return std::size_t(std::count_if(rows_.begin(),rows_.end(),[](const auto& row){return bool(row);}))==party->size();
        };
        for(const auto& member:*party){
            Row* row=nullptr;
            for(auto& candidate:rows_)if(candidate&&candidate->lease.same_lifetime(member.lease)){
                if(row)return false;row=&*candidate;
            }
            if(!row||!observer_action::same(row->member,member.binding)||!row->managed||!row->managed->solved||
               !row->managed->story||!row->actor||!row->participant)return false;
            const auto h=handle(*row);const auto scope=row->managed->exact;const auto ticket=*row->managed->story;
            const auto proof=controller_witness(h,member.lease,member.binding);
            const auto motion=guest_story::native::verified_managed_motion_scope(ticket,proof);
            if(!motion||!guest_story::same_owner_scope(*motion,scope)||!acknowledged_motion(h,member.lease,member.binding,*motion))return false;
            const auto initial=solved_body_observation(h,member.lease,member.binding,scope);
            const bool admitted=guest_story::native::verified_scope(ticket,proof).has_value();
            auto* r=find(h);if(!initial||!r||!r->actor||!r->managed||!r->managed->solved||!r->participant||!r->participant->actor_)return false;
            const auto pose=native_observation(*r);
            if(!pose||pose->pitch!=initial->sample.pitch||!(native_guest_actor::game_identity(*pose)==member.acknowledged.scope.identity)||
               initial->solved.role!=member.acknowledged.solved.role||initial->solved.step<member.acknowledged.solved.step)return false;
            auto actual_body=initial->sample.body;std::optional<float> same_step_hp;
            if(!(pose->body==actual_body)){
                // Local final-only continuation after a verified genuine
                // stock repeating hit changed HP, without a new solve.
                // All actual solved geometry, native owner and ACK remain
                // exact; no new solver/transport sample is published.
                if(!cop_final_event)return false;
                const se::CopMemberPlan owner{pose->member,false,pose->birth,initial->solved.step,pose->native_client,pose->id};
                const auto hp=se::cop_repeat_party().final_followup(*cop_final_event,owner);
                if(!hp||r->participant->actor_->GetfHealth()!=hp->after)return false;
                const auto before=guest_motion::living_health(hp->before),after=guest_motion::living_health(hp->after);
                if(!before||!after||actual_body.health!=*before||pose->body.health!=*after)return false;
                actual_body.health=*after;
                if(!(pose->body==actual_body))return false;
                same_step_hp=hp->after;
            }
            witnessed.push_back({h,member.lease,member.binding,scope,*pose,*initial,admitted,same_step_hp});
        }
        auto current=[&](const Witness& w){
            const auto actual=solved_body_observation(w.handle,w.lease,w.binding,w.scope);
            auto* r=find(w.handle);
            if(!actual||!(actual->solved==w.initial.solved)||!(actual->sample==w.initial.sample)||
               !r||!r->actor||!r->managed||!r->managed->story||!r->managed->solved||!r->participant||!r->participant->actor_)return false;
            const auto ticket=*r->managed->story;const auto proof=controller_witness(w.handle,w.lease,w.binding);
            if(w.same_step_hp&&r->participant->actor_->GetfHealth()!=*w.same_step_hp)return false;
            const auto pose=native_observation(*r);
            if(!pose||!native_guest_actor::same_identity(*pose,w.pose)||!(pose->body==w.pose.body)||pose->pitch!=w.pose.pitch)return false;
            const auto motion=guest_story::native::verified_managed_motion_scope(ticket,proof);
            return motion&&guest_story::same_owner_scope(*motion,w.scope)&&acknowledged_motion(w.handle,w.lease,w.binding,*motion)&&
                guest_story::native::verified_scope(ticket,proof).has_value()==w.admitted;
        };
        if(!same_party()||!std::all_of(witnessed.begin(),witnessed.end(),current))return false;
        for(const auto& w:witnessed){
            if(!current(w))return false;
            auto* r=find(w.handle);
            if(!r||!r->actor||!r->participant||!r->participant->actor_||!r->managed||!r->managed->solved)return false;
            auto solved=*r->managed->solved;
            if(cop_final_event)solved.body.health=w.pose.body.health; // local exact witnessed continuation only
            inspect(static_cast<const CActor&>(*r->participant->actor_),static_cast<const CSE_ALifeCreatureActor&>(*r->actor),
                w.lease,w.pose,solved,w.admitted);
            // Re-find, never retain a mutable native pointer across a
            // callback. Any membership, scope, body or ACK drift voids the
            // entire cohort; caller publishes no partially gathered result.
            if(!same_party()||!std::all_of(witnessed.begin(),witnessed.end(),current))return false;
        }
        return same_party();
#else
        (void)inspect;(void)cop_final_event;return false;
#endif
    }
    // Two-player script conditions must not silently observe a first guest
    // and omit another still-pending or managed row. Keep the existing
    // sensory visitor's semantics for its unrelated render/AI callers.
    template<class Visitor>bool visit_single_managed_party(const Lease& expected,Visitor&& inspect){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        const auto exact=[&]{
            if(thread_!=std::this_thread::get_id()||frame_active_||!gate_ready()||!managed_motion_||staging_||!prepared_clients_exact())return false;
            unsigned count=0;
            for(const auto& row:rows_)if(row){
                if(++count!=1||!row->lease.same_lifetime(expected)||!row->managed||!row->managed->solved||
                   !row->managed->story||!row->actor||!row->participant)return false;
            }
            return count==1&&endpoint_.native_guest_only_party_member(expected);
        };
        if(!exact())return false;
        bool visited=false;
        const bool current=visit_managed_attention([&](const CActor& actor,const CSE_ALifeCreatureActor& entity,
            const Lease& lease,const Observation& pose,const guest_motion::SolvedBody& solved){
            if(!lease.same_lifetime(expected)||!exact())return;
            inspect(actor,entity,lease,pose,solved);visited=true;
        });
        return visited&&current&&exact();
#else
        (void)expected;(void)inspect;return false;
#endif
    }
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "managed_sleep_registry.inc"
    // Only the synchronous local authored WFX+stock shelter proof supplies
    // this pulse. No client RPC or CMosquitoBald event is synthesized.
    template<class Verify>managed_scripted_emission::Result apply_scripted_emission(const managed_scripted_emission::Pulse& pulse,
        const Lease& lease,const Observation& pose,u64 step,bool sheltered,Verify&& source_current,managed_scripted_emission::Ledger* cop_receipt=nullptr){
        namespace se=managed_scripted_emission;
        if(!se::valid(pulse)||pulse.world.epoch!=scope_.session||pulse.world.level!=scope_.level||pulse.world.generation!=scope_.world||
           party_rollback::actions_blocked()||pending_inventory::managed_world_drop_blocked()||!source_current())return se::Result::unavailable;
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        if(typed_stock_quest::native::transaction_active())return se::Result::unavailable;
#endif
        const bool first_wave=pulse.kind==se::Kind::original_first_wave;
        const bool final=pulse.kind==se::Kind::cop_final;
        const bool repeat=pulse.kind==se::Kind::cop_repeat;
        const bool cop=final||repeat;
        const bool psy=!final&&pulse.kind!=se::Kind::direct_health;
        if(first_wave&&(sheltered||pulse.guest!=pose.member))return se::Result::unavailable;
        if(cop){
            auto& book=final?se::cop_final_party():se::cop_repeat_party();
            const se::CopMemberPlan owner{pose.member,sheltered,pose.birth,step,pose.native_client,pose.id};
            if(pulse.guest!=pose.member||!book.owns(pulse,cop_receipt,owner))return se::Result::unavailable;
        }else if(cop_receipt)return se::Result::unavailable;
        auto& ledger=cop?*cop_receipt:first_wave?se::first_wave_ledger():(psy?se::psychic_ledger():se::ledger());
        if(const auto replay=ledger.replay(pulse))return *replay;
        if(!cop){
            bool observed=false;
            if(!visit_single_managed_party(lease,[&](const CActor&,const CSE_ALifeCreatureActor&,const Lease& exact,
                const Observation& actual,const guest_motion::SolvedBody& solved){
                observed=exact.same_lifetime(lease)&&native_guest_actor::same_identity(actual,pose)&&actual.body==pose.body&&
                    actual.pitch==pose.pitch&&solved.step==step;
            })||!observed)return se::Result::unavailable;
        }
        Row* row=nullptr;for(auto& r:rows_)if(r&&r->lease.same_lifetime(lease)){row=&*r;break;}
        if(!row||!row->participant||!row->participant->actor_||row->member.player()!=pose.member)return se::Result::unavailable;
        const auto h=handle(*row);const auto member=row->member;
        auto* r=managed_damage_owner(*row->participant->actor_,pose,step);
        if(!r||r!=row||!r->actor||!r->managed||!r->participant)return se::Result::unavailable;
        // Never reorder the scripted effect ahead of already observed stock
        // damage or a pending personal action. Refuse before consuming serial.
        if(r->managed->projectiles.pending()||r->managed->melee.pending()||r->managed->zones.pending()||r->managed->controller.zone_pull_pending()||r->managed->medkit.active()||r->participant->wound_medicine_.active()||r->managed->medkit_request||
           r->managed->drop_pending||r->managed->medkit_fault)return se::Result::unavailable;
        if(sheltered){
            if(!source_current()||!ledger.begin(pulse))return se::Result::unavailable;
            return ledger.sheltered(pulse)?se::Result::sheltered:se::Result::unavailable;
        }
        if((psy?(!r->managed->psy_known||!r->managed->metabolism_known||!r->managed->wound_known||!r->participant->scripted_telepatic_ready()):
           !r->participant->scripted_emission_ready())||!sample_managed_life(r,lease,member,step))return se::Result::unavailable;
        r=find(h);if(!r||!r->participant||!r->participant->actor_||!r->actor||!r->managed||
            managed_damage_owner(*r->participant->actor_,pose,step)!=r||(!cop&&!endpoint_.native_guest_only_party_member(lease))||!source_current())return se::Result::unavailable;
        const auto before=managed_medkit_inventory(*r);if(!before||(psy&&(!before->psy_health_bits||!before->metabolism||!before->wounds)))return se::Result::unavailable;
        auto raw=pulse.loss;bool marked_final=false;
        if(repeat||final){
            // Exact private native flags, not the host's survival condlist.
            if(!before->survival)return se::Result::unavailable;
            const auto& survival=*before->survival;
            const auto hp=r->participant->actor_->GetfHealth();if(!std::isfinite(hp)||hp<=0.f||hp>1.f)return se::Result::unavailable;
            if(final){
                // The known durable mark alone satisfies the first original
                // survival predicate. An active personal drug requires a
                // different actual item/callback/counter transaction.
                if(survival.anabiotic)return se::Result::unavailable;
                marked_final=survival.marked.has_value();
                if(marked_final?!r->participant->cop_marked_ready(step):!r->participant->cop_terminal_ready(step))
                    return se::Result::unavailable;
            }else{
                const auto actual=se::cop_repeat_power(hp,raw,bool(survival.marked||survival.anabiotic));
                if(!actual)return se::Result::unavailable;
                raw=*actual;
            }
        }
        if(!source_current()||!ledger.begin(pulse))return se::Result::unavailable;
        auto fail=[&]{ledger.fault(pulse);party_rollback::managed_emission_fault(pulse.world.epoch,pulse.world.level,pulse.world.generation);return se::Result::recovery;};
        // No callback, asynchronous wait or stock packet beyond this
        // one-shot boundary. Any uncertain readback poisons this pulse and
        // freezes the prior verified checkpoint; never rerun the effect.
        try{
            se::Readback hp;
            const bool applied=final?(marked_final?r->participant->apply_cop_marked(step,hp):r->participant->apply_cop_terminal(step,hp)):
                psy?r->participant->apply_scripted_telepatic(raw,hp,first_wave,nullptr,nullptr,repeat&&raw==0.f):r->participant->apply_scripted_emission(pulse.loss,hp);
            if(!applied||hp.cop_marked!=marked_final||!r->managed||!r->participant||!r->actor)return fail();
            const auto prior=guest_motion::living_health(hp.before);
            if(!prior||*prior!=before->health||r->participant->actor_->GetfHealth()!=hp.after)return fail();
            if(r->participant->actor_->g_Alive()){
                const auto health=guest_motion::living_health(hp.after);if(!health)return fail();
                r->actor->set_health(hp.after);
                auto want=*before;want.health=*health;
                const auto actual=managed_medkit_inventory(*r);
                if(repeat&&raw==0.f&&(!actual||*actual!=*before))return fail();
                if(psy){
                    // The shared genuine stock condition already verified
                    // the exact psyche/power deltas. Only those two fields
                    // and actual living HP may change in this full bag.
                    if(!actual||!actual->metabolism||!actual->psy_health_bits)return fail();
                    want.metabolism->power_bits=actual->metabolism->power_bits;want.psy_health_bits=actual->psy_health_bits;
                }
                if(!actual||!(*actual==want)||guest_motion::living_health(r->actor->get_health())!=health||
                   !sample_managed_life(r,lease,member,step))return fail();
            }else{
                // The genuine native death sample belongs to the exact
                // same acknowledged owner. It alone may trigger rollback.
                if(hp.after>0.f||sample_managed_life(r,lease,member,step)||r->actor->get_health()!=0.f||
                   !party_rollback::recovery_required())return fail();
            }
            return ledger.applied(pulse,hp)?se::Result::applied:fail();
        }catch(...){return fail();}
    }
    // Complete actual vanilla roster before first write. Each settled
    // body may change HP, so subsequent membership checks retain all exact
    // role ACKs and births; each unprocessed owner re-proves its own pose.
    template<class Targets,class Verify>managed_scripted_emission::Result apply_cop_party(const managed_scripted_emission::Pulse& event,
        const Targets& targets,Verify&& source_current){
        namespace se=managed_scripted_emission;static_assert(se::cop_party_limit==bootstrap::max_managed_guests);
        const bool final=event.kind==se::Kind::cop_final;
        if(!se::valid(event)||event.guest!=se::CopMember{}||(!final&&event.kind!=se::Kind::cop_repeat)||
           event.world.epoch!=scope_.session||event.world.level!=scope_.level||event.world.generation!=scope_.world||
           !source_current()||targets.empty()||targets.size()>se::cop_party_limit||party_rollback::actions_blocked()||se::cop_party_busy())return se::Result::unavailable;
        const auto party=endpoint_.native_guest_party_members();if(!party||party->size()!=targets.size())return se::Result::unavailable;
        se::CopPlan plan{};
        for(std::size_t i=0;i<targets.size();++i){const auto& t=targets[i];
            plan[i]={t.pose.member,t.sheltered,t.pose.birth,t.step,t.pose.native_client,t.pose.id};
        }
        if(!se::cop_plan_valid(event,plan,targets.size()))return se::Result::unavailable;
        auto& book=final?se::cop_final_party():se::cop_repeat_party();
        if(const auto replay=book.replay(event,plan,targets.size()))return *replay;
        auto party_current=[&]{
            if(!source_current()||!gate_ready()||staging_||!prepared_clients_exact())return false;
            const auto actual=endpoint_.native_guest_party_members();
            if(!actual||actual->size()!=party->size())return false;
            for(std::size_t i=0;i<party->size();++i){
                const auto& a=(*party)[i];const auto& b=(*actual)[i];
                if(!a.lease.same_lifetime(b.lease)||!observer_action::same(a.binding,b.binding)||
                   a.acknowledged.sequence!=b.acknowledged.sequence||!(a.acknowledged.solved==b.acknowledged.solved)||
                   !native_guest_role::same_owner(a.acknowledged.scope,b.acknowledged.scope)||
                   a.acknowledged.scope.actor_sequence!=b.acknowledged.scope.actor_sequence||
                   a.acknowledged.scope.game_sequence!=b.acknowledged.scope.game_sequence)return false;
            }
            return std::size_t(std::count_if(rows_.begin(),rows_.end(),[](const auto& row){return bool(row);}))==party->size();
        };
        std::array<bool,se::cop_party_limit> seen{};bool malformed=false;
        const bool complete=visit_managed_sensory_party([&](const CActor&,const CSE_ALifeCreatureActor&,const Lease& lease,
            const Observation& pose,const guest_motion::SolvedBody& solved,bool){
            for(std::size_t i=0;i<targets.size();++i){const auto& t=targets[i];
                if(!t.lease.same_lifetime(lease))continue;
                if(seen[i]||!native_guest_actor::same_identity(t.pose,pose)||!(t.pose.body==pose.body)||
                   t.pose.pitch!=pose.pitch||t.step!=solved.step){malformed=true;return;}
                seen[i]=true;return;
            }
            malformed=true;
        },final?&event:nullptr);
        if(!complete||malformed||!party_current())return se::Result::unavailable;
        for(std::size_t i=0;i<targets.size();++i)if(!seen[i])return se::Result::unavailable;
        if(!book.begin(event,plan,targets.size()))return se::Result::unavailable;
        auto fail=[&]{const auto result=book.fault(event);
            party_rollback::managed_emission_fault(event.world.epoch,event.world.level,event.world.generation);return result;};
        try{
            for(std::size_t i=0;i<targets.size();++i){
                const auto& target=targets[i];
                auto* receipt=book.receipt(event,i);if(!receipt||!party_current())return fail();
                const auto pulse=se::cop_personal_pulse(event,plan[i]);
                const auto result=apply_scripted_emission(pulse,target.lease,target.pose,target.step,target.sheltered,party_current,receipt);
                if(result==se::Result::recovery)return fail();
                if(result==se::Result::unavailable){
                    if(final)return fail();
                    const auto omission=book.omit_repeat(event);
                    return omission==se::Result::recovery?fail():omission;
                }
                if(party_rollback::recovery_required()){
                    const auto hp=receipt->readback(pulse);
                    return hp&&hp->after<=0.f?book.terminal(event,i):fail();
                }
            }
            if(!party_current())return fail();
            const auto settled=book.finish(event);return settled==se::Result::recovery?fail():settled;
        }catch(...){return fail();}
    }
#endif
    // Actual stock PM origin readiness ONLY. The existing managed attention
    // visitor rechecks exact freshly acknowledged native body/role before
    // and after; no generic action, target, cartridge debit or stock event.
    bool probe_managed_stock_projectile(bool* target_ready=nullptr){
        if(target_ready)*target_ready=false;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        bool verified=false,target=false;
        const bool current=visit_managed_attention([&](const CActor& actor,const CSE_ALifeCreatureActor& entity,
            const Lease& lease,const Observation& pose,const guest_motion::SolvedBody& solved){
            for(auto& row:rows_)if(row&&row->lease.same_lifetime(lease)&&row->participant&&row->participant->actor_==&actor&&row->actor.get()==&entity){
                auto& r=*row;if(!r.managed||!r.managed->ruck||!r.managed->story||!r.managed->solved||
                   r.managed->solved->step!=solved.step||r.managed->applied_step!=solved.step||!complete_supply_scene(r))return;
                const auto role=r.managed->role_life.mark();const auto accuracy=r.participant->private_weapon_accuracy(solved.step);
                if(!accuracy||!role.alive())return;
                const auto exact=[&](const CSE_ALifeItem& e){return exact_supply(r,e);};
                const auto owned=[&](const CSE_ALifeItem& e,const Gate::ChildTicket& ticket,const lifetime::Mark& birth){return owned_supply(r,e,ticket,birth);};
                verified=r.managed->ruck->visit_held_pm(exact,owned,[&](const managed_supply::LocalPM& weapon,const CSE_ALifeItem& e,const lifetime::Mark& child){
                    const managed_projectile::GuestBirth source{scope_.session,solved.step,pose.birth,pose.native_client,pose.id,e.ID,
                        reinterpret_cast<std::uintptr_t>(g_pGameLevel),reinterpret_cast<std::uintptr_t>(static_cast<const CGameObject*>(&actor)),
                        reinterpret_cast<std::uintptr_t>(static_cast<const CGameObject*>(&weapon.stock_weapon())),
                        reinterpret_cast<std::uintptr_t>(static_cast<const CSE_Abstract*>(&entity)),reinterpret_cast<std::uintptr_t>(static_cast<const CSE_Abstract*>(&e)),role,child,weapon.native_identity()};
                    if(!source.valid())return false;
                    const auto draft=weapon.inspect_stock_projectile(actor,e,source,*accuracy);
                    const bool exact_draft=draft&&source.same(draft->source)&&!draft->bullet.flags.allow_sendhit&&draft->bullet.parent_id==pose.id&&draft->bullet.weapon_id==e.ID;
                    if(exact_draft&&target_ready){const auto candidate=managed_projectile_native::probe_guest_target(source,draft->bullet);target=candidate&&candidate->source.same(source);}
                    return exact_draft;
                });
                return; // the current managed native role is exclusive
            }
        });
        if(target_ready)*target_ready=current&&verified&&target;
        return current&&verified;
#else
        return false;
#endif
    }
    // Historical paid projectile origin, not current input authority.
    // Called outside Registry drive by the stock flight owner frame. A
    // newer solver/ACK or an empty/holstered original PM is legitimate;
    // a replaced child, member, lease, scene or actor is not.
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    bool managed_flight_owner_current(const managed_projectile::GuestBirth& birth,const personal::Binding& member,const Lease& lease){
        bool motion=managed_motion_;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
        if(remote_pending_mode_)motion=true; // independent authenticated receipt and actual ruck below
#endif
        if(thread_!=std::this_thread::get_id()||frame_active_||!birth.valid()||!gate_ready()||!motion||
           !g_pGameLevel||&Level()!=scope_.scene||birth.scene!=reinterpret_cast<std::uintptr_t>(g_pGameLevel)||
           birth.epoch!=scope_.session||lease.session()!=scope_.session||lease.world()!=scope_.world||
           !lease.alive()||Device.Paused()||party_rollback::actions_blocked())return false;
        for(const auto& row:rows_)if(row&&row->lease.same_lifetime(lease)&&observer_action::same(row->member,member)){
            if(!row->managed||!row->managed->story||!row->managed->ruck||!row->participant||
               !row->managed->role_life.mark().same(birth.role)||row->birth!=birth.actor_birth||
               row->id!=birth.actor_id||row->client_id.value()!=birth.native_client)return false;
            const auto h=handle(*row);const auto story=*row->managed->story;const auto expected=row->managed->exact;
            const auto proof=guest_story::native::verified_managed_controller_scope(story,controller_witness(h,lease,member));
            auto* r=find(h);
            if(!proof||!guest_story::same_owner_scope(*proof,expected)||!r||!r->actor||!r->participant||
               !r->participant->actor_||!r->participant->actor_->g_Alive()||!r->actor->g_Alive()||!r->managed||
               !r->managed->role_life.mark().same(birth.role)||!r->managed->ruck||!r->managed->solved||
               r->managed->applied_step<birth.step||r->managed->solved->step<birth.step||
               !guest_story::same_owner_scope(r->managed->exact,expected)||!complete_supply_scene(*r))return false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
            if(remote_pending_mode_&&(!remote_inventory_world(*r,false)||!remote_inventory_receipt(*r)))return false;
#endif
            const auto actual=[&](const CSE_ALifeItem& e){return exact_supply(*r,e);};
            const auto owned=[&](const CSE_ALifeItem& e,const Gate::ChildTicket& ticket,const lifetime::Mark& mark){return owned_supply(*r,e,ticket,mark);};
            return r->managed->ruck->flight_pm_current(birth,actual,owned)&&birth.valid()&&lease.alive();
        }
        return false;
    }
#endif
    bool managed_projectile_ready(const CActor& target,const Observation& pose,u64 step){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        return projectile_owner(target,pose,step)!=nullptr;
#else
        (void)target;(void)pose;(void)step;return false;
#endif
    }
    bool record_managed_projectile(const CActor& target,const Observation& pose,u64 step,u64 serial,
            const IGameObject& source,const IGameObject& weapon,u16 bone,u16 material,float power,float ap,const Fvector& dir){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        return queue_managed_projectile(target,pose,step,serial,source,weapon,bone,material,power,ap,dir);
#else
        (void)target;(void)pose;(void)step;(void)serial;(void)source;(void)weapon;(void)bone;(void)material;(void)power;(void)ap;(void)dir;return false;
#endif
    }
    bool managed_melee_role(const CActor& target,const Observation& pose,u64 step,u64& role){
        role=0;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        const auto* r=melee_owner(target,pose,step);if(!r||!r->managed->exact.managed)return false;
        role=r->managed->exact.managed->role;return role!=0;
#else
        (void)target;(void)pose;(void)step;return false;
#endif
    }
    bool record_managed_melee(const CActor& target,const Observation& pose,u64 step,u64 serial,
            const IGameObject& source,const managed_ai_attention_native::MeleeIntent& intent,u16 bone,u16 material,float power,float impulse,const Fvector& dir){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        return queue_managed_melee(target,pose,step,serial,source,intent,bone,material,power,impulse,dir);
#else
        (void)target;(void)pose;(void)step;(void)serial;(void)source;(void)intent;(void)bone;(void)material;(void)power;(void)impulse;(void)dir;return false;
#endif
    }
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
    template<class Visitor>bool visit_remote_zone_party(Visitor&& inspect){return visit_remote_zone(nullptr,std::forward<Visitor>(inspect));}
    template<class Visitor>bool with_remote_zone_member(const Lease& lease,Visitor&& inspect){return visit_remote_zone(&lease,std::forward<Visitor>(inspect));}
#endif
    bool managed_zone_ready(const CActor& target,const Observation& pose,u64 step,ALife::EHitType type,bool field=false){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        return zone_owner(target,pose,step,type,field)!=nullptr;
#else
        (void)target;(void)pose;(void)step;(void)type;(void)field;return false;
#endif
    }
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    bool managed_gigant_stomp_role(const CActor& target,const Observation& pose,u64 step,u64& role){
        role=0;
        if(target.GetOutfit())return false;
        const auto* r=zone_owner(target,pose,step,ALife::eHitTypeStrike);
        if(!r||!r->managed||!r->managed->exact.managed||!r->managed->solved||r->managed->solved->step!=step||
           !r->participant||!r->participant->melee_motion_ready(step))return false;
        auto* rig=target.Visual()?target.Visual()->dcast_PKinematics():nullptr;
        if(!rig||!rig->LL_BoneCount()||rig->LL_GetBoneRoot()!=0)return false;
        role=r->managed->exact.managed->role;return role!=0;
    }
    bool record_managed_gigant_stomp(const CActor& target,const Observation& pose,u64 step,u64 serial,
            const managed_gigant_stomp::Source& source){
        return queue_managed_gigant_stomp(target,pose,step,serial,source);
    }
#endif
    bool record_managed_zone(const CActor& target,const Observation& pose,u64 step,u64 serial,
            const managed_zone_native::StockSource& zone,ALife::EHitType type,u16 bone,float power,const Fvector& dir,bool secondary,u8 count){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        return queue_managed_zone(target,pose,step,serial,zone,type,bone,power,dir,secondary,count);
#else
        (void)target;(void)pose;(void)step;(void)serial;(void)zone;(void)type;(void)bone;(void)power;(void)dir;(void)secondary;(void)count;return false;
#endif
    }
#if defined(OXRMP_CHECKPOINT_NATIVE_HANDOFF_PRESENT)
    // The dedicated checkpoint-only Endpoint has no managed row or control
    // lease today. Therefore this owner hook leaves that request pending.
    // Once a genuinely authenticated transport owns the existing native
    // controller, only its exact registered role mark can approve the
    // native handoff. Never mint an owner or use receipt/credential alone.
    bool approve_remote_checkpoint_member(const checkpoint_transfer::NativeRequest& request,
            const checkpoint_transfer::Digest& installed_content,bool explicit_consent)noexcept{
        try{
            if(!explicit_consent||!request.live()||thread_!=std::this_thread::get_id()||frame_active_||!gate_ready())return false;
            for(const auto& row:rows_)if(row&&row->managed&&row->managed->story&&row->participant&&
                observer_action::same(row->member,request.member())){
                const auto lease=row->lease;const auto member=row->member;const auto h=handle(*row);
                if(!request.link_lifetime().same(lease.control_lifetime())||!lease.alive()||
                   !endpoint_.native_guest_role_current(lease))return false;
                const auto story=*row->managed->story;const auto expected=row->managed->exact;
                const auto witness=controller_witness(h,lease,member);
                const auto actual=guest_story::native::verified_managed_controller_scope(story,witness);
                if(!actual||!guest_story::same_owner_scope(*actual,expected)||!verify(h,lease,member))return false;
                auto* r=find(h);
                if(!r||!r->managed||!r->managed->ruck||!r->participant||!complete_supply_scene(*r))return false;
                r=find(h);
                if(!r||!r->managed||!r->managed->ruck||!guest_story::same_owner_scope(r->managed->exact,expected))return false;
                const auto role=r->managed->role_life.mark();
                if(!role.alive()||role.same(request.link_lifetime())||
                   !remote_member_continuity::actual_host_checkpoint(request,lease,*actual,installed_content,explicit_consent))return false;
                const auto rechecked=guest_story::native::verified_managed_controller_scope(story,witness);
                if(!rechecked||!guest_story::same_owner_scope(*rechecked,expected)||!verify(h,lease,member))return false;
                r=find(h);
                if(!r||!r->managed||!r->managed->role_life.mark().same(role)||!r->managed->ruck||!complete_supply_scene(*r))return false;
                r=find(h);
                if(!r||!r->managed||!r->managed->role_life.mark().same(role)||
                   !guest_story::same_owner_scope(r->managed->exact,expected)||!request.live()||
                   !request.link_lifetime().same(lease.control_lifetime())||!gate_ready()||!endpoint_.native_guest_role_current(lease))return false;
                return endpoint_.approve_checkpoint_native_guest(request,role,true);
            }
            return false;
        }catch(...){return false;}
    }
#endif
    bool record_managed_zone_pull(const CActor& target,const Observation& pose,u64 step,u64 serial,
            const managed_zone_native::StockSource& zone,const Fvector& force){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        return queue_managed_zone(target,pose,step,serial,zone,ALife::eHitTypeStrike,0,0.f,force,false,1,true);
#else
        (void)target;(void)pose;(void)step;(void)serial;(void)zone;(void)force;return false;
#endif
    }
    // Only the typed quest reader may use this narrow contact path. The
    // canonical mutation still requires exact original metadata/contact and a
    // once-only host transaction. This does not populate general action proof.
    template<class Visitor>bool visit_managed_quest(const Lease& lease,Visitor&& visit){
        if(thread_!=std::this_thread::get_id()||frame_active_||!gate_ready()||!endpoint_.native_guest_role_current(lease))return false;
        for(auto& row:rows_)if(row&&row->managed&&row->managed->story&&row->lease.same_lifetime(lease)){
            const auto h=handle(*row);const auto member=row->member;const auto story=*row->managed->story;
            const auto witness=controller_witness(h,lease,member);
            const auto live=guest_story::native::verified_managed_motion_scope(story,witness);
            if(!live||live->role!=guest_story::Role::managed_host_participant||!verify(h,lease,member)||!gate_ready()||
               !endpoint_.native_guest_role_current(lease))return false;
            visit(endpoint_,lease,story,witness);return true;
        }
        return false;
    }

#endif
    bool detach_lifecycle(){
        if(thread_!=std::this_thread::get_id()||!owns_domain_)return false;
        if(!close_managed(false))return false;
        if(gate_){
            if(gate_->attached(lifecycle_life_.mark())&&!gate_->close(lifecycle_life_.mark()))return false;
            gate_=nullptr;lifecycle_life_.retire();
        }
        return true;
    }
    std::optional<Handle> create(const Lease& l,const personal::Binding& b,xrClientData& client,lifetime::Mark client_life){
        if(lifecycle_used_||!paired(l,b)||!client_life.alive()||!candidate(client)||client.owner||birth_serial_==UINT64_MAX||!excluded_||!pose_)return {};
        std::optional<Row>* dest=nullptr;std::optional<Lease>* claim=nullptr;
        for(auto& row:rows_){
            if(!row){if(!dest)dest=&row;continue;}
            if(row->client==&client||row->client_lifetime.same(client_life)||row->lease.same_lifetime(l)||observer_action::same(row->member,b))return {};
        }
        for(auto& old:claimed_){
            if(old&&!old->alive())old.reset();
            if(old&&old->same_lifetime(l))return {};
            if(!old&&!claim)claim=&old;
        }
        if(!dest||!claim||!actor_settings())return {};
        const auto p=pose_(l);if(!valid_seed(p))return {};
        // All potentially allocating copies complete before native ownership.
        std::optional<Lease> prepared_claim(l);
        Row stage(l,b,client,client_life,std::make_unique<Actor>(*p));
        if(!stage.actor->clean()||stage.actor->owner||stage.actor->ID!=UINT16_MAX||stage.actor->m_tClassID!=story_.m_tClassID||
           !stage.actor->observed()||!paired(l,b)||!exact_client(stage)||client.owner)return {};
        const auto id=server_.PerformIDgen(u16(-1));
        if(id==UINT16_MAX||server_.ID_to_entity(id)){fault_=true;return {};} // cannot release an ID belonging to another object
        stage.id=id;stage.actor->ID=id;
        try{
            if(!server_.entities.emplace(id,stage.actor.get()).second){fault_=true;return {};}
        }catch(...){server_.FreeID(id,Device.TimerAsync());throw;}
        stage.actor->owner=&client;client.owner=stage.actor.get();
        bool verified=false;
        try{verified=paired(l,b)&&enrolled(stage);}catch(...){}
        if(!verified){
            if(!erase(stage,true))std::terminate(); // unpublished native registration is rolled back, not left in the stock map
            return {};
        }
        stage.birth=++birth_serial_;
        auto handle=Handle(life_.mark(),stage.mark.mark(),id,stage.birth);
        static_assert(std::is_nothrow_move_constructible_v<Row>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(prepared_claim)>);
        dest->emplace(std::move(stage));*claim=std::move(prepared_claim);return handle;
    }
    std::optional<Observation> resolve(const Handle& h,const Lease& l,const personal::Binding& b){
        if(thread_!=std::this_thread::get_id())return {};
        try{if(!verify(h,l,b))return {};
        auto* r=find(h);if(!r)return {};
        auto actual=r->actor->observed();if(!actual)return {};
        Observation value{r->id,r->client->ID.value(),actual->body,actual->pitch,r->birth,r->lease.offer().token,r->member.player(),scope_.world};
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
        if(host_participant_requested()&&(!r->participant||!r->participant->linked()||!r->participant->matches(value)))return {};
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(r->managed&&(!r->managed->solved||!(r->managed->solved->body==value.body)||r->managed->solved->pitch!=value.pitch))return {};
#endif
#endif
        return value;
        }catch(...){return {};}
    }
    std::optional<native_guest_actor::Evidence> evidence(const Handle& h,const Lease& l,const personal::Binding& b){
        if(thread_!=std::this_thread::get_id())return {};
        try{
            const auto v=resolve(h,l,b);auto* row=find(h);
            if(!v||!row)return {};
            // Guarded read is invoked only by synchronous owner-thread publish,
            // never by a delayed ENet tick. Weak marks retire before teardown.
            std::function<std::optional<native_guest_actor::GameClock>()> clock;
            if(row->owned_client&&game_&&gate_ready())clock=[this,h,l,b]()->std::optional<native_guest_actor::GameClock>{
                if(!gate_ready()||!verify(h,l,b))return {};
                const auto sample=game_(l);
                if(!sample||!native_guest_actor::valid(*sample)||!gate_ready()||!verify(h,l,b))return {};
                return sample;
            };
            return native_guest_actor::Evidence(native_guest_actor::Source(life_.mark(),row->mark.mark(),row->client_lifetime),
                l,b,*v,[this,h,l,b](){return resolve(h,l,b);},std::move(clock));
        }catch(...){return {};}
    }
    bool retire(const Handle& h){
        if(thread_!=std::this_thread::get_id())return false;
        auto* r=find(h);if(!r)return false;
        if(r->owned_client)return erase_prepared(h);
        if(!erase(*r))return false;
        for(auto& row:rows_)if(row&&&*row==r){row.reset();return true;}return false;
    }
    // Explicit owner-thread frame seam. No native game entry point calls it
    // until the separate lifecycle exclusion/teardown gate is proven. The
    // return says only that a dormant native row is current, never Ready.
    struct FrameMember {Lease lease;bool refresh=true;};
    bool frame_party(const std::vector<FrameMember>& desired){
        if(thread_!=std::this_thread::get_id()||!owns_domain_||!gate_ready()||staging_||frame_active_||desired.size()>bootstrap::max_managed_guests)return false;
        struct FrameExit{bool& active;~FrameExit(){active=false;}} exit{frame_active_};frame_active_=true;
        struct CurrentMember {FrameMember frame;personal::Binding binding;};
        std::vector<CurrentMember> live;
        try{
            for(const auto& member:desired){
                auto binding=open()&&gate_ready()?endpoint_.native_guest_actor_binding(member.lease):std::nullopt;
                if(!binding)continue;
                for(const auto& old:live)if(old.frame.lease.peer()==member.lease.peer()||old.binding.player()==binding->player())return false;
                live.push_back({member,*binding});
            }
        }catch(...){return false;}
        if(!gate_ready())return false;
        bool retired_active=false;
        // Exact old rows leave before any successor claims the same local
        // member; other native owners are never erased by a single dropout.
        for(auto& row:rows_)if(row&&row->owned_client){
            bool keep=false;for(const auto& item:live)if(row->lease.same_lifetime(item.frame.lease)&&observer_action::same(row->member,item.binding)){keep=true;break;}
            if(keep)continue;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
            retired_active=retired_active||bool(row->managed);
#endif
            const auto h=handle(*row);
            if(!erase_prepared(h)){fault_=true;return false;}
            if(!gate_ready())return false;
        }
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        // Sample actual existing managed bodies before considering pending
        // admissions. A candidate listed first by the transport must not
        // keep seeing last-frame solved steps while its actual physics peers
        // have already advanced. A newly staged body remains in the second
        // partition only and is never driven twice in this same owner frame.
        try{std::stable_partition(live.begin(),live.end(),[&](const CurrentMember& item){return has_managed_role(item.frame.lease);});}
        catch(...){return false;}
#endif
        bool kept=false;
        for(const auto& item:live){
            const auto& lease=item.frame.lease;const auto& binding=item.binding;
            std::optional<Handle> h;
            for(const auto& row:rows_)if(row&&row->owned_client&&row->lease.same_lifetime(lease)){h=handle(*row);break;}
            if(!h){
                if(!item.frame.refresh)continue; // a stale sample cannot create a native row
                h=stage_prepared(lease,binding);if(!h){if(fault_||!gate_ready())return false;continue;}
            }
            bool refresh=item.frame.refresh;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
            refresh=refresh||has_managed_role(lease);
#endif
            if(refresh?refresh_prepared(*h,lease,binding,!retired_active):verify(*h,lease,binding)){kept=true;continue;}
            if(!gate_ready())return false; // actual stock boundary consumed its native rows
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
            if(const auto* row=find(*h))retired_active=retired_active||bool(row->managed);
#endif
            if(find(*h)&&!erase_prepared(*h)){fault_=true;return false;}
        }
        return kept&&!fault_&&gate_ready();
    }
    bool frame(const std::optional<Lease>& lease){
        return lease?frame_party({FrameMember{*lease,true}}):frame_party({});
    }
    // Call before native server/client teardown and before destroying their
    // marks. May run after current world proof disappears; the stock owner
    // anchor must still be intact. Never remove an unrelated native row.
    bool close_prepared(){return close_managed(false);}
    unsigned reap(){
        if(thread_!=std::this_thread::get_id())return 0;
        // Managed rows have an explicit owner-frame and lifecycle gate; do
        // not bypass either with the old borrowed fixture sweep.
        unsigned n=0;for(auto& row:rows_)if(row&&!row->owned_client&&!paired(row->lease,row->member)&&erase(*row)){row.reset();++n;}return n;
    }
};
}
