// Optional matched owner-frame source seam. Actual registered guest required;
// no pending observer, script dispatch, invented task or personal payment.
#include "typed_stock_native.hpp"
#include "managed_sleep_story_native.hpp"
#include "stock_dialogue_final_receipt.hpp"
#include "stock_dialogue_party.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
#include "managed_supply_hooks.hpp"
#include "ground_loot_hooks.hpp"
#include "personal_currency_native.hpp"
#endif
#include "managed_relation_native.hpp"
#include "ai/stalker/ai_stalker.h"
#include "UIGameSP.h"
#include "ui/UITalkWnd.h"
#include "prepared_guest_view_contract.hpp"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
extern float cammera_into_collision_shift;
#include "oxrmp/endpoint.hpp"
#include "typed_stock_metadata.hpp"
#include "stock_task_marker.hpp"
#include "stock_task_spot_recipe.hpp"
#include "stock_task_marker_lookup.hpp"
#include "stock_task_marker_enum_native.hpp"
#include "map_manager.h"
#include "map_location.h"
#include "map_spot.h"
#include "alife_story_registry.h"
#include "alife_registry_wrappers.h"
#include "stock_script_shape_lua.hpp"
#include "stock_level_condition_native.hpp"
#include "stock_surge_condition_native.hpp"
#include "stock_alife_condition_native.hpp"
#include "stock_story_life_native.hpp"
#include "stock_raid_native.hpp"
#include "stock_registered_contact_native.hpp"
#include "stock_simulation_contact_native.hpp"
#include "host_agent_source.hpp"
#include "stock_faction_dialogue_native.hpp"
#include "stock_party_recruitment_native.hpp"
#include "stock_zulus_counter_native.hpp"
#include "stock_sokolov_note_native.hpp"
#include "stock_campaign_custody_native.hpp"
#include "stock_shared_turnin_native.hpp"
#include "stock_actor_wallet_condition_native.hpp"
#include "stock_dialogue_money_native.hpp"
#include "stock_dynamic_reward_native.hpp"
#include "stock_dynamic_hello_native.hpp"
#include "stock_farewell_native.hpp"
#include "stock_universal_dialogue_native.hpp"
#include "stock_quest_inquiry_native.hpp"
#include "stock_actor_info_callback_native.hpp"
#include "xrServer_Objects_ALife_Items.h"
#include "pending_observer_reach.hpp"
#include "NET_Queue.h"
#include "xrScriptEngine/script_callback_ex.h"
#include <atomic>
#include <cstdlib>
#include <memory>
// The pinned ALife script exporter fills this native vector from the
// original pGameIni story_ids section before exporting the Luabind enum.
// Read the actual native catalogue; no executing the possibly rebound Lua
// story_ids object to identify an already materialized task's map target.
extern xr_vector<std::pair<shared_str,int>> story_ids;
bool CGameObject::OXRMP_NoBoundCallback(GameObject::ECallbackType type)const noexcept{
    // Stock callback(type) uses operator[] and would create a slot merely to
    // inspect it. Refuse missing registry, otherwise read an existing record.
    if(!m_callbacks)return false;
    const auto it=m_callbacks->find(type);return it==m_callbacks->end()||!it->second;
}
bool CGameObject::OXRMP_StockInfoCallback()const noexcept{
    // Do not call callback(type): it could allocate a slot. Only the exact
    // original bound CoP actor-binder no-effect logger may run naturally
    // through the stock OnReceiveInfo method below.
    if(!m_callbacks)return false;
    const auto it=m_callbacks->find(GameObject::eInventoryInfo);if(it==m_callbacks->end()||!it->second)return true;
    return oxrmp::stock_actor_info_callback::review(it->second.OXRMP_CallbackFunctor(),it->second.OXRMP_CallbackReceiver(),
        const_cast<CGameObject*>(this)->GetScriptBinderObject(),OXRMP_ExistingLuaGameObject());
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
namespace oxrmp::stock_route_autosave {
bool try_paid_member(const checkpoint_transfer::NativeReceipt&,const guest_story::Book::Ticket&,const guest_story::Book::Witness&,
                     const guest_story::Scope&,const personal_currency::native::WalletRead&)noexcept;
}
#endif
namespace oxrmp::typed_stock_quest::native {
namespace {
using guest_story::Scope;
namespace gs=guest_story::native;
namespace geom=resident::reach_geometry;
std::atomic_bool corrupt{false};
Gate& gate(){static Gate g;return g;}
// Synchronous exact native owner-frame readback. This is intentionally not
// installed in pending_inventory's legacy local fixture provider. It must
// not escape this checked remote dialogue call. Wallet-only settlement
// additionally requires a distinct exact quiescent owner/Handoff read.
thread_local const RemoteBagReader* remote_bag_read=nullptr;
thread_local const RemoteWalletReader* remote_wallet_read=nullptr;
thread_local const RemoteHandoffProvider* remote_handoff=nullptr;
thread_local const checkpoint_transfer::NativeReceipt* remote_dialogue_receipt=nullptr;
struct RemoteBagWindow{
    const RemoteBagReader* previous;
    const RemoteWalletReader* previous_wallet;
    const RemoteHandoffProvider* previous_handoff;
    const checkpoint_transfer::NativeReceipt* previous_receipt;
    RemoteBagWindow(const RemoteBagReader& read,const RemoteWalletReader& wallet,const RemoteHandoffProvider& handoff,
        const checkpoint_transfer::NativeReceipt& receipt):previous(remote_bag_read),previous_wallet(remote_wallet_read),
        previous_handoff(remote_handoff),previous_receipt(remote_dialogue_receipt){
        remote_bag_read=&read;remote_wallet_read=wallet?&wallet:nullptr;
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT)
        remote_handoff=handoff?&handoff:nullptr;remote_dialogue_receipt=&receipt;
#else
        (void)handoff;(void)receipt;remote_handoff=nullptr;remote_dialogue_receipt=nullptr;
#endif
    }
    ~RemoteBagWindow(){remote_bag_read=previous;remote_wallet_read=previous_wallet;remote_handoff=previous_handoff;remote_dialogue_receipt=previous_receipt;}
};

struct Contact{CGameObject* object{};CInventoryOwner* owner{};std::uint64_t agent{};script_dialogue::Person script=script_dialogue::Person::none;std::uint64_t registry_identity{};bool simulation{};};
struct Inspection{Snapshot proof;CActor* story{};CGameTask* root{};std::optional<std::string> member_community{};
    // Only the synchronous generic registry pure-info lane can set this.
    // The chosen frame remains alive through execute; no pointer is stored
    // in the handoff/late-settlement path (generic has no personal debit).
    const stock_dialogue::Frame* registry_frame{};
    std::function<bool()> shared_handoff_current{};
};
struct RestoreXmlRoot{CUIXml& xml;XML_NODE saved;~RestoreXmlRoot(){xml.SetLocalRoot(saved);}};
std::optional<stock_quest::View> canonical(){
    const auto c=stock_quest::canonical_context();if(!c)return {};
    const auto& registry=ai().alife().registry(static_cast<CGameTaskRegistry*>(nullptr));
    auto& manager=Level().GameTaskManager();const auto* rows=stock_quest::owner_rows(registry);
    // Two absent pointers are an actual empty canonical registry, only
    // usable for observation or a pure narrative flag. A stock task grant
    // still requires an already initialized exact task vector below.
    if(manager.OXRMP_TaskRows()!=rows)return {};
    return stock_quest::capture_registry(*c,registry,[&](const vGameTasks& actual)->std::optional<JournalBook>{return journal_runtime::read_book(manager,actual,dialogue_hud::russian());});
}
CActor* current_actor(const gs::HostActorView& host,const stock_quest::Context& c){
    const auto& s=host.scope;
    if(!guest_story::host_role(s)||s.session!=c.epoch||s.generation!=c.generation||!(s.world==c.world)||
       s.profile.manifest!=oxrmp::native::campaign_manifest()||campaign_level_id(s.profile.adapter)!=c.level||
       !host.actor||host.actor!=s.actor||static_cast<CGameObject*>(host.actor)!=s.object||host.actor==g_actor||host.level!=&Level()||
       host.inventory_owner!=s.info_owner||host.client!=s.native_owner||!host.entity||host.entity->ID!=s.native_actor)return nullptr;
    if(s.role==guest_story::Role::managed_host_participant){
        // verified_host_actor resolves the actual protected row and current
        // dynamic host body + acknowledged separate role. Do NOT manufacture
        // normal Session/Ready or look this protected actor up as stock.
        return s.managed?host.actor:nullptr;
    }
    const auto peers=oxrmp::native::sync_members();if(std::find(peers.begin(),peers.end(),s.peer)==peers.end())return nullptr;
    return Level().Objects.net_Find(s.native_actor)==host.actor?host.actor:nullptr;
}
std::optional<ManagedVisit> visit_identity(const Scope& s){
    if(!s.managed)return {};
    return ManagedVisit{s.managed->birth,s.managed->grant,s.managed->role,s.managed->row};
}
// Only the established exact managed owner/stock profile relation can
// supply the new first-speaker faction read. Old roles and unknown profiles
// do not silently become the host faction or a default stalker.
std::optional<std::string> managed_member_community(const gs::HostActorView& host){
    const auto& s=host.scope;
    if(s.role!=guest_story::Role::managed_host_participant||!s.managed||!guest_story::live(s)||!g_pGameLevel||host.level!=&Level()||
       !host.actor||host.actor==g_actor||host.actor!=s.actor||host.actor->ID()!=s.native_actor||
       !host.inventory_owner||host.inventory_owner!=s.info_owner||!host.entity||host.entity->ID!=s.native_actor||
       host.entity->owner!=s.native_owner||!Level().Server||Level().Server->ID_to_entity(s.native_actor)!=host.entity)return {};
    const auto seed=managed_relation::source(*host.entity);
    if(!seed||!managed_relation::matches(*host.inventory_owner,*seed))return {};
    const auto& community=host.inventory_owner->CharacterInfo().Community();
    const auto count=CHARACTER_COMMUNITY::OXRMP_IndexCount();
    if(!count||community.index()<0||std::size_t(community.index())>=count||community.index()!=seed->community)return {};
    const auto id=community.id();
    if(!id.c_str()||!stock_script_shape::valid_community_id(id.c_str()))return {};
    return std::string(id.c_str());
}
bool community_matches(const std::optional<std::string>& expected,const std::optional<gs::HostActorView>& current){
    return !expected||(current&&managed_member_community(*current)==expected);
}
bool script_read_window(const Scope& s){
    return s.managed&&s.role==guest_story::Role::managed_host_participant&&remote_bag_read&&remote_dialogue_receipt&&
        remote_dialogue_receipt->live()&&remote_dialogue_receipt->side()==checkpoint_transfer::NativeSide::host&&
        observer_action::same(remote_dialogue_receipt->member(),s.member);
}
std::optional<script_dialogue::Person> registered_story_person(CGameObject& npc,CInventoryOwner& owner){
    if(typeid(npc)!=typeid(CAI_Stalker)||!g_pGameLevel||!Level().name().c_str()||
       !pSettings||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return {};
    const auto profile=owner.CharacterInfo().OXRMP_SpecificCharacterId();const auto faction=owner.CharacterInfo().Community().id();
    const auto section=npc.cNameSect();
    if(!profile.c_str()||!faction.c_str()||!section.c_str())return {};
    for(const auto& row:script_dialogue::rules){
        const auto key=row.key;
        if(std::strcmp(profile.c_str(),key)||std::strcmp(section.c_str(),key)||std::strcmp(faction.c_str(),row.faction)||
           std::strcmp(Level().name().c_str(),row.level)||
           !pSettings->line_exist(key,"story_id")||!pSettings->line_exist(key,"character_profile"))continue;
        const auto* id=pSettings->r_string(key,"story_id"),*character=pSettings->r_string(key,"character_profile");
        namespace registry=stock_story_life_condition::contact_trace;
        if(!id||!character||std::strcmp(id,key)||std::strcmp(character,key)||
           registry::observe_registered_pair(GEnv.ScriptEngine->lua(),key,npc.ID(),true)!=registry::Pair::matched)return {};
        return row.person;
    }
    return {};
}
std::optional<Contact> contact(CActor& a,const stock_quest::Context& c,const Scope& s,bool allow_registry=false){
    if(!oxrmp::native::agent_scan_verified()||!g_pGamePersistent||!Level().Server||!g_ai_space||!ai().get_alife()||a.IsTalking())return {};
    auto& host=*Level().Server;auto& sim=ai().alife();auto* local=host.GetServerClient();auto& objects=Level().Objects;
    const auto count=objects.o_count();const auto& state=campaign_native::state();
    if(!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local||count>8192||
       !state.local_scan_complete||state.epoch!=c.epoch||state.level!=c.level)return {};
    if(s.role==guest_story::Role::managed_host_participant){
        auto* entity=dynamic_cast<const CSE_ALifeCreatureActor*>(host.ID_to_entity(a.ID()));
        if(!entity||entity->ID!=a.ID()||!s.managed||s.actor!=&a||entity->owner!=s.native_owner)return {};
        const auto seed=managed_relation::source(*entity);if(!seed||!managed_relation::matches(a,*seed))return {};
    }
    if(a.Community()==NO_COMMUNITY_INDEX||a.Rank()==NO_RANK||a.Reputation()==NO_REPUTATION)return {};
    geom::Eye eye;eye.foot=a.Position();a.Center(eye.origin);eye.direction=a.Direction();
    if(s.role==guest_story::Role::managed_host_participant){
        // XFORM is the horizontal body. The guest can pitch independently;
        // use the actual accepted native first-eye direction and current box,
        // never the host camera, peer position or standing height for crouch.
        auto* physics=a.character_physics_support();auto* mv=physics?physics->movement():nullptr;
        if(!a.cam_FirstEye()||a.cam_FirstEye()!=a.cam_Active()||!mv||mv->BoxID()>=3||!pSettings||
           !pSettings->line_exist("actor","camera_height_factor"))return {};
        Fvector extent;mv->Box().getsize(extent);const auto* raw=pSettings->r_string("actor","camera_height_factor");
        const auto h=raw?guest_actor::view_contract::height_config(raw,extent.y,cammera_into_collision_shift):std::nullopt;
        if(!h||pSettings->r_float("actor","camera_height_factor")!=h->factor)return {};
        eye.origin=eye.foot;eye.origin.y+=h->height;eye.direction=a.cam_FirstEye()->Direction();
    }
    const float len=eye.direction.magnitude();if(!std::isfinite(len)||len<.01f)return {};eye.direction.mul(1.f/len);
    const auto* mesh=Level().ObjectSpace.GetStaticModel();if(!mesh)return {};
    const auto source=g_actor?campaign_native::HostAgentSource::bind(*g_actor):std::nullopt;
    if(!source)return {};
    std::optional<Contact> hit;
    for(u32 j=0;j<count;++j){
        auto* npc=smart_cast<CGameObject*>(objects.o_get_by_iterator(j));
        if(!npc||npc==&a||npc==g_actor||!npc->getReady()||npc->getDestroy()||!npc->getEnabled()||npc->H_Parent()||
           !npc->cast_stalker()||!npc->cast_entity_alive()||!npc->cast_entity_alive()->g_Alive()||(npc->story_id()==INVALID_STORY_ID&&!allow_registry)||
           npc->ID()==UINT16_MAX||objects.net_Find(npc->ID())!=npc||!geom::in_range(eye,npc->Position())||!resident::dynamic_walk::stock_blocker(*npc))continue;
        auto* owner=smart_cast<CInventoryOwner*>(npc);if(!owner||!owner->IsTalkEnabled()||owner->IsTalking())continue;
        const auto* ns=dynamic_cast<const CSE_ALifeHumanStalker*>(host.ID_to_entity(npc->ID()));
        if(!ns||ns->ID!=npc->ID()||ns->owner!=local||!ns->m_bOnline||!ns->m_bALifeControl||ns->ID_Parent!=UINT16_MAX||ns->ID_Phantom!=UINT16_MAX||
           !ns->g_Alive()||ns->m_story_id!=npc->story_id()||sim.objects().object(ns->ID,true)!=ns||(ns->m_story_id!=INVALID_STORY_ID&&sim.story_objects().object(ns->m_story_id,true)!=ns)||
           !ns->s_name.c_str()||!npc->cNameSect().c_str()||std::strcmp(ns->s_name.c_str(),npc->cNameSect().c_str())||
           !resident::dynamic_walk::bounded_point(ns->o_Position)||ns->o_Position.distance_to_sqr(npc->Position())>1.f)continue;
        const auto slot=state.agents.slots.find(npc->ID());const auto agent=runtime::talk_agent(npc->ID());
        const auto birth=source->birth(*npc,true);
        if(!birth||!state.agents.same_birth(npc->ID(),birth)||slot==state.agents.slots.end()||!agent||slot->second.id!=agent||slot->second.story!=npc->story_id()||
           slot->second.section!=section_id(npc->cNameSect().c_str()))continue;
        if(owner->Community()==NO_COMMUNITY_INDEX||owner->Rank()==NO_RANK||owner->Reputation()==NO_REPUTATION||
           owner->Community()!=ns->m_community_index||owner->Rank()!=ns->CSE_ALifeTraderAbstract::m_rank||owner->Reputation()!=ns->m_reputation)continue;
        const auto relation=npc->cast_entity_alive()->tfGetRelationType(&a);
        if(relation!=ALife::eRelationTypeFriend&&relation!=ALife::eRelationTypeNeutral)continue;
        const auto* graph=ai().get_game_graph();if(!graph||!graph->valid_vertex_id(ns->m_tGraphID))continue;
        const auto& levels=graph->header().levels();const auto l=levels.find(graph->vertex(ns->m_tGraphID)->level_id());
        if(l==levels.end()||l->second.name()!=Level().name())continue;
        Fvector center;npc->Center(center);
        if(!geom::visible(*mesh,Level().ObjectSpace.GetBoundingVolume(),g_pGamePersistent->SpatialSpace,eye,npc->Position(),center,
           [&](ISpatial& row){auto* obj=row.dcast_GameObject();return obj!=npc&&obj!=&a&&resident::dynamic_walk::stock_blocker(row);}))continue;
        if(ns->m_story_id==INVALID_STORY_ID){
            if(!allow_registry||!script_read_window(s)||a.Position().distance_to_sqr(npc->Position())>4.f)continue;
            collide::rq_result ray{};
            if(!Level().ObjectSpace.RayPick(eye.origin,eye.direction,3.f,collide::rqtBoth,ray,&a)||
               ray.O!=npc||!std::isfinite(ray.range)||ray.range<0.f||ray.range>3.f)continue;
            const auto person=registered_story_person(*npc,*owner);
            if(person){
                if(hit)return {};
                hit=Contact{npc,owner,agent,*person};continue;
            }
            const auto exact=stock_registered_contact::review(*npc,*owner,*ns);
            if(exact){
                if(hit)return {};
                hit=Contact{npc,owner,agent,script_dialogue::Person::registered,*exact};continue;
            }
            const auto simulated=stock_simulation_contact::review(*npc,*owner,*ns);
            if(!simulated)continue;
            if(hit)return {};
            hit=Contact{npc,owner,agent,script_dialogue::Person::registered,*simulated,true};continue;
        }
        unsigned matches=0;for(u32 i=0;i<count;++i){const auto* o=smart_cast<CGameObject*>(objects.o_get_by_iterator(i));if(o&&o->getReady()&&!o->getDestroy()&&o->story_id()==npc->story_id())++matches;}
        if(matches!=1||hit)return {};
        hit=Contact{npc,owner,agent};
    }
    return hit;
}
std::optional<Bag> bag(CActor& a,const Scope* s=nullptr){
    auto& inv=a.inventory();auto* owner=smart_cast<CInventoryOwner*>(&a);if(!owner||inv.GetOwner()!=owner||inv.m_all.size()>512)return {};
    Bag b{&inv,a.ID(),owner->get_money(),inv.ModifyFrame(),{}};b.items.reserve(inv.m_all.size());
    const bool managed=s&&s->role==guest_story::Role::managed_host_participant;
    if(managed){
        if(!s->managed||!guest_story::live(*s)||s->actor!=&a||s->inventory!=&inv||s->info_owner!=owner||a.ID()!=s->native_actor)return {};
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(remote_bag_read){
            b.custody=(*remote_bag_read)(*s);if(!b.custody)return {};
            b.read_only_custody=true; // native per-owner Handoff read, never physical delivery
            b.wallet_settlement=remote_wallet_read&&(*remote_wallet_read)(*s)==b.custody; // separate actual quiescent wallet
            b.handoff_settlement=b.wallet_settlement&&remote_handoff&&pending_inventory::managed_state(*b.custody)&&
                remote_handoff->available(*s); // independently actual owner and closed native stock transfer provider
        }else if(pending_inventory::managed_requested()){
            b.custody=pending_inventory::sample_managed(*s);if(!b.custody)return {};
        }
#endif
        if(!b.custody&&!inv.m_all.empty())return {};
    }
    for(const auto* item:inv.m_all){if(!item||item->m_pInventory!=&inv)return {};const auto& obj=item->object();
        const auto* visible=Level().Objects.net_Find(obj.ID());
        if(obj.H_Parent()!=&a||obj.getDestroy()||(managed?(visible!=nullptr||!b.custody):visible!=&obj))return {};
        b.items.push_back({obj.ID(),&obj,item->GetCondition()});}
    if(b.custody&&!verified_supply_bag(b))return {};
    std::sort(b.items.begin(),b.items.end(),[](const auto& x,const auto& y){return x.id<y.id;});return b;
}
// Read-only member-owned inventory predicate. No global Actor()/host bag
// lookup. Require a complete actual local CInventory + CSE parent/owner mirror,
// not a peer count, detached supplies or inventory name guessed from Lua.
using Supplies=std::set<stock_script_shape::Supply>;
std::optional<Supplies> member_supplies(CActor& a,const Scope& s,const Bag& stamped){
    if(s.role==guest_story::Role::managed_host_participant){
        if(stamped.inventory!=s.inventory||stamped.actor!=a.ID())return {};
        const auto kinds=verified_supply_kinds(stamped);if(!kinds)return {};
        Supplies out;
        for(const auto kind:*kinds){
            using K=personal::Kind;using S=stock_script_shape::Supply;
            switch(kind){case K::medkit:out.insert(S::medkit);break;case K::bandage:out.insert(S::bandage);break;
            case K::antirad:out.insert(S::antirad);break;case K::bread:out.insert(S::bread);break;
            case K::sausage:out.insert(S::sausage);break;case K::tin:out.insert(S::tin);break;default:return {};}
        }
        return out;
    }

    auto* owner=smart_cast<CInventoryOwner*>(&a);auto& inv=a.inventory();
    if(!owner||owner!=s.info_owner||&inv!=s.inventory||inv.GetOwner()!=owner||&a!=s.actor||&a==g_actor||a.ID()!=s.native_actor||inv.m_all.size()>512||
       !Level().Server||!g_ai_space||!ai().get_alife())return {};
    auto& host=*Level().Server;auto& sim=ai().alife();auto* companion=smart_cast<CSE_ALifeCreatureActor*>(host.ID_to_entity(s.native_actor));
    if(!companion||companion->ID!=a.ID()||!companion->owner||companion->owner!=s.native_owner||companion->owner->owner!=companion||
       host.ID_to_client(companion->owner->ID)!=companion->owner||!companion->owner->flags.bConnected||companion->m_bALifeControl||
       sim.objects().object(companion->ID,true)||companion->children.size()!=inv.m_all.size())return {};
    std::set<u16> ids,children,server_children,local_children;Supplies out;
    for(const auto* item:inv.m_all){
        if(!item||item->m_pInventory!=&inv)return {};
        const auto& obj=item->object();const auto id=obj.ID();const auto* entity=host.ID_to_entity(id);
        const auto* server_item=dynamic_cast<const CSE_ALifeInventoryItem*>(entity);
        if(!id||id==UINT16_MAX||!ids.insert(id).second||obj.H_Parent()!=&a||obj.getDestroy()||Level().Objects.net_Find(id)!=&obj||
           !entity||!server_item||entity->ID!=id||entity->ID_Parent!=a.ID()||entity->owner!=companion->owner||entity->m_bALifeControl||
           entity->ID_Phantom!=UINT16_MAX||sim.objects().object(id,true)||!entity->s_name.c_str()||!obj.cNameSect().c_str()||obj.cNameSect()!=entity->s_name)return {};
        for(const auto k:stock_script_shape::supplies)if(stock_script_shape::section(k)==obj.cNameSect().c_str())out.insert(k);
    }
    for(auto id:companion->children)if(!children.insert(id).second)return {};
    for(u32 id=0;id<UINT16_MAX;++id){const auto* e=host.ID_to_entity(static_cast<u16>(id));if(e&&e->ID_Parent==a.ID()){if(e->ID!=id)return {};server_children.insert(static_cast<u16>(id));}}
    const auto n=Level().Objects.o_count();if(n>UINT16_MAX)return {};
    for(u32 i=0;i<n;++i){const auto* e=Level().Objects.o_get_by_iterator(i);if(e&&e->H_Parent()==&a){if(Level().Objects.net_Find(e->ID())!=e||!local_children.insert(e->ID()).second)return {};}}
    if(children!=ids||server_children!=ids||local_children!=ids||!guest_story::live(s))return {};
    return out;
}
bool story_callbacks_readable(CActor& story){
    const auto sleep=managed_sleep_story::flags();
    return sleep&&sleep->idle()&&!story.IsTalking()&&!gs::blocked_object(&story)&&story.OXRMP_StockInfoCallback()&&
        CurrentGameUI()&&!CurrentGameUI()->TopInputReceiver();
}
bool callbacks_clear(CActor& story){
    // Direct typed task terminal/grant may invoke actual stock task-state
    // callbacks. Continue to require no such callback in this narrow lane.
    return story_callbacks_readable(story)&&story.OXRMP_NoBoundCallback(GameObject::eTaskStateChange);
}
// Direct-local stock SP only. Server broadcast reaches the local receive
// queue synchronously; both that queue and the Level event queue must be
// empty so a prior stock GE_INFO_TRANSFER cannot later undo a removal.
// We never drain, intercept, fabricate, or consume an ordinary stock event.
bool stock_story_queue_idle(CActor& actor){
    if(!psNET_direct_connect||!g_pGameLevel||!Level().Server||!Level().game_events||
       !Level().game_events->queue.empty()||!g_ai_space||!ai().get_alife()||
       !IsGameTypeSingle()||g_actor!=&actor||actor.ID()!=0||typeid(actor)!=typeid(CActor))return false;
    auto& host=*Level().Server;const auto* local=host.GetServerClient();const auto* story=ai().alife().graph().actor();
    if(!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local||
       !story||story->ID!=actor.ID()||host.ID_to_entity(story->ID)!=story||story->owner!=local||story->owner->owner!=story||
       Level().Objects.net_Find(story->ID)!=&actor)return false;
#ifdef DEBUG
    if(host.IsPlayersMonitorLockedByMe())return false;
#endif
    // Match the exact stock SendBroadcast recipient predicate. Private
    // managed CSE/client rows are not stock accepted clients.
    unsigned recipients=0;bool foreign=false;
    auto inspect=[&](IClient* client){
        if(!client){foreign=true;return;}
        if(client->flags.bConnected&&static_cast<const xrClientData*>(client)->net_Accepted){
            ++recipients;if(client!=local)foreign=true;
        }
    };
    host.ForEachClientDo(inspect);
    return !foreign&&recipients==1&&Level().OXRMP_StockReceiveIdle();
}
bool removal_callbacks_clear(CActor& story){
    return story_callbacks_readable(story)&&story.OXRMP_NoBoundCallback(GameObject::eInventoryInfoRemoved);
}
template<class Indexed>const ITEM_DATA* unique(const shared_str& key){
    // The local stock catalogue is already initialized by the verified running
    // story. Do not initialize registries or load from a peer-provided path.
    if(!key.c_str()||!id(key.c_str()))return nullptr;
    const auto count=Indexed::OXRMP_IndexCount();if(!count||count>8192)return nullptr;
    const ITEM_DATA* one=nullptr;
    for(unsigned i=0;i<count;++i){const auto* r=Indexed::GetByIndex(i,true);if(r&&r->id==key){if(one)return nullptr;one=r;}}
    return one;
}
std::optional<stock_dialogue::InfoFlags> canonical_info(CActor& story){
    if(&story!=g_actor||story.ID()!=0||!g_ai_space||!ai().get_alife()||!story.m_known_info_registry)return {};
    const auto& registry=ai().alife().registry(static_cast<CInfoPortionRegistry*>(nullptr));
    const auto* canonical=stock_quest::owner_rows(registry);
    const auto* installed=story.m_known_info_registry->registry().objects_ptr();
    return metadata::campaign_info_flags(canonical,installed);
}
std::optional<metadata::InfoRows> canonical_info_rows(CActor& story){
    if(&story!=g_actor||story.ID()!=0||!g_ai_space||!ai().get_alife()||!story.m_known_info_registry)return {};
    const auto& registry=ai().alife().registry(static_cast<CInfoPortionRegistry*>(nullptr));
    const auto* canonical=stock_quest::owner_rows(registry);
    const auto* installed=story.m_known_info_registry->registry().objects_ptr();
    return metadata::campaign_info_rows(canonical,installed);
}
// CActor::UpdateAvailableDialogs consults both the story actor's received
// infoportions and the contacted NPC's ActorDialogs. Never obtain a guest's
// private info registry or call stock AddAvailableDialog/its Lua predicate.
std::optional<std::vector<shared_str>> available_topics(CActor& story,CInventoryOwner& npc){
    if(&story!=g_actor||story.ID()!=0||!g_ai_space||!ai().get_alife()||!story.m_known_info_registry)return {};
    const auto& registry=ai().alife().registry(static_cast<CInfoPortionRegistry*>(nullptr));
    const auto* canonical=stock_quest::owner_rows(registry);
    const auto* installed=story.m_known_info_registry->registry().objects_ptr();
    if(installed!=canonical||(canonical&&canonical->size()>8192))return {};
    std::map<std::string,const ITEM_DATA*> index;
    if(canonical&&!canonical->empty()){
        const auto count=CInfoPortion::OXRMP_IndexCount();if(!count||count>8192)return {};
        for(unsigned i=0;i<count;++i){
            const auto* r=CInfoPortion::GetByIndex(i,true);if(!r||!r->id.c_str())return {};
            // Duplicate IDs are ambiguous only for that received flag.
            const auto found=index.emplace(r->id.c_str(),r);if(!found.second)found.first->second=nullptr;
        }
    }
    // NavigateToNode(root, tag, slot) scans all preceding siblings. Index a
    // file once per interaction, so old saves with many received flags do
    // not repeatedly rescan the same XML list. No pointer survives the call.
    std::map<const CUIXml*,std::vector<CONST_XML_NODE>> files;
    return metadata::campaign_topics(canonical,installed,npc.CharacterInfo().ActorDialogs(),[&](const shared_str& info)->std::optional<std::vector<std::string>>{
        const auto found=index.find(info.c_str());
        // Retail CoP also accepts symbolic info flags without an indexed
        // definition; they unlock no dialogue.
        if(found==index.end())return std::vector<std::string>{};
        const auto* row=found->second;if(!row||!row->_xml||!row->_xml->GetRoot())return {};
        auto& xml=*row->_xml;auto doc=files.try_emplace(&xml);
        auto& nodes=doc.first->second;
        if(doc.second)for(auto n=xml.GetRoot()->FirstChild("info_portion");n;n=n->NextSibling("info_portion")){
            if(nodes.size()>=8192)return {};nodes.push_back(n);
        }
        if(row->pos_in_file<0||static_cast<std::size_t>(row->pos_in_file)>=nodes.size())return {};
        const auto node=nodes[static_cast<std::size_t>(row->pos_in_file)];
        auto names=metadata::unlock_names(xml,node,info.c_str());if(!names||names->empty())return names;
        // load_shared reads lists; no RunScriptActions/TransferInfo. Stock's
        // loader asserts nonempty article/task values, so preflight them.
        for(const auto tag:{"task","article","article_disable"})if(!metadata::sequence(xml,node,tag))return {};
        RestoreXmlRoot restore{xml,xml.GetLocalRoot()};CInfoPortion source;source.Load(info);
        return metadata::loaded_unlocks(source,*names)?names:std::nullopt;
    });
}
namespace task_marker=oxrmp::typed_stock_quest::marker;
struct StoryMapTarget{std::uint32_t story{};std::uint16_t object{};const CSE_ALifeDynamicObject* entity{};};
std::optional<StoryMapTarget> map_story_target(const TaskMapSource& source){
    if(!valid(source)||!g_pGameLevel||!Level().Server||!g_ai_space||!ai().get_alife()||story_ids.empty()||story_ids.size()>8193)return {};
    std::optional<ALife::_STORY_ID> key;
    for(const auto& row:story_ids)if(row.first.c_str()&&source.story_name==row.first.c_str()){
        if(key||row.second<0)return {};
        key=static_cast<ALife::_STORY_ID>(row.second);
    }
    if(!key||*key==INVALID_STORY_ID||std::count_if(story_ids.begin(),story_ids.end(),[&](const auto& row){return row.second>=0&&static_cast<ALife::_STORY_ID>(row.second)==*key;})!=1)return {};
    auto& sim=ai().alife();
    const auto* entity=sim.story_objects().object(*key,true);
    if(!entity||entity->m_story_id!=*key||!entity->ID||entity->ID==UINT16_MAX||sim.objects().object(entity->ID,true)!=entity)return {};
    const auto* server=Level().Server->ID_to_entity(entity->ID);
    // Offline stock targets belong to the same canonical ALife registry;
    // an online/wrong native CSE must never alias a private or stale target.
    if((entity->m_bOnline&&!server)||(server&&server!=static_cast<const CSE_Abstract*>(entity)))return {};
    return StoryMapTarget{*key,entity->ID,entity};
}
std::optional<task_marker::Roster> map_roster(){
    if(GEnv.isDedicatedServer||!g_pGameLevel||!g_pGameLevel->bReady||!g_ai_space||!ai().get_alife()||!Level().Server||!IsGameTypeSingle())return {};
    const auto& manager=Level().MapManager();const auto* rows=manager.OXRMP_MapLocationRows();const auto& pending=manager.OXRMP_MapDeferredDestroy();
    // Do not call Locations(): that lazily binds a native registry. We
    // only support the actual already-initialized stock marker roster.
    if(!rows||rows->size()>8192||pending.size()>8192)return {};
    task_marker::Roster out{&manager,rows,{},{}};out.rows.reserve(rows->size());out.deferred.reserve(pending.size());
    for(const auto& row:*rows){
        auto* location=row.location;
        if(!location||!row.spot_type.c_str()||location->ObjectID()!=row.object_id)return {};
        out.rows.push_back({location,row.object_id,row.spot_type.c_str(),location->m_owner_task_id.c_str()?location->m_owner_task_id.c_str():"",
                            row.actual,location->Serializable(),location->IsUserDefined()});
    }
    for(const auto* location:pending)out.deferred.push_back(location); // compare queued identities only
    return task_marker::valid(out)?std::optional<task_marker::Roster>(std::move(out)):std::nullopt;
}
// Compare actual map registry identities for a pure story flag; neither
// absent storage nor an existing roster may be created/replaced by it.
struct StoryMarkers{
    const void* manager{};std::optional<task_marker::Roster> roster;
    bool operator==(const StoryMarkers& b)const{return manager==b.manager&&roster==b.roster;}
};
std::optional<StoryMarkers> story_markers(){
    if(GEnv.isDedicatedServer||!g_pGameLevel||!g_pGameLevel->bReady||!g_ai_space||!ai().get_alife()||!Level().Server||!IsGameTypeSingle())return {};
    const auto& manager=Level().MapManager();
    if(!manager.OXRMP_MapLocationRows()){
        if(!manager.OXRMP_MapDeferredDestroy().empty())return {};
        return StoryMarkers{&manager,{}};
    }
    auto roster=map_roster();if(!roster)return {};
    return StoryMarkers{&manager,std::move(roster)};
}
const vGameTasks* exact_map_task_rows(){
    if(GEnv.isDedicatedServer||!g_pGameLevel||!g_pGameLevel->bReady||!g_ai_space||!ai().get_alife())return nullptr;
    const auto& registry=ai().alife().registry(static_cast<CGameTaskRegistry*>(nullptr));
    const auto* rows=stock_quest::owner_rows(registry);
    return rows&&rows==Level().GameTaskManager().OXRMP_TaskRows()&&rows->size()<=journal_rows_max?rows:nullptr;
}
std::optional<unsigned> marker_task_refs(const void* marker){
    const auto* rows=exact_map_task_rows();if(!marker||!rows)return {};
    unsigned refs=0;std::size_t total=0;
    for(const auto& row:*rows){
        auto* task=row.game_task;
        if(!task||row.task_id!=task->m_ID)return {};
        const auto count=task->GetObjectivesCount(false);if(!count||count>journal_rows_max-total)return {};
        total+=count;
        for(unsigned n=0;n<count;++n)if(static_cast<const void*>(task->Objective(static_cast<TASK_OBJECTIVE_ID>(n)).m_linked_map_location)==marker)++refs;
    }
    return refs;
}
struct ActiveTaskMarker{TaskMap proof;task_marker::Roster roster;};
std::optional<ActiveTaskMarker> active_task_marker(CGameTask* root,const metadata::TaskXml& source){
    const auto* tasks=exact_map_task_rows();
    if(!root||!source.map||!tasks||std::count_if(tasks->begin(),tasks->end(),[&](const auto& row){return row.game_task==root&&row.task_id==source.task.c_str();})!=1)return {};
    if(root->GetTaskState()!=eTaskStateInProgress||root->GetObjectivesCount(false)!=1||root->ActiveObjectiveIdx()!=ROOT_TASK_OBJECTIVE)return {};
    const auto target=map_story_target(*source.map);auto roster=map_roster();
    auto* marker=root->m_linked_map_location;
    if(!target||!roster||!marker||root->LinkedMapLocation()!=marker)return {};
    TaskMap proof{*source.map,target->story,target->object,target->entity,marker,roster->manager,roster->registry};
    const auto refs=marker_task_refs(marker);
    // Only the exact stock root's ordinary serializable location in its
    // actual roster may be removed by stock SetTaskState. Reject any other
    // task/object backlink, unrelated owner or deferred/duplicate marker.
    if(!refs||*refs!=1||!task_marker::selected_marker(proof,source.task,*roster)||
       !(typeid(*marker)==typeid(CMapLocation))||marker->OXRMP_MapOwnerEntity()!=target->entity||
       !metadata::loaded_task(*root,source,proof))return {};
    return ActiveTaskMarker{std::move(proof),std::move(*roster)};
}
bool exact_task_marker_removed(const TaskMap& map,const std::string& task,const task_marker::Roster& before){
    const auto target=map_story_target(map.source);const auto after=map_roster();const auto refs=marker_task_refs(map.marker);
    // Do not dereference the removed location: stock owns its deferred
    // destruction. Prove exactly its removal/queue insertion, unchanged
    // sibling roster and no remaining task backlink before publishing or pay.
    return target&&target->story==map.story&&target->object==map.object&&target->entity==map.entity&&after&&refs&&!*refs&&
        task_marker::exact_marker_removed(map,task,before,*after);
}
struct MapGrantFactory{TaskMapGrant proof;task_marker::Roster roster;};
bool grant_enum_matches(const TaskMapGrant& grant){
    if(!GEnv.ScriptEngine||grant.story>INT32_MAX)return false;
    const auto checked=marker_enum::checked_story_enum(GEnv.ScriptEngine->lua(),grant.source.story_name,static_cast<int>(grant.story),story_ids.size());
    return checked&&checked->vm==grant.enum_vm&&checked->native_class==grant.enum_class&&checked->metatable==grant.enum_meta&&checked->index==grant.enum_index;
}
using task_marker::MapSpotRecipe;
using task_marker::map_spot_recipe;
using task_marker::same_spot_layout;
std::optional<std::array<const void*,6>> map_spot_parts(const CMapLocation* factory,const MapSpotRecipe& recipe){
    if(!factory||typeid(*factory)!=typeid(CMapLocation))return {};
    const std::array<const CMapSpot*,3> spots{factory->LevelMapSpot(),factory->MiniMapSpot(),factory->complex_spot()};
    const std::array<const std::type_info*,3> types{&typeid(CMapSpot),&typeid(CMiniMapSpot),&typeid(CComplexMapSpot)};
    std::array<const void*,6> parts{};
    for(std::size_t n=0;n<spots.size();++n){
        const auto* spot=spots[n];const auto* pointer=factory->OXRMP_MapPointer(static_cast<unsigned>(n));
        if(bool(spot)!=bool(recipe.nodes[n*4])||bool(pointer)!=bool(recipe.nodes[n*4+1]))return {};
        if(spot&&(typeid(*spot)!=*types[n]||spot->OXRMP_MapLocationOwner()!=factory))return {};
        if(pointer&&(typeid(*pointer)!=typeid(CMapSpotPointer)||pointer->OXRMP_MapLocationOwner()!=factory))return {};
        if(recipe.groups&(1u<<n))for(unsigned j=0;j<2;++j){
            const auto* name=factory->OXRMP_MapBorderName(static_cast<unsigned>(n*2+j));
            if(std::string_view(name?name:"")!=std::string_view(recipe.references[n*4+2+j]))return {};
        }
        parts[n*2]=spot;parts[n*2+1]=pointer;
    }
    return parts;
}
std::optional<MapGrantFactory> map_grant_witness(const metadata::TaskXml& source,CActor& story){
    if(!source.map||&story!=g_actor||!callbacks_clear(story)||!story.OXRMP_NoBoundCallback(GameObject::eMapLocationAdded)||!GEnv.ScriptEngine)return {};
    const auto target=map_story_target(*source.map);auto roster=map_roster();
    if(!target||target->story>INT32_MAX||!roster)return {};
    const auto native_enum=marker_enum::checked_story_enum(GEnv.ScriptEngine->lua(),source.map->story_name,static_cast<int>(target->story),story_ids.size());
    if(!native_enum)return {};
    // OnUIReset reloads existing native locations from this exact installed
    // map XML. A different native location type can be a real factory for
    // this original XML type only if ALL original template references and
    // the actual native spot/pointer layout agree. Never create a probing
    // UI location, copy native widgets, or substitute the factory's type.
    const auto& xml=CMapManager::m_uiSpotXml;const auto recipe=map_spot_recipe(xml,source.map->type);
    if(!recipe||(recipe->no_offline&&!target->entity->m_bOnline))return {};
    TaskMapGrant prototype{*source.map,target->story,target->object,target->entity,nullptr,nullptr,roster->manager,roster->registry,
                           &xml,recipe->node,native_enum->vm,native_enum->native_class,native_enum->metatable,native_enum->index};
    prototype.groups=recipe->groups;prototype.visuals=recipe->visuals;prototype.references=recipe->references;prototype.reference_nodes=recipe->nodes;
    prototype.source_hint=recipe->hint;prototype.source_store=recipe->store;prototype.source_no_offline=recipe->no_offline;
    for(const auto& row:roster->rows)if(row.owner==source.task)return {}; // new task must not already own any location
    // Prefer the actual same type; only search bounded distinct aliases if
    // it has no live witness. Cache local XML recipe reads by native type.
    std::map<std::string,std::optional<MapSpotRecipe>> aliases;
    for(bool exact_type:{true,false})for(const auto& row:roster->rows){
        if((row.type==source.map->type)!=exact_type||!row.actual||!row.serializable||row.user_defined)continue;
        auto* factory=static_cast<const CMapLocation*>(row.marker);
        if(!factory||typeid(*factory)!=typeid(CMapLocation))continue;
        const auto* owner=factory->OXRMP_MapOwnerEntity();
        if(!owner||ai().alife().objects().object(row.object,true)!=owner||owner->ID!=row.object)continue;
        const MapSpotRecipe* factory_recipe=&*recipe;
        if(!exact_type){
            auto found=aliases.find(row.type);
            if(found==aliases.end()){
                if(aliases.size()>=256)return {};
                found=aliases.emplace(row.type,map_spot_recipe(xml,row.type)).first;
            }
            if(!found->second)continue;
            factory_recipe=&*found->second;
        }
        if((factory_recipe->no_offline&&!owner->m_bOnline)||!same_spot_layout(*recipe,*factory_recipe))continue;
        const auto parts=map_spot_parts(factory,*factory_recipe);if(!parts)continue;
        auto proof=prototype;proof.factory=factory;proof.factory_entity=owner;proof.factory_object=row.object;proof.factory_type=row.type;proof.factory_spot_node=factory_recipe->node;
        proof.factory_parts=*parts;proof.factory_hint=factory_recipe->hint;proof.factory_store=factory_recipe->store;proof.factory_no_offline=factory_recipe->no_offline;
        if(task_marker::grant_factory(proof,source.task,*roster))return MapGrantFactory{std::move(proof),std::move(*roster)};
    }
    return {};
}
bool granted_map_appearance(const TaskMapGrant& grant,const TaskMap& actual){
    // Caller has already proved the exact stock append, including the live
    // identities of both the new actual marker and its original factory.
    const auto& xml=CMapManager::m_uiSpotXml;
    const auto recipe=map_spot_recipe(xml,grant.source.type),factory_recipe=map_spot_recipe(xml,grant.factory_type);
    if(&xml!=grant.spot_xml||!recipe||!factory_recipe||recipe->node!=grant.spot_node||factory_recipe->node!=grant.factory_spot_node||
       recipe->groups!=grant.groups||recipe->visuals!=grant.visuals||recipe->references!=grant.references||recipe->nodes!=grant.reference_nodes||
       recipe->hint!=grant.source_hint||recipe->store!=grant.source_store||recipe->no_offline!=grant.source_no_offline||
       factory_recipe->hint!=grant.factory_hint||factory_recipe->store!=grant.factory_store||factory_recipe->no_offline!=grant.factory_no_offline||
       !same_spot_layout(*recipe,*factory_recipe))return false;
    const auto* factory=static_cast<const CMapLocation*>(grant.factory);const auto* marker=static_cast<const CMapLocation*>(actual.marker);
    const auto target=map_story_target(grant.source);
    if(!target||target->entity!=actual.entity||(recipe->no_offline&&!target->entity->m_bOnline)||!factory||!marker)return false;
    const auto* factory_owner=ai().alife().objects().object(grant.factory_object,true);
    if(!factory_owner||factory_owner!=grant.factory_entity||factory_owner->ID!=grant.factory_object||
       (factory_recipe->no_offline&&!factory_owner->m_bOnline)||factory->OXRMP_MapOwnerEntity()!=factory_owner||marker->OXRMP_MapOwnerEntity()!=actual.entity)return false;
    const auto old_parts=map_spot_parts(factory,*factory_recipe),new_parts=map_spot_parts(marker,*recipe);
    if(!old_parts||!new_parts||*old_parts!=grant.factory_parts)return false;
    for(const auto* part:*new_parts)if(part&&std::find(old_parts->begin(),old_parts->end(),part)!=old_parts->end())return false;
    return true; // newly constructed stock widgets, never aliased to the original factory
}
// Compare each real instance of this display-hash family to the exact
// original task ID and canonical receive-key pointer, before and after the
// native transaction. A hash collision is not a second instance.
bool exact_task_family(const vGameTasks& rows,const stock_quest::View& view,std::string_view task){
    const auto task_hash=journal_capture::content(task);if(!task_hash)return false;
    for(const auto& entry:rows){
        const auto* t=entry.game_task;
        if(!t||!t->m_ID.c_str()||entry.task_id!=t->m_ID)return false;
        if(journal_capture::content(t->m_ID.c_str())!=task_hash)continue;
        if(std::string_view(t->m_ID.c_str())!=task)return false;
        const JournalKey key{task_hash,t->m_ReceiveTime,0};
        const auto instance=view.roots.find(key);
        if(instance==view.roots.end()||instance->second!=t)return false;
    }
    return true;
}
std::optional<StoryInfo> story_info_witness(const ITEM_DATA* indexed,const CInfoPortion& portion){
    if(!indexed||!indexed->_xml||!indexed->id.c_str())return {};
    const auto& xml=*indexed->_xml;if(!xml.GetRoot()||xml.IsErrored())return {};
    const auto node=xml.NavigateToNode(xml.GetRoot(),"info_portion",indexed->pos_in_file);
    const auto source=metadata::narrative_xml(xml,node,indexed->id.c_str());
    return source?metadata::narrative_info(indexed,portion,*source):std::nullopt;
}
bool symbolic_info_mode()noexcept{return CallOfPripyatMode&&!ShadowOfChernobylMode&&!ClearSkyMode;}
bool task_info_reference(const std::string& flag){
    // Native CheckInfo uses HasInfo on the XML's exact ID, not a loaded
    // InfoPortion. A genuine absent CoP index row is a valid symbolic read;
    // no load/mutation or fabricated definition for a mere predicate.
    const auto source=metadata::info_catalogue<CInfoPortion>(flag);
    return source&&(source->row||symbolic_info_mode());
}
std::optional<StoryInfo> current_story_source(const std::string& flag){
    const auto catalogue=metadata::info_catalogue<CInfoPortion>(flag);if(!catalogue)return {};
    if(!catalogue->row){
        if(!symbolic_info_mode())return {};
        CInfoPortion portion;portion.Load(flag.c_str());
        if(!(metadata::info_catalogue<CInfoPortion>(flag)==catalogue))return {};
        return metadata::symbolic_info(*catalogue,portion);
    }
    const auto* indexed=catalogue->row;if(!indexed->_xml)return {};
    RestoreXmlRoot restore{*indexed->_xml,indexed->_xml->GetLocalRoot()};
    const auto& xml=*indexed->_xml;if(!xml.GetRoot()||xml.IsErrored())return {};
    if(!metadata::narrative_xml(xml,xml.NavigateToNode(xml.GetRoot(),"info_portion",indexed->pos_in_file),flag))return {};
    CInfoPortion portion;portion.Load(flag.c_str());return story_info_witness(indexed,portion);
}
std::optional<StoryInfo> current_story_info(const Definition& d){
    return story_only(d.kind)&&d.story_info?current_story_source(d.give_info):std::nullopt;
}
std::optional<StoryRemoval> current_story_removal(const Definition& d){
    if(d.kind!=Kind::story_replace||!d.replacement)return {};
    const auto source=current_story_source(d.replacement->flag);if(!source)return {};
    return StoryRemoval{d.replacement->flag,*source};
}
bool current_story_additions(const Definition& d){
    if((d.kind!=Kind::story_sequence&&d.kind!=Kind::story_replace&&!d.conjunction_source)||d.story_additions.empty())return false;
    for(const auto& addition:d.story_additions){
        const auto actual=current_story_source(addition.flag);
        if(!actual||!(*actual==addition.source))return false;
    }
    return true;
}
// Exact original stock terminal output sources. No source selector comes
// from the guest. The selected branch may append only previously absent,
// independently pure indexed or exact CoP symbolic info portions.
bool capture_outcome_sources(Definition& d,CActor& story){
    const auto& signal=selected_signal(d);const auto& additional=selected_signal_additions(d);
    if(signal.empty())return additional.empty();
    if(additional.size()>=task_signal_limit||!stock_story_queue_idle(story))return false;
    const auto capture=[&](const std::string& flag)->std::optional<StoryInfo>{
        if(managed_sleep_story::reserved(flag)||story.HasInfo(flag.c_str()))return {};
        return current_story_source(flag);
    };
    const auto source=capture(signal);if(!source)return false;d.outcome_source=*source;
    for(const auto& flag:selected_signal_additions(d)){
        const auto next=capture(flag);if(!next)return false;
        d.outcome_additions.push_back({flag,*next});
    }
    return true;
}
bool current_outcome_sources(const Definition& d,CActor& story,bool applied){
    const auto& signal=selected_signal(d);const auto& additional=selected_signal_additions(d);
    if(!d.outcome_source||signal.empty()||d.outcome_additions.size()!=additional.size()||
       !(current_story_source(signal)==d.outcome_source)||bool(story.HasInfo(signal.c_str()))!=applied)return false;
    for(std::size_t i=0;i<additional.size();++i){
        const auto& exact=d.outcome_additions[i];const auto source=current_story_source(additional[i]);
        if(exact.flag!=additional[i]||!source||!(*source==exact.source)||bool(story.HasInfo(exact.flag.c_str()))!=applied)return false;
    }
    return true;
}
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
// Before the first irreversible native promotion, and again before
// claiming the actual delivered NPC receipt, prove that all original
// compound dialogue and stock output flags are still absent, pure and fit
// the complete canonical info store.
// This is an inspection only, never a receipt or a write permission.
bool handoff_outputs_preflight(const Definition& d,CActor& story){
    if(!d.outcome_source&&!d.conjunction_source)return true;
    if(!callbacks_clear(story)||!stock_story_queue_idle(story)||
       (d.conjunction_source&&(!(current_story_source(d.give_info)==d.conjunction_source)||!current_story_additions(d)))||
       (d.outcome_source&&!current_outcome_sources(d,story,false)))return false;
    const auto flags=canonical_info(story);const auto rows=canonical_info_rows(story);
    return flags&&rows&&rows->size()+1+d.story_additions.size()+outcome_count(d)<=8192&&progress_before(d,*flags);
}
#endif
// Exact group of pure flags that PRECEDES a task-bearing original flag.
// This does not resolve or create the actual grant source; it only rereads
// the independent installed pure InfoPortions and actual host presence.
bool current_grant_prefix(const Definition& d,CActor& story,bool present){
    if(d.kind!=Kind::grant||d.grant_prefix.empty())return false;
    for(const auto& addition:d.grant_prefix){
        const auto source=current_story_source(addition.flag);
        if(!source||!(*source==addition.source)||bool(story.HasInfo(addition.flag.c_str()))!=present)return false;
    }
    return true;
}
// Exact full active native roster, including original script-created tasks
// and timed objectives. This is observation only, never a functor call or
// a guessed task/terminal/reward recipe.
std::optional<std::vector<PassiveRoot>> passive_task_roots(const stock_quest::View& view){
    if(!view.valid()||!g_pGameLevel)return {};
    const auto* rows=Level().GameTaskManager().OXRMP_TaskRows();
    const auto& registry=ai().alife().registry(static_cast<CGameTaskRegistry*>(nullptr));
    if(rows!=stock_quest::owner_rows(registry))return {};
    std::vector<PassiveRoot> result;std::size_t total=0;
    if(rows)for(const auto& row:*rows){
        const auto* t=row.game_task;if(!t||row.task_id!=t->m_ID)return {};
        if(t->GetTaskState()!=eTaskStateInProgress)continue;
        if(result.size()>=sibling_limit)return {};
        auto source=metadata::passive_task(*t);if(!source||source->objectives.size()>journal_rows_max-total)return {};
        const auto native=view.roots.find(source->key);
        if(native==view.roots.end()||native->second!=t)return {};
        total+=source->objectives.size();result.push_back(std::move(*source));
    }
    std::sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.key<b.key;});
    return result;
}
// Re-read every actual active native root, both ordered dormant terminal
// lists and held subsets. Pure story flags (including the pure prefix
// BEFORE a genuine new grant exists) may not alter any native quest. After
// a prefixed stock grant, additionally match its ONE actual new root and
// exact native dormant predicates while retaining every original sibling.
bool story_roots_unchanged(const Definition& d,const stock_quest::View& view,CActor& story,const CGameTask* granted=nullptr){
    const bool prefix=d.kind==Kind::grant&&!d.grant_prefix.empty();
    if(d.passive_roots){ // no later stock Lua update within this synchronous write
        return !granted&&story_only(d.kind)&&compatible(d,view)&&passive_task_roots(view)==d.passive_roots;
    }
    if(granted){if(!prefix||!valid(d)||!view.valid())return false;}
    else if((!story_only(d.kind)&&!prefix)||!compatible(d,view))return false;
    const auto* rows=Level().GameTaskManager().OXRMP_TaskRows();
    if(!rows)return !granted&&view.roots.empty()&&d.siblings.empty();
    std::vector<Sibling> actual;unsigned granted_count=0;
    const auto known=[&](const std::string& flag){return story.HasInfo(flag.c_str());};
    for(const auto& row:*rows){
        const auto* task=row.game_task;if(!task||!task->m_ID.c_str()||row.task_id!=task->m_ID)return false;
        if(task->GetTaskState()!=eTaskStateInProgress)continue;
        const JournalKey key{journal_capture::content(task->m_ID.c_str()),task->m_ReceiveTime,0};
        const auto root=view.roots.find(key);const auto flags=metadata::dormant_info(*task,known);
        if(root==view.roots.end()||root->second!=task||!flags)return false;
        if(task==granted){
            if(++granted_count!=1||task->m_ID!=d.task.c_str()||flags->complete_info!=d.complete_info||flags->fail_info!=d.fail_info||
               !(flags->completion==d.completion)||!(flags->failure==d.failure)||!(flags->signals==d.signals))return false;
            continue;
        }
        if(actual.size()>=sibling_limit)return false;
        actual.push_back({key,flags->complete_info,flags->fail_info,flags->completion,flags->failure,flags->signals});
    }
    std::sort(actual.begin(),actual.end(),[](const Sibling& a,const Sibling& b){return a.key<b.key;});
    return actual==d.siblings&&granted_count==(granted?1u:0u);
}
std::optional<Definition> derive_info(const std::string& dialogue,const std::string& phrase,const std::string& info_id,const std::string& label,
    const std::string& raw,const std::string& caption,const std::vector<std::string>& have,const std::vector<std::string>& lacks,
    CActor& story,const stock_quest::View& view,CGameTask*& root,bool disable=false){
    if(managed_sleep_story::reserved(info_id))return {};
    const auto catalogue=metadata::info_catalogue<CInfoPortion>(info_id);
    if(!catalogue||bool(story.HasInfo(info_id.c_str()))!=disable)return {};
    if(disable&&(!removal_callbacks_clear(story)||!stock_story_queue_idle(story)))return {};
    const auto* indexed_info=catalogue->row;CInfoPortion portion;std::optional<StoryInfo> symbolic;
    if(indexed_info){
        RestoreXmlRoot restore_info{*indexed_info->_xml,indexed_info->_xml->GetLocalRoot()};
        const auto& info_xml=*indexed_info->_xml;if(!info_xml.GetRoot()||info_xml.IsErrored())return {};
        const auto info_node=info_xml.NavigateToNode(info_xml.GetRoot(),"info_portion",indexed_info->pos_in_file);
        if(!metadata::unlock_names(info_xml,info_node,info_id))return {};
        // The pinned loader asserts nonempty article/task values; reject
        // malformed indexed source before reading its native shared data.
        for(const auto tag:{"task","article","article_disable"})if(!metadata::sequence(info_xml,info_node,tag))return {};
        portion.Load(info_id.c_str());
    }else{
        // The original XML/complete local prototype supplies this exact ID,
        // never the peer. CoP stock explicitly accepts missing index rows.
        // Load creates/returns the genuine empty shared data for that ID;
        // it does not dispatch any arbitrary original Lua.
        if(!symbolic_info_mode())return {};
        portion.Load(info_id.c_str());
        if(!(metadata::info_catalogue<CInfoPortion>(info_id)==catalogue))return {};
        symbolic=metadata::symbolic_info(*catalogue,portion);if(!symbolic)return {};
    }
    const auto tasks=metadata::info(portion);if(!tasks)return {};
    const bool grant=!tasks->empty();if(disable&&grant)return {};
    // CoP's real actor binder registers task-state callbacks and most stock
    // live tasks use script functors/timers. The original pure InfoPortion
    // itself calls NO task state callback (native AddGameTask list empty).
    // Commit just that genuine flag, then leave all native roots to the
    // original next Level::UpdateTasks; no early completion or payment.
    bool passive=!story.OXRMP_NoBoundCallback(GameObject::eTaskStateChange);
    if(!grant&&!passive)if(const auto* active=Level().GameTaskManager().OXRMP_TaskRows())for(const auto& row:*active){
        const auto* task=row.game_task;if(!task)return {};
        if(task->GetTaskState()==eTaskStateInProgress&&!metadata::dormant_info(*task,[&](const std::string& flag){return story.HasInfo(flag.c_str());})){passive=true;break;}
    }
    if(passive){
        if(grant||!story_callbacks_readable(story)||!stock_story_queue_idle(story))return {};
        const auto info=symbolic?symbolic:story_info_witness(indexed_info,portion);const auto roots=passive_task_roots(view);
        if(!info||!roots)return {};
        std::vector<std::string> identity{raw,caption,disable?"pure_original_info_disable":"pure_original_info",info_id,"0"};
        identity.insert(identity.end(),info->unlocks.begin(),info->unlocks.end());
        Definition d{disable?Kind::story_disable:Kind::story,dialogue,phrase,info_id,{},{},label,have,lacks,{},std::move(identity),{}};
        d.story_info=*info;d.passive_roots=*roots;
        return compatible(d,view)?std::optional<Definition>(std::move(d)):std::nullopt;
    }
std::string task;std::optional<JournalKey> root_key;Kind kind=grant?Kind::grant:Kind::finish;
    std::optional<metadata::TaskFlags> selected_flags;
    auto& manager=Level().GameTaskManager();const auto* rows=manager.OXRMP_TaskRows();
    if(!rows&&(grant||!view.roots.empty()||!view.book.rows.empty()))return {};
    std::vector<Sibling> siblings;
    const auto known=[&](const std::string& flag){return story.HasInfo(flag.c_str());};
    if(grant)task=tasks->front();
    if(rows)for(const auto& row:*rows){
        auto* t=row.game_task;if(!t||!t->m_ID.c_str())return {};
        if(t->ObjectiveState(ROOT_TASK_OBJECTIVE)!=eTaskStateInProgress)continue;
        // A compiled script, timer or unreviewed condition could respond to
        // the info change. Every dormant root must have an exact held subset
        // of its bounded native completion and failure conjunctions.
        const auto info=metadata::dormant_info(*t,known);
        if(!info)return {};
        const JournalKey key{journal_capture::content(t->m_ID.c_str()),t->m_ReceiveTime,0};
        const auto actual=view.roots.find(key);if(actual==view.roots.end()||actual->second!=t)return {};
        const bool failing=failure_has(info->fail_info,info->failure,info_id);
        if(completion_has(info->complete_info,info->completion,info_id)||failing){
            if(grant||root)return {}; // cannot cause a second task transition
            if(disable)return {}; // never change a currently active task predicate by removing a flag
            kind=failing?Kind::fail:Kind::finish;
            // Stock CheckInfo applies the same AND to failure and to
            // completion. Only the last missing flag is terminal; an
            // earlier original flag is an active, unpaid progress step.
            if(kind==Kind::finish&&!completion_last_missing(info->complete_info,info->completion,info_id)){
                if(!completion_partial_missing(info->complete_info,info->completion,info_id))return {};
                kind=Kind::progress;
            }else if(kind==Kind::fail&&!failure_last_missing(info->fail_info,info->failure,info_id)){
                if(!failure_partial_missing(info->fail_info,info->failure,info_id))return {};
                kind=Kind::progress;
            }
            root=t;root_key=key;task=t->m_ID.c_str();selected_flags=info;
        }else{
            if(siblings.size()>=sibling_limit)return {};
            siblings.push_back({key,info->complete_info,info->fail_info,info->completion,info->failure,info->signals});
        }
    }
    std::sort(siblings.begin(),siblings.end(),[](const Sibling& x,const Sibling& y){return x.key<y.key;});
    if(!grant&&!root){
        // No native task or terminal predicate mentions this original info
        // portion; it can still be a genuine narrative choice and unlock
        // later stock dialogue. Do not invent a task to fit the gate.
        const auto info=symbolic?symbolic:story_info_witness(indexed_info,portion);if(!info)return {};
        std::vector<std::string> identity{raw,caption,disable?"pure_original_info_disable":"pure_original_info",info_id,"0"};
        identity.insert(identity.end(),info->unlocks.begin(),info->unlocks.end());
        Definition d{disable?Kind::story_disable:Kind::story,dialogue,phrase,info_id,{},{},label,have,lacks,{},std::move(identity),std::move(siblings)};
        d.story_info=*info;
        return compatible(d,view)?std::optional<Definition>(std::move(d)):std::nullopt;
    }
    const auto tx=metadata::task_xml(CGameTaskManager::m_gameTaskXml,task);
    if(!tx||!task_info_reference(tx->complete_info)||(!tx->fail_info.empty()&&!task_info_reference(tx->fail_info)))return {};
    for(const auto& flag:tx->complete_additional)if(!task_info_reference(flag))return {};
    for(const auto& flag:tx->fail_additional)if(!task_info_reference(flag))return {};
    std::optional<TaskMap> marker;std::optional<TaskMapGrant> map_grant;
    if(tx->map){
        if(grant){
            // Actual native enum and same already-instantiated stock spot
            // factory; no generic new UI location or Lua dispatch.
            const auto factory=map_grant_witness(*tx,story);if(!factory)return {};
            map_grant=factory->proof;
        }else{
            const auto actual=active_task_marker(root,*tx);if(!actual)return {};
            marker=actual->proof;
        }
    }
    if(grant){
        if(CGameTaskManager::m_gameTaskXml.GetLocalRoot()&&CGameTaskManager::m_gameTaskXml.GetLocalRoot()!=CGameTaskManager::m_gameTaskXml.GetRoot())return {};
        selected_flags=metadata::dormant_flags(metadata::TaskFlags{tx->complete_info,tx->fail_info,{tx->complete_additional,{}},{tx->fail_additional,{}},tx->signals},known);
    }else if(!marker&&!metadata::loaded_task(*root,*tx))return {};
    if(!selected_flags||selected_flags->complete_info!=tx->complete_info||selected_flags->fail_info!=tx->fail_info||
       selected_flags->completion.additional!=tx->complete_additional||selected_flags->failure.additional!=tx->fail_additional||!(selected_flags->signals==tx->signals))return {};
    auto unlocks=metadata::strings(portion.DialogNames());if(!unlocks)return {};
    std::vector<std::string> identity{raw,caption,tx->title,tx->text,std::to_string(tx->priority)};
    identity.insert(identity.end(),unlocks->begin(),unlocks->end());
    Definition d{kind,dialogue,phrase,info_id,task,tx->complete_info,label,have,lacks,root_key,std::move(identity),std::move(siblings)};
    d.fail_info=tx->fail_info;d.completion=selected_flags->completion;d.failure=selected_flags->failure;d.icon=tx->icon;d.map=std::move(marker);d.map_grant=std::move(map_grant);
    d.symbolic_effect=symbolic; // selected non-grant symbolic operation, actual empty native source
    d.signals=tx->signals;
    if(!capture_outcome_sources(d,story))return {}; // original stock ordered terminal list only
    // Historical rows of an already-active repeatable native task may
    // share its ID but not its receive key. Prove real registry pointers
    // and exact source IDs, not merely a display-hash equality. No static
    // InfoPortion grant ever bypasses the stock bCheckExisting default.
    if(!exact_task_family(*rows,view,d.task))return {};
    return compatible(d,view)?std::optional<Definition>(std::move(d)):std::nullopt;
}
// The actual stock helper gives before it disables, irrespective of XML
// tag order. Both sides must independently be pure narrative portions
// (indexed or exact CoP symbolic), and neither may alter active task predicates.
std::optional<Definition> derive_story_pair(const std::string& dialogue,const std::string& phrase,
    const std::string& give,const std::string& disable,const std::string& label,const std::string& raw,const std::string& caption,
    const std::vector<std::string>& have,const std::vector<std::string>& lacks,CActor& story,const stock_quest::View& view){
    if(give==disable||!removal_callbacks_clear(story)||!stock_story_queue_idle(story))return {};
    CGameTask* first_root=nullptr;CGameTask* second_root=nullptr;
    auto first=derive_info(dialogue,phrase,give,label,raw,caption,have,lacks,story,view,first_root);
    if(!first||first_root||first->kind!=Kind::story||!first->story_info)return {};
    const auto second=derive_info(dialogue,phrase,disable,label,raw,caption,have,lacks,story,view,second_root,true);
    if(!second||second_root||second->kind!=Kind::story_disable||!second->story_info||first->siblings!=second->siblings||first->passive_roots!=second->passive_roots)return {};
    first->kind=Kind::story_replace;first->source_identity[2]="pure_original_info_replace";
    first->replacement=StoryRemoval{disable,*second->story_info};
    return compatible(*first,view)?std::move(first):std::nullopt;
}
// The actual stock helper iterates its give list in original XML order.
// Either all sources are pure narrative, or every original flag is a
// missing condition of the SAME actual dormant single-root stock task,
// or a pure narrative prefix followed by ONE original task-bearing flag.
// A pure give list followed by one pure original removal is also allowed.
// A mixed root, earlier grant, opposite predicate or unknown effect is not inferred.
std::optional<Definition> derive_story_sequence(const std::string& dialogue,const std::string& phrase,
    const std::string& first_flag,const std::vector<std::string>& additional,const std::string& label,const std::string& raw,const std::string& caption,
    const std::vector<std::string>& have,const std::vector<std::string>& lacks,CActor& story,const stock_quest::View& view,CGameTask*& selected_root,const std::string& disable={}){
    if(additional.empty()||additional.size()>=story_give_limit||!story_callbacks_readable(story)||!stock_story_queue_idle(story))return {};
    CGameTask* root=nullptr;auto first=derive_info(dialogue,phrase,first_flag,label,raw,caption,have,lacks,story,view,root);
    if(!first)return {};
    const bool compound=root&&first->kind==Kind::progress&&first->root;
    if(compound&&!disable.empty())return {}; // never remove an info flag in a task-bearing group
    if(!compound&&(root||first->kind!=Kind::story||!first->story_info))return {};
    const auto primary=current_story_source(first_flag);if(!primary)return {};
    auto* exact_root=root;
    for(const auto& flag:additional){
        root=nullptr;auto next=derive_info(dialogue,phrase,flag,label,raw,caption,have,lacks,story,view,root);
        if(!next||first->siblings!=next->siblings||first->passive_roots!=next->passive_roots)return {};
        if(disable.empty()&&!compound&&!root&&next->kind==Kind::grant&&(&flag==&additional.back())){
            // Exactly one genuine original indexed grant as the last flag.
            // Every previously read entry is the independently pure source
            // already proved against the same actual pre-grant native roots.
            if(!(*primary==*first->story_info))return {};
            next->grant_prefix.push_back({first_flag,*primary});
            next->grant_prefix.insert(next->grant_prefix.end(),first->story_additions.begin(),first->story_additions.end());
            if(!compatible(*next,view))return {};
            selected_root=nullptr;return next;
        }
        if(compound){
            // Every individual choice is still only progress in the
            // original before-state; it must identify the same root,
            // metadata, held subset, icon and already-existing marker.
            if(root!=exact_root||next->kind!=Kind::progress||!(next->root==first->root)||next->task!=first->task||
               next->complete_info!=first->complete_info||next->fail_info!=first->fail_info||
               !(next->completion==first->completion)||!(next->failure==first->failure)||!(next->signals==first->signals)||
               !(next->icon==first->icon)||!(next->map==first->map)||next->map_grant||
               !std::equal(first->source_identity.begin(),first->source_identity.begin()+5,next->source_identity.begin()))return {};
        }else if(root||next->kind!=Kind::story||!next->story_info)return {};
        const auto source=current_story_source(flag);if(!source)return {};
        first->story_additions.push_back({flag,*source});
    }
    if(compound){
        const auto kind=group_result(*first);if(!kind)return {};
        first->kind=*kind;first->conjunction_source=*primary;first->symbolic_effect.reset();
        if(!capture_outcome_sources(*first,story))return {};
    }else{
        if(!(*primary==*first->story_info))return {};
        first->kind=Kind::story_sequence;first->source_identity[2]="pure_original_info_sequence";
        if(!disable.empty()){
            // Same genuine pre-choice facts for all gives and the one
            // already-held original removal. No task/payout/script effect.
            CGameTask* removed_root=nullptr;
            const auto removed=derive_info(dialogue,phrase,disable,label,raw,caption,have,lacks,story,view,removed_root,true);
            if(!removed||removed_root||removed->kind!=Kind::story_disable||!removed->story_info||first->siblings!=removed->siblings||first->passive_roots!=removed->passive_roots)return {};
            first->kind=Kind::story_replace;first->source_identity[2]="pure_original_info_replace";
            first->replacement=StoryRemoval{disable,*removed->story_info};
        }
    }
    if(!compatible(*first,view))return {};
    selected_root=compound?exact_root:nullptr;
    return first;
}
std::optional<Definition> derive(const shared_str& dialog,CActor& story,const stock_quest::View& view,CGameTask*& root,const std::optional<Supplies>& member,Status& denial){
    const auto* source=unique<CPhraseDialog>(dialog);if(!source||!source->_xml)return {};
    auto& xml=*source->_xml;RestoreXmlRoot restore_dialog{xml,xml.GetLocalRoot()};auto node=xml.NavigateToNode(xml.GetRoot(),"dialog",source->pos_in_file);
    const auto shape=metadata::dialogue_xml(xml,node,dialog.c_str(),true);if(!shape)return {};
    // Only AFTER static source validation: dynamic init_func cannot run here.
    CPhraseDialog actual;actual.Load(dialog);if(!metadata::loaded_dialogue(actual,*shape))return {};
    for(const auto& info:shape->have)if(!story.HasInfo(info.c_str()))return {};
    for(const auto& info:shape->lacks)if(story.HasInfo(info.c_str()))return {};
    // User-facing exact local static caption; no script_text evaluation.
    const auto* data=actual.get_sd();const auto* text=data&&data->m_sCaption.size()?data->m_sCaption.c_str():shape->text.c_str();
    const auto label=dialogue_view::label(StringTable().translate(text).c_str(),dialogue_hud::russian(),dialogue_label_max);
    auto definition=derive_info(shape->dialogue,"0",shape->info,label,shape->text,text,shape->have,shape->lacks,story,view,root);
    if(!definition)return {};
    auto& identity=definition->source_identity;
    std::optional<stock_script_shape::Plan> condition,action;
    // The pinned stock UI topic precondition's first speaker is the initiating
    // actor; the terminal root's action is also spoken by that actor. Only
    // exact observed direct stock method prototypes are supported. No Lua call
    // and no story-actor redirect. Already loaded functions only.
    if(!shape->condition.empty()){
        if(!GEnv.ScriptEngine)return {};
        condition=stock_script_shape::review(GEnv.ScriptEngine->lua(),shape->condition,stock_script_shape::Role::dialogue_condition);
        if(!condition||!condition->required||!member)return {};
        identity.push_back("condition="+shape->condition);
        identity.push_back("required="+std::string(stock_script_shape::section(*condition->required)));
    }
    if(!shape->action.empty()){
        if(!GEnv.ScriptEngine)return {};
        action=stock_script_shape::review(GEnv.ScriptEngine->lua(),shape->action,stock_script_shape::Role::root_action);
        if(!action)return {};
    }
    if(!compatible(*definition,view))return {};
    if(condition&&!member->count(*condition->required)){denial=Status::missing_member_item;return {};}
    // Recognized transfer/reward is not a successful quest. Stock TransferItem
    // queues asynchronous GE_TRADE_SELL/BUY; money needs its own durable state.
    if(action){denial=Status::personal_effect_unavailable;return {};}
    return definition;
}
std::optional<Inspection> inspect(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,Status& why){
    why=Status::unavailable;const auto host=gs::verified_host_actor(ticket,witness);const auto* s=host?&host->scope:nullptr;auto view=canonical();if(!s||!view||!g_actor||!callbacks_clear(*g_actor)){
        if(s&&view)why=Status::unsupported_effect;
        return {};
    }
    auto* actor=current_actor(*host,view->context);if(!actor)return {};
    auto contact_match=contact(*actor,view->context,*s);if(!contact_match){why=Status::no_target;return {};}
    why=Status::unsupported_effect;const auto names=available_topics(*g_actor,*contact_match->owner);if(!names||names->empty())return {};
    auto guest_bag=bag(*actor,s),host_bag=bag(*g_actor);if(!guest_bag||!host_bag)return {};
    const auto member=member_supplies(*actor,*s,*guest_bag);
    std::optional<Definition> definition;CGameTask* selected_root=nullptr;
    std::set<std::string> seen;
    for(const auto& name:*names){if(!name.c_str()||!seen.insert(name.c_str()).second)continue;CGameTask* root=nullptr;
        Status denied=Status::unsupported_effect;auto candidate=derive(name,*g_actor,*view,root,member,denied);
        if(denied==Status::personal_effect_unavailable)why=denied;
        else if(denied==Status::missing_member_item&&why==Status::unsupported_effect)why=denied;
        if(candidate){if(definition)return {};definition=std::move(candidate);selected_root=root;}}
    if(!definition||why==Status::personal_effect_unavailable)return {};
    const auto check=gs::verified_host_actor(ticket,witness);if(!check||!guest_story::same_owner_scope(*s,check->scope)||check->actor!=actor)return {};
    // Reconfirm after native callback inspection. No stale/local fallback for
    // required supply or member-owned child identities.
    const auto fresh_bag=bag(*actor,&check->scope);
    if(!fresh_bag||!(guest_bag==fresh_bag)||member!=member_supplies(*actor,check->scope,*fresh_bag)||!(host_bag==bag(*g_actor)))return {};
    const auto fresh_contact=contact(*actor,view->context,*s);if(!fresh_contact||fresh_contact->object!=contact_match->object||fresh_contact->agent!=contact_match->agent)return {};
    typed_stock_quest::Scope proof{view->context,s->peer,s->native_actor,s->native_client,contact_match->object->ID(),contact_match->object->story_id(),contact_match->agent,s->member.player(),
        s->lease_life,s->actor_life,s->scene_life,s->owner_life,contact_match->object,s->actor,s->native_owner,visit_identity(*s)};
    Snapshot snapshot{proof,std::move(*definition),std::move(*view),BagStamp{std::move(*guest_bag),std::move(*host_bag)}};
    if(!valid(snapshot))return {};
    why=Status::offered;return Inspection{std::move(snapshot),g_actor,selected_root};
}
namespace sd=stock_dialogue;namespace tq=typed_stock_quest;
sd::Session& conversation(){static sd::Session session;return session;}
sd::PartySessions& managed_conversations(){static sd::PartySessions slots;return slots;}
// Host-local normal-wire visit binding. No stored admission callback, native
// pointer or peer-supplied graph identifier lives beyond the owner frame.
struct NormalLink{std::uint64_t peer{},token{};std::uint32_t generation{};};
NormalLink& normal(){static NormalLink link;return link;}
void close_normal()noexcept{
    const auto link=normal();normal()={};
    try{if(link.peer&&oxrmp::native::talk_offer_owner()==link.peer&&oxrmp::native::talk_offer().generation==link.generation)
        oxrmp::native::talk_publish_for({},link.peer);}catch(...){}
}
bool publish_normal(const sd::Offer& selected,const std::string& npc){
    const auto* f=conversation().frame();if(!f||oxrmp::native::talk_offer().npc||!valid_dialogue_label(npc,dialogue_name_max))return false;
    DialogueOffer offer{};offer.level=f->scope.context.level;offer.npc=f->scope.agent;offer.dialogue=section_id(f->graph.id.c_str());offer.npc_label=npc;
    std::set<std::uint64_t> ids;for(const auto& option:selected.options){
        const auto id=section_id(option.id.c_str());if(!id||!ids.insert(id).second)return false;
        offer.options.push_back({id,option.label});
    }
    if(!oxrmp::native::talk_publish_for(offer,f->scope.peer))return false;
    const auto live=oxrmp::native::talk_offer();normal()={f->scope.peer,selected.token,live.generation};
    runtime::talk_scene_seen();return true;
}
using ActorReader=decltype(&gs::verified_host_actor);
static_assert(dialogue_view::opening_text_limit==native_guest_dialogue::opening_text_max,
    "Full original opening normalization and signed dialog codec must agree");
struct GraphInspection{sd::Frame frame;CActor* story{};std::map<std::string,CGameTask*> roots;std::string npc;std::optional<std::string> community{};std::string opening{};std::optional<stock_dynamic_hello::View> hello{};std::optional<sd::StaticOpening> opening_variants{};};
// Closed original direct native transfer shapes only. The literal is from
// the fully reviewed local callback, never a peer-provided section string.
struct HandoffSupply{personal::Kind kind;const char* section;};
std::optional<HandoffSupply> handoff_supply(const stock_script_shape::Plan& p){
    if(!p.debit||p.required||p.credit||p.to_contact||(!p.money&&p.money_transfer)||p.money>20000u||
       p.minimum_money||p.info_test||p.info_give||p.absent||p.community_test)return {};
    switch(*p.debit){
    case stock_script_shape::Supply::medkit:return HandoffSupply{personal::Kind::medkit,"medkit"};
    case stock_script_shape::Supply::bandage:return HandoffSupply{personal::Kind::bandage,"bandage"};
    case stock_script_shape::Supply::antirad:return HandoffSupply{personal::Kind::antirad,"antirad"};
    case stock_script_shape::Supply::bread:return HandoffSupply{personal::Kind::bread,"bread"};
    case stock_script_shape::Supply::sausage:return HandoffSupply{personal::Kind::sausage,"kolbasa"};
    case stock_script_shape::Supply::tin:return HandoffSupply{personal::Kind::tin,"conserva"};
    default:return {};
    }
}

// Re-review the entire original direct transfer (and at most its existing
// finite native credit) against the exact retained original definition.
// This neither invokes the Lua prototype nor substitutes a stock item ID.
bool exact_handoff_action(const Definition& d,const std::string& action,const stock_script_shape::Plan& p){
    const auto supply=handoff_supply(p);
    return d.item_payment&&action==d.item_payment->action&&supply&&supply->kind==d.item_payment->plan.kind&&
        bool(p.money)==bool(d.reward)&&(!d.reward||(p.money==d.reward->amount&&p.money_transfer==d.reward->from_contact&&
        !p.to_contact&&!d.reward->to_contact&&d.reward->action==action));
}

struct EffectWindow{
    bool previous=effect_window;
    EffectWindow(){effect_window=true;}
    ~EffectWindow(){effect_window=previous;}
};
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
struct HandoffWindow{
    EffectWindow effect;bool previous=npc_handoff_window;
    HandoffWindow(){npc_handoff_window=true;}
    ~HandoffWindow(){npc_handoff_window=previous;}
};
struct DeferredHandoff{
    Inspection terminal;sd::Frame visit;Gate::Receipt receipt;
    observer_control::Lease lease;native_guest_dialogue::Request request;
    native_guest_dialogue::Contact contact;std::string selected,npc_reply;
    Clock::time_point deadline;std::optional<native_guest_dialogue::Outcome> final{};
    std::unique_ptr<stock_quest::Window::Deferred> fence{};
    bool remote{}; // actual retained transport origin, no stored provider/owner pointer
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    std::optional<stock_shared_turnin::Ticket> shared{};
    std::optional<metadata::InfoRows> shared_before{};
#endif
};
std::optional<DeferredHandoff>& handoff(){static std::optional<DeferredHandoff> pending;return pending;}
#endif

std::optional<bool> graph_predicate(const sd::InfoFlags& known,sd::InfoReads& reads,const std::vector<std::string>& have,const std::vector<std::string>& lacks,
    const std::vector<std::string>& callbacks,const std::optional<Supplies>& member,const Bag& stamped,
    std::optional<std::uint32_t> wallet,const std::optional<std::string>& community,sd::PredicateReads& identities,
    CGameObject* canonical_contact=nullptr,std::string_view stock_topic={},std::string_view stock_phrase={}){
    bool allowed=true;
    for(const auto& flag:have){const auto pass=sd::info_predicate(known,reads,flag,true);if(!pass)return {};if(!*pass)allowed=false;}
    for(const auto& flag:lacks){const auto pass=sd::info_predicate(known,reads,flag,false);if(!pass)return {};if(!*pass)allowed=false;}
    return sd::callback_conjunction(callbacks,allowed,identities,[&](const std::string& callback,std::string& identity)->std::optional<bool>{
        if(!GEnv.ScriptEngine)return {};
        // Every peer is in the same admitted native level. The original
        // CoP level predicate observes that canonical stock level, not the
        // requesting guest's string or an invocation of a loaded callback.
        if(callback=="dialogs.npc_stalker"||callback=="dialogs.npc_bandit"){
            const bool stalker=callback=="dialogs.npc_stalker";
            if(!g_actor||!canonical_contact||!stock_phrase.empty()||
               stock_topic!=(stalker?"about_skadovsk_dialog_stalkers":"about_skadovsk_dialog_bandit"))return {};
            auto* npc=dynamic_cast<CAI_Stalker*>(canonical_contact);
            if(!npc||!stock_dynamic_hello::review(*g_actor,*npc))return {};
            const auto group=npc->CharacterInfo().Community().id();
            if(!group.c_str())return {};
            identity="stock_npc_community:"+std::to_string(npc->ID())+":"+group.c_str();
            return std::string_view(group.c_str())==(stalker?"stalker":"bandit");
        }
        if(sd::world_condition_name(callback)){
            if(!g_pGameLevel||!Level().name().c_str())return {};
            const auto read=stock_level_condition::review(GEnv.ScriptEngine->lua(),callback,Level().name().c_str());
            if(!read)return {}; // never reinterpret a rebound NPC callback as a member-inventory predicate
            identity=read->identity;return read->passed;
        }
        if(sd::surge_condition_name(callback)){
            const auto read=stock_surge_condition::review(GEnv.ScriptEngine->lua(),callback);
            if(!read)return {}; // no guessed sky phase or member callback fallback
            identity=read->identity;return read->passed;
        }
        if(sd::story_life_condition_name(callback)){
            const auto checked=stock_story_life_condition::review(GEnv.ScriptEngine->lua(),callback,[&](std::string_view id){
                return sd::info_predicate(known,reads,std::string(id),true);
            });
            if(!checked)return {};identity=checked->identity;return checked->passed;
        }
        if(sd::alife_condition_name(callback)){
            const auto checked=stock_alife_condition::review(GEnv.ScriptEngine->lua(),callback,[&](std::string_view id){
                const std::string flag(id);return sd::info_predicate(known,reads,flag,true);
            });
            if(!checked)return {}; // unknown helper/simulator is not an absent world flag
            identity="stock_alife_info:"+callback;return *checked;
        }
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(const auto* raid=stock_raid::find(callback)){
            if(!stock_phrase.empty()||stock_topic!=raid->topic||!g_actor||!stock_story_queue_idle(*g_actor))return {};
            const auto id=stock_raid::squad_identity(GEnv.ScriptEngine->lua(),*raid);if(!id)return {};
            const auto passed=stock_raid::result(*raid,*id!=0,[&](std::string_view flag){return sd::info_predicate(known,reads,std::string(flag),true);});
            if(!passed)return {};
            identity=std::string("stock_raid_squad:")+(*id?std::to_string(*id):"absent");return *passed;
        }
        if(const auto* rule=stock_shared_turnin::find(stock_topic)){
            if(!stock_phrase.empty()||callback!=rule->condition||!g_actor||!canonical_contact||!stock_story_queue_idle(*g_actor))return {};
            const auto checked=stock_shared_turnin::inspect(*rule,*g_actor,*canonical_contact);
            if(!checked)return {};
            identity="stock_shared_turnin:"+std::to_string(canonical_contact->ID());
            for(const auto& unit:checked->units)identity+=":"+std::to_string(unit.item_id);
            return true;
        }
#endif
        if(const auto* stock=stock_campaign_custody::find(callback,stock_topic,stock_phrase)){
            if(!canonical_contact||!g_actor||!stock_story_queue_idle(*g_actor))return {};
            const auto checked=stock_campaign_custody::review(GEnv.ScriptEngine->lua(),*stock,*g_actor,*canonical_contact);
            if(!checked||!stock_story_queue_idle(*g_actor))return {};
            identity=checked->identity;return checked->passed;
        }
        if(callback==stock_sokolov_note::callback){
            if(stock_topic!=stock_sokolov_note::topic||!stock_phrase.empty()||!canonical_contact||!g_actor||!stock_story_queue_idle(*g_actor))return {};
            const auto checked=stock_sokolov_note::absent(GEnv.ScriptEngine->lua(),*g_actor,*canonical_contact);
            if(!checked||!stock_story_queue_idle(*g_actor))return {};
            identity="original_sokolov_evacuation_note:"+std::to_string(canonical_contact->ID())+":"+std::to_string(*checked);
            return *checked;
        }
        if(stock_zulus_counter::find(callback)){
            if(!canonical_contact||!g_actor||g_actor->ID()!=0)return {};
            const auto checked=stock_zulus_counter::review(GEnv.ScriptEngine->lua(),callback,stock_topic,stock_phrase,*g_actor,*canonical_contact);
            if(!checked)return {};identity=checked->identity;return checked->passed;
        }
        if(callback==stock_party_recruitment::predicate){
            if(!canonical_contact||!g_actor||g_actor->ID()!=0)return {};
            const auto checked=stock_party_recruitment::review(GEnv.ScriptEngine->lua(),callback,stock_topic,stock_phrase,*g_actor,*canonical_contact);
            if(!checked)return {};identity=checked->identity;return checked->passed;
        }
        if(stock_faction_dialogue::find(callback)){
            if(!canonical_contact||!g_actor||g_actor->ID()!=0)return {};
            const auto checked=stock_faction_dialogue::review(GEnv.ScriptEngine->lua(),callback,stock_topic,stock_phrase,*g_actor,*canonical_contact);
            if(!checked)return {};identity=checked->identity;return checked->passed;
        }
        if(sd::actor_wallet_condition_name(callback)){
            if(!g_actor||g_actor->ID()!=0||!g_actor->OXRMP_ExistingLuaGameObject())return {};
            const auto checked=stock_actor_wallet_condition::review(GEnv.ScriptEngine->lua(),callback,
                g_actor->OXRMP_ExistingLuaGameObject(),[&](std::uint32_t threshold){
                    return verified_money_at_least(stamped,wallet,threshold);
                });
            if(!checked)return {}; // unknown proof is neither enough nor insufficient cash
            identity="stock_actor_wallet:"+callback;return *checked;
        }
        const auto checked=stock_script_shape::review(GEnv.ScriptEngine->lua(),callback,stock_script_shape::Role::dialogue_condition);
        if(!checked||checked->debit||checked->credit||checked->money||checked->money_transfer||checked->to_contact||checked->info_give||
           unsigned(bool(checked->required))+unsigned(bool(checked->minimum_money))+unsigned(bool(checked->info_test))+
           unsigned(bool(checked->absent))+unsigned(bool(checked->community_test))!=1)return {};
        if(checked->info_test){
            const auto& source=*checked->info_test;
            const auto pass=sd::info_predicate(known,reads,source.id,source.expects_present());
            if(!pass)return {};
            identity=source.identity();
            return *pass;
        }
        if(checked->minimum_money){
            const auto enough=verified_money_at_least(stamped,wallet,*checked->minimum_money);
            if(!enough)return {}; // unknown source is not an insufficient balance
            identity="money_at_least="+std::to_string(*checked->minimum_money);
            return *enough;
        }
        if(checked->community_test){
            const auto read=stock_script_shape::community_read(*checked->community_test,community);
            if(!read)return {};
            identity=read->identity;return read->passed;
        }
        if(checked->absent){
            if(!member||!verified_supply_bag(stamped))return {};
            identity="absent="+std::string(stock_script_shape::section(*checked->absent));
            return member->count(*checked->absent)==0;
        }
        if(!member)return {};
        identity=std::string(stock_script_shape::section(*checked->required));
        return member->count(*checked->required)!=0;
    });
}
// Only exact native managed member and stock NPC, idle as native talk owners:
// neither can be in a separate host dialogue. Verify the menu pointer even
// when hidden since the stock StopTalk method reads it unconditionally in SP.
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
std::optional<std::uint32_t> read_managed_wallet(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,
    const Scope& scope,const personal::State& state){
    return remote_bag_read?personal_currency::native::managed_wallet_observed(ticket,witness,scope,state,*remote_bag_read):
        personal_currency::native::managed_wallet(ticket,witness,scope,state);
}
#endif
bool stock_close_idle(CActor& actor,const Contact& c){
    auto* ui=smart_cast<CUIGameSP*>(CurrentGameUI());
    return g_actor&&g_actor!=&actor&&c.object&&c.object!=g_actor&&typeid(actor)==typeid(CActor)&&
        typeid(*c.object)==typeid(CAI_Stalker)&&c.owner&&c.owner==smart_cast<CInventoryOwner*>(c.object)&&
        ui&&ui->TalkMenu&&!ui->TalkMenu->IsShown()&&!ui->TopInputReceiver()&&
        !g_actor->IsTalking()&&!g_actor->GetTalkPartner()&&!actor.IsTalking()&&!actor.GetTalkPartner()&&
        !c.owner->IsTalking()&&!c.owner->GetTalkPartner();
}
// Verify the installed original campaign task manager and complete regional
// task tables. Its own next update selects the marker/title or terminal
// outcome; a dialogue receipt is never an invented objective or payout.
bool registry_task_sources_installed()noexcept{
    try{
        if(!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||
           !original_surge_task::cop_resource("$game_scripts$","task_objects.script",stock_task_party::objects_pin))return false;
        for(const auto& dep:stock_task_party::dependencies)
            if(!original_surge_task::cop_resource(dep.alias,dep.path,dep.pin))return false;
        return true;
    }catch(...){return false;}
}
bool registry_xml_installed(std::string_view path)noexcept{
    try{
        const auto* source=stock_registry_xml::source(path);
        return source&&symbolic_info_mode()&&xr_FS&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan)&&
            original_surge_task::cop_resource("$game_config$",source->path,source->pin);
    }catch(...){return false;}
}
std::optional<std::set<std::string>> registry_paid_completion_flags(){
    try{
        std::set<std::string> out;unsigned observed=0;
        for(const auto& dep:stock_task_party::dependencies){
            const std::string_view path=dep.path;
            if(path!="misc\\tm_zaton.ltx"&&path!="misc\\tm_jupiter.ltx"&&path!="misc\\tm_pripyat.ltx")continue;
            const auto text=stock_dynamic_reward::detail::mounted_current(dep.alias,dep.path,dep.pin);if(!text)return {};
            const auto flags=stock_registry_xml::paid_completion_flags(*text);
            out.insert(flags.begin(),flags.end());
            // A removed negative condition can also settle a stock paid
            // task. Fence it before admitting any grouped story mutation.
            const auto removals=stock_registry_xml::paid_removal_flags(*text);
            out.insert(removals.begin(),removals.end());++observed;
        }
        if(observed==3)return out;
        return {};
    }catch(...){return {};}
}
std::optional<GraphInspection> inspect_graph(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,ActorReader read_actor,const std::string* topic=nullptr,std::vector<sd::Frame>* other_topics=nullptr,
    const sd::Graph* resume_graph=nullptr,const std::set<std::string>* resumed_gives=nullptr){
    // Only the already-owned, exact active original topic may be resumed.
    // Initial catalogue selection still requires every stock predicate.
    if(bool(resume_graph)!=bool(resumed_gives)||(resume_graph&&(!topic||*topic!=resume_graph->id||resumed_gives->empty()||!sd::stageable_topic(*resume_graph))))return {};
    const auto host=read_actor(ticket,witness);const auto* s=host?&host->scope:nullptr;auto view=canonical();if(!s||!view||!g_actor||!story_callbacks_readable(*g_actor))return {};
    auto* actor=current_actor(*host,view->context);if(!actor)return {};
    const auto contact_match=contact(*actor,view->context,*s,script_read_window(*s));if(!contact_match)return {};
    const auto npc_label=dialogue_view::label(contact_match->owner->Name(),dialogue_hud::russian(),dialogue_name_max);if(npc_label.empty())return {};
    const auto known=canonical_info(*g_actor);if(!known)return {};
    auto names=available_topics(*g_actor,*contact_match->owner);if(!names)return {};
    const bool zulus_resume=script_read_window(*s)&&remote_dialogue_receipt&&
        stock_route_autosave::zulus_resume_ready(*s,*contact_match->object,*remote_dialogue_receipt);
    if(zulus_resume){
        if(topic&&*topic!=stock_route_autosave::zulus_topic)return {};
        names->clear();names->emplace_back(stock_route_autosave::zulus_topic.data());
    }
    // Vanilla NPC-start dialogue is chosen by its live AI manager, not
    // CharacterInfo.ActorDialogs. Admit only the exact authored
    // starters; a real current starter precedes the ordinary topic menu.
    const auto start_dialog=[&]()->std::optional<std::string>{
        if(!s->managed||!script_read_window(*s)||!g_pGameLevel||!Level().name().c_str()||
           typeid(*contact_match->object)!=typeid(CAI_Stalker)||!stock_story_queue_idle(*g_actor))return {};
        const auto& info=contact_match->owner->CharacterInfo();
        const auto profile=info.OXRMP_SpecificCharacterId();const auto group=info.Community().id();
        if(!profile.c_str()||!group.c_str())return {};
        auto* matched=dynamic_cast<CAI_Stalker*>(contact_match->object);if(!matched)return {};
        const auto actual=matched->GetStartDialog();if(!actual.c_str())return {};
        // Inspect only the live AI-selected original greeting. A passive
        // later visit falls through to simple_opening. No client chooses
        // this ID, reply, flag, or branch and preview performs no write.
        if(const auto* rule=sd::intro_rule(actual.c_str())){
            if(contact_match->script!=rule->person||contact_match->simulation||rule->profile!=profile.c_str()||
               rule->faction!=group.c_str()||rule->level!=Level().name().c_str())return {};
            const auto* src=unique<CPhraseDialog>(actual);if(!src||!src->_xml)return {};
            auto& xml=*src->_xml;RestoreXmlRoot restore{xml,xml.GetLocalRoot()};
            if(stock_registry_xml::source(xml.m_xml_file_name)!=&stock_registry_xml::sources[rule->source]||!registry_xml_installed(xml.m_xml_file_name))return {};
            const auto graph=metadata::dialogue_graph_xml(xml,xml.NavigateToNode(xml.GetRoot(),"dialog",src->pos_in_file),actual.c_str(),true);
            if(!graph||!sd::intro_shape(*graph))return {};
            CPhraseDialog loaded;loaded.Load(actual);if(!metadata::loaded_graph(loaded,*graph))return {};
            const auto* terminal=sd::intro_terminal(*graph,sd::intro_eligible(*graph,*known));
            if(!terminal||known->count(terminal->info)||!current_story_source(terminal->info))return {};
            return std::string(actual.c_str());
        }
        if(contact_match->script!=script_dialogue::Person::kovalsky||std::strcmp(Level().name().c_str(),"pripyat")||
           std::strcmp(profile.c_str(),stock_kovalsky::profile)||std::strcmp(group.c_str(),"army")||!stock_pripyat_start::topic(actual.c_str()))return {};
        return std::string(actual.c_str());
    };
    // Resolve the exact active endgame NPC starter BEFORE the passive
    // greeting filter. It has original member choices/automatic effects,
    // so the read-only simple_opening lane must never be its prerequisite.
    const auto start=start_dialog();
    // A remote guest must not skip the stock AI-selected introduction.
    // These exact original graphs have a unique terminal greeting under
    // canonical info and level reads. Any selected effect or unknown
    // mandatory story override refuses the entire visit.
    const auto simple_opening=[&]()->std::optional<sd::StaticOpening>{
        const auto* rule=script_dialogue::rule(contact_match->script);
        const bool generic=script_dialogue::is_generic(contact_match->script);
        if((!rule&&!generic)||!script_read_window(*s)||!stock_story_queue_idle(*g_actor)||!Level().name().c_str())return {};
        auto* npc=dynamic_cast<CAI_Stalker*>(contact_match->object);if(!npc)return {};
        const auto start_name=npc->GetStartDialog();
        // Empty start leads to the real dynamic hello_dialog (including
        // wounded NPC and simulation actions). Never skip it, synthesize
        // a greeting or run its arbitrary Lua as the guest.
        if(!start_name.c_str()||!start_name.size()||(rule&&start_name!=rule->start))return {};
        if(generic&&stock_route_autosave::zulus_start==start_name.c_str()&&stock_route_autosave::zulus_finished_opening(*npc)){
            const auto translated=StringTable().translate("jup_b15_zulus_about_dialog_21");
            const auto line=dialogue_view::opening_label(translated.c_str(),dialogue_hud::russian());
            if(!valid_dialogue_label(line,native_guest_dialogue::opening_text_max))return {};
            return sd::StaticOpening{{{std::string(stock_route_autosave::zulus_start)+":21",line}},0};
        }
        const auto* source=unique<CPhraseDialog>(start_name);if(!source||!source->_xml)return {};
        auto& xml=*source->_xml;RestoreXmlRoot restore{xml,xml.GetLocalRoot()};
        const auto* intro=sd::intro_rule(start_name.c_str());
        if(intro){
            const auto profile=npc->CharacterInfo().OXRMP_SpecificCharacterId();const auto faction=npc->CharacterInfo().Community().id();
            if(contact_match->script!=intro->person||contact_match->simulation||!profile.c_str()||!faction.c_str()||
               intro->profile!=profile.c_str()||intro->faction!=faction.c_str()||intro->level!=Level().name().c_str()||
               stock_registry_xml::source(xml.m_xml_file_name)!=&stock_registry_xml::sources[intro->source])return {};
        }
        const bool source_opening=generic||intro;
        if(source_opening&&!registry_xml_installed(xml.m_xml_file_name))return {};
        const auto graph=metadata::dialogue_graph_xml(xml,xml.NavigateToNode(xml.GetRoot(),"dialog",source->pos_in_file),start_name.c_str(),source_opening);
        if(!graph||(source_opening?!sd::source_opening_roles(*graph):!sd::registry_start_graph(*graph)))return {};
        CPhraseDialog actual;actual.Load(start_name);if(!metadata::loaded_graph(actual,*graph))return {};
        sd::InfoReads reads;std::set<std::string> eligible;
        std::map<std::string,bool> world;
        std::optional<std::string> relation_state;
        const auto check_world=[&](std::string_view phrase,const std::string& callback)->std::optional<bool>{
            auto found=world.find(callback);
            if(found==world.end()){
                if(const auto* faction=stock_faction_dialogue::find(callback);generic&&faction&&stock_faction_dialogue::allows_start(*faction,graph->id,phrase)){
                    const auto checked=stock_faction_dialogue::review(GEnv.ScriptEngine->lua(),callback,graph->id,phrase,*g_actor,*npc);
                    if(!checked)return {};
                    const auto prefix="stock_relation:"+callback+":npc="+std::to_string(npc->ID())+":canonical=";
                    if(checked->identity.compare(0,prefix.size(),prefix)!=0)return {};
                    const auto state=checked->identity.substr(prefix.size());
                    if((state!="0"&&state!="1"&&state!="2")||(relation_state&&*relation_state!=state))return {};
                    relation_state=state;return world.emplace(callback,checked->passed).first->second;
                }
                if(generic&&graph->id==stock_route_autosave::pilot_start&&sd::surge_condition_name(callback)){
                    const auto surge=stock_surge_condition::review(GEnv.ScriptEngine->lua(),callback);
                    if(!surge)return {};return world.emplace(callback,surge->passed).first->second;
                }
                const auto checked=stock_level_condition::review(GEnv.ScriptEngine->lua(),callback,rule?rule->level:Level().name().c_str());
                if(!checked)return {};found=world.emplace(callback,checked->passed).first;
            }
            return found->second;
        };
        // Topic-level predicates belong to the same actual start dialogue.
        for(const auto& flag:graph->have){const auto pass=sd::info_predicate(*known,reads,flag,true);if(!pass||!*pass)return {};}
        for(const auto& flag:graph->lacks){const auto pass=sd::info_predicate(*known,reads,flag,false);if(!pass||!*pass)return {};}
        for(const auto& callback:graph->conditions){const auto pass=check_world("",callback);if(!pass||!*pass)return {};}
        for(const auto& n:graph->nodes){
            bool pass=true;
            for(const auto& flag:n.have){const auto value=sd::info_predicate(*known,reads,flag,true);if(!value)return {};pass=pass&&*value;}
            for(const auto& flag:n.lacks){const auto value=sd::info_predicate(*known,reads,flag,false);if(!value)return {};pass=pass&&*value;}
            for(const auto& callback:n.conditions){const auto value=check_world(n.id,callback);if(!value)return {};pass=pass&&*value;}
            if(pass)eligible.insert(n.id);
        }
        const auto line_for=[&](const sd::Node& node)->std::optional<std::pair<std::string,std::string>>{
            if(!eligible.count(node.id)||node.text.empty()||!node.next.empty()||sd::info_effect(node)||!node.action.empty()||node.finalizer)return {};
            const auto translated=StringTable().translate(node.text.c_str());
            const auto line=dialogue_view::opening_label(translated.c_str(),dialogue_hud::russian());
            if(!translated.c_str()||!valid_dialogue_label(line,native_guest_dialogue::opening_text_max))return {};
            return std::make_pair(graph->id+":"+node.id,line);
        };
        unsigned dummy_draws=0;
        const auto* chosen=graph->get("0");
        for(std::size_t hops=0;hops<graph->nodes.size()&&chosen&&chosen->text.empty();++hops){
            const auto profile=npc->CharacterInfo().OXRMP_SpecificCharacterId();
            // Original guide repeats its already-owned canonical flag on
            // every visit to Pripyat. Read the actual stock no-op only
            // when host already met him; never grant it from this preview.
            const bool earned_guide=generic&&profile.c_str()&&stock_route_autosave::route_profile==profile.c_str()&&
                graph->id=="jup_b43_stalker_assistant_pripyat_start"&&chosen->id=="1"&&
                chosen->info==stock_route_autosave::remote_known&&chosen->more_info.empty()&&chosen->disable.empty()&&
                known->count(chosen->info)&&current_story_source(chosen->info).has_value();
            if(!eligible.count(chosen->id)||(sd::info_effect(*chosen)&&!earned_guide)||!chosen->action.empty()||chosen->finalizer)return {};
            const auto next=sd::opening_successors(*graph,*chosen,eligible);if(!next)return {};
            if(next->size()>1){
                // The exact loaded native adjacency and stock equal-goodwill
                // sort determine the RNG's real candidate order, not the
                // XML map iteration or a synthesized alternative.
                const auto* vertex=actual.get_sd()->m_PhraseGraph.vertex(chosen->id.c_str());if(!vertex)return {};
                PHRASE_VECTOR candidates;
                for(const auto& edge:vertex->edges()){
                    const auto* id=edge.vertex_id().c_str();
                    if(!id||!eligible.count(id))continue;
                    const auto* v=actual.get_sd()->m_PhraseGraph.vertex(id);
                    if(!v||!v->data()||v->data()->GoodwillLevel()!=-10000)return {};
                    candidates.push_back(v->data());
                }
                if(candidates.size()!=next->size())return {};
                std::sort(candidates.begin(),candidates.end(),[](const CPhrase* left,const CPhrase* right){return left->GoodwillLevel()>right->GoodwillLevel();});
                sd::StaticOpening variants{{},dummy_draws};
                for(const auto* phrase:candidates){
                    const auto* node=graph->get(phrase->GetID().c_str());if(!node)return {};
                    const auto line=line_for(*node);if(!line)return {};
                    variants.lines.push_back(*line);
                }
                return variants;
            }
            chosen=graph->get(next->front());
            if(chosen&&chosen->text.empty())++dummy_draws;
        }
        const auto line=chosen?line_for(*chosen):std::nullopt;
        return line?std::optional<sd::StaticOpening>(sd::StaticOpening{{*line},dummy_draws}):std::nullopt;
    };
    const auto registry_opening=(zulus_resume||start)?std::optional<sd::StaticOpening>{}:simple_opening();
    const auto original_hello=[&]()->std::optional<stock_dynamic_hello::View>{
        if(!script_dialogue::is_generic(contact_match->script)||!script_read_window(*s)||!stock_story_queue_idle(*g_actor))return {};
        auto* npc=dynamic_cast<CAI_Stalker*>(contact_match->object);
        if(!npc||typeid(*npc)!=typeid(CAI_Stalker))return {};
        const auto start=npc->GetStartDialog();
        if(start.c_str()&&start!="hello_dialog")return {}; // never override a mandatory named NPC starter
        const auto* src=unique<CPhraseDialog>("hello_dialog");if(!src||!src->_xml)return {};
        auto& xml=*src->_xml;RestoreXmlRoot restore{xml,xml.GetLocalRoot()};
        if(stock_registry_xml::source(xml.m_xml_file_name)!=&stock_registry_xml::sources[0]||!registry_xml_installed(xml.m_xml_file_name))return {};
        const auto node=xml.NavigateToNode(xml.GetRoot(),"dialog",src->pos_in_file);
        if(!node||!metadata::same_text(xml.ReadAttrib(node,"id",nullptr),"hello_dialog")||xml.GetNodesNum(node,"init_func")!=1||
           !metadata::same_text(xml.Read(node,"init_func",0,nullptr),"dialog_manager.init_hello_dialogs")||
           !metadata::absent(xml,node,{"phrase_list","action","precondition","has_info","dont_has_info","give_info","disable_info","script_text"}))return {};
        return stock_dynamic_hello::review(*g_actor,*npc);
    };
    const auto hello=(registry_opening||zulus_resume||start)?std::optional<stock_dynamic_hello::View>{}:original_hello();
    if(contact_match->script!=script_dialogue::Person::none&&!registry_opening&&!hello&&!zulus_resume&&!start)return {};
    bool evacuation_greeting_complete=false;
    std::string passive_opening;
    if(start){
        if(!stock_story_queue_idle(*g_actor))return {};
        // Once the original ready flag is earned, its special NPC greeting
        // is the conditional dummy 0 -> 1 -> spoken terminal 12, with no
        // effect. Only after proving that installed native graph may we
        // return to the original actor topic catalogue. Never replay it.
        if(*start==stock_pripyat_start::evacuation&&known->count(stock_pripyat_start::ready)){
            if(!known->count(stock_pripyat_start::instructions))return {};
            const auto* source=unique<CPhraseDialog>(start->c_str());if(!source||!source->_xml)return {};
            auto& xml=*source->_xml;RestoreXmlRoot restore{xml,xml.GetLocalRoot()};
            const auto graph=metadata::dialogue_graph_xml(xml,xml.NavigateToNode(xml.GetRoot(),"dialog",source->pos_in_file),*start);
            if(!graph)return {};CPhraseDialog actual;actual.Load(start->c_str());if(!metadata::loaded_graph(actual,*graph))return {};
            const auto* line=graph->get("12");if(!line||line->text.empty()||sd::info_effect(*line)||!line->action.empty())return {};
            const auto translation=StringTable().translate(line->text.c_str());
            passive_opening=dialogue_view::opening_label(translation.c_str(),dialogue_hud::russian());
            if(!valid_dialogue_label(passive_opening,native_guest_dialogue::opening_text_max))return {};
            evacuation_greeting_complete=true;
        }else{
            if(topic&&*topic!=*start)return {};
            names->clear();names->emplace_back(start->c_str());
        }
    }
    if(names->empty())return {};
    const auto gb=bag(*actor,s),hb=bag(*g_actor);if(!gb||!hb)return {};
    const auto member=member_supplies(*actor,*s,*gb);
    const auto community=managed_member_community(*host);
    const tq::Scope proof{view->context,s->peer,s->native_actor,s->native_client,contact_match->object->ID(),contact_match->object->story_id(),contact_match->agent,s->member.player(),
        s->lease_life,s->actor_life,s->scene_life,s->owner_life,contact_match->object,s->actor,s->native_owner,visit_identity(*s),contact_match->script,contact_match->registry_identity};
    std::optional<NpcBalance> npc_cash;std::optional<std::uint32_t> wallet;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    if(s->managed){
        if(proof.script==script_dialogue::Person::none||proof.script==script_dialogue::Person::vano)
            npc_cash=personal_currency::native::managed_npc_balance(ticket,witness,*s,proof);
        if(gb->custody)wallet=read_managed_wallet(ticket,witness,*s,*gb->custody);
    }
#endif
    static_assert(sd::topic_offer_limit==native_guest_dialogue::max_options);
    std::optional<GraphInspection> result;std::vector<GraphInspection> departure_routes,passive_hubs,story_inquiries;
    std::set<std::string> seen,hub_labels,inquiry_labels;
    std::map<const CUIXml*,bool> source_pins;std::optional<bool> task_sources;
    std::optional<std::set<std::string>> paid_flags;
    const auto task_sources_match=[&]{
        if(!task_sources)task_sources=registry_task_sources_installed();
        return *task_sources;
    };
    for(const auto& name:*names){
        if(!name.c_str()||!seen.insert(name.c_str()).second||(topic&&*topic!=name.c_str()))continue;
        const auto* source=unique<CPhraseDialog>(name);if(!source||!source->_xml)continue;
        auto& xml=*source->_xml;RestoreXmlRoot restore{xml,xml.GetLocalRoot()};
        if(stock_route_autosave::remote_route(name.c_str())){
            const auto* terms=stock_route_autosave::fare(name.c_str(),known->count(std::string(stock_route_autosave::pilot_maps))!=0);
            const bool zulus=std::string_view(name.c_str())==stock_route_autosave::zulus_topic;
            // Dedicated genuine free departure: display original localized
            // lines only. The stock save + silent terminal helper are not
            // treated as a synthetic passive graph or generic info write.
            if(resume_graph||!script_read_window(*s)||!stock_close_idle(*actor,*contact_match)||
               (terms&&(!remote_wallet_read||!gb->wallet_settlement||!wallet||!stock_route_autosave::funded(*terms,*wallet))))continue;
            const auto zulus_branch=zulus&&!zulus_resume?stock_route_autosave::zulus_branch(*contact_match->object):std::optional<bool>{};
            if(zulus?(!zulus_resume&&!zulus_branch):!stock_route_autosave::remote_available(*contact_match->object,name.c_str(),wallet))continue;
            sd::Graph graph{std::string(name.c_str()),"",0,{},{},{},{}};
            bool labels=true;std::set<std::string> eligible;
            std::vector<const char*> actual_ids=terms?std::vector<const char*>{"0",terms->offer,terms->choose,terms->decline}:zulus&&!zulus_resume?std::vector<const char*>{"0"}:std::vector<const char*>{"0","1","11","12"};
            if(terms&&terms->decline_reply)actual_ids.push_back(terms->decline_reply);
            for(const auto* id:actual_ids){
                auto key=graph.id+"_"+id;const auto text=StringTable().translate(key.c_str());
                auto label=dialogue_view::label(text.c_str(),dialogue_hud::russian(),dialogue_label_max);
                if(!text.c_str()||text==key.c_str()||!valid_dialogue_label(label)){labels=false;break;}
                const std::string_view row=id;
                graph.nodes.push_back({id,std::move(key),std::move(label),{},{},{},"",terms?sd::fare_edges(*terms,row):row=="0"&&(!zulus||zulus_resume)?sd::Strings{"1"}:row=="1"?sd::Strings{"11","12"}:sd::Strings{},false});
                eligible.insert(id);
            }
            if(!labels)continue;
            sd::Frame frame{proof,std::move(graph),*view,{*gb,*hb,npc_cash},std::move(eligible),{},{},npc_label};
            frame.registry_source=xml.m_xml_file_name;frame.stock_remote_route=true;frame.zulus_after_save=zulus&&zulus_resume;frame.zulus_full_crew=zulus_branch.value_or(false);
            if(sd::valid(frame)&&(other_topics||topic))departure_routes.push_back({std::move(frame),g_actor,{},npc_label,community});
            continue;
        }
        if(const auto* inquiry=stock_quest_inquiry::find(name.c_str())){
            namespace qi=stock_quest_inquiry;
            // Whole original static graph, not a per-quest replacement.
            // Unsupported action/item predicates and any still-eligible
            // original info-writing NPC reply exclude that question.
            if(!contact_match->simulation||resume_graph||!script_read_window(*s)||!stock_story_queue_idle(*g_actor)||
               stock_registry_xml::source(xml.m_xml_file_name)!=&stock_registry_xml::sources[0]||
               !registry_xml_installed(xml.m_xml_file_name))continue;
            auto* npc=dynamic_cast<CAI_Stalker*>(contact_match->object);if(!npc)continue;
            const auto group=npc->CharacterInfo().Community().id();
            if(!group.c_str()||std::string_view(group.c_str())!=inquiry->community)continue;
            auto graph=metadata::dialogue_graph_xml(xml,xml.NavigateToNode(xml.GetRoot(),"dialog",source->pos_in_file),name.c_str());
            if(!graph||!sd::inquiry_roles(*graph))continue;
            // Original phrase_list loader has no dynamic init or callbacks.
            CPhraseDialog actual;actual.Load(name);if(!metadata::loaded_graph(actual,*graph))continue;
            const auto checked=qi::native::review(*g_actor,*npc,*inquiry);
            if(!checked.cache||!qi::valid(*checked.cache))continue;
            bool labels_ok=true;for(auto& node:graph->nodes){
                const auto label=stock_universal::native::label(node.text);if(!label){labels_ok=false;break;}node.label=*label;
            }
            if(!labels_ok)continue;
            const auto* data=actual.get_sd();const auto* hub=data?data->m_PhraseGraph.vertex("1"):nullptr;
            if(!hub)continue;
            qi::Read read{data,*checked.cache,{},qi::native::terrain(*npc)};
            sd::Frame frame{proof,std::move(*graph),*view,{*gb,*hb,npc_cash},{"0","1","98"},{},{},npc_label};
            frame.registry_source=xml.m_xml_file_name;
            for(const auto& edge:hub->edges()){
                const auto* qid=edge.vertex_id().c_str();if(!qid||!qi::available(read.cache,qid))continue;
                const auto* q=frame.graph.get(qid);if(!q)continue;
                sd::InfoReads flags;sd::ReviewedConditions reviewed;
                const auto permit=[&](const sd::Node& node)->std::optional<bool>{
                    sd::Strings callbacks;bool terrain_ok=true;
                    for(const auto& callback:node.conditions){
                        if(std::string_view(callback)==qi::disabled){if(node.id!=q->id)return {};continue;}
                        if(const auto* rule=qi::terrain_rule(callback)){
                            const auto pass=qi::terrain_pass(*rule,read.terrain);if(!pass)return {};
                            terrain_ok=terrain_ok&&*pass;continue;
                        }
                        if(!sd::shared_world_condition_name(callback))return {};
                        callbacks.push_back(callback);
                    }
                    sd::PredicateReads evidence;
                    const auto pass=graph_predicate(*known,flags,node.have,node.lacks,callbacks,member,*gb,wallet,community,evidence,contact_match->object,frame.graph.id,node.id);
                    if(pass&&!evidence.empty())reviewed.emplace(node.id,std::move(evidence));
                    return pass?std::optional<bool>(*pass&&terrain_ok):std::nullopt;
                };
                const auto allowed=permit(*q);if(!allowed||!*allowed)continue;
                const auto* vertex=data->m_PhraseGraph.vertex(qid);if(!vertex)continue;
                PHRASE_VECTOR replies;bool safe=true;
                for(const auto& next:vertex->edges()){
                    const auto* rid=next.vertex_id().c_str();const auto* reply=rid?frame.graph.get(rid):nullptr;
                    const auto* actual_reply=rid?data->m_PhraseGraph.vertex(rid):nullptr;
                    if(!reply||!actual_reply||!actual_reply->data()){safe=false;break;}
                    const auto test=permit(*reply);if(!test){safe=false;break;}
                    if(*test){
                        if(sd::info_effect(*reply)||!reply->action.empty()||!reply->next.empty()){safe=false;break;}
                        replies.push_back(actual_reply->data());
                    }
                }
                if(!safe||replies.empty())continue;
                std::sort(replies.begin(),replies.end(),[](const CPhrase* a,const CPhrase* b){return a->GoodwillLevel()>b->GoodwillLevel();});
                qi::Question question;question.id=qid;
                for(const auto* reply:replies)question.replies.emplace_back(reply->GetID().c_str());
                // Keep one genuine exit row. The next original inquiry can
                // expose remaining eligible questions after the selected
                // stock disabled-phrase cell has been written.
                if(read.questions.size()>=sd::topic_offer_limit-1)break;
                for(const auto& [id,value]:flags){
                    const auto inserted=frame.info_reads.emplace(id,value);if(!inserted.second&&inserted.first->second!=value){safe=false;break;}
                }
                if(!safe)break;
                frame.reviewed.insert(reviewed.begin(),reviewed.end());
                frame.eligible.insert(question.id);frame.eligible.insert(question.replies.begin(),question.replies.end());
                read.questions.push_back(std::move(question));
            }
            frame.inquiry=std::move(read);
            if(sd::valid(frame)&&(other_topics||topic))story_inquiries.push_back({std::move(frame),g_actor,{},npc_label,community});
            continue; // never generic-execute any original inquiry action
        }
        if(name=="dm_universal_dialog"&&contact_match->simulation&&script_read_window(*s)){
            if(resume_graph||!stock_story_queue_idle(*g_actor)||stock_registry_xml::source(xml.m_xml_file_name)!=&stock_registry_xml::sources[0]||
               !registry_xml_installed(xml.m_xml_file_name))continue;
            const auto node=xml.NavigateToNode(xml.GetRoot(),"dialog",source->pos_in_file);
            if(!node||!metadata::same_text(xml.ReadAttrib(node,"id",nullptr),"dm_universal_dialog")||
               xml.ReadAttribInt(node,"priority",0)||xml.GetNodesNum(node,"precondition")!=1||
               !metadata::same_text(xml.Read(node,"precondition",0,nullptr),"dialog_manager.uni_dialog_precond")||
               xml.GetNodesNum(node,"init_func")!=1||!metadata::same_text(xml.Read(node,"init_func",0,nullptr),"dialog_manager.init_new_dialog")||
               !metadata::absent(xml,node,{"caption","phrase_list","action","has_info","dont_has_info","give_info","disable_info","script_text"}))continue;
            auto* npc=dynamic_cast<CAI_Stalker*>(contact_match->object);
            const auto info=stock_universal::native::observed_flags(*known);if(!npc||!info)continue;
            const auto actual=stock_universal::native::review(*g_actor,*npc,*info);if(!actual.read)continue;
            const auto& u=*actual.read;const auto open=stock_universal::native::label("dm_universal_actor_start");if(!open)continue;
            // Host-local display projection of actual source
            // categories only. Every question and reply ID comes from the
            // verified full 195-vertex native stock graph. No replacement
            // native graph, arbitrary Lua, invented flags or quest grants.
            sd::Strings choices;for(const auto& q:u.questions)choices.push_back(q.id);choices.push_back(u.exit_id);
            sd::Graph graph{"dm_universal_dialog","",0,{},{},{"dialog_manager.uni_dialog_precond"},{
                {"0","dm_universal_actor_start",*open,{},{},{},"",{u.npc_id},false},
                {u.npc_id,"dm_universal_npc_start_"+std::to_string(unsigned(u.npc_id.front()-'1')),u.npc_label,{},{},{},"",choices,false}
            }};
            for(const auto& q:u.questions){
                const std::string kind=stock_universal::name(q.category);
                graph.nodes.push_back({q.id,"dm_"+kind+"_general",q.label,{},{},{},"",{},false,"dialog_manager.fill_priority_"+kind+"_table"});
            }
            graph.nodes.push_back({u.exit_id,"dm_universal_actor_exit",u.exit_label,{},{},{},"",{},false});
            sd::Frame frame{proof,std::move(graph),*view,{*gb,*hb,npc_cash},{},{},{},npc_label};
            for(const auto& n:frame.graph.nodes)frame.eligible.insert(n.id);
            frame.registry_source=xml.m_xml_file_name;frame.universal=u;
            if(sd::valid(frame)&&(other_topics||topic))passive_hubs.push_back({std::move(frame),g_actor,{},npc_label,community});
            continue; // never dispatch original dynamic init callbacks during a preview
        }
        if(name=="actor_break_dialog"&&script_dialogue::is_generic(proof.script)&&script_read_window(*s)){
            if(resume_graph||!stock_story_queue_idle(*g_actor)||!stock_close_idle(*actor,*contact_match)||
               !stock_script_shape::stock_close_pair(GEnv.ScriptEngine->lua(),"dialogs.break_dialog")||
               stock_registry_xml::source(xml.m_xml_file_name)!=&stock_registry_xml::sources[0]||!registry_xml_installed(xml.m_xml_file_name))continue;
            const auto actual=stock_farewell::from_source(xml,xml.NavigateToNode(xml.GetRoot(),"dialog",source->pos_in_file));
            if(!actual)continue;
            const auto key=sd::farewell_key(actual->seed);
            const auto text=StringTable().translate(key.data());
            if(!text.c_str()||text==key.data())continue;
            const auto line=dialogue_view::label(text.c_str(),dialogue_hud::russian(),dialogue_label_max);
            sd::Graph graph{"actor_break_dialog","",-5,{},{},{},{{"0","actor_break_dialog_0",line,{},{},{},"",{},true,"dialogs.break_dialog"}}};
            sd::Frame frame{proof,std::move(graph),*view,{*gb,*hb,npc_cash},{"0"},{},{},npc_label};
            frame.registry_source=xml.m_xml_file_name;frame.passive_closes={{"0",true}};frame.farewell=actual;
            if(sd::valid(frame)&&(!topic||*topic=="actor_break_dialog")&&(other_topics||topic))
                passive_hubs.push_back({std::move(frame),g_actor,{},npc_label,community});
            continue; // no unreviewed dynamic text, action or default greeting
        }
        const bool intro_start=start&&*start==name.c_str()&&sd::intro_rule(name.c_str());
        auto graph=metadata::dialogue_graph_xml(xml,xml.NavigateToNode(xml.GetRoot(),"dialog",source->pos_in_file),name.c_str(),intro_start);
        if(!graph)continue;
        if(contact_match->simulation&&!sd::simulation_skadovsk_topic(*graph))continue;
        bool source_derived=false;
        if(proof.script!=script_dialogue::Person::none){
            if(sd::registry_topic(proof.script,*graph)){
                if(sd::registry_effect_topic(proof.script,*graph)&&!task_sources_match())continue;
            }else{
                // Known exact legacy rules still require their more specific
                // task/branch witnesses. Everything else is source-derived,
                // using the live NPC's real available_topics result.
                if(script_dialogue::commit_rule(proof.script,graph->id)||!sd::registry_source_topic(*graph))continue;
                auto pin=source_pins.find(&xml);
                if(pin==source_pins.end())pin=source_pins.emplace(&xml,registry_xml_installed(xml.m_xml_file_name)).first;
                if(!pin->second||!task_sources_match())continue;
                if(!paid_flags)paid_flags=registry_paid_completion_flags();
                if(!paid_flags)continue;
                source_derived=true;
            }
        }
        if(stock_pripyat_start::topic(graph->id)&&(!start||*start!=graph->id||evacuation_greeting_complete))continue;
        if(graph->id==stock_pripyat_start::evacuation_ready&&!evacuation_greeting_complete)continue;
        if(const auto* rule=sd::flag_closing_rule(graph->id)){
            const auto& info=contact_match->owner->CharacterInfo();
            const auto profile=info.OXRMP_SpecificCharacterId();const auto faction=info.Community().id();
            if(!s->managed||!g_pGameLevel||!Level().name().c_str()||
               typeid(*contact_match->object)!=typeid(CAI_Stalker)||!profile.c_str()||!faction.c_str()||
               !sd::flag_closing_contact(*rule,Level().name().c_str(),profile.c_str(),faction.c_str()))continue;
        }
        if(const auto* raid=stock_raid::topic(graph->id)){
            const auto& info=contact_match->owner->CharacterInfo();
            const auto profile=info.OXRMP_SpecificCharacterId();const auto group=info.Community().id();
            if(!source_derived||!s->managed||!g_pGameLevel||!Level().name().c_str()||std::string_view(Level().name().c_str())!="zaton"||
               typeid(*contact_match->object)!=typeid(CAI_Stalker)||!profile.c_str()||!group.c_str()||
               !stock_raid::contact(*raid,profile.c_str(),group.c_str()))continue;
        }
        if(graph->id==stock_kovalsky::topic){
            const auto& info=contact_match->owner->CharacterInfo();
            const auto profile=info.OXRMP_SpecificCharacterId();const auto faction=info.Community().id();
            if(!s->managed||!g_pGameLevel||!Level().name().c_str()||std::strcmp(Level().name().c_str(),"pripyat")||
               typeid(*contact_match->object)!=typeid(CAI_Stalker)||!profile.c_str()||
               std::strcmp(profile.c_str(),stock_kovalsky::profile)||!faction.c_str()||std::strcmp(faction.c_str(),"army"))continue;
        }
        CPhraseDialog actual;actual.Load(name);if(!metadata::loaded_graph(actual,*graph))continue;
        const auto roles=sd::roles(*graph);if(!roles)continue;
        std::string intro_phrase;
        if(intro_start){
            const auto* terminal=sd::intro_terminal(*graph,sd::intro_eligible(*graph,*known));
            if(!source_derived||!terminal||known->count(terminal->info)||!paid_flags||paid_flags->count(terminal->info))continue;
            intro_phrase=terminal->id;
        }
        sd::Frame frame{proof,std::move(*graph),*view,{*gb,*hb,npc_cash},{},{},{},npc_label};
        if(source_derived)frame.registry_source=xml.m_xml_file_name;
        sd::PredicateReads topic_shape;const auto allowed=graph_predicate(*known,frame.info_reads,frame.graph.have,frame.graph.lacks,frame.graph.conditions,member,*gb,wallet,community,topic_shape,s->managed?contact_match->object:nullptr,frame.graph.id);
        if(!allowed)continue;
        if(stock_pripyat_start::topic(frame.graph.id)||frame.graph.id==stock_pripyat_start::evacuation_ready){
            namespace p=stock_pripyat_start;
            const auto requires_flag=[&](const char* key,bool present){const auto read=sd::info_predicate(*known,frame.info_reads,key,present);return read&&*read;};
            if(frame.graph.id==p::evacuation||frame.graph.id==p::evacuation_ready){
                if(!requires_flag(p::instructions,true)||!requires_flag(p::ready,frame.graph.id==p::evacuation_ready))continue;
            }else if(frame.graph.id==p::mission?!requires_flag(p::mission_done,false):
                (!requires_flag(p::mission_done,true)||!requires_flag(p::recon_done,true)||!requires_flag(p::got_gauss,false)))continue;
        }
        if(resume_graph){
            if(!s->managed||!sd::stageable_topic(frame.graph)||std::any_of(topic_shape.begin(),topic_shape.end(),[](const auto& read){return !read.passed;}))continue;
            // An original conversation may lose its initial topic option
            // when our accepted intermediate flag is given. That is not
            // a new topic admission. Every unrelated initial prerequisite
            // must still hold; the only exceptions are our own committed
            // original give-info flags. All are re-read canonically.
            if(std::any_of(frame.graph.have.begin(),frame.graph.have.end(),[&](const std::string& id){return !known->count(id);})||
               std::any_of(frame.graph.lacks.begin(),frame.graph.lacks.end(),[&](const std::string& id){return known->count(id)&&!resumed_gives->count(id);})||
               std::any_of(resumed_gives->begin(),resumed_gives->end(),[&](const std::string& id){return !known->count(id);}))continue;
            bool exact_gives=true;
            for(const auto& id:*resumed_gives){const auto present=sd::info_predicate(*known,frame.info_reads,id,true);if(!present||!*present){exact_gives=false;break;}}
            if(!exact_gives)continue;frame.resumed_gives=*resumed_gives;
        }else if(!*allowed)continue;
        if(!frame.graph.conditions.empty())frame.reviewed.emplace("",std::move(topic_shape));
        std::map<std::string,CGameTask*> roots;bool unsupported=false;
        for(auto& n:frame.graph.nodes){
            const auto& raw=(n.id=="0"&&!frame.graph.caption.empty())?frame.graph.caption:n.text;
            const bool silent_evacuation=frame.graph.id==stock_pripyat_start::evacuation&&n.text.empty();
            if(n.text.empty()&&!silent_evacuation&&!intro_start){
                // Exact original passive automatic routing vertex.
                n.label.clear();frame.eligible.insert(n.id);continue;
            }
            if(n.text.empty())n.label.clear();
            else{
                n.label=dialogue_view::label(StringTable().translate(raw.c_str()).c_str(),dialogue_hud::russian(),dialogue_label_max);
                if(!valid_dialogue_label(n.label)){unsupported=true;break;}
            }
            auto* predicate_contact=s->managed&&!roles->at(n.id)?contact_match->object:nullptr;
            if(s->managed&&stock_campaign_custody::topic(frame.graph.id))predicate_contact=contact_match->object;
            sd::PredicateReads condition_shape;const auto pass=graph_predicate(*known,frame.info_reads,n.have,n.lacks,n.conditions,member,*gb,wallet,community,condition_shape,
                predicate_contact,frame.graph.id,n.id);
            if(!pass){unsupported=true;break;}
            if(!n.conditions.empty())frame.reviewed.emplace(n.id,std::move(condition_shape));
            if(*pass)frame.eligible.insert(n.id);
            if(!*pass||(intro_start&&n.id!=intro_phrase))continue;
            const auto* shared_turnin=stock_shared_turnin::find(frame.graph.id);
            const bool split_handoff=shared_turnin&&shared_turnin->split_flags()&&source_derived&&s->managed&&
                sd::shared_turnin_shape(frame.graph);
            if(split_handoff&&n.id=="0")continue; // do not offer the original first flag without the physical hand-in
            // Keep the original loaded Graph unchanged. For an original
            // action-only give_info_portion, derive its one canonical info ID
            // from the exact locally loaded prototype rather than inventing
            // an XML give_info or executing the guest Lua callback.
            std::optional<stock_script_shape::Plan> shape;
            const bool npc_wallet_close=s->managed&&!roles->at(n.id)&&sd::money_staged_npc_close(frame.graph,n)&&GEnv.ScriptEngine&&
                stock_close_idle(*actor,*contact_match)&&stock_script_shape::stock_close_pair(GEnv.ScriptEngine->lua(),"dialogs.break_dialog");
            const auto* relocation=remote_bag_read&&remote_wallet_read&&GEnv.ScriptEngine&&g_actor&&!n.action.empty()&&(n.next.empty()||npc_wallet_close||(roles->at(n.id)&&n.more_info.empty()&&sd::pure_closing_replies(frame.graph,n)))?
                stock_dialogue_money::review(GEnv.ScriptEngine->lua(),n.action,g_actor->OXRMP_ExistingLuaGameObject()):nullptr;
            if(!relocation&&!n.action.empty()&&n.action!="dialogs.break_dialog"&&roles->at(n.id)&&GEnv.ScriptEngine&&
               (n.next.empty()||(n.info.empty()&&sd::pure_closing_replies(frame.graph,n))))
                shape=stock_script_shape::review(GEnv.ScriptEngine->lua(),n.action,n.info.empty()?
                    stock_script_shape::Role::direct_info_action:stock_script_shape::Role::root_action);
            if(relocation){shape=stock_script_shape::Plan{};shape->money=relocation->amount;shape->money_transfer=relocation->payment;shape->to_contact=relocation->payment;}
            const bool direct_info=shape&&shape->info_give&&!shape->required&&!shape->debit&&!shape->credit&&
                (!shape->money_transfer||shape->money)&&(!shape->to_contact||shape->money_transfer)&&!shape->minimum_money&&!shape->info_test&&!shape->absent&&!shape->community_test&&n.info.empty()&&n.disable.empty()&&
                (!shape->info_give->disable||!shape->money)&&(!shape->money||(!shape->info_give->returned&&n.next.empty()));
            const bool pair=!n.info.empty()&&!n.disable.empty();
            const bool sequence=!n.more_info.empty();
            // The pinned two-speaker helper applies the original XML give
            // list and its exact terminal action. The closed direct member
            // credit or genuine closed ordinary-supply NPC transfer is the only
            // reviewed group action, never a fee or arbitrary local Lua.
            const bool sequence_credit=sequence&&!n.action.empty()&&n.next.empty()&&(roles->at(n.id)||relocation)&&
                shape&&(stock_script_shape::pure_terminal_credit(*shape)||(relocation&&relocation->payment));
            const bool sequence_handoff=sequence&&!n.action.empty()&&n.next.empty()&&roles->at(n.id)&&
                shape&&handoff_supply(*shape);
            const bool sequence_action=sequence_credit||sequence_handoff;
            const bool disable=!n.disable.empty()||(direct_info&&shape->info_give->disable);
            const auto& info=direct_info?shape->info_give->id:(disable&&!pair?n.disable:n.info);
            const bool close_pair=s->managed&&n.next.empty()&&
                n.action=="dialogs.break_dialog"&&GEnv.ScriptEngine&&stock_close_idle(*actor,*contact_match)&&
                stock_script_shape::stock_close_pair(GEnv.ScriptEngine->lua(),n.action);
            if(n.action=="dialogs.break_dialog"&&!close_pair)continue;
            if(close_pair&&!sd::info_effect(n)){
                frame.passive_closes.emplace(n.id,roles->at(n.id));continue;
            }
            if(close_pair&&n.info.empty())continue; // no supported original pure-removal-only close
            if(!info.empty()){
                // Stock supplied branch 101 is itself a member dummy;
                // its silent NPC terminal 1011 gives the original ready
                // flag. Retain exact dummy text/ID; use the real previous
                // spoken NPC 11 only as the internal receipt caption.
                std::string effect_label=n.label;
                std::string source_caption=raw;
                if(silent_evacuation){
                    if(n.id!="1011"||n.info!=stock_pripyat_start::ready||!n.action.empty()||!n.next.empty()){unsupported=true;break;}
                    const auto* speaker=frame.graph.get("11");if(!speaker){unsupported=true;break;}
                    source_caption=speaker->text;
                    effect_label=dialogue_view::label(StringTable().translate(source_caption.c_str()).c_str(),dialogue_hud::russian(),dialogue_label_max);
                    if(!valid_dialogue_label(effect_label)){unsupported=true;break;}
                }
                CGameTask* root=nullptr;
                auto d=split_handoff&&n.id==shared_turnin->terminal()?derive_story_sequence(frame.graph.id,n.id,
                    frame.graph.get("0")->info,{n.info},n.label,n.text,raw,n.have,n.lacks,*g_actor,*view,root):
                    sequence?((n.action.empty()||close_pair||(sequence_action&&n.disable.empty()))?derive_story_sequence(frame.graph.id,n.id,n.info,n.more_info,n.label,n.text,raw,n.have,n.lacks,*g_actor,*view,root,n.disable):std::nullopt):
                    pair?((n.action.empty()||close_pair)?derive_story_pair(frame.graph.id,n.id,n.info,n.disable,n.label,n.text,raw,n.have,n.lacks,*g_actor,*view):std::nullopt):
                    derive_info(frame.graph.id,n.id,info,effect_label,n.text,source_caption,n.have,n.lacks,*g_actor,*view,root,disable);
                if(!d||(sequence_action&&(!d->conjunction_source||d->kind!=Kind::finish)&&
                    !(relocation&&d->kind==Kind::story_sequence)))continue;
                if(source_derived){
                    // The original loaded InfoPortion itself is empty of
                    // tasks/scripts/articles/unlocks. A symbolic flag must
                    // likewise have its actual stock catalogue absence and
                    // real empty data witness, never a peer-proposed name.
                    const auto expected=[&](const std::string& flag,bool present){
                        const auto checked=sd::info_predicate(*known,frame.info_reads,flag,present);return checked&&*checked;
                    };
                    if(!paid_flags||!tq::registry_source_effect(*d)||
                       !expected(d->give_info,d->kind==Kind::story_disable))continue;
                    // Preserve the full ordered original give-list. At most
                    // one positive paid completion may be claimed. A removal
                    // that participates in a payout, or a second positive paid
                    // flag (even if no root currently exists), remains fenced.
                    std::optional<std::string> paid;
                    const auto positive_paid=[&](const std::string& flag){
                        if(!paid_flags->count(flag))return true;
                        if(paid)return false;paid=flag;return true;
                    };
                    if(d->kind==Kind::story_disable){if(paid_flags->count(d->give_info))continue;}
                    else if(!positive_paid(d->give_info))continue;
                    if(d->replacement&&(!expected(d->replacement->flag,true)||paid_flags->count(d->replacement->flag)))continue;
                    if(std::any_of(d->story_additions.begin(),d->story_additions.end(),[&](const auto& addition){
                        return !expected(addition.flag,false)||!positive_paid(addition.flag);
                    }))continue;
                    if(paid){
                        // This continuation carries no separate money
                        // receipt. Only the original terminal paid lane
                        // may establish a delayed guest claim.
                        if(close_pair)continue; // a paid original close needs an independent reviewed settlement
                        if(relocation)continue; // no delayed task payout in addition to this direct stock credit
                        if(sd::registry_stageable_node(frame.graph,n,roles->at(n.id)))continue;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
                        const auto selected=stock_dynamic_reward::select(*paid,*view);
                        if((!tq::registry_pure_effect(*d)&&d->kind!=Kind::story_sequence)||selected.ambiguous||!selected.rule||!gb->custody||
                           !gb->wallet_settlement||!remote_wallet_read||!remote_dialogue_receipt||!remote_dialogue_receipt->live()||
                           !observer_action::same(remote_dialogue_receipt->member(),s->member)||
                           !stock_dynamic_reward::prepare(selected,*view,*s,proof)||
                           !personal_currency::native::managed_observed_wallet_available(ticket,witness,*s,proof,*gb->custody,{},
                               MintReward{"task_manager.task_complete",selected.rule->money,false,false},*remote_wallet_read))continue;
#else
                        continue;
#endif
                    }
                }
                if(direct_info){
                    d->info_action=InfoAction{n.action,shape->info_give->id,shape->info_give->returned,shape->info_give->disable};
                }
                if(close_pair){
                    d->close_member_first=roles->at(n.id);
                    if(!compatible(*d,*view)||!sd::terminal_close_effect(n,*d))continue;
                }
                else if(const auto* shared=stock_shared_turnin::find(frame.graph.id);
                        shared&&shared->accepts_terminal(n.id)&&
                        n.action==shared->action&&sd::shared_turnin_shape(frame.graph)&&source_derived&&
                        ((shared->blackbox()&&!roles->at(n.id))||
                         (shared->member_receipt()&&roles->at(n.id)&&sd::pure_closing_replies(frame.graph,n)))){
                    // The actual original blackbox action is not a
                    // personal supply debit nor an arbitrary callback.
                    // It may be offered only via the deferred canonical
                    // physical transfer lane tied to this exact branch.
                    if(!remote_bag_read||!remote_dialogue_receipt||!remote_dialogue_receipt->live()||
                       !s->managed||!tq::registry_pure_effect(*d))continue;
                }
                else if(!n.action.empty()&&(!direct_info||shape->money)){
                    // Exact terminal member speech and sole stock task
                    // change only. Credit after one exact direct info action
                    // uses the same real native money gate as reviewed XML
                    // info and closed item-then-credit recipes.
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
                    // A remote pure wallet effect is admitted only by a
                    // second exact quiescent wallet owner proof. Its
                    // read-only native bag cannot authorize item delivery.
                    if(!s->managed||!GEnv.ScriptEngine)continue;
                    if(!relocation&&(!roles->at(n.id)||!n.next.empty()||!gb->custody))continue; // original direct/handoff lane unchanged
                    if(relocation&&(!gb->custody||(!n.next.empty()&&!npc_wallet_close&&(!roles->at(n.id)||!sd::pure_closing_replies(frame.graph,n)))))continue;
                    if(remote_bag_read&&(!remote_wallet_read||!gb->wallet_settlement||!shape||
                       (shape->debit?(!remote_handoff||!gb->handoff_settlement):!shape->money)))continue;
                    if(!shape||shape->required||shape->minimum_money||shape->info_test||(shape->info_give&&!direct_info)||shape->credit||shape->absent||shape->community_test)continue;
                    if(shape->debit){
                        // Exactly original direct transfer_item for the six
                        // ordinary supplies. No other section, exchange,
                        // scripted effect or generic drop. Prove the original
                        // selected native unit and actual eligible NPC now.
                        const auto supply=handoff_supply(*shape);
                        if(gb->custody->hand||!supply||!tq::unique_handoff_supply(*gb->custody,supply->kind)||
                           !(remote_bag_read?(remote_handoff&&gb->handoff_settlement&&remote_handoff->available(*s)):pending_inventory::managed_npc_handoff_available(*s)))continue;
                        const auto plan=remote_bag_read?remote_handoff->plan(*s,*gb->custody,supply->kind,1):
                            pending_inventory::managed_debit_plan(*s,*gb->custody,supply->kind,1);
                        const auto* original=actor->inventory().GetItemFromInventory(supply->section);
                        const auto receiver=ground_native::npc_receiver(*contact_match->object,*actor,supply->kind,true);
                        if(!plan||!managed_supply::debit::valid(*plan)||!original||!receiver||receiver->object!=contact_match->object||
                           receiver->entity!=Level().Server->ID_to_entity(contact_match->object->ID())||
                           plan->units.front().object!=&original->object()||plan->units.front().native!=original->object().ID())continue;
                        d->item_payment=ItemPayment{n.action,*plan,receiver->entity};
                    }
                    if(shape->money){
                        if((shape->to_contact&&!shape->money_transfer)||(d->kind!=Kind::finish&&!shape->to_contact&&
                           !(relocation&&(d->kind==Kind::story||d->kind==Kind::story_sequence))))continue;
                        const MintReward original{n.action,shape->money,shape->money_transfer&&!shape->to_contact,shape->to_contact,
                            relocation?std::optional<bool>(roles->at(n.id)):std::nullopt};
                        if(remote_bag_read){
                            if(!remote_wallet_read||!gb->wallet_settlement||
                               !personal_currency::native::managed_observed_wallet_available(ticket,witness,*s,proof,*gb->custody,npc_cash,original,*remote_wallet_read))continue;
                        }else if(shape->money_transfer){
                            if(!npc_cash||!personal_currency::native::managed_transfer_available(ticket,witness,*s,proof,*gb->custody,*npc_cash,shape->money,shape->to_contact))continue;
                        }else if(!personal_currency::native::managed_mint_available(ticket,witness,*s,*gb->custody,shape->money))continue;
                        d->reward=MintReward{original};
                    }
                    if((!d->item_payment&&!d->reward)||!projected_bags(*d,frame.scope,frame.bags))continue;
#else
                    continue;
#endif
                }
                // Source-derived actions are never admitted by the
                // generic numeric path alone. The attached original
                // credit must independently qualify after wallet proof
                // and exact source shape, or the branch remains hidden.
                if(source_derived&&!tq::registry_source_effect(*d))continue;
                frame.effects.emplace(n.id,std::move(*d));roots.emplace(n.id,root);
            }
        }
        // The narrow managed UI has eight selection keys. Keep only original
        // supported topics; never collapse an overflow into an implicit first.
        // The old single-topic normal transport is unchanged.
        if(unsupported||!sd::valid(frame)||(resume_graph&&!(frame.graph==*resume_graph)))continue;
        if(resume_graph){
            // The exact original graph has already been offered and entered.
            // Its earlier flag is now committed and may no longer be an
            // available effect, so a supported read-only final line can remain.
            result=GraphInspection{std::move(frame),g_actor,std::move(roots),npc_label,community};break;
        }
        // Filter only while building a new managed actor-topic catalogue.
        // Entries for NPC-first dummy paths and actual in-progress topic
        // reinspection still obey their own exact entry/continuation rules.
        if(other_topics&&!topic&&!intro_start&&!stock_pripyat_start::topic(frame.graph.id)&&!sd::Session::reachable_topic_root(frame))continue;
        if(frame.effects.empty()){
            // Do not change legacy one-topic resolution or displace any
            // previously supported task when adding optional conversation.
            const auto* entry=frame.graph.get("0");const auto* warm=entry?sd::reactive_member_reply(frame.graph,*entry):nullptr;
            const auto remembered=entry?frame.info_reads.find(entry->info):frame.info_reads.end();
            const bool reactive_passive=s->managed&&warm&&remembered!=frame.info_reads.end()&&remembered->second&&frame.eligible.count(warm->id);
            // After the original helicopter report, the remaining questions and
            // exit still exist. Only the exact canonical consumed flag relaxes
            // the no-effect catalogue filter, not an unavailable derivation.
            const auto heli=frame.info_reads.find(stock_kovalsky::heli);
            const bool colonel_passive=frame.graph.id==stock_kovalsky::topic&&s->managed&&heli!=frame.info_reads.end()&&heli->second;
            if(!other_topics&&!topic)continue;
            // Deduplicate WITHIN each passive tier before spending its
            // budget. The first eight distinct labels per tier suffice:
            // collisions with higher ranks already occupy a displayed row.
            const auto remember_passive=[&](auto& rows,auto& labels){
                if(rows.size()<sd::topic_offer_limit&&labels.insert(frame.graph.get("0")->label).second)
                    rows.push_back({std::move(frame),g_actor,{},npc_label,community});
            };
            if(reactive_passive||colonel_passive||sd::has_silent_nodes(frame.graph)||!frame.passive_closes.empty()){
                remember_passive(passive_hubs,hub_labels);
            }else if(source_derived||sd::passive_story_inquiry(frame,*roles)){
                // Keep this fallback separate: never displace a previously
                // offered quest or an original return-to-menu conversation.
                remember_passive(story_inquiries,inquiry_labels);
            }
            continue;
        }
        if(result){
            if(!other_topics||other_topics->size()>=sd::topic_offer_limit-1)return {};
            other_topics->push_back(std::move(frame));continue;
        }
        result=GraphInspection{std::move(frame),g_actor,std::move(roots),npc_label,community};
    }
    // Fill only unused catalogue slots, preserving original task options
    // and avoiding duplicate display labels. Source order is deterministic;
    // begin_topics applies the original priorities to admitted candidates.
    std::set<std::string> displayed;
    if(result)displayed.insert(result->frame.graph.get("0")->label);
    if(other_topics)for(const auto& f:*other_topics)displayed.insert(f.graph.get("0")->label);
    const auto append_passive=[&](std::vector<GraphInspection>& rows){
        for(auto& hub:rows){
            if(!displayed.insert(hub.frame.graph.get("0")->label).second)continue;
            if(!result)result=std::move(hub);
            else if(other_topics&&other_topics->size()<sd::topic_offer_limit-1)other_topics->push_back(std::move(hub.frame));
            else break;
        }
    };
    append_passive(departure_routes); // actual group exit must not lose to flavor conversations
    append_passive(passive_hubs);
    append_passive(story_inquiries);
    const auto check=read_actor(ticket,witness);
    if(!result||!check||!guest_story::same_owner_scope(*s,check->scope)||check->actor!=actor||
       community!=managed_member_community(*check))return {};
    const auto fresh_bag=bag(*actor,&check->scope);
    if(!fresh_bag||!(gb==fresh_bag)||member!=member_supplies(*actor,check->scope,*fresh_bag)||!(hb==bag(*g_actor)))return {};
    const auto fresh_contact=contact(*actor,view->context,*s,script_read_window(*s));
    if(!fresh_contact||fresh_contact->script!=contact_match->script||fresh_contact->registry_identity!=contact_match->registry_identity||fresh_contact->simulation!=contact_match->simulation||fresh_contact->object!=contact_match->object||fresh_contact->agent!=contact_match->agent||
       dialogue_view::label(fresh_contact->owner->Name(),dialogue_hud::russian(),dialogue_name_max)!=result->npc)return {};
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    if(s->managed){
        if((proof.script==script_dialogue::Person::none||proof.script==script_dialogue::Person::vano)&&
           !(npc_cash==personal_currency::native::managed_npc_balance(ticket,witness,check->scope,proof)))return {};
        const auto fresh_wallet=fresh_bag->custody?read_managed_wallet(ticket,witness,check->scope,*fresh_bag->custody):std::nullopt;
        if(wallet!=fresh_wallet)return {};
    }
#endif
    // The info snapshot belongs to the same canonical story owner and
    // inspected frame. The available-topic scan, native source reads and
    // graph inspection must not race an intervening stock info change.
    if(!g_actor||g_actor!=result->story||known!=canonical_info(*g_actor))return {};
    if(start&&(!stock_story_queue_idle(*g_actor)||start_dialog()!=start))return {};
    // The only opening image originates in a verified current stock
    // NPC-start graph, after both actual contact/owner and canonical info
    // rechecks. Ordinary actor menu topics have no injected introduction.
    if(zulus_resume){
        if(!result->frame.zulus_after_save||!remote_dialogue_receipt||!stock_route_autosave::zulus_resume_ready(check->scope,*fresh_contact->object,*remote_dialogue_receipt))return {};
        const auto translated=StringTable().translate("jup_b15_zulus_go_to_pripyat_1");
        result->opening=dialogue_view::opening_label(translated.c_str(),dialogue_hud::russian());
        if(!valid_dialogue_label(result->opening,native_guest_dialogue::opening_text_max))return {};
    }else if(registry_opening){
        if(simple_opening()!=registry_opening)return {};
        if(registry_opening->lines.empty())return {};
        if(registry_opening->lines.size()==1)result->opening=registry_opening->lines.front().second;
        else result->opening_variants=registry_opening;
    }
    else if(hello){const auto current=original_hello();if(!current||!(*current==*hello))return {};result->hello=hello;}
    else if(evacuation_greeting_complete)result->opening=std::move(passive_opening);
    else if(start){
        const auto key=sd::opening_text_key(result->frame);if(!key)return {};
        const auto translation=StringTable().translate(key->c_str());
        result->opening=dialogue_view::opening_label(translation.c_str(),dialogue_hud::russian());
        if(!valid_dialogue_label(result->opening,native_guest_dialogue::opening_text_max))return {};
    }
    return result;
}
void quarantine(const Gate::Receipt& receipt)noexcept{
    gate().fail(receipt);corrupt.store(true);oxrmp::native::invalidate_journal_observation();oxrmp::native::fence_dropin_base();
    Msg("! OXRMP: typed stock quest postcondition failed; shared campaign frozen. Verified common recovery required.");
}
// A genuine original passive terminal close has no quest transaction to
// mint or replay. It consumes the exact already-reviewed Session choice and
// calls only both real idle native talk owners, with complete unchanged
// campaign/custody readback. The ordinary host is never one of them.
Status execute_passive_close(const GraphInspection& inspected,bool member_first,const guest_story::Book::Ticket& ticket,
    const guest_story::Book::Witness& witness,const stock_quest::Window& exclusive,ActorReader read_actor){
    const auto& original=inspected.frame;auto* story=inspected.story;
    if(!original.scope.managed||!g_actor||story!=g_actor||!exclusive.clean()||!story_callbacks_readable(*story)||!stock_story_queue_idle(*story))return Status::stale;
    const bool registered=original.scope.script!=script_dialogue::Person::none;
    const bool registered_farewell=registered&&original.farewell&&sd::stock_farewell_frame(original)&&original.farewell->seed;
    if(registered){
        // Re-read the actual original graph even for dynamic farewell.
        // Its independently rooted rnd and translation proof cannot be
        // replaced by the generic campaign-task lane or a stale receipt.
        if((original.farewell&&!registered_farewell)||!registry_xml_installed(original.registry_source)||
           (!registered_farewell&&(!sd::registry_source_frame(original)||!registry_task_sources_installed())))return Status::stale;
        const auto* resume=original.resumed_gives.empty()?nullptr:&original.graph;
        const auto* committed=resume?&original.resumed_gives:nullptr;
        const auto fresh=inspect_graph(ticket,witness,read_actor,&original.graph.id,nullptr,resume,committed);
        if(!fresh||!sd::same(original,fresh->frame)||!exclusive.clean())return Status::stale;
    }
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    if(pending_inventory::managed_world_drop_blocked())return Status::stale;
#endif
    const auto sleep=managed_sleep_story::flags();if(!sleep||!sleep->idle())return Status::stale;
    const auto info=canonical_info_rows(*story);const auto markers=story_markers();
    const auto* task_rows=Level().GameTaskManager().OXRMP_TaskRows();
    if(!info||!markers)return Status::stale;
    using Owners=std::pair<CInventoryOwner*,CInventoryOwner*>;
    const auto resolve=[&]()->std::optional<Owners>{
        if(!GEnv.ScriptEngine||!stock_script_shape::stock_close_pair(GEnv.ScriptEngine->lua(),"dialogs.break_dialog")||
           !g_actor||g_actor!=story||!exclusive.clean()||!story_callbacks_readable(*story)||!stock_story_queue_idle(*story))return {};
        const auto own=read_actor(ticket,witness);if(!own||!own->scope.managed||(registered&&!script_read_window(own->scope))||!community_matches(inspected.community,own))return {};
        auto* member=current_actor(*own,original.scope.context);if(!member)return {};
        const auto target=contact(*member,original.scope.context,own->scope,registered);
        if(!target||!stock_close_idle(*member,*target))return {};
        const auto& s=own->scope;
        const tq::Scope exact{original.scope.context,s.peer,s.native_actor,s.native_client,target->object->ID(),
            target->object->story_id(),target->agent,s.member.player(),s.lease_life,s.actor_life,s.scene_life,s.owner_life,
            target->object,s.actor,s.native_owner,visit_identity(s),target->script,target->registry_identity};
        if(!same_scope(exact,original.scope))return {};
        const auto fresh=canonical();const auto gb=bag(*member,&s),hb=bag(*story);
        if(!fresh||!(fresh->context==original.journal.context)||fresh->roots!=original.journal.roots||
           fresh->book.rows!=original.journal.book.rows||!gb||!hb||!(*gb==original.bags.guest)||!(*hb==original.bags.host)||
           !(canonical_info_rows(*story)==info)||!(story_markers()==markers)||
           Level().GameTaskManager().OXRMP_TaskRows()!=task_rows||!exclusive.clean())return {};
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        const bool wallet_scope=!registered||original.scope.script==script_dialogue::Person::vano;
        if(wallet_scope?!(personal_currency::native::managed_npc_balance(ticket,witness,s,exact)==original.bags.counterparty):
           bool(original.bags.counterparty))return {};
#endif
        const auto confirmed=read_actor(ticket,witness);
        if(!confirmed||!guest_story::same_owner_scope(s,confirmed->scope)||confirmed->actor!=member||
           (registered&&!script_read_window(confirmed->scope))||!g_actor||g_actor!=story||!exclusive.clean())return {};
        // The currency/controller witness can retire native objects. Refetch
        // the actual target before either borrowed owner is dereferenced.
        const auto live=contact(*member,original.scope.context,confirmed->scope,registered);
        if(!live||live->script!=target->script||live->registry_identity!=target->registry_identity||live->object!=target->object||live->agent!=target->agent||!stock_close_idle(*member,*live)||
           !(canonical_info_rows(*story)==info)||!(story_markers()==markers)||!exclusive.clean())return {};
        // The extra native owner read above may invalidate a displayed
        // dynamic label. Inspect its actual unchanged stock Lua seed and
        // source immediately before each StopTalk and in both readbacks.
        if(registered_farewell&&(!registry_xml_installed(original.registry_source)||
           !(stock_farewell::review()==original.farewell)))return {};
        CInventoryOwner* a=member;CInventoryOwner* b=live->owner;
        return member_first?Owners{a,b}:Owners{b,a};
    };
    const auto owners=resolve();if(!owners)return Status::stale;
    const auto recovery=[](){
        corrupt.store(true);oxrmp::native::invalidate_journal_observation();oxrmp::native::fence_dropin_base();
        Msg("! OXRMP: passive stock dialogue close postcondition failed; verified common recovery required.");
        return Status::requires_recovery;
    };
    EffectWindow effect;
    try{
        owners->first->StopTalk();
        const auto after_first=resolve();if(!after_first||after_first!=owners)return recovery();
        after_first->second->StopTalk();
        if(resolve()!=owners)return recovery();
        return Status::closed;
    }catch(...){return recovery();}
}
// Both one-root and multi-phrase final choices pass through the SAME stock
// canonical transaction; no native script dispatch and no new quest registry.
Status execute(Inspection* v,const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,const Gate::Receipt& receipt,stock_quest::Window& exclusive,ActorReader read_actor=gs::verified_host_actor){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    // An offline adopted world supply and private profile must become one
    // verified public ownership before another original stock mutation.
    // This does not block the motion/ACK or the world-confirmation poll.
    const bool item_ready=(v->proof.definition.item_payment||v->shared_handoff_current)&&npc_handoff_active()&&gate().handoff_ready(receipt);
    if(pending_inventory::managed_world_drop_blocked()&&!item_ready){gate().deny_unstarted(receipt);return Status::unavailable;}
    if(v->proof.definition.item_payment&&!item_ready){quarantine(receipt);return Status::requires_recovery;}
#else
    if(v->proof.definition.item_payment){gate().deny_unstarted(receipt);return Status::personal_effect_unavailable;}
#endif

    const auto& d=v->proof.definition;auto* story=v->story;
    const bool registry_effect=v->proof.scope.script!=script_dialogue::Person::none;
    const auto* registry_rule=script_dialogue::commit_rule(v->proof.scope.script,d.dialogue);
    const auto registry_effect_current=[&]{
        if(!registry_effect)return true;
        if(!tq::valid(v->proof)||!tq::registry_effect_allowed(v->proof.scope.script,d)||!registry_task_sources_installed()||!exclusive.clean())return false;
        const auto own=read_actor(ticket,witness);if(!own||!script_read_window(own->scope))return false;
        auto* member=current_actor(*own,v->proof.scope.context);
        if(!member||member!=v->proof.scope.actor_object)return false;
        const auto live=contact(*member,v->proof.scope.context,own->scope,true);if(!live)return false;
        const auto& s=own->scope;
        const tq::Scope exact{v->proof.scope.context,s.peer,s.native_actor,s.native_client,live->object->ID(),
            live->object->story_id(),live->agent,s.member.player(),s.lease_life,s.actor_life,s.scene_life,s.owner_life,
            live->object,s.actor,s.native_owner,visit_identity(s),live->script,live->registry_identity};
        if(!same_scope(exact,v->proof.scope)||g_actor!=story||!stock_story_queue_idle(*story)||!exclusive.clean())return false;
        if(!registry_rule){
            // After the signed ordinal is consumed, repeat the complete
            // native source, graph, contact, root and personal-owner read
            // before the one actual stock write. A callback or second player
            // that changed the world cannot reuse the old frame.
            if(!v->registry_frame||v->registry_frame->registry_source.empty()||
               !registry_xml_installed(v->registry_frame->registry_source)||
               !(current_story_source(d.give_info)==d.story_info))return false;
            // The chosen frame already owns any successful intermediate
            // stock writes. Reinspect that exact resumed graph and canonical
            // flag set, never pretend it is a brand-new topic.
            // The one reviewed shared PDA transfer already removed the
            // original actor_has_item predicate. The immutable accepted
            // graph, original info vector and exact native destination
            // receipt stand in for that *consumed* predicate only.
            if(v->shared_handoff_current)return gate().shared_handoff_ready(receipt)&&v->shared_handoff_current()&&exclusive.clean();
            const auto* resume=v->registry_frame->resumed_gives.empty()?nullptr:&v->registry_frame->graph;
            const auto* committed=resume?&v->registry_frame->resumed_gives:nullptr;
            const auto fresh=inspect_graph(ticket,witness,read_actor,&d.dialogue,nullptr,resume,committed);
            return fresh&&sd::same(*v->registry_frame,fresh->frame)&&
                same_scope(fresh->frame.scope,v->proof.scope)&&exclusive.clean();
        }
        const auto current=canonical();const auto flags=canonical_info(*story);
        return current&&flags&&current->context==v->proof.journal.context&&current->roots==v->proof.journal.roots&&
            current->book.rows==v->proof.journal.book.rows&&story_roots_unchanged(d,*current,*story)&&
            flags->count(registry_rule->required)&&!flags->count(registry_rule->flag)&&
            (!registry_rule->other_have||flags->count(registry_rule->other_have))&&
            (!registry_rule->before_lack||!flags->count(registry_rule->before_lack))&&
            (!registry_rule->before_lack2||!flags->count(registry_rule->before_lack2))&&
            (!registry_rule->other_lack||!flags->count(registry_rule->other_lack))&&exclusive.clean();
    };
    if(!registry_effect_current()){gate().deny_unstarted(receipt);return Status::stale;}

#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    std::optional<stock_dynamic_reward::Plan> dynamic_claim;
    // These are actual original terminal flags, not a requester-provided
    // task ID. Do not lose the stock reward to actor zero when a guest
    // chooses the exact original pure flag which completes an active root.
    auto dynamic_selected=stock_dynamic_reward::select(d.give_info,v->proof.journal);
    const bool registry_cash_group=registry_effect&&!registry_rule&&v->registry_frame&&d.kind==Kind::story_sequence&&registry_source_effect(d);
    // Ambiguous primary selection stays denied even if a later
    // ordered secondary flag happens to identify a unique paid root.
    bool extra_reward_flag=dynamic_selected.ambiguous;
    const auto check_extra=[&](const std::string& flag){const auto choice=stock_dynamic_reward::select(flag,v->proof.journal);return choice.ambiguous||choice.rule;};
    extra_reward_flag=extra_reward_flag||check_extra(selected_signal(d));
    for(const auto& addition:d.story_additions){
        if(!registry_cash_group){extra_reward_flag=extra_reward_flag||check_extra(addition.flag);continue;}
        const auto candidate=stock_dynamic_reward::select(addition.flag,v->proof.journal);
        if(candidate.ambiguous||(candidate.rule&&dynamic_selected.rule)){extra_reward_flag=true;break;}
        if(candidate.rule)dynamic_selected=candidate;
    }
    for(const auto& addition:d.outcome_additions)extra_reward_flag=extra_reward_flag||check_extra(addition.flag);
    for(const auto& prefix:d.grant_prefix)extra_reward_flag=extra_reward_flag||check_extra(prefix.flag);
    if(extra_reward_flag||dynamic_selected.ambiguous){gate().deny_unstarted(receipt);return Status::personal_effect_unavailable;}
    if(dynamic_selected.rule){
        if((!registry_cash_group&&((registry_effect&&!tq::registry_pure_effect(d))||d.kind!=Kind::story))||d.reward||d.item_payment||d.info_action||d.close_member_first||!remote_bag_read||!remote_wallet_read||
           !remote_dialogue_receipt||!remote_dialogue_receipt->live()||!v->proof.bags.guest.custody||!v->proof.bags.guest.wallet_settlement){
            gate().deny_unstarted(receipt);return Status::personal_effect_unavailable;}
        const auto own=read_actor(ticket,witness);const MintReward payout{"task_manager.task_complete",dynamic_selected.rule->money,false,false};
        if(own&&observer_action::same(remote_dialogue_receipt->member(),own->scope.member)&&
           personal_currency::native::managed_observed_wallet_available(ticket,witness,own->scope,v->proof.scope,*v->proof.bags.guest.custody,{},payout,*remote_wallet_read))
            dynamic_claim=stock_dynamic_reward::prepare(dynamic_selected,v->proof.journal,own->scope,v->proof.scope);
        if(!dynamic_claim||!exclusive.clean()){gate().deny_unstarted(receipt);return Status::personal_effect_unavailable;}
    }
#endif
    const auto safe_callbacks=[&]{return story_only(d.kind)?story_callbacks_readable(*story):callbacks_clear(*story);};
    const auto relocation_current=[&]{
        if(!d.reward||!d.reward->stock_member_first)return true;
        if(!remote_bag_read||!remote_wallet_read||!remote_dialogue_receipt||!remote_dialogue_receipt->live()||!g_actor||g_actor!=story||!GEnv.ScriptEngine)return false;
        const auto* stock=stock_dialogue_money::review(GEnv.ScriptEngine->lua(),d.reward->action,story->OXRMP_ExistingLuaGameObject());
        return stock&&stock->amount==d.reward->amount&&stock->payment==d.reward->to_contact&&!d.reward->from_contact;
    };

    if(!safe_callbacks()||!relocation_current()){
        if(d.item_payment){quarantine(receipt);return Status::requires_recovery;}
        gate().deny_unstarted(receipt);return Status::stale;
    }

    // Recheck the real stock transient flags in the claimed owner frame,
    // before ANY stock story/reward mutation. A delivered native item
    // cannot be silently discarded if sleep intervenes.
    const auto sleep=managed_sleep_story::flags();
    if(!sleep||!sleep->idle()){
        if(d.item_payment){quarantine(receipt);return Status::requires_recovery;}
        gate().deny_unstarted(receipt);return Status::stale;
    }
    if(d.symbolic_effect&&!(current_story_source(d.give_info)==d.symbolic_effect)){
        // A physical handoff may already be irreversible. Do not silently
        // clear its receipt when the original symbolic source becomes stale.
        if(d.item_payment){quarantine(receipt);return Status::requires_recovery;}
        gate().deny_unstarted(receipt);return Status::stale;
    }
    if(v->member_community&&!community_matches(v->member_community,read_actor(ticket,witness))){
        if(d.item_payment){quarantine(receipt);return Status::requires_recovery;}
        gate().deny_unstarted(receipt);return Status::stale;
    }
    using CloseOwners=std::pair<CInventoryOwner*,CInventoryOwner*>;
    // Reacquire from the live lease/ray/world on this owner frame. The
    // participant (not g_actor) and that exact story NPC are the speakers.
    const auto close_owners=[&]()->std::optional<CloseOwners>{
        if(!d.close_member_first||!GEnv.ScriptEngine||
           !stock_script_shape::stock_close_pair(GEnv.ScriptEngine->lua(),"dialogs.break_dialog"))return {};
        const auto own=read_actor(ticket,witness);if(!own||!own->scope.managed||(registry_effect&&!script_read_window(own->scope)))return {};
        auto* member=current_actor(*own,v->proof.scope.context);
        if(!member||member!=v->proof.scope.actor_object)return {};
        const auto c=contact(*member,v->proof.scope.context,own->scope,registry_effect);
        if(!c||!stock_close_idle(*member,*c)||!exclusive.clean())return {};
        const auto& s=own->scope;
        const tq::Scope exact{v->proof.scope.context,s.peer,s.native_actor,s.native_client,c->object->ID(),
            c->object->story_id(),c->agent,s.member.player(),s.lease_life,s.actor_life,s.scene_life,s.owner_life,
            c->object,s.actor,s.native_owner,visit_identity(s),c->script,c->registry_identity};
        if(!same_scope(exact,v->proof.scope))return {};
        CInventoryOwner* a=member;CInventoryOwner* b=c->owner;
        return *d.close_member_first?CloseOwners{a,b}:CloseOwners{b,a};
    };
    const auto expected_close=d.close_member_first?close_owners():std::nullopt;
    if(d.close_member_first&&!expected_close){gate().deny_unstarted(receipt);return Status::stale;}
    if(d.reward){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(d.conjunction_source&&!d.reward->stock_member_first){
            const auto checked=GEnv.ScriptEngine?stock_script_shape::review(GEnv.ScriptEngine->lua(),d.reward->action,
                stock_script_shape::Role::root_action):std::nullopt;
            if(!checked||(d.item_payment?!exact_handoff_action(d,d.reward->action,*checked):
                (!stock_script_shape::pure_terminal_credit(*checked)||checked->money!=d.reward->amount||
                 checked->money_transfer!=d.reward->from_contact||d.reward->to_contact))||!exclusive.clean()){
                if(d.item_payment){quarantine(receipt);return Status::requires_recovery;}
                gate().deny_unstarted(receipt);return Status::stale;
            }
        }
        // Item delivery (if present) is already a real irreversible native
        // mutation. Failure now must retain the old shared checkpoint, not
        // pretend that the original choice simply did not start.
        const auto reward_preflight_failure=[&](){
            if(d.item_payment){quarantine(receipt);return Status::requires_recovery;}
            gate().deny_unstarted(receipt);return Status::personal_effect_unavailable;
        };
        // Copy the exact delivered leaf before any native witness callback.
        const auto bags=d.item_payment?gate().handoff_snapshot(receipt):std::optional<BagStamp>(v->proof.bags);
        const auto own=read_actor(ticket,witness);
        if(!own||own->actor!=v->proof.scope.actor_object||!(visit_identity(own->scope)==v->proof.scope.managed)||
           !bags||!bags->guest.custody||!exclusive.clean())return reward_preflight_failure();
        const bool available=remote_bag_read?
            ((!d.item_payment||(item_ready&&remote_handoff&&bags->guest.handoff_settlement))&&remote_wallet_read&&bags->guest.wallet_settlement&&
             personal_currency::native::managed_observed_wallet_available(ticket,witness,own->scope,v->proof.scope,*bags->guest.custody,bags->counterparty,*d.reward,*remote_wallet_read)):
            ((d.reward->from_contact||d.reward->to_contact)?
             (bags->counterparty&&personal_currency::native::managed_transfer_available(ticket,witness,own->scope,v->proof.scope,*bags->guest.custody,*bags->counterparty,d.reward->amount,d.reward->to_contact)):
             personal_currency::native::managed_mint_available(ticket,witness,own->scope,*bags->guest.custody,d.reward->amount));
        if(!available||!exclusive.clean())return reward_preflight_failure();
#else
        gate().deny_unstarted(receipt);return Status::personal_effect_unavailable;
#endif
    }
    if(d.conjunction_source&&d.item_payment&&!d.reward){
        const auto checked=GEnv.ScriptEngine?stock_script_shape::review(GEnv.ScriptEngine->lua(),d.item_payment->action,
            stock_script_shape::Role::root_action):std::nullopt;
        if(!checked||!exact_handoff_action(d,d.item_payment->action,*checked)||!exclusive.clean()){
            quarantine(receipt);return Status::requires_recovery;
        }
    }
    // A grant's stock Load would resolve its named icon by an asserting
    // lookup. Verify the same exact installed source and rectangle again
    // immediately before any original mutation. An already delivered item
    // cannot be silently denied on a now unavailable presentation witness.
    const auto before_xml=story_only(d.kind)?std::optional<metadata::TaskXml>{}:metadata::task_xml(CGameTaskManager::m_gameTaskXml,d.task);
    if(!story_only(d.kind)&&(!before_xml||!(before_xml->signals==d.signals)||!(before_xml->icon==d.icon)||!map_source_matches(before_xml->map,d.map,d.map_grant))){
        if(d.item_payment){quarantine(receipt);return Status::requires_recovery;}
        gate().deny_unstarted(receipt);return Status::stale;
    }
    std::optional<task_marker::Roster> before_markers;
    if(d.map){
        const auto exact=active_task_marker(v->root,*before_xml);
        if(!exact||!(exact->proof==*d.map)){
            if(d.item_payment){quarantine(receipt);return Status::requires_recovery;}
            gate().deny_unstarted(receipt);return Status::stale;
        }
        before_markers=exact->roster;
    }else if(d.map_grant){
        const auto factory=map_grant_witness(*before_xml,*story);
        if(!factory||!(factory->proof==*d.map_grant)){
            if(d.item_payment){quarantine(receipt);return Status::requires_recovery;}
            gate().deny_unstarted(receipt);return Status::stale;
        }
        before_markers=factory->roster;
    }
    // A pure narrative flag has no selected task or marker to mutate.
    // Reconfirm the actual local InfoPortion and every dormant native root,
    // with an unchanged map registry proof before/after the stock write.
    std::optional<StoryMarkers> before_story_markers;const vGameTasks* before_story_tasks=nullptr;
    // Keep an independent canonical info-vector receipt for any accepted
    // original story/InfoAction, not only registry-only pure XML choices.
    const auto source_task_info_before=story_only(d.kind)?canonical_info_rows(*story):std::nullopt;
    std::optional<metadata::InfoRows> expected_removed_info,before_pair_info,before_passive_info,registry_expected_info;
    std::optional<metadata::InfoRows> before_sequence_info,expected_sequence_info;
    std::optional<metadata::InfoRows> before_grant_prefix_info,expected_grant_prefix_info,expected_grant_info;
    std::optional<metadata::InfoRows> before_outcome_info,first_outcome_info,expected_outcome_info;
    bool prefix_started=false;
    const auto& signal=selected_signal(d);
    const auto outcome_preflight_failure=[&](){
        if(d.item_payment){quarantine(receipt);return Status::requires_recovery;}
        gate().deny_unstarted(receipt);return Status::stale;
    };
    if(d.outcome_source){
        // The stock manager itself grants the original selected ordered
        // output list, not this adapter. No concurrent local input, queue
        // or active bound script can interleave the original InfoPortions.
        if(!stock_story_queue_idle(*story)||!current_outcome_sources(d,*story,false)||!exclusive.clean())return outcome_preflight_failure();
        before_outcome_info=canonical_info_rows(*story);
        if(!before_outcome_info||before_outcome_info->size()+1+d.story_additions.size()+outcome_count(d)>8192)return outcome_preflight_failure();
    }
    if(story_only(d.kind)){
        before_story_tasks=Level().GameTaskManager().OXRMP_TaskRows();
        before_story_markers=story_markers();
        if(v->root||!before_story_markers||!(current_story_info(d)==d.story_info)||
           !story_roots_unchanged(d,v->proof.journal,*story)||!exclusive.clean()||
           (d.kind==Kind::story_sequence&&(!current_story_additions(d)||!safe_callbacks()||!stock_story_queue_idle(*story)))||
           (d.kind==Kind::story_replace&&(!(current_story_removal(d)==d.replacement)||(!d.story_additions.empty()&&!current_story_additions(d))||!removal_callbacks_clear(*story)||!stock_story_queue_idle(*story)))||
           (d.kind==Kind::story_disable&&(!removal_callbacks_clear(*story)||!stock_story_queue_idle(*story)))||
           (d.kind==Kind::story&&psNET_direct_connect&&!stock_story_queue_idle(*story))){
            gate().deny_unstarted(receipt);return Status::stale;
        }
    }
    // A nonterminal progress/story flag needs more than an unchanged
    // journal: capture the complete actual info vector before the write.
    if((d.passive_roots||story_money_helper(d))&&d.kind==Kind::story){
        before_passive_info=canonical_info_rows(*story);
        if(!before_passive_info||before_passive_info->size()>=8192||!stock_story_queue_idle(*story)||!safe_callbacks()){
            gate().deny_unstarted(receipt);return Status::stale;
        }
    }
    if(d.kind==Kind::story_disable){
        const auto rows=canonical_info_rows(*story);
        if(rows)expected_removed_info=metadata::remove_info_row(*rows,d.give_info);
        if(!expected_removed_info){gate().deny_unstarted(receipt);return Status::stale;}
    }
    if(d.kind==Kind::story_replace){
        before_pair_info=canonical_info_rows(*story);
        if(!before_pair_info||!metadata::remove_info_row(*before_pair_info,d.replacement->flag)||before_pair_info->size()+1+d.story_additions.size()>8192){
            gate().deny_unstarted(receipt);return Status::stale;
        }
    }
    if(d.kind==Kind::story_sequence||d.conjunction_source){
        before_sequence_info=canonical_info_rows(*story);
        if(!before_sequence_info||before_sequence_info->size()+1+d.story_additions.size()+outcome_count(d)>8192)return outcome_preflight_failure();
        if(d.conjunction_source){
            before_story_tasks=Level().GameTaskManager().OXRMP_TaskRows();
            before_story_markers=story_markers(); // all markers remain unchanged until actual SetTaskState
            if(!before_story_tasks||!before_story_markers||!v->root||!before_xml||
               !(current_story_source(d.give_info)==d.conjunction_source)||!current_story_additions(d)||
               !metadata::loaded_task(*v->root,*before_xml,d.map)||!safe_callbacks()||!stock_story_queue_idle(*story)||
               !exclusive.clean())return outcome_preflight_failure();
        }
    }
    if(!d.grant_prefix.empty()){
        before_grant_prefix_info=canonical_info_rows(*story);
        before_story_tasks=Level().GameTaskManager().OXRMP_TaskRows();before_story_markers=story_markers();
        if(!before_grant_prefix_info||before_grant_prefix_info->size()+1+d.grant_prefix.size()>8192||
           !before_story_tasks||!before_story_markers||v->root||!before_xml||!current_grant_prefix(d,*story,false)||
           !story_roots_unchanged(d,v->proof.journal,*story)||!safe_callbacks()||!stock_story_queue_idle(*story)||!exclusive.clean())return outcome_preflight_failure();
    }
    if(info_receipt_required(d)){
        const auto flags=canonical_info(*story);
        if(!flags||!gate().prepare_progress(receipt,*flags)||!exclusive.clean())return outcome_preflight_failure();
    }
    // Same native game-owner frame: no common save/travel or participant
    // destruction while a stock task and its private reward are being sealed.
    EffectWindow effect;
    if(!d.grant_prefix.empty()){
        auto expected=before_grant_prefix_info;
        // The original stock dialogue gives these pure narrative flags in
        // order BEFORE its one task-bearing final InfoPortion. Use the same
        // direct-local native receive override; no redundant self echo.
        for(const auto& addition:d.grant_prefix){
            const auto checked=current_story_source(addition.flag);
            if(!expected||!checked||!(*checked==addition.source)||story->HasInfo(addition.flag.c_str())||
               !safe_callbacks()||!stock_story_queue_idle(*story)||!(canonical_info_rows(*story)==expected)||!exclusive.clean()){
                if(prefix_started){quarantine(receipt);return Status::requires_recovery;}
                return outcome_preflight_failure();
            }
            if(!prefix_started)oxrmp::native::invalidate_journal_observation();
            prefix_started=true;const auto earliest=Level().GetGameTime();
            story->OnReceiveInfo(addition.flag.c_str());
            const auto latest=Level().GetGameTime();const auto actual=canonical_info_rows(*story);const auto intermediate=canonical();
            if(!actual||!metadata::exact_info_append(*expected,*actual,addition.flag,earliest,latest)||!intermediate||
               !(intermediate->context==v->proof.journal.context)||intermediate->roots!=v->proof.journal.roots||
               !(intermediate->book.rows==v->proof.journal.book.rows)||!story_roots_unchanged(d,*intermediate,*story)||
               Level().GameTaskManager().OXRMP_TaskRows()!=before_story_tasks||!(story_markers()==before_story_markers)||
               !safe_callbacks()||!stock_story_queue_idle(*story)||!exclusive.clean()){
                quarantine(receipt);return Status::requires_recovery;
            }
            expected=*actual;
        }
        expected_grant_prefix_info=std::move(expected);
        // The pure prefix has not altered any native prior root or marker.
        // Re-derive the actual last indexed InfoPortion grant from its
        // installed source while that root is still absent. The selected
        // dialogue's original predicates were evaluated before the list,
        // not spuriously re-applied to the just received prefix flags.
        const auto intermediate=canonical();CGameTask* exact_root=nullptr;
        if(!intermediate||!(intermediate->context==v->proof.journal.context)||intermediate->roots!=v->proof.journal.roots||
           !(intermediate->book.rows==v->proof.journal.book.rows)||!story_roots_unchanged(d,*intermediate,*story)){
            quarantine(receipt);return Status::requires_recovery;
        }
        auto checked=derive_info(d.dialogue,d.phrase,d.give_info,d.label,d.source_identity[0],d.source_identity[1],d.have,d.lacks,*story,*intermediate,exact_root);
        const auto latest=canonical();
        if(!checked||exact_root||checked->kind!=Kind::grant||!latest||!(latest->context==intermediate->context)||latest->roots!=intermediate->roots||
           !(latest->book.rows==intermediate->book.rows)||!story_roots_unchanged(d,*latest,*story)||!current_grant_prefix(d,*story,true)||
           Level().GameTaskManager().OXRMP_TaskRows()!=before_story_tasks||!(canonical_info_rows(*story)==expected_grant_prefix_info)||
           !(story_markers()==before_story_markers)||!safe_callbacks()||!stock_story_queue_idle(*story)||!exclusive.clean()){
            quarantine(receipt);return Status::requires_recovery;
        }
        checked->grant_prefix=d.grant_prefix;checked->close_member_first=d.close_member_first;
        if(!same_definition(*checked,d)){quarantine(receipt);return Status::requires_recovery;}
    }
    // Any native map enum override is reserved ONLY for the one actual
    // task constructor, after all preceding purely narrative receives.
    std::optional<task_marker::GrantLookup> lookup;
    if(d.map_grant){
        lookup.emplace(d.task,d.map_grant->source.story_name,d.map_grant->story);
        if(!lookup->entered()){
            if(d.item_payment||prefix_started){quarantine(receipt);return Status::requires_recovery;}
            gate().deny_unstarted(receipt);return Status::stale;
        }
    }
    // One exact stock host actor0 info operation, no original guest Lua,
    // no task ID from wire. Stock duplicate info
    // check guards the event echo and repeat across reconnect/save.
    oxrmp::native::invalidate_journal_observation();
    const auto primary_time=Level().GetGameTime();
    if(prefix_started&&(!expected_grant_prefix_info||!(canonical_info_rows(*story)==expected_grant_prefix_info)||
       !current_grant_prefix(d,*story,true)||!safe_callbacks()||!stock_story_queue_idle(*story)||!exclusive.clean())){
        quarantine(receipt);return Status::requires_recovery;
    }
    if(d.outcome_source&&(!stock_story_queue_idle(*story)||!(canonical_info_rows(*story)==before_outcome_info)||!exclusive.clean()))return outcome_preflight_failure();
    if(registry_effect&&!registry_pure_effect(d)&&!registry_effect_current())return outcome_preflight_failure();
    if(d.kind==Kind::story_sequence||d.conjunction_source){
        // Same stock OnReceiveInfo override as TransferInfo(true), exact
        // single accepted direct-local stock owner. No redundant queued
        // echo from any of the additions, no guest script or fake task.
        auto expected=before_sequence_info;bool started=false;
        const auto apply=[&](const std::string& flag,const StoryInfo& source){
            const auto checked=current_story_source(flag);
            if(!expected||!checked||!(*checked==source)||story->HasInfo(flag.c_str())||
               !safe_callbacks()||!stock_story_queue_idle(*story)||!(canonical_info_rows(*story)==expected)||!exclusive.clean())return false;
            const auto earliest=Level().GetGameTime();started=true;
            story->OnReceiveInfo(flag.c_str());
            const auto latest=Level().GetGameTime();
            const auto actual=canonical_info_rows(*story);const auto intermediate=canonical();
            if(!actual||!metadata::exact_info_append(*expected,*actual,flag,earliest,latest)||
               !intermediate||!exclusive.clean()||Level().GameTaskManager().OXRMP_TaskRows()!=before_story_tasks||
               !(story_markers()==before_story_markers)||!safe_callbacks()||!stock_story_queue_idle(*story))return false;
            if(d.conjunction_source){
                // Even when the last original flag satisfies the AND, no
                // stock task state is set until the complete list has been
                // read back. Every current root and journal row stays exact.
                if(!(intermediate->context==v->proof.journal.context)||intermediate->roots!=v->proof.journal.roots||
                   !(intermediate->book.rows==v->proof.journal.book.rows)||!before_xml||!v->root||
                   !metadata::loaded_task(*v->root,*before_xml,d.map))return false;
            }else if(!transition(d,v->proof.journal,*intermediate)||!story_roots_unchanged(d,*intermediate,*story))return false;
            expected=*actual;return true;
        };
        const auto& primary_source=d.conjunction_source?d.conjunction_source:d.story_info;
        bool all=primary_source&&apply(d.give_info,*primary_source);
        if(all)for(const auto& addition:d.story_additions)if(!apply(addition.flag,addition.source)){all=false;break;}
        if(!all){
            if(started){quarantine(receipt);return Status::requires_recovery;}
            return outcome_preflight_failure();
        }
        expected_sequence_info=std::move(expected);
    }else if(d.kind==Kind::story_replace){
        // Exact direct-local stock owner, no queued echo from either side.
        // OnReceiveInfo is the same public override invoked synchronously
        // by stock TransferInfo(true); it appends the real original record.
        if(!before_pair_info||!safe_callbacks()||!removal_callbacks_clear(*story)||!stock_story_queue_idle(*story)||
           !(canonical_info_rows(*story)==before_pair_info)||!exclusive.clean()){
            gate().deny_unstarted(receipt);return Status::stale;
        }
        const auto earliest=Level().GetGameTime();
        story->OnReceiveInfo(d.give_info.c_str()); // stock return also depends on local UI; verify registry instead
        const auto latest=Level().GetGameTime();
        auto added=canonical_info_rows(*story);const auto intermediate=canonical();
        if(!added||!metadata::exact_info_append(*before_pair_info,*added,d.give_info,earliest,latest)||
           !intermediate||!transition(d,v->proof.journal,*intermediate)||!exclusive.clean()||
           !story_roots_unchanged(d,*intermediate,*story)||Level().GameTaskManager().OXRMP_TaskRows()!=before_story_tasks||
           !(story_markers()==before_story_markers)||!(current_story_removal(d)==d.replacement)||
           !safe_callbacks()||!removal_callbacks_clear(*story)||!stock_story_queue_idle(*story)){
            quarantine(receipt);return Status::requires_recovery;
        }
        // The pinned stock helper walks the complete m_GiveInfo list
        // before any m_DisableInfo. Prove each remaining actual receive
        // and preserve the original root/marker/INFO_DATA registries.
        for(const auto& addition:d.story_additions){
            const auto source=current_story_source(addition.flag);
            if(!source||!(*source==addition.source)||story->HasInfo(addition.flag.c_str())||
               !(canonical_info_rows(*story)==added)||!exclusive.clean()||!safe_callbacks()||
               !removal_callbacks_clear(*story)||!stock_story_queue_idle(*story)){
                quarantine(receipt);return Status::requires_recovery;
            }
            const auto earliest_addition=Level().GetGameTime();
            story->OnReceiveInfo(addition.flag.c_str());
            const auto latest_addition=Level().GetGameTime();const auto next=canonical_info_rows(*story);const auto exact=canonical();
            if(!next||!metadata::exact_info_append(*added,*next,addition.flag,earliest_addition,latest_addition)||!exact||
               !transition(d,v->proof.journal,*exact)||!story_roots_unchanged(d,*exact,*story)||!exclusive.clean()||
               Level().GameTaskManager().OXRMP_TaskRows()!=before_story_tasks||!(story_markers()==before_story_markers)||
               !(current_story_removal(d)==d.replacement)||!safe_callbacks()||!removal_callbacks_clear(*story)||!stock_story_queue_idle(*story)){
                quarantine(receipt);return Status::requires_recovery;
            }
            added=*next;
        }
        expected_removed_info=metadata::remove_info_row(*added,d.replacement->flag);
        if(!expected_removed_info||!(canonical_info_rows(*story)==added)||!(current_story_removal(d)==d.replacement)||
           !exclusive.clean()||!safe_callbacks()||!removal_callbacks_clear(*story)||!stock_story_queue_idle(*story)){
            quarantine(receipt);return Status::requires_recovery;
        }
        story->OnDisableInfo(d.replacement->flag.c_str());
    }else if(d.kind==Kind::story_disable){
        // The actual public actor override removes the flag and performs
        // the stock UI/receive callback semantics. In exact direct-local SP
        // GE_INFO_TRANSFER has only a redundant broadcast back to the same
        // stock owner. Do not enqueue an old inverse echo that could erase a
        // later legitimate re-grant. No previously queued echo is permitted.
        if(!removal_callbacks_clear(*story)||!stock_story_queue_idle(*story)){gate().deny_unstarted(receipt);return Status::stale;}
        story->OnDisableInfo(d.give_info.c_str());
    }else if((d.passive_roots||story_money_helper(d))&&d.kind==Kind::story){
        // Same actual original actor override, no duplicate local GE_INFO
        // echo and no early native task-state or opaque script invocation.
        if(!registry_effect_current()||!safe_callbacks()||!stock_story_queue_idle(*story)||canonical_info_rows(*story)!=before_passive_info||!exclusive.clean()){
            gate().deny_unstarted(receipt);return Status::stale;
        }
        story->OnReceiveInfo(d.give_info.c_str());
    }else story->TransferInfo(d.give_info.c_str(),true);
    const auto primary_end=Level().GetGameTime();
    if(before_passive_info){
        const auto now_info=canonical_info_rows(*story);
        if(!now_info||!metadata::exact_info_append(*before_passive_info,*now_info,d.give_info,primary_time,primary_end)||!safe_callbacks()){
            quarantine(receipt);return Status::requires_recovery;
        }
        if(registry_effect)registry_expected_info=*now_info;
    }
    if(prefix_started){
        expected_grant_info=canonical_info_rows(*story);
        if(!expected_grant_prefix_info||!expected_grant_info||
           !metadata::exact_info_append(*expected_grant_prefix_info,*expected_grant_info,d.give_info,primary_time,primary_end)||
           !current_grant_prefix(d,*story,true)||!safe_callbacks()||!exclusive.clean()){
            quarantine(receipt);return Status::requires_recovery;
        }
    }
    if(d.outcome_source){
        first_outcome_info=d.conjunction_source?expected_sequence_info:canonical_info_rows(*story);
        if(!before_outcome_info||!first_outcome_info||!current_outcome_sources(d,*story,false)||
           (d.conjunction_source?!(canonical_info_rows(*story)==first_outcome_info):
             !metadata::exact_info_append(*before_outcome_info,*first_outcome_info,d.give_info,primary_time,primary_end))){
            quarantine(receipt);return Status::requires_recovery;
        }
    }
    const bool resolved=!lookup||lookup->accepted();lookup.reset(); // no grant lookup during subsequent native effects
    if(!resolved){quarantine(receipt);return Status::requires_recovery;}
    const auto immediate=canonical();
    if(!exclusive.clean()||!immediate||!(immediate->context==v->proof.scope.context)||g_actor!=story||!terminal_info_readback(d,[&](const std::string& flag){return story->HasInfo(flag.c_str());},false)||!safe_callbacks()){quarantine(receipt);return Status::requires_recovery;}
    if(d.symbolic_effect&&!(current_story_source(d.give_info)==d.symbolic_effect)){
        quarantine(receipt);return Status::requires_recovery;
    }
    if(expected_close){
        // Pinned CPhrase's TWO-speaker Action transfers its original XML
        // info FIRST. Never close another conversation, replay Lua or issue
        // a second info write when the exact participant is lost afterwards.
        const auto owners=close_owners();
        if(!owners||owners!=expected_close){quarantine(receipt);return Status::requires_recovery;}
        owners->first->StopTalk();
        const auto after_first=close_owners();
        if(after_first!=expected_close||!exclusive.clean()){quarantine(receipt);return Status::requires_recovery;}
        after_first->second->StopTalk();
        if(close_owners()!=expected_close||!exclusive.clean()){quarantine(receipt);return Status::requires_recovery;}
    }
    if(d.kind!=Kind::grant&&!story_only(d.kind)){
        // Exactly the original loaded native terminal predicate. Stock
        // UpdateState checks failure before the completion conjunction;
        // require its actual result, never reinterpret a failed job as a
        // successful turn-in.
        const auto& checked=immediate;
        const auto current_xml=metadata::task_xml(CGameTaskManager::m_gameTaskXml,d.task);
        const auto terminal=d.kind==Kind::progress?eTaskStateInProgress:
            (d.kind==Kind::fail?eTaskStateFail:eTaskStateCompleted);
        if(!d.root||!v->root||!checked->roots.count(*d.root)||checked->roots.at(*d.root)!=v->root||!current_xml||
           current_xml->complete_info!=d.complete_info||current_xml->fail_info!=d.fail_info||current_xml->complete_additional!=d.completion.additional||current_xml->fail_additional!=d.failure.additional||!(current_xml->signals==d.signals)||!(current_xml->icon==d.icon)||!metadata::loaded_task(*v->root,*current_xml,d.map)||
           v->root->Objective(ROOT_TASK_OBJECTIVE).UpdateState()!=terminal){quarantine(receipt);return Status::requires_recovery;}
        if(d.map){
            const auto exact=active_task_marker(v->root,*current_xml);
            if(!before_markers||!exact||!(exact->proof==*d.map)||!(exact->roster==*before_markers)){quarantine(receipt);return Status::requires_recovery;}
        }
        // A genuine earlier AND condition leaves the actual task active.
        // SetTaskState(inprogress) is not harmless: do not call it at all.
        if(d.kind!=Kind::progress){
            if(d.outcome_source&&(!first_outcome_info||!(canonical_info_rows(*story)==first_outcome_info)||
               !current_outcome_sources(d,*story,false)||!safe_callbacks()||!exclusive.clean())){quarantine(receipt);return Status::requires_recovery;}
            const auto outcome_time=Level().GetGameTime();
            Level().GameTaskManager().SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE);
            const auto outcome_end=Level().GetGameTime();
            if(d.outcome_source){
                expected_outcome_info=canonical_info_rows(*story);
                // Stock SGameTaskObjective::SetTaskState -> SendInfo has
                // applied the exact original ordered XML output list. Never
                // grant any output a second time or pay on a partial list.
                if(!first_outcome_info||!expected_outcome_info||!metadata::exact_info_appends(*first_outcome_info,*expected_outcome_info,signal,selected_signal_additions(d),outcome_time,outcome_end)||
                   !current_outcome_sources(d,*story,true)||!safe_callbacks()||!exclusive.clean()){
                    quarantine(receipt);return Status::requires_recovery;
                }
            }
        }
    }
    auto after=canonical();const auto host=read_actor(ticket,witness);const auto* scope=host?&host->scope:nullptr;
    auto* guest=after&&host?current_actor(*host,after->context):nullptr;
    if(!after||!scope||!guest||!exclusive.clean()||!community_matches(v->member_community,host)||scope->actor!=v->proof.scope.actor_object||!scope->lease_life.same(v->proof.scope.lease)||
       !scope->owner_life.same(v->proof.scope.owner_life)||!scope->scene_life.same(v->proof.scope.scene_life)||!scope->actor_life.same(v->proof.scope.actor_life)){
        quarantine(receipt);return Status::requires_recovery;}
    // Reconfirm the exact actual native root from loaded stock metadata.
    const auto tx=story_only(d.kind)?std::optional<metadata::TaskXml>{}:metadata::task_xml(CGameTaskManager::m_gameTaskXml,d.task);
    const auto* rows=Level().GameTaskManager().OXRMP_TaskRows();
    if(!story_only(d.kind)&&(!rows||!exact_task_family(*rows,*after,d.task))){quarantine(receipt);return Status::requires_recovery;}
    CGameTask* task=nullptr;
    if(d.root){
        // Native active instance identity remains exact across the write.
        // Do not select by task name: an earlier completed/failed instance
        // of a repeatable stock job can have exactly the same ID.
        const auto selected=after->roots.find(*d.root);
        if(!v->root||selected==after->roots.end()||selected->second!=v->root){quarantine(receipt);return Status::requires_recovery;}
        if(rows)for(const auto& row:*rows)if(row.game_task==v->root){
            if(task||row.task_id!=d.task.c_str()||row.game_task->m_ID!=d.task.c_str()||
               row.game_task->m_ReceiveTime!=d.root->received){quarantine(receipt);return Status::requires_recovery;}
            task=row.game_task;
        }
    }else if(d.kind==Kind::grant&&rows)for(const auto& row:*rows)if(row.game_task&&row.game_task->m_ID==d.task.c_str()){
        // New static constructor must create exactly one original ID.
        if(task||row.task_id!=d.task.c_str()){quarantine(receipt);return Status::requires_recovery;}
        task=row.game_task;
    }
    std::optional<ActiveTaskMarker> granted_marker;
    if(d.map_grant&&tx&&task)granted_marker=active_task_marker(task,*tx);
    const auto actual_map=granted_marker?std::optional<TaskMap>(granted_marker->proof):d.map;
    const auto retained_progress_marker=[&](){
        if(d.kind!=Kind::progress||!d.map||!before_markers||!tx||!task)return false;
        const auto current=active_task_marker(task,*tx);
        return current&&current->proof==*d.map&&current->roster==*before_markers;
    };
    const bool settled=d.kind==Kind::finish||d.kind==Kind::fail;
    if(!story_only(d.kind)&&(!tx||!task||g_actor!=story||tx->complete_info!=d.complete_info||tx->fail_info!=d.fail_info||tx->complete_additional!=d.completion.additional||tx->fail_additional!=d.failure.additional||!(tx->signals==d.signals)||!(tx->icon==d.icon)||
       !map_source_matches(tx->map,d.map,d.map_grant)||!metadata::loaded_task(*task,*tx,actual_map,settled)||
       !terminal_info_readback(d,[&](const std::string& flag){return story->HasInfo(flag.c_str());})||
       (d.map&&(!before_markers||(d.kind==Kind::progress?!retained_progress_marker():!exact_task_marker_removed(*d.map,d.task,*before_markers))))||
       (d.map_grant&&(!before_markers||!granted_marker||!grant_enum_matches(*d.map_grant)||!story->OXRMP_NoBoundCallback(GameObject::eMapLocationAdded)||
          !task_marker::exact_marker_added(*d.map_grant,granted_marker->proof,d.task,*before_markers,granted_marker->roster)||
          !granted_map_appearance(*d.map_grant,granted_marker->proof))))){
        quarantine(receipt);return Status::requires_recovery;}
    const auto contact_match=contact(*guest,after->context,*scope,registry_effect);
    if(!contact_match||contact_match->script!=v->proof.scope.script||contact_match->registry_identity!=v->proof.scope.registry_identity||contact_match->object!=v->proof.scope.contact||contact_match->agent!=v->proof.scope.agent||contact_match->object->story_id()!=v->proof.scope.story){quarantine(receipt);return Status::requires_recovery;}
    const typed_stock_quest::Scope fresh{after->context,scope->peer,scope->native_actor,scope->native_client,contact_match->object->ID(),contact_match->object->story_id(),contact_match->agent,scope->member.player(),scope->lease_life,scope->actor_life,scope->scene_life,scope->owner_life,contact_match->object,scope->actor,scope->native_owner,visit_identity(*scope),contact_match->script,contact_match->registry_identity};
    auto gb=bag(*guest,scope),hb=bag(*story);if(!gb||!hb){quarantine(receipt);return Status::requires_recovery;}
    std::optional<NpcBalance> npc_cash;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    if(v->proof.bags.counterparty){
        npc_cash=personal_currency::native::managed_npc_balance(ticket,witness,*scope,fresh);
        if(!npc_cash){quarantine(receipt);return Status::requires_recovery;}
    }
#endif
    if(!d.grant_prefix.empty()&&(!task||!story_roots_unchanged(d,*after,*story,task))){quarantine(receipt);return Status::requires_recovery;}
    if(d.outcome_source||(d.conjunction_source&&!flag_only(d.kind))||!d.grant_prefix.empty()){
        const auto flags=canonical_info(*story);
        const auto& expected=!d.grant_prefix.empty()?expected_grant_info:d.outcome_source?expected_outcome_info:expected_sequence_info;
        if(!flags||!expected||!(canonical_info_rows(*story)==expected)||
           !exclusive.clean()||!gate().confirm_progress(receipt,fresh,*after,{*gb,*hb,npc_cash},*flags)){
            quarantine(receipt);return Status::requires_recovery;
        }
    }
    std::optional<stock_dialogue::InfoFlags> sealed_helper_flags;
    if(story_money_helper(d)){
        // Unlike a direct typed completed task, these original stock
        // dialogue payouts are anchored by the exact authored new shared
        // flag(s). No currency claim until the actual full before/after
        // flag delta, unchanged native task roster/map and both bags seal.
        const auto flags=canonical_info(*story);
        if(!flags||!relocation_current()||!safe_callbacks()||!exclusive.clean()||
           !(current_story_info(d)==d.story_info)||!story_roots_unchanged(d,*after,*story)||
           Level().GameTaskManager().OXRMP_TaskRows()!=before_story_tasks||!before_story_markers||!(story_markers()==before_story_markers)||
           (d.kind==Kind::story_sequence&&(!expected_sequence_info||canonical_info_rows(*story)!=expected_sequence_info||!current_story_additions(d)))||
           !gate().confirm_progress(receipt,fresh,*after,{*gb,*hb,npc_cash},*flags)){
            quarantine(receipt);return Status::requires_recovery;
        }
        sealed_helper_flags=*flags;
    }
    if(d.reward){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(!relocation_current()){quarantine(receipt);return Status::requires_recovery;}
        if(d.conjunction_source&&!d.reward->stock_member_first){
            const auto checked=GEnv.ScriptEngine?stock_script_shape::review(GEnv.ScriptEngine->lua(),d.reward->action,
                stock_script_shape::Role::root_action):std::nullopt;
            if(!checked||(d.item_payment?!exact_handoff_action(d,d.reward->action,*checked):
                (!stock_script_shape::pure_terminal_credit(*checked)||checked->money!=d.reward->amount||
                 checked->money_transfer!=d.reward->from_contact||d.reward->to_contact))||!exclusive.clean()){
                // The original native root/flags already changed; never
                // pay a rebound callback or abandon a partly committed job.
                quarantine(receipt);return Status::requires_recovery;
            }
        }
        // No money until the actual canonical stock transition is complete,
        // other tasks and both bags are unchanged, and our owner receipt
        // has been consumed once for exactly the original reward.
        const auto mint=gate().claim_reward(receipt,fresh,*after,{*gb,*hb,npc_cash});
        if(!mint||!gb->custody||!exclusive.clean()){quarantine(receipt);return Status::requires_recovery;}
        const bool paid=remote_bag_read?
            ((!d.item_payment||(item_ready&&remote_handoff&&gb->handoff_settlement))&&remote_wallet_read&&gb->wallet_settlement&&
             personal_currency::native::managed_observed_wallet_reward(ticket,witness,*scope,fresh,*gb->custody,npc_cash,*mint,*remote_wallet_read)):
            ((mint->from_contact||mint->to_contact)?
             (npc_cash&&personal_currency::native::managed_transfer_reward(ticket,witness,*scope,fresh,*gb->custody,*npc_cash,mint->amount,mint->to_contact)):
             personal_currency::native::managed_mint_reward(ticket,witness,*scope,*gb->custody,mint->amount));
        if(!paid){quarantine(receipt);return Status::requires_recovery;}
        if(npc_cash)npc_cash=personal_currency::native::managed_npc_balance(ticket,witness,*scope,fresh);
        gb=bag(*guest,scope);hb=bag(*story);after=canonical();
        if(!after||!exclusive.clean()||!gb||!hb){quarantine(receipt);return Status::requires_recovery;}
#else
        quarantine(receipt);return Status::requires_recovery;
#endif
    }
    if(d.map_grant){
        const auto final_marker=active_task_marker(task,*tx);
        if(!before_markers||!granted_marker||!final_marker||!(final_marker->proof==granted_marker->proof)||!grant_enum_matches(*d.map_grant)||
           g_actor!=story||!story->OXRMP_NoBoundCallback(GameObject::eMapLocationAdded)||!task_marker::exact_marker_added(*d.map_grant,final_marker->proof,d.task,*before_markers,final_marker->roster)||
           !granted_map_appearance(*d.map_grant,final_marker->proof)){
            quarantine(receipt);return Status::requires_recovery;
        }
    }
    if(story_only(d.kind)){
        if(Level().GameTaskManager().OXRMP_TaskRows()!=before_story_tasks||!before_story_markers||!(story_markers()==before_story_markers)||
           !(current_story_info(d)==d.story_info)||!story_roots_unchanged(d,*after,*story)||
           (d.kind==Kind::story_sequence&&(!expected_sequence_info||!(canonical_info_rows(*story)==expected_sequence_info)||
             !current_story_additions(d)||!safe_callbacks()||!stock_story_queue_idle(*story)))||
           (d.kind==Kind::story_replace&&(!(current_story_removal(d)==d.replacement)||!(d.story_additions.empty()||current_story_additions(d))))||
           ((d.kind==Kind::story_disable||d.kind==Kind::story_replace)&&(!expected_removed_info||!(canonical_info_rows(*story)==expected_removed_info)||
             !removal_callbacks_clear(*story)||!stock_story_queue_idle(*story)))){
            quarantine(receipt);return Status::requires_recovery;
        }
    }
    if(d.conjunction_source){
        const auto& expected=d.outcome_source?expected_outcome_info:expected_sequence_info;
        if(!expected||!(canonical_info_rows(*story)==expected)||!(current_story_source(d.give_info)==d.conjunction_source)||
           !current_story_additions(d)||!safe_callbacks()||
           Level().GameTaskManager().OXRMP_TaskRows()!=before_story_tasks||
           ((!d.map||d.kind==Kind::progress)&&!(story_markers()==before_story_markers))){
            quarantine(receipt);return Status::requires_recovery;
        }
    }
    if(!d.grant_prefix.empty()){
        // The real grant and optional exact marker constructor are already
        // verified above. Preserve the whole ordered native info vector and
        // native task registry; an unmarked grant cannot alter any marker.
        if(!prefix_started||!expected_grant_info||!(canonical_info_rows(*story)==expected_grant_info)||
           !current_grant_prefix(d,*story,true)||!safe_callbacks()||
           Level().GameTaskManager().OXRMP_TaskRows()!=before_story_tasks||
           (!d.map_grant&&!(story_markers()==before_story_markers))){quarantine(receipt);return Status::requires_recovery;}
    }
    if(flag_only(d.kind)){
        const auto flags=canonical_info(*story);
        // Gate confirms exactly one new real info flag, all previously held
        // flags and actual task identities unchanged, and no wallet/item
        // effect. Only then can this owner frame acknowledge the choice.
        if(!flags||!exclusive.clean()||(sealed_helper_flags?*sealed_helper_flags!=*flags:
           !gate().confirm_progress(receipt,fresh,*after,{*gb,*hb,npc_cash},*flags))){
            quarantine(receipt);return Status::requires_recovery;
        }
    }
    if(d.outcome_source&&(!expected_outcome_info||!(canonical_info_rows(*story)==expected_outcome_info)||
       !current_outcome_sources(d,*story,true))){quarantine(receipt);return Status::requires_recovery;}
    // The existing ordered sequence/replacement lanes seal every real
    // INFO_DATA row, not just its flag set. Use that exact final expected
    // vector for the source-registered receipt, never a new snapshot.
    if(registry_effect){
        if(d.kind==Kind::story_sequence)registry_expected_info=expected_sequence_info;
        else if(d.kind==Kind::story_replace||d.kind==Kind::story_disable)registry_expected_info=expected_removed_info;
    }
    if(registry_effect&&(!registry_expected_info||canonical_info_rows(*story)!=registry_expected_info||
       !registry_task_sources_installed()||
       (!registry_rule&&(!v->registry_frame||!registry_xml_installed(v->registry_frame->registry_source)))||
       !safe_callbacks()||!stock_story_queue_idle(*story)||!exclusive.clean())){
        quarantine(receipt);return Status::requires_recovery;
    }
    if((d.map&&(!before_markers||(d.kind==Kind::progress?!retained_progress_marker():!exact_task_marker_removed(*d.map,d.task,*before_markers))))||!gate().finish(receipt,fresh,*after,{*gb,*hb,npc_cash})){
        quarantine(receipt);return Status::requires_recovery;}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    // The genuine stock flag and unchanged canonical native root have been
    // committed. Retain the single claimant before returning to stock's
    // later task evaluation. No guest payment has occurred in this choice.
    if(dynamic_claim&&!stock_dynamic_reward::arm(std::move(*dynamic_claim),*after,*scope)){
        quarantine(receipt);return Status::requires_recovery;}
    // A real original ordered append/removal is attributable only when the
    // entire canonical native vector agrees with the signed Gate effect.
    // Includes typed NPC actions and exact existing member item/money
    // turn-ins; neither arbitrary Lua nor a caller-supplied task ID.
    if(source_task_info_before&&story_only(d.kind)){
        const auto actual=canonical_info_rows(*story);
        if(actual&&(!registry_effect||(registry_expected_info&&*actual==*registry_expected_info))){
            auto expected=*source_task_info_before;metadata::InfoRows appended;
            std::optional<std::pair<std::string,std::uint64_t>> removed;
            const auto append=[&](const std::string& flag){
                if(std::any_of(expected.begin(),expected.end(),[&](const auto& row){return row.first==flag;}))return false;
                const auto row=std::find_if(actual->begin(),actual->end(),[&](const auto& r){return r.first==flag;});
                if(row==actual->end())return false;
                expected.push_back(*row);appended.push_back(*row);return true;
            };
            const auto remove=[&](const std::string& flag){
                const auto row=std::find_if(expected.begin(),expected.end(),[&](const auto& r){return r.first==flag;});
                if(row==expected.end()||removed)return false;
                removed=*row;expected.erase(row);return true;
            };
            bool matched=d.kind==Kind::story_disable?remove(d.give_info):append(d.give_info);
            for(const auto& addition:d.story_additions)matched=matched&&append(addition.flag);
            if(d.replacement)matched=matched&&remove(d.replacement->flag);
            if(matched&&expected==*actual){
                const auto& witness=v->proof.scope;
                const stock_task_grant::GuestClaim claim{after->context,witness.member,witness.peer,witness.lease,
                    witness.actor_life,witness.scene_life,witness.owner_life};
                for(const auto& row:appended)stock_task_grant::arm_guest_flag(claim,row.first,row.second);
                if(removed)stock_task_grant::arm_guest_removal(claim,removed->first,removed->second);
            }
        }
    }

#endif
    // Existing canonical owner-frame journal updater publishes the actual
    // native postcondition only. No synthetic guest dialogue/reward card.
    // A deferred item's native provider must also complete its final actual
    // NPC recheck before publishing the new canonical edition.
    if(!d.item_payment&&!stock_quest::refresh_canonical_journal())oxrmp::native::invalidate_journal_observation();
    managed_conversations().invalidate_after_write(); // all pre-write visitor offers are stale
    return Status::committed;
 }
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
bool journal_unchanged(const stock_quest::View& expected,const stock_quest::View& actual){
    return actual.valid()&&actual.context==expected.context&&actual.roots==expected.roots&&actual.book.rows==expected.book.rows;
}
void fail_handoff()noexcept{
    if(!handoff()||handoff()->final)return;
    const auto receipt=handoff()->receipt;
    handoff()->final=native_guest_dialogue::Outcome{native_guest_dialogue::Status::recovery,{},{},{},{},{}};
    {
        HandoffWindow call;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(handoff()->shared){quarantine(receipt);return;} // never abort an unrelated private bag provider
#endif
        if(handoff()->remote){
            // During teardown/timeout the owner callback may be absent;
            // fence the retained native global receipt, never an unrelated
            // local fixture. The exact Registry row retires its own fault.
            if(remote_handoff&&remote_dialogue_receipt&&remote_dialogue_receipt->link_lifetime().same(handoff()->lease.control_lifetime()))remote_handoff->abort();
            else {managed_supply::npc_handoff::journal().fail();managed_supply::world_drop::journal().fail();}
        }else pending_inventory::managed_npc_handoff_abort();
    }
    quarantine(receipt);
}
// Re-read the exact loaded original topic, all reviewed conditions and the
// canonical native task definition. The consumed supply predicates are read
// against the proven pre-handoff bag, never against a fake replenishment.
// The exact physical receipt separately proves its ONLY intended removal.
bool recheck_handoff_source(const DeferredHandoff& p,const gs::HostActorView& host,const stock_quest::View& journal,
                            const Bag& current,const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness){
    const auto& before=p.terminal.proof;const auto& d=before.definition;
    if(!d.item_payment||!GEnv.ScriptEngine||!g_actor||g_actor!=p.terminal.story||!callbacks_clear(*g_actor))return false;
    const auto known=canonical_info(*g_actor);if(!known)return false;
    const auto community=managed_member_community(host);if(community!=p.terminal.member_community)return false;
    const auto live=contact(*host.actor,journal.context,host.scope);
    if(!live||live->object!=before.scope.contact||live->agent!=before.scope.agent)return false;
    const auto names=available_topics(*g_actor,*live->owner);
    if(!names||std::none_of(names->begin(),names->end(),[&](const shared_str& name){return name.c_str()&&d.dialogue==name.c_str();}))return false;
    const auto* source=unique<CPhraseDialog>(d.dialogue.c_str());if(!source||!source->_xml)return false;
    auto& xml=*source->_xml;RestoreXmlRoot restore{xml,xml.GetLocalRoot()};
    auto graph=metadata::dialogue_graph_xml(xml,xml.NavigateToNode(xml.GetRoot(),"dialog",source->pos_in_file),d.dialogue);
    if(!graph)return false;CPhraseDialog actual;actual.Load(d.dialogue.c_str());if(!metadata::loaded_graph(actual,*graph))return false;
    const auto member=member_supplies(*host.actor,host.scope,before.bags.guest);
    const auto wallet=current.custody?read_managed_wallet(ticket,witness,host.scope,*current.custody):std::nullopt;
    sd::InfoReads reads;std::set<std::string> eligible;sd::ReviewedConditions reviewed;
    sd::PredicateReads identity;
    const auto allowed=graph_predicate(*known,reads,graph->have,graph->lacks,graph->conditions,member,before.bags.guest,wallet,community,identity);
    if(!allowed||!*allowed)return false;
    if(!graph->conditions.empty())reviewed.emplace("",std::move(identity));
    for(auto& n:graph->nodes){
        const auto& raw=(n.id=="0"&&!graph->caption.empty())?graph->caption:n.text;
        n.label=dialogue_view::label(StringTable().translate(raw.c_str()).c_str(),dialogue_hud::russian(),dialogue_label_max);
        sd::PredicateReads shape;
        const auto pass=graph_predicate(*known,reads,n.have,n.lacks,n.conditions,member,before.bags.guest,wallet,community,shape);
        if(!pass)return false;
        if(!n.conditions.empty())reviewed.emplace(n.id,std::move(shape));
        if(*pass)eligible.insert(n.id);
    }
    if(!(*graph==p.visit.graph)||reads!=p.visit.info_reads||eligible!=p.visit.eligible||reviewed!=p.visit.reviewed)return false;
    const auto* node=graph->get(d.phrase);if(!node||!node->next.empty()||node->action!=d.item_payment->action)return false;
    const auto shape=stock_script_shape::review(GEnv.ScriptEngine->lua(),node->action,stock_script_shape::Role::root_action);
    if(!shape||!exact_handoff_action(d,node->action,*shape))return false;
    // A physical handoff may accompany only the whole original same-root
    // AND completion, never a discounted first flag or a new guessed task.
    if(bool(d.conjunction_source)!=!node->more_info.empty())return false;
    CGameTask* exact_root=nullptr;const auto& raw=(node->id=="0"&&!graph->caption.empty())?graph->caption:node->text;
    auto fresh=d.conjunction_source?derive_story_sequence(graph->id,node->id,node->info,node->more_info,node->label,node->text,raw,node->have,node->lacks,*g_actor,journal,exact_root):
        derive_info(graph->id,node->id,node->info,node->label,node->text,raw,node->have,node->lacks,*g_actor,journal,exact_root);
    if(!fresh||exact_root!=p.terminal.root)return false;
    fresh->item_payment=d.item_payment;fresh->reward=d.reward;
    return tq::same_definition(*fresh,d)&&known==canonical_info(*g_actor);
}
#endif
}
bool registered_wallet_contact(const guest_story::Scope& s,const typed_stock_quest::Scope& expected,CActor& member)noexcept{
    try{
        const bool vano=expected.script==script_dialogue::Person::vano&&!expected.registry_identity;
        const bool paid_guide=script_dialogue::is_generic(expected.script)&&expected.registry_identity;
        if((!vano&&!paid_guide)||expected.story!=INVALID_STORY_ID||
           !tq::valid(expected)||!guest_story::valid(s)||!script_read_window(s)||s.actor!=&member||member.ID()!=s.native_actor||
           expected.context.epoch!=s.session||expected.context.generation!=s.generation||!(expected.context.world==s.world))return false;
        const auto live=contact(member,expected.context,s,true);
        if(!live||live->simulation||live->script!=expected.script||live->registry_identity!=expected.registry_identity||
           (paid_guide&&!stock_route_autosave::paid_wallet_contact(s,*live->object)))return false;
        const tq::Scope exact{expected.context,s.peer,s.native_actor,s.native_client,live->object->ID(),
            live->object->story_id(),live->agent,s.member.player(),s.lease_life,s.actor_life,s.scene_life,s.owner_life,
            live->object,s.actor,s.native_owner,visit_identity(s),live->script,live->registry_identity};
        return same_scope(exact,expected);
    }catch(...){return false;}
}
bool poisoned()noexcept{return corrupt.load();}
int dynamic_reward_due(CGameTask* root,const char* id,double amount,bool no_items)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    return stock_dynamic_reward::observe(root,id,amount,no_items);
#else
    (void)root;(void)id;(void)amount;(void)no_items;return 0;
#endif
}
bool shared_turnin_pending()noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    return handoff()&&handoff()->shared&&!handoff()->final;
#else
    return false;
#endif
}
bool dynamic_reward_pending()noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    return stock_dynamic_reward::pending();
#else
    return false;
#endif
}
bool dynamic_reward_faulted()noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    return stock_dynamic_reward::faulted();
#else
    return false;
#endif
}
void dynamic_reward_tick()noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    stock_dynamic_reward::tick();
#endif
}
void dynamic_reward_verified_load(personal::Guid campaign,const party_profile::World& world,std::uint64_t load)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    stock_dynamic_reward::verified_load(campaign,world,load);
#else
    (void)campaign;(void)world;(void)load;
#endif
}
void dynamic_reward_new_game()noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    stock_dynamic_reward::new_game();
#endif
}
Result offer(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness)noexcept{
    if(poisoned())return {Status::requires_recovery,{}};
    if(conversation_active())return {};
    try{Status why;const auto v=inspect(ticket,witness,why);if(!v)return {why,{}};auto o=gate().publish(v->proof,Clock::now());return {o?Status::offered:Status::unavailable,std::move(o)};}catch(...){return {};}
}
Status commit(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,std::uint64_t token)noexcept{
    if(poisoned())return Status::requires_recovery;
    if(conversation_active())return Status::unavailable;
    std::optional<Gate::Receipt> receipt;
    try{
        stock_quest::Window exclusive(true);if(!exclusive.permitted())return Status::unavailable;
        Status why;auto v=inspect(ticket,witness,why);if(!v){gate().cancel(token);return why;}
        receipt=gate().take(token,v->proof,Clock::now());if(!receipt)return Status::stale;
        return execute(&*v,ticket,witness,*receipt,exclusive);
    }catch(...){if(receipt){quarantine(*receipt);return Status::requires_recovery;}gate().cancel(token);return Status::unavailable;}
}
bool conversation_active()noexcept{
    try{
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(handoff()){
            if(!npc_handoff_active()&&!handoff()->final&&(!handoff()->lease.alive()||Clock::now()>=handoff()->deadline))fail_handoff();
            if(handoff()&&handoff()->final&&!handoff()->lease.alive())handoff().reset();
            if(handoff())return true;
        }
#endif
        const auto link=normal();
        if(conversation().expired(Clock::now())||(link.peer&&
           (oxrmp::native::talk_offer_owner()!=link.peer||oxrmp::native::talk_offer().generation!=link.generation))){
            conversation().clear();close_normal();
        }
        return conversation().active()||managed_conversations().active(Clock::now());
    }catch(...){conversation().clear();close_normal();return true;}
}
void conversation_cancel()noexcept{conversation().clear();close_normal();}
static ConversationResult begin_checked(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,ActorReader read_actor,bool allow_catalogue=false,
    sd::Session* managed_visit=nullptr,const native_guest_dialogue::Accepted* original_request=nullptr)noexcept{
    if(poisoned())return {Status::requires_recovery,{},{},{},{}};
    auto& visit=managed_visit?*managed_visit:conversation();
    if(managed_visit?(visit.active()||conversation().active()):conversation_active())return {};
    std::optional<Gate::Receipt> auto_receipt;
    bool automatically_committed=false;
    try{
        stock_quest::Window exclusive(true);if(!exclusive.permitted())return {};
        std::vector<sd::Frame> candidates;
        auto inspected=inspect_graph(ticket,witness,read_actor,nullptr,allow_catalogue?&candidates:nullptr);
        if(!inspected||!exclusive.clean())return {};
        const auto bound=inspected->frame.scope;
        if(managed_visit&&(!managed_conversations().bound(visit,bound)||managed_conversations().occupied(bound,&visit)))return {};
        // Copy the actual first spoken NPC line from this exact original
        // entry. If the supplied dummy path commits a ready flag, its
        // same Begin still speaks this original pre-write greeting, not
        // the next independent visit's post-ready passive greeting.
        const auto opening=inspected->opening;
        const auto static_variants=inspected->opening_variants;
        const auto live_begin=[&]{return managed_visit&&original_request&&original_request->request().verb==native_guest_dialogue::Verb::begin&&
            original_request->live(native_guest_motion::millis())&&original_request->lease().body_lifetime().same(bound.lease);};
        if(!opening.empty()&&!live_begin())return {};
        if((inspected->hello||static_variants)&&!live_begin())return {};
        std::optional<std::string> selected_static_opening;
        const auto materialize_static_opening=[&]{
            if(!static_variants||static_variants->lines.size()<2||static_variants->lines.size()>8||static_variants->dummy_draws>24||
               !exclusive.clean()||!live_begin()||g_actor!=inspected->story||Level().Objects.net_Find(bound.npc)!=bound.contact||
               !managed_conversations().bound(visit,bound)||managed_conversations().occupied(bound,&visit))return false;
            if(selected_static_opening)return true; // do not draw again when the menu is later materialized
            // Only the accepted native Begin consumes stock randomness,
            // after every possible payload has been checked by the caller.
            for(unsigned n=0;n<static_variants->dummy_draws;++n)(void)Random.randI(1);
            const auto row=Random.randI(0,static_cast<int>(static_variants->lines.size()));
            selected_static_opening=static_variants->lines[row].second;return true;
        };
        const auto* automatic=sd::automatic_evacuation(inspected->frame);
        if(!automatic)automatic=sd::automatic_intro(inspected->frame);
        if(automatic){
            // The original supplied start contains a stock automatic
            // effect, not a clickable quest choice. Only this authenticated
            // native BEGIN for the exact actual NPC can run that one proven
            // terminal. No fake member speech or selection token is sent.
            if(!managed_visit||!original_request||original_request->request().verb!=native_guest_dialogue::Verb::begin||
               !original_request->live(native_guest_motion::millis())||!original_request->lease().body_lifetime().same(bound.lease)||
               !candidates.empty()||!exclusive.clean())return {};
            const auto native=inspected->roots.find(automatic->phrase);
            if(native==inspected->roots.end()||native->second)return {};
            Inspection terminal{{bound,*automatic,inspected->frame.journal,inspected->frame.bags},inspected->story,native->second,inspected->community};
            // Execute rechecks the exact mounted source frame (including
            // the actual starter), just as for every explicit stock choice.
            if(inspected->frame.registry_source.empty()||!sd::registry_source_frame(inspected->frame))return {};
            terminal.registry_frame=&inspected->frame;
            const auto staged=gate().publish(terminal.proof,Clock::now());if(!staged)return {};
            auto_receipt=gate().take(staged->token,terminal.proof,Clock::now());if(!auto_receipt)return {};
            const auto committed=execute(&terminal,ticket,witness,*auto_receipt,exclusive,read_actor);
            if(committed!=Status::committed){auto_receipt.reset();return {committed,{},{},{},{}};}
            // Actual flag is now irreversible, even if the next real menu
            // image cannot be presented yet. Reopening may only inspect the
            // post-flag stock greeting/actor topics, never rerun the dummy.
            if(!g_actor||g_actor!=terminal.story||!g_actor->HasInfo(automatic->give_info.c_str())){
                quarantine(*auto_receipt);auto_receipt.reset();return {Status::requires_recovery,{},{},{},{}};
            }
            auto_receipt.reset();automatically_committed=true;
            candidates.clear();
            inspected=inspect_graph(ticket,witness,read_actor,nullptr,&candidates);
            if(!inspected||!exclusive.clean()||!tq::same_scope(bound,inspected->frame.scope)||
               !managed_conversations().bound(visit,bound)||managed_conversations().occupied(bound,&visit)||sd::automatic_intro(inspected->frame)||sd::automatic_evacuation(inspected->frame))return {Status::stale,{},{},{},{}};
            // Commit changed canonical flags; do not speak or consume RNG
            // for a second (new visit) greeting in this same Begin.
            inspected->hello.reset();inspected->opening_variants.reset();
        }
        candidates.push_back(std::move(inspected->frame));
        // A genuine stock farewell requires the original Lua label seed.
        // Internal seed-zero previews can never enter a Session: materialize
        // exactly once after this real live Begin and all source/bag checks.
        for(auto& frame:candidates)if(frame.farewell){
            const std::function<bool()> current=[&]{return live_begin()&&exclusive.clean()&&g_actor==inspected->story&&
                tq::same_scope(frame.scope,bound)&&Level().Objects.net_Find(bound.npc)==bound.contact&&
                managed_conversations().bound(visit,bound)&&!managed_conversations().occupied(bound,&visit);};
            // Each possible authentic phrase must be available locally and
            // distinct from the other menu labels, BEFORE the stock draw.
            bool labels_ok=true;std::array<std::string,3> labels;
            for(unsigned i=0;i<3;++i){
                const auto key=sd::farewell_key(1+33*i);const auto text=StringTable().translate(key.data());
                labels[i]=dialogue_view::label(text.c_str(),dialogue_hud::russian(),dialogue_label_max);
                if(!text.c_str()||text==key.data()||!valid_dialogue_label(labels[i])||
                   std::any_of(candidates.begin(),candidates.end(),[&](const sd::Frame& x){return &x!=&frame&&x.graph.get("0")->label==labels[i];}))labels_ok=false;
            }
            if(!labels_ok||!current())return {};
            // Before consuming a random draw prove the actual complete
            // candidate set (using a known valid internal trial seed).
            auto trial=candidates;
            for(auto& c:trial)if(c.farewell){
                if(!c.farewell->seed)c.farewell->seed=1;c.graph.nodes.front().label=labels[c.farewell->seed>=66?2:c.farewell->seed>=33?1:0];
            }
            sd::Session probe;auto preview_offer=probe.begin_topics(std::move(trial),Clock::now());if(!preview_offer)return {};
            if(inspected->hello){
                const native_guest_dialogue::Contact exact{bound.npc,bound.story,bound.agent,inspected->npc,bound.script};
                for(const auto& choice:inspected->hello->lines){
                    const auto text=StringTable().translate(choice.key.c_str());
                    const auto greet=dialogue_view::opening_label(text.c_str(),dialogue_hud::russian());
                    if(!text.c_str()||text==choice.key.c_str()||!valid_dialogue_label(greet,native_guest_dialogue::opening_text_max))return {};
                    for(const auto& label:labels){
                        native_guest_dialogue::Outcome preview{native_guest_dialogue::Status::offered,exact,preview_offer->token,{}, {},greet};
                        for(const auto& option:preview_offer->options)preview.options.push_back(option.id=="actor_break_dialog"?label:option.label);
                        if(!native_guest_dialogue::valid(preview))return {};
                    }
                }
            }
            if(static_variants){
                const native_guest_dialogue::Contact exact{bound.npc,bound.story,bound.agent,inspected->npc,bound.script};
                for(const auto& line:static_variants->lines)for(const auto& label:labels){
                    native_guest_dialogue::Outcome preview{native_guest_dialogue::Status::offered,exact,preview_offer->token,{}, {},line.second};
                    for(const auto& option:preview_offer->options)preview.options.push_back(option.id=="actor_break_dialog"?label:option.label);
                    if(!native_guest_dialogue::valid(preview))return {};
                }
                // Vanilla greeting precedes dynamic farewell labels. A
                // preflight of every pair has now proved both payloads.
                if(!materialize_static_opening())return {};
            }
            const auto materialized=stock_farewell::review(&*frame.farewell,&current);
            if(!materialized||!materialized->seed||!current())return {};
            frame.farewell=materialized;
            frame.graph.nodes.front().label=labels[materialized->seed>=66?2:materialized->seed>=33?1:0];
        }
        auto offer=visit.begin_topics(std::move(candidates),Clock::now());if(offer)gate().cancel_pending();
        if(!offer)return {automatically_committed?Status::stale:Status::unavailable,{},{},{},{}};
        const native_guest_dialogue::Contact exact{bound.npc,bound.story,bound.agent,inspected->npc,bound.script};
        if(inspected->hello){
            // Preview/reinspection never speaks, touches RNG or changes Lua.
            // Every possible choice must fit before a live accepted Begin
            // can publish the one cache effect and consume the stock draws.
            const auto& hello=*inspected->hello;std::vector<std::string> labels;
            native_guest_dialogue::Outcome preview{native_guest_dialogue::Status::offered,exact,offer->token,{}, {},{}};
            for(const auto& choice:offer->options)preview.options.push_back(choice.label);
            for(const auto& choice:hello.lines){
                const auto text=StringTable().translate(choice.key.c_str());
                auto line=dialogue_view::opening_label(text.c_str(),dialogue_hud::russian());
                preview.npc_reply=line;
                if(!text.c_str()||text==choice.key.c_str()||!valid_dialogue_label(line,native_guest_dialogue::opening_text_max)||
                   !native_guest_dialogue::valid(preview)){visit.clear();return {Status::stale,{},{},{},{}};}
                labels.push_back(std::move(line));
            }
            auto* target=dynamic_cast<CAI_Stalker*>(Level().Objects.net_Find(bound.npc));
            const std::function<bool()> current=[&]{return live_begin()&&exclusive.clean()&&g_actor==inspected->story&&
                target&&target==bound.contact&&Level().Objects.net_Find(bound.npc)==target&&
                tq::valid(bound)&&managed_conversations().bound(visit,bound)&&!managed_conversations().occupied(bound,&visit);};
            if(labels.size()!=3||!current()||!stock_dynamic_hello::review(*g_actor,*target,true,&hello,&current)){
                visit.clear();return {Status::stale,{},{},{},{}};
            }
            (void)Random.randI(1); // stock TalkMenu auto-speaks the one actor dummy
            auto selected=std::move(labels[Random.randI(0,static_cast<int>(labels.size()))]);
            // Vanilla builds the NPC greeting first, THEN the actor's
            // dynamic topic catalogue. If a real simulation NPC is the
            // first visitor in this campaign, construct the exact mounted
            // dm_universal graph only now; hello already advanced its own
            // stock id_counter and produced its real selected greeting.
            if(!CPhraseDialog::OXRMP_ExistingShared("dm_universal_dialog")&&current()&&target->cNameSect().c_str()&&
               stock_simulation_contact::faction(target->cNameSect().c_str())&&
               std::any_of(target->CharacterInfo().ActorDialogs().begin(),target->CharacterInfo().ActorDialogs().end(),
                   [](const shared_str& id){return id=="dm_universal_dialog";})){
                const auto* src=unique<CPhraseDialog>("dm_universal_dialog");
                if(src&&src->_xml){
                    auto& xml=*src->_xml;RestoreXmlRoot restore{xml,xml.GetLocalRoot()};
                    if(stock_registry_xml::source(xml.m_xml_file_name)==&stock_registry_xml::sources[0]&&registry_xml_installed(xml.m_xml_file_name)){
                        const auto initialized=stock_universal::native::initialize(*g_actor,*target,xml,
                            xml.NavigateToNode(xml.GetRoot(),"dialog",src->pos_in_file),current);
                        if(initialized.fault){
                            visit.clear();corrupt.store(true);oxrmp::native::invalidate_journal_observation();oxrmp::native::fence_dropin_base();
                            return {Status::requires_recovery,{},{},{},{}};
                        }
                        if(initialized.ready&&current()){
                            std::vector<sd::Frame> fresh_topics;
                            auto fresh=inspect_graph(ticket,witness,read_actor,nullptr,&fresh_topics);
                            if(fresh&&exclusive.clean()&&tq::same_scope(bound,fresh->frame.scope)&&fresh->npc==inspected->npc){
                                fresh_topics.push_back(std::move(fresh->frame));
                                sd::Session candidate;
                                auto candidate_offer=candidate.begin_topics(fresh_topics,Clock::now());
                                if(candidate_offer){
                                    native_guest_dialogue::Outcome preview{native_guest_dialogue::Status::offered,exact,candidate_offer->token,{}, {},selected};
                                    for(const auto& item:candidate_offer->options)preview.options.push_back(item.label);
                                    if(native_guest_dialogue::valid(preview)&&current()){
                                        visit.clear();offer=visit.begin_topics(std::move(fresh_topics),Clock::now());
                                        if(!offer)return {Status::stale,{},{},{},{}};
                                    }
                                }
                            }
                        }
                    }
                }
            }
            return {Status::offered,std::move(offer),inspected->npc,{},std::move(selected),exact};
        }
        if(static_variants){
            for(const auto& line:static_variants->lines){
                native_guest_dialogue::Outcome preview{native_guest_dialogue::Status::offered,exact,offer->token,{}, {},line.second};
                for(const auto& choice:offer->options)preview.options.push_back(choice.label);
                if(!native_guest_dialogue::valid(preview)){visit.clear();return {Status::stale,{},{},{},{}};}
            }
            if(!materialize_static_opening()||!selected_static_opening){visit.clear();return {Status::stale,{},{},{},{}};}
            return {Status::offered,std::move(offer),inspected->npc,{},*selected_static_opening,exact};
        }
        if(!opening.empty()){
            native_guest_dialogue::Outcome preview{native_guest_dialogue::Status::offered,exact,offer->token,{}, {},opening};
            for(const auto& choice:offer->options)preview.options.push_back(choice.label);
            if(!exclusive.clean()||!live_begin()||!native_guest_dialogue::valid(preview)){
                visit.clear();return {Status::stale,{},{},{},{}};
            }
        }
        return {Status::offered,std::move(offer),inspected->npc,{},opening,exact};
    }catch(...){visit.clear();if(auto_receipt){quarantine(*auto_receipt);return {Status::requires_recovery,{},{},{},{}};}
        return {automatically_committed?Status::stale:Status::unavailable,{},{},{},{}};}
}
static ConversationResult choose_checked(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,std::uint64_t token,std::size_t row,ActorReader read_actor,
    const native_guest_dialogue::Accepted* original_request=nullptr,sd::Session* managed_visit=nullptr)noexcept{
    if(poisoned())return {Status::requires_recovery,{},{},{},{}};
    auto& visit=managed_visit?*managed_visit:conversation();
    std::optional<Gate::Receipt> receipt;
    try{
        stock_quest::Window exclusive(true);if(!exclusive.permitted()||(managed_visit?!visit.active():!conversation_active()))return {};
        const auto options=visit.offer();const auto* held=visit.frame();
        if(!options||!held||options->token!=token||row>=options->options.size())return {Status::stale,{},{},{},{}};
        // Copy immutable identity before calling any owner-supplied witness;
        // it must not leave a dangling pointer if native teardown intervenes.
        const auto expected=held->scope;const auto topic=visit.selecting_topic()?options->options[row].id:held->graph.id;
        const auto resumed_graph=held->resumed_gives.empty()?std::optional<sd::Graph>{}:std::optional<sd::Graph>(held->graph);
        const auto resumed_gives=held->resumed_gives;
        const auto view=read_actor(ticket,witness);const auto* owner=view?&view->scope:nullptr;
        const auto still=visit.offer();
        if(!owner||!still||still->token!=token||owner->peer!=expected.peer||owner->member.player()!=expected.member||!owner->lease_life.same(expected.lease))return {Status::stale,{},{},{},{}};
        auto inspected=inspect_graph(ticket,witness,read_actor,&topic,nullptr,resumed_graph?&*resumed_graph:nullptr,
            resumed_graph?&resumed_gives:nullptr);
        if(!inspected||!exclusive.clean()||(managed_visit&&!managed_conversations().bound(visit,inspected->frame.scope))){visit.clear();return {Status::stale,{},{},{},{}};}
        auto step=visit.choose(inspected->frame,token,options->options[row].id,Clock::now());
        if(!step)return {Status::stale,{},{},{},{}};
        const auto& bound=inspected->frame.scope;
        const native_guest_dialogue::Contact exact{bound.npc,bound.story,bound.agent,inspected->npc,bound.script};
        if(inspected->frame.stock_remote_route){
            const bool accepted=managed_visit&&original_request&&original_request->request().verb==native_guest_dialogue::Verb::choose&&
                original_request->live(native_guest_motion::millis())&&original_request->lease().body_lifetime().same(bound.lease)&&script_read_window(*owner)&&
                exclusive.clean()&&tq::valid(bound)&&g_actor==inspected->story&&Level().Objects.net_Find(bound.npc)==bound.contact;
            if(!accepted||step->quest||step->passive_close||step->resume||step->universal_choice||step->inquiry_choice){visit.clear();return {Status::stale,{},{},{},{}};}
            if(inspected->frame.zulus_after_save){
                if(step->next||!remote_dialogue_receipt)return {Status::stale,{},{},{},{}};
                const bool finished=stock_route_autosave::finish_zulus(*original_request,*owner,*static_cast<const CGameObject*>(bound.contact),
                    *remote_dialogue_receipt,step->stock_route_choice);
                if(!finished)return {poisoned()?Status::requires_recovery:Status::stale,{},{},{},{}};
                if(!exclusive.clean()){
                    if(step->stock_route_choice){corrupt.store(true);oxrmp::native::invalidate_journal_observation();oxrmp::native::fence_dropin_base();return {Status::requires_recovery,{},{},{},{}};}
                    return {Status::stale,{},{},{},{}};
                }
                return {step->stock_route_choice?Status::committed:Status::closed,{},inspected->npc,std::move(step->selected),{},exact};
            }
            if(step->stock_route_choice){
                const auto money=inspected->frame.bags.guest.custody?inspected->frame.bags.guest.custody->money:std::nullopt;
                if(step->next||!stock_route_autosave::stage_remote(*original_request,*owner,*static_cast<const CGameObject*>(bound.contact),inspected->frame.graph.id,money,sd::shown_route_fare(inspected->frame.graph),inspected->frame.zulus_full_crew))return {Status::stale,{},{},{},{}};
                // The genuine member speech is accepted, not a committed
                // world effect. Old authority will retire on the deferred
                // stock save; no invented completion receipt on old lease.
                return {Status::closed,{},inspected->npc,std::move(step->selected),{},exact};
            }
            return {step->next?Status::spoken:Status::closed,std::move(step->next),inspected->npc,std::move(step->selected),std::move(step->npc_reply),exact};
        }
        if(inspected->frame.inquiry){
            namespace qi=stock_quest_inquiry;
            const auto& frame=inspected->frame;const auto& proof=*frame.inquiry;
            const auto* source=qi::find(frame.graph.id);
            auto* npc=dynamic_cast<CAI_Stalker*>(Level().Objects.net_Find(bound.npc));
            const std::function<bool()> accepted=[&]{return managed_visit&&original_request&&original_request->request().verb==native_guest_dialogue::Verb::choose&&
                original_request->live(native_guest_motion::millis())&&original_request->lease().body_lifetime().same(bound.lease)&&script_read_window(*owner)&&
                exclusive.clean()&&tq::valid(bound)&&g_actor==inspected->story&&npc&&npc==bound.contact&&Level().Objects.net_Find(bound.npc)==npc&&
                CPhraseDialog::OXRMP_ExistingShared(frame.graph.id.c_str())==proof.graph&&
                (!proof.terrain||(g_ai_space&&ai().get_alife()&&stock_universal::native::native_smart(*ai().get_alife(),*npc)==proof.terrain));};
            if(!source||!accepted()||step->quest||step->passive_close||step->resume||step->universal_choice){visit.clear();return {Status::stale,{},{},{},{}};}
            if(step->inquiry_choice){
                if(step->next)return {Status::stale,{},{},{},{}};
                const auto question=std::find_if(proof.questions.begin(),proof.questions.end(),[&](const auto& q){return q.id==*step->inquiry_choice;});
                if(question==proof.questions.end()||question->replies.empty())return {Status::stale,{},{},{},{}};
                const auto committed=qi::native::review(*g_actor,*npc,*source,&proof.cache,question->id,&accepted);
                if(committed.fault){
                    corrupt.store(true);oxrmp::native::invalidate_journal_observation();oxrmp::native::fence_dropin_base();
                    return {Status::requires_recovery,{},{},{},{}};
                }
                if(!committed.committed)return {Status::stale,{},{},{},{}};
                const auto* answer=frame.graph.get(question->replies[Random.randI(0,static_cast<int>(question->replies.size()))]);
                // Every reply has been selected from the exact complete
                // eligible stock list; failure after cache mutation is fenced.
                if(!answer||!frame.eligible.count(answer->id)||sd::info_effect(*answer)){
                    corrupt.store(true);oxrmp::native::invalidate_journal_observation();oxrmp::native::fence_dropin_base();
                    return {Status::requires_recovery,{},{},{},{}};
                }
                return {Status::closed,{},inspected->npc,std::move(step->selected),answer->label,exact};
            }
            if(step->next)(void)Random.randI(1); // stock single authored NPC response to the actual question catalogue
            return {step->next?Status::spoken:Status::closed,std::move(step->next),inspected->npc,std::move(step->selected),std::move(step->npc_reply),exact};
        }
        if(inspected->frame.universal){
            auto* npc=dynamic_cast<CAI_Stalker*>(Level().Objects.net_Find(bound.npc));
            const std::function<bool()> accepted=[&]{return managed_visit&&original_request&&original_request->request().verb==native_guest_dialogue::Verb::choose&&
                original_request->live(native_guest_motion::millis())&&original_request->lease().body_lifetime().same(bound.lease)&&script_read_window(*owner)&&
                exclusive.clean()&&tq::valid(bound)&&g_actor==inspected->story&&npc&&npc==bound.contact&&Level().Objects.net_Find(bound.npc)==npc;};
            if(!accepted()||step->quest||step->passive_close||step->resume){visit.clear();return {Status::stale,{},{},{},{}};}
            if(step->universal_choice){
                if(step->next)return {Status::stale,{},{},{},{}};
                const auto known=canonical_info(*g_actor);const auto flags=known?stock_universal::native::observed_flags(*known):std::nullopt;
                if(!flags)return {Status::stale,{},{},{},{}};
                const auto& expected=*inspected->frame.universal;
                const auto committed=stock_universal::native::review(*g_actor,*npc,*flags,&expected,step->universal_choice,&accepted);
                if(committed.fault){
                    corrupt.store(true);oxrmp::native::invalidate_journal_observation();oxrmp::native::fence_dropin_base();
                    return {Status::requires_recovery,{},{},{},{}};
                }
                if(!committed.answer)return {Status::stale,{},{},{},{}};
                return {Status::closed,{},inspected->npc,std::move(step->selected),committed.answer->label,exact};
            }
            if(step->next)(void)Random.randI(1); // stock NPC start: one exact faction response, one real native draw
            return {step->next?Status::spoken:Status::closed,std::move(step->next),inspected->npc,std::move(step->selected),std::move(step->npc_reply),exact};
        }
        if(bound.script!=script_dialogue::Person::none){
            // Preserve a terminal actor-only original answer as spoken,
            // not an invented closing NPC line. Legacy registered effects
            // still require their authored NPC response.
            const bool member_terminal=step->quest&&sd::registry_terminal_member_effect(inspected->frame,*step->quest,step->selected);
            const bool source_continue=step->quest&&step->resume&&sd::registry_staged_effect(inspected->frame,*step->quest);
            const auto* source_giver=source_continue?inspected->frame.graph.get(step->resume->effect):nullptr;
            const bool source_terminal=source_giver&&step->resume->terminal&&!step->resume->reactive&&
                sd::verified_closing_replies(inspected->frame.graph,*source_giver);
            const auto* source_warm=source_giver?sd::registry_reactive_member(inspected->frame.graph,*source_giver):nullptr;
            const bool source_reactive=source_warm&&step->resume->reactive&&source_warm==inspected->frame.graph.get(step->resume->reply);
            const bool original_farewell=step->passive_close&&sd::stock_farewell_frame(inspected->frame)&&
                inspected->frame.farewell->seed&&managed_visit&&original_request&&original_request->request().verb==native_guest_dialogue::Verb::choose&&original_request->live(native_guest_motion::millis())&&
                original_request->lease().body_lifetime().same(bound.lease)&&script_read_window(*owner);
            const bool source_close=step->passive_close&&sd::registry_source_frame(inspected->frame)&&
                managed_visit&&original_request&&original_request->request().verb==native_guest_dialogue::Verb::choose&&original_request->live(native_guest_motion::millis())&&
                original_request->lease().body_lifetime().same(bound.lease)&&script_read_window(*owner)&&registry_task_sources_installed();
            if((step->passive_close&&!source_close&&!original_farewell)||(step->resume&&(!source_continue||(step->resume->terminal&&!source_terminal)||(step->resume->reactive&&!source_reactive)))||
               (step->quest&&(!tq::registry_effect_allowed(bound.script,*step->quest)||step->next||(step->npc_reply.empty()&&!member_terminal&&!source_reactive&&!source_terminal)||
                !managed_visit||!original_request||!original_request->live(native_guest_motion::millis())||
                !original_request->lease().body_lifetime().same(bound.lease)||!registry_task_sources_installed()))){
                visit.clear();return {Status::stale,{},{},{},{}};
            }
        }
        if(step->passive_close){
            if(step->quest||step->next||!managed_visit||!original_request)return {Status::stale,{},{},{},{}};
            const auto closed=execute_passive_close(*inspected,*step->passive_close,ticket,witness,exclusive,read_actor);
            if(closed!=Status::closed)return {closed,{},{},{},{}};
            return {closed,{},inspected->npc,std::move(step->selected),std::move(step->npc_reply),exact};
        }
        if(!step->quest)return {step->next?Status::spoken:Status::closed,std::move(step->next),inspected->npc,std::move(step->selected),std::move(step->npc_reply),exact};
        if(step->resume){const auto* giving=inspected->frame.graph.get(step->resume->effect);
            if(!managed_visit||!original_request||!remote_bag_read||!giving||!sd::stageable_effect(inspected->frame.graph,*giving,*step->quest)||step->next)return {Status::stale,{},{},{},{}};}

        const auto native=inspected->roots.find(step->quest->phrase);if(native==inspected->roots.end())return {Status::stale,{},{},{},{}};
        Inspection terminal{{inspected->frame.scope,*step->quest,inspected->frame.journal,inspected->frame.bags},inspected->story,native->second,inspected->community};
        if(!inspected->frame.registry_source.empty())terminal.registry_frame=&inspected->frame;
        if(remote_bag_read&&((terminal.proof.definition.item_payment&&(!remote_handoff||!terminal.proof.bags.guest.handoff_settlement))||
           (terminal.proof.definition.reward&&(!remote_wallet_read||!terminal.proof.bags.guest.wallet_settlement))))
            return {Status::personal_effect_unavailable,{},{},{},{}}; // before any canonical claim or delivery
        const auto staged=gate().publish(terminal.proof,Clock::now());if(!staged)return {};
        receipt=gate().take(staged->token,terminal.proof,Clock::now());if(!receipt)return {Status::stale,{},{},{},{}};
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(sd::shared_turnin_shape(inspected->frame.graph)){
            const auto* rule=stock_shared_turnin::find(topic);const auto& proof=terminal.proof;
            const auto admitted=read_actor(ticket,witness);
            if(!rule||!managed_visit||!remote_bag_read||!remote_dialogue_receipt||!remote_dialogue_receipt->live()||
               !original_request||!original_request->live(native_guest_motion::millis())||original_request->request().verb!=native_guest_dialogue::Verb::choose||
               !original_request->lease().body_lifetime().same(proof.scope.lease)||!admitted||!admitted->actor||!script_read_window(admitted->scope)||
               admitted->scope.role!=guest_story::Role::managed_host_participant||handoff()||step->resume||!rule->accepts_terminal(proof.definition.phrase)||
               !registry_task_sources_installed()||!g_actor||g_actor!=terminal.story||!stock_story_queue_idle(*g_actor)||!exclusive.clean()||
               (rule->paid&&(!remote_wallet_read||!proof.bags.guest.wallet_settlement))){
                gate().deny_unstarted(*receipt);return {Status::personal_effect_unavailable,{},{},{},{}};
            }
            const auto target=contact(*admitted->actor,proof.scope.context,admitted->scope,true);
            auto source=target&&target->object==proof.scope.contact&&target->agent==proof.scope.agent?
                stock_shared_turnin::inspect(*rule,*g_actor,*target->object):std::nullopt;
            const auto before=canonical_info_rows(*g_actor);
            if(!source||!before){gate().deny_unstarted(*receipt);return {Status::stale,{},{},{},{}};}
            std::vector<Item> expected;
            for(const auto& unit:source->units)expected.push_back({unit.item_id,unit.item,unit.condition});
            const auto* v=source->graph->m_PhraseGraph.vertex(rule->blackbox()?proof.definition.phrase.c_str():"0");
            const auto* action=v&&v->data()?v->data()->GetScriptHelper():nullptr;
            CPhraseDialog actual;actual.Load(shared_str(topic.c_str()));
            if(!action||!metadata::loaded_graph(actual,inspected->frame.graph)||actual.get_sd()!=source->graph||!exclusive.clean()){
                gate().deny_unstarted(*receipt);return {Status::stale,{},{},{},{}};
            }
            handoff().emplace(DeferredHandoff{terminal,std::move(inspected->frame),*receipt,original_request->lease(),original_request->request(),
                exact,std::move(step->selected),std::move(step->npc_reply),Clock::now()+tq::handoff_timeout});
            handoff()->remote=true;handoff()->shared=std::move(source);handoff()->shared_before=before;
            handoff()->terminal.registry_frame=&handoff()->visit;
            handoff()->fence=std::make_unique<stock_quest::Window::Deferred>(exclusive);
            if(!handoff()->fence->held()||!gate().begin_shared_handoff(*receipt,proof,expected,Clock::now())){
                handoff().reset();gate().deny_unstarted(*receipt);return {};
            }
            HandoffWindow call;
            if(stock_shared_turnin::begin(*handoff()->shared,*action,proof.definition.phrase)&&exclusive.clean())return {Status::pending,{},{},{},{}};
            if(!handoff()->shared->entered&&exclusive.clean()){
                gate().deny_handoff_before_write(*receipt);handoff().reset();return {Status::stale,{},{},{},{}};
            }
            fail_handoff();handoff().reset();return {Status::requires_recovery,{},{},{},{}};
        }
#endif
        if(terminal.proof.definition.item_payment){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
            const auto admitted=read_actor(ticket,witness);
            if(!original_request||handoff()||!original_request->live(native_guest_motion::millis())||!admitted||
               admitted->scope.role!=guest_story::Role::managed_host_participant||!admitted->actor||!community_matches(terminal.member_community,admitted)||
               !original_request->lease().body_lifetime().same(terminal.proof.scope.lease)){
                gate().deny_unstarted(*receipt);return {Status::personal_effect_unavailable,{},{},{},{}};
            }
            const auto target=contact(*admitted->actor,terminal.proof.scope.context,admitted->scope);
            if(!target||target->object!=terminal.proof.scope.contact||target->agent!=terminal.proof.scope.agent){
                gate().deny_unstarted(*receipt);return {Status::stale,{},{},{},{}};
            }
            if(!g_actor||g_actor!=terminal.story||!handoff_outputs_preflight(terminal.proof.definition,*g_actor)||!exclusive.clean()){
                gate().deny_unstarted(*receipt);return {Status::stale,{},{},{},{}};
            }
            // All retained source allocation happens before the first
            // irreversible native promotion. Only this local Gate receipt
            // and the precise original Accepted request can start it.
            handoff().emplace(DeferredHandoff{terminal,std::move(inspected->frame),*receipt,original_request->lease(),original_request->request(),
                exact,std::move(step->selected),std::move(step->npc_reply),Clock::now()+tq::handoff_timeout});
            handoff()->remote=bool(remote_bag_read);
            handoff()->fence=std::make_unique<stock_quest::Window::Deferred>(exclusive);
            if(!handoff()->fence->held()||!gate().begin_handoff(*receipt,terminal.proof,Clock::now())){handoff().reset();gate().deny_unstarted(*receipt);return {};}
            HandoffWindow call;
            const auto started=remote_bag_read?remote_handoff->begin(admitted->scope,*target->object,terminal.proof.definition.item_payment->plan):
                pending_inventory::managed_npc_handoff_begin(admitted->scope,*target->object,terminal.proof.definition.item_payment->plan);
            using WorldStatus=managed_supply::world_drop::Status;
            if(started.status==WorldStatus::pending&&!started.receipt&&exclusive.clean())
                return {Status::pending,{},{},{},{}};
            if(started.status==WorldStatus::denied&&!started.receipt&&!pending_inventory::managed_world_drop_blocked()&&exclusive.clean()){
                const auto journal=canonical();const auto own=read_actor(ticket,witness);
                const auto gb=own&&own->actor?bag(*own->actor,&own->scope):std::nullopt;
                if(journal&&own&&gb&&community_matches(terminal.member_community,own)&&guest_story::same_owner_scope(admitted->scope,own->scope)&&journal_unchanged(terminal.proof.journal,*journal)&&
                   *gb==terminal.proof.bags.guest&&g_actor==terminal.story&&bag(*g_actor)==std::optional<Bag>(terminal.proof.bags.host)){
                    gate().deny_handoff_before_write(*receipt);handoff().reset();return {Status::personal_effect_unavailable,{},{},{},{}};
                }
            }
            fail_handoff();handoff().reset();return {Status::requires_recovery,{},{},{},{}};
#else
            (void)original_request;gate().deny_unstarted(*receipt);return {Status::personal_effect_unavailable,{},{},{},{}};
#endif
        }
        const auto outcome=execute(&terminal,ticket,witness,*receipt,exclusive,read_actor);
        if(outcome!=Status::committed)return {outcome,{},{},{},{}};
        const auto& reward=terminal.proof.definition.reward;
        const auto wallet=reward&&reward->stock_member_first?std::optional<native_guest_dialogue::WalletDelta>{{reward->amount,reward->to_contact}}:std::nullopt;
        if(step->resume){
            // The canonical original effect really happened once. The
            // global Gate invalidated all older visits. Keep this exact
            // original owner's slot and rebuild ONLY the authored onward
            // choices from fresh stock state, not the pre-write offer.
            try{
                const auto next=inspect_graph(ticket,witness,read_actor,&topic,nullptr,&inspected->frame.graph,&step->resume->gives);
                if(next&&exclusive.clean()&&managed_conversations().bound(visit,next->frame.scope)&&!managed_conversations().occupied(next->frame.scope,&visit)){
                    if(step->resume->terminal){
                        const auto reply=visit.finish_terminal(inspected->frame,next->frame,*step->resume);
                        if(reply)return {Status::committed,{},inspected->npc,std::move(step->selected),*reply,exact,wallet};
                    }
                    auto offer=visit.resume(inspected->frame,next->frame,*step->resume,Clock::now());
                    if(offer){
                        // For stock reply predicates that depend on the exact
                        // just-committed member flag, only now can the genuine
                        // original NPC line be announced, never the cold line.
                        if(step->resume->reactive){const auto* reply=next->frame.graph.get(step->resume->reply);if(!reply){visit.clear();return {Status::committed,{},inspected->npc,std::move(step->selected),{},exact,wallet};}step->npc_reply=reply->label;}
                        return {Status::spoken,std::move(offer),inspected->npc,std::move(step->selected),std::move(step->npc_reply),exact,wallet};
                    }
                }
            }catch(...){visit.clear();}
            // Never undo, repeat or report denied after the accepted real
            // pure effect. Missing continuation closes this visit only.
            visit.clear();return {Status::committed,{},inspected->npc,std::move(step->selected),std::move(step->npc_reply),exact,wallet};
        }
        return {outcome,{},inspected->npc,std::move(step->selected),std::move(step->npc_reply),exact,wallet};
    }catch(...){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(receipt&&handoff()){fail_handoff();handoff().reset();}
#endif
        visit.clear();if(receipt){quarantine(*receipt);return {Status::requires_recovery,{},{},{},{}};}return {};
    }
}

ConversationResult conversation_begin(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness)noexcept{
    return begin_checked(ticket,witness,gs::verified_host_actor);
}
ConversationResult conversation_choose(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,std::uint64_t token,std::size_t row)noexcept{
    return choose_checked(ticket,witness,token,row,gs::verified_host_actor);
}
ConversationResult conversation_begin_normal(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness)noexcept{
    try{
        const auto actor=gs::verified_host_actor(ticket,witness);
        if(!actor||actor->scope.role!=guest_story::Role::host_participant||oxrmp::native::talk_offer().npc)return {};
        auto started=conversation_begin(ticket,witness);
        if(started.status!=Status::offered||!started.offer)return started;
        if(!publish_normal(*started.offer,started.npc)){conversation_cancel();return {};}
        return started;
    }catch(...){conversation_cancel();return {};}
}
std::optional<ConversationResult> conversation_update_normal(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness)noexcept{
    try{
        if(!normal().peer)return {};
        if(!conversation_active()){close_normal();return {};}
        const auto link=normal();const auto* f=conversation().frame();const auto live=oxrmp::native::talk_offer();const auto options=conversation().offer();
        if(!f||!options){conversation_cancel();return {};}
        const auto expected=f->scope;
        const auto host=gs::verified_host_actor(ticket,witness);const auto* owner=host?&host->scope:nullptr;
        // Other admitted members may also receive owner-frame updates. Never
        // let a different role or a failed unrelated proof cancel/refresh
        // this selected participant's visit.
        if(!owner||owner->role!=guest_story::Role::host_participant||owner->peer!=link.peer||owner->member.player()!=expected.member||!owner->lease_life.same(expected.lease))return {};
        auto* actor=current_actor(*host,expected.context);const auto still=conversation().offer();
        if(!actor||!still||still->token!=link.token||
           !g_actor||!callbacks_clear(*g_actor)||!live.npc||live.generation!=link.generation||oxrmp::native::talk_offer().generation!=link.generation||options->token!=link.token||oxrmp::native::talk_offer_owner()!=link.peer){
            conversation_cancel();return {};
        }
        const auto contact_match=contact(*actor,expected.context,*owner);
        if(!contact_match||contact_match->object!=expected.contact||contact_match->agent!=expected.agent){conversation_cancel();return {};}
        runtime::talk_scene_seen();
        const auto request=oxrmp::native::talk_next();if(!request)return {};
        const auto* selected=dialogue_option(live,request->choice);
        if(request->peer!=link.peer||!selected||!oxrmp::native::talk_claim(*request)){
            oxrmp::native::talk_finish(*request,DialogueResult::stale);return {};
        }
        std::optional<std::size_t> row;for(std::size_t i=0;i<options->options.size();++i)
            if(section_id(options->options[i].id.c_str())==selected->phrase&&options->options[i].label==selected->label){if(row){row.reset();break;}row=i;}
        if(!row){oxrmp::native::talk_finish(*request,DialogueResult::denied);conversation_cancel();return {};}
        // Reconfirm the exact pending claim inside each native admission
        // witness: before metadata/choice and final canonical mutation.
        const guest_story::Book::Witness frozen=[&](const Scope& exact){return witness&&witness(exact)&&oxrmp::native::talk_claim_current(*request);};
        auto outcome=conversation_choose(ticket,frozen,link.token,*row);
        if(outcome.status!=Status::spoken&&outcome.status!=Status::closed&&outcome.status!=Status::committed){
            oxrmp::native::talk_finish(*request,DialogueResult::denied);conversation_cancel();return outcome;
        }
        // Endpoint uses the already claimed option and member to publish
        // exact accepted guest text/name on ALL admitted peers. Only the
        // canonical task journal carries actual quest progress (no fake card).
        if(!oxrmp::native::talk_finish_checked(*request,DialogueResult::accepted)){
            conversation_cancel();outcome.offer.reset();
            // The final canonical commit may already be verified. Do not
            // roll it back or replay it to manufacture a lost speech feed.
            if(outcome.status!=Status::committed)outcome.status=Status::stale;
            return outcome;
        }
        normal()={};
        if(outcome.offer&&!publish_normal(*outcome.offer,outcome.npc)){conversation_cancel();outcome.offer.reset();}
        return outcome;
    }catch(...){conversation_cancel();return {};}
}

namespace {
namespace nd=native_guest_dialogue;
bool managed_exact(Endpoint& endpoint,const observer_control::Lease& lease,const Scope& s){
    if(s.role!=guest_story::Role::managed_host_participant||!s.managed||!guest_story::valid(s)||!lease.alive()||
       s.session!=lease.session()||s.peer!=lease.peer()||s.generation!=lease.world()||!s.lease_life.same(lease.body_lifetime())||
       s.member.campaign()!=lease.offer().campaign||s.profile.manifest!=lease.offer().target.manifest)return false;
    const auto grant=endpoint.native_guest_role_current(lease);
    return grant&&grant->scope.token==lease.offer().token&&grant->scope.world==s.generation&&grant->scope.grant==s.managed->grant&&
        grant->scope.identity.id==s.native_actor&&grant->scope.identity.native_client==s.native_client&&grant->scope.identity.birth==s.managed->birth&&
        grant->scope.identity.member==s.member.player()&&grant->solved.role==s.managed->role;
}
bool conversation_owned(const Scope& s,const sd::Session& visit){
    const auto* f=visit.frame();
    return f&&f->scope.managed&&s.managed&&f->scope.managed==visit_identity(s)&&f->scope.peer==s.peer&&f->scope.member==s.member.player()&&
        f->scope.lease.same(s.lease_life)&&f->scope.actor_life.same(s.actor_life)&&f->scope.owner_life.same(s.owner_life)&&
        f->scope.scene_life.same(s.scene_life);
}
// No grants or borrowed objects escape this trace. It runs only for an
// already denied authenticated remote Begin, and never changes its outcome.
bool story_contact_trace_due()noexcept{
    static const bool enabled=[](){const auto* v=std::getenv("OXRMP_TRACE_STORY_CONTACT");return v&&std::strcmp(v,"1")==0;}();
    if(!enabled)return false;
    static thread_local Clock::time_point next{};const auto now=Clock::now();
    if(now<next)return false;next=now+std::chrono::seconds(5);return true;
}
void trace_story_contact(CActor& a)noexcept{
    try{
        if(!g_pGameLevel||&a==g_actor||!a.g_Alive()||!Level().Server||!g_ai_space||
           !ai().get_alife()||!ai().alife().initialized()||!pSettings||!g_pGamePersistent||
           !a.cam_FirstEye()||a.cam_FirstEye()!=a.cam_Active()||!pSettings->line_exist("actor","camera_height_factor"))return;
        auto* physics=a.character_physics_support();auto* mv=physics?physics->movement():nullptr;
        if(!mv||mv->BoxID()>=3)return;
        Fvector extent;mv->Box().getsize(extent);const auto* raw=pSettings->r_string("actor","camera_height_factor");
        const auto height=raw?guest_actor::view_contract::height_config(raw,extent.y,cammera_into_collision_shift):std::nullopt;
        if(!height||pSettings->r_float("actor","camera_height_factor")!=height->factor)return;
        auto origin=a.Position(),direction=a.cam_FirstEye()->Direction();origin.y+=height->height;
        const float len=direction.magnitude();
        if(!resident::dynamic_walk::bounded_point(origin)||!std::isfinite(len)||len<.01f)return;
        direction.mul(1.f/len);collide::rq_result ray{};
        if(!Level().ObjectSpace.RayPick(origin,direction,3.f,collide::rqtBoth,ray,&a)||!ray.O||
           !std::isfinite(ray.range)||ray.range<0.f||ray.range>3.f)return;
        auto* npc=smart_cast<CAI_Stalker*>(ray.O);
        if(!npc||typeid(*npc)!=typeid(CAI_Stalker)||!npc->g_Alive()||npc->getDestroy()||!npc->getReady()||
           !npc->ID()||npc->ID()==UINT16_MAX||Level().Objects.net_Find(npc->ID())!=npc||
           !(a.Position().distance_to_sqr(npc->Position())<=4.f))return;
        auto* se=dynamic_cast<const CSE_ALifeHumanStalker*>(Level().Server->ID_to_entity(npc->ID()));
        if(!se||se->ID!=npc->ID()||!se->m_bOnline||!se->m_bALifeControl||
           ai().alife().objects().object(se->ID,true)!=se||se->m_story_id!=npc->story_id())return;
        const auto profile=npc->CharacterInfo().OXRMP_SpecificCharacterId();const auto section=npc->cNameSect();
        if(!profile.c_str()||!section.c_str()||!se->s_name.c_str()||section!=se->s_name)return;
        // Only fixed vanilla acceptance contacts. Do not log player names,
        // other NPCs, file paths, general Lua keys or network identifiers.
        const char* alias=nullptr;
        for(const char* key:{"zat_a2_stalker_barmen","jup_a10_stalker_vano","pri_a17_military_colonel_kovalski"})
            if(profile==key&&section==key)alias=key;
        if(!alias||!pSettings->line_exist(alias,"story_id"))return;
        const char* configured=pSettings->r_string(alias,"story_id");if(!configured||std::strcmp(configured,alias))return;
        namespace trace=stock_story_life_condition::contact_trace;
        const auto object_id=npc->ID();const bool numeric=se->m_story_id!=INVALID_STORY_ID;
        const auto lua_pair=GEnv.ScriptEngine&&!GEnv.ScriptEngine->current_thread()?
            trace::observe_registered_pair(GEnv.ScriptEngine->lua(),alias,object_id):trace::Pair::unknown;
        Msg("* OXRMP dialogue contact trace: profile=%s native-story=%s lua-pair=%s (read only)",alias,
            numeric?"present":"absent",
            lua_pair==trace::Pair::matched?"matched":lua_pair==trace::Pair::mismatch?"mismatch":"unavailable");
    }catch(...){/* A diagnostic cannot change a denied request. */}
}
nd::Outcome outcome(ConversationResult&& result){
    nd::Outcome out;
    switch(result.status){
    case Status::offered:out.status=nd::Status::offered;break;
    case Status::spoken:out.status=nd::Status::spoken;break;
    case Status::closed:out.status=nd::Status::closed;break;
    case Status::committed:out.status=nd::Status::committed;break;
    case Status::stale:out.status=nd::Status::stale;return out;
    case Status::requires_recovery:out.status=nd::Status::recovery;return out;
    case Status::pending:return {nd::Status::pending,{},{},{},{},{}}; // owner-local only, never wire
    default:return out;
    }
    out.contact=std::move(result.contact);
    out.selected=std::move(result.selected);out.npc_reply=std::move(result.npc_reply);out.wallet=std::move(result.wallet);
    if(result.offer){out.token=result.offer->token;for(auto& row:result.offer->options)out.options.push_back(std::move(row.label));}
    return nd::valid(out)?out:nd::Outcome{}; // never sends host-local source IDs
}
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
bool retained_lease(const DeferredHandoff& p,const observer_control::Lease& lease){
    // Teardown calls may happen after a weak local lease has expired. The
    // old exact offer/world/peer identity is still enough to fence its own
    // irreversible operation, never to authorize any mutation.
    return (p.lease.alive()?p.lease.same_lifetime(lease):!lease.alive())&&
        p.lease.session()==lease.session()&&p.lease.world()==lease.world()&&bootstrap::same(p.lease.offer(),lease.offer());
}
// The actual retained original request chooses one transport origin for
// its entire physical handoff. No generic inner packet and no re-opening a
// legacy OV7 deferred ordinal for an authenticated native OL guest.
bool remote_handoff_receipt(const observer_control::Lease& lease)noexcept{
    return remote_dialogue_receipt&&remote_dialogue_receipt->live()&&
        remote_dialogue_receipt->side()==checkpoint_transfer::NativeSide::host&&
        remote_dialogue_receipt->link_lifetime().same(lease.control_lifetime());
}
std::optional<nd::Request> handoff_deferred(Endpoint& endpoint,const observer_control::Lease& lease){
    if(handoff()&&handoff()->remote){
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT)
        if(remote_handoff_receipt(lease))return endpoint.checkpoint_native_dialogue_deferred(*remote_dialogue_receipt,lease);
#endif
        return {};
    }
    return endpoint.native_guest_dialogue_deferred(lease);
}
bool handoff_retained(Endpoint& endpoint,const observer_control::Lease& lease,const nd::Request& request){
    if(handoff()&&handoff()->remote){
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT)
        if(remote_handoff_receipt(lease))return endpoint.checkpoint_native_dialogue_retained(*remote_dialogue_receipt,lease,request);
#endif
        return false;
    }
    return endpoint.native_guest_dialogue_retained(lease,request);
}
bool handoff_complete(Endpoint& endpoint,const observer_control::Lease& lease,const nd::Request& request,const nd::Outcome& value){
    if(handoff()&&handoff()->remote){
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT)
        if(remote_handoff_receipt(lease))return endpoint.complete_checkpoint_native_dialogue(*remote_dialogue_receipt,lease,request,value);
#endif
        return false;
    }
    return endpoint.complete_native_guest_dialogue(lease,request,value);
}
// Only retain the claimed original request through a transient issued-ACK
// age gap. Never use retention itself to sample, mutate or claim delivery.
bool waiting_handoff_ack(Endpoint& endpoint,const observer_control::Lease& lease){
    return handoff()&&!handoff()->final&&retained_lease(*handoff(),lease)&&Clock::now()<handoff()->deadline&&
        !handoff_deferred(endpoint,lease)&&handoff_retained(endpoint,lease,handoff()->request);
}
// Transport delivery or local speech construction may fail AFTER the
// exact native transaction has settled. Retain the immutable final only
// while the same live lease still owns that exact deferred ordinal. This
// cannot reopen the native item/quest or bypass a new role/scene admission.
bool keep_final_handoff_receipt(Endpoint& endpoint,const observer_control::Lease& lease)noexcept{
    if(!handoff())return false;
    const auto& p=*handoff();
    return stock_dialogue::retry_final_receipt(p.lease,lease,p.request,p.final,
        [&](const observer_control::Lease& exact,const nd::Request& request){return handoff_retained(endpoint,exact,request);});
}
// Actual stock ownership events can still be queued when the provider
// first proves the real delivered item and canonical NPC. Never enter the
// original terminal info transaction until the direct-local stock queue is
// idle. Only this already-delivered receipt may wait in its original
// deadline; the provider's delivered phase is readback-only on later polls.
bool waiting_handoff_output_queue(Endpoint& endpoint,const observer_control::Lease& lease,
    const Delivery& delivered,const stock_quest::Window& exclusive){
    if(!handoff()||handoff()->final||!handoff()->lease.same_lifetime(lease)||Clock::now()>=handoff()->deadline||!exclusive.clean())return false;
    const auto& p=*handoff();const auto& old=p.terminal.proof;
    if((!old.definition.outcome_source&&!old.definition.conjunction_source)||!old.definition.item_payment||!matches_delivery(*old.definition.item_payment,old.scope,delivered)||
       !g_actor||g_actor!=p.terminal.story||!callbacks_clear(*g_actor))return false;
    const auto original=handoff_deferred(endpoint,lease);
    return original&&nd::same_request(*original,p.request)&&!stock_story_queue_idle(*g_actor);
}
void poll_handoff(Endpoint& endpoint,const observer_control::Lease& lease,const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness){
    if(!handoff()||!retained_lease(*handoff(),lease))return;
    if(!handoff()->final){
        const auto claimed=handoff_deferred(endpoint,lease);
        if(Clock::now()>=handoff()->deadline){fail_handoff();}
        else if(!claimed){
            // A still-live original issued ACK may briefly age out under
            // latency. Retention is wait-only; never a native action proof.
            if(waiting_handoff_ack(endpoint,lease))return;
            fail_handoff();
        }else if(!nd::same_request(*claimed,handoff()->request)){fail_handoff();}
        else{
            stock_quest::Window exclusive(true,handoff()->fence.get());
            // The trusted owner witness can synchronously reach a native
            // retirement boundary. Prevent erasing the retained handoff
            // from under any subsequent borrowed source reference.
            HandoffWindow call;
            const guest_story::Book::Witness current=[&](const Scope& s){
                const auto request=handoff_deferred(endpoint,lease);
                return request&&handoff()&&nd::same_request(*request,handoff()->request)&&witness&&witness(s)&&managed_exact(endpoint,lease,s);
            };
            auto host=gs::verified_managed_dialogue_contact(ticket,current);auto journal=canonical();
            const auto& old=handoff()->terminal.proof;
            auto* actor=journal&&host?current_actor(*host,journal->context):nullptr;
            const auto target=actor?contact(*actor,journal->context,host->scope,true):std::nullopt;
            if(!exclusive.permitted()||!host||!journal||!actor||!target||!journal_unchanged(old.journal,*journal)||
               target->object!=old.scope.contact||target->agent!=old.scope.agent||!host->scope.lease_life.same(old.scope.lease)){
                if(waiting_handoff_ack(endpoint,lease))return;
                fail_handoff();
            }
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
            else if(handoff()->shared){
                auto& p=*handoff();const auto& source=*p.shared;
                const auto result=stock_shared_turnin::observe(source);
                std::vector<Item> selected;
                for(const auto& unit:source.units)selected.push_back({unit.item_id,unit.item,unit.condition});
                if(result==stock_shared_turnin::Result::pending&&exclusive.clean())return;
                const auto gb=bag(*actor,&host->scope);const auto hb=g_actor&&g_actor==p.terminal.story?bag(*g_actor):std::nullopt;
                const auto& s=host->scope;
                const tq::Scope fresh{journal->context,s.peer,s.native_actor,s.native_client,target->object->ID(),target->object->story_id(),target->agent,s.member.player(),
                    s.lease_life,s.actor_life,s.scene_life,s.owner_life,target->object,s.actor,s.native_owner,visit_identity(s),target->script,target->registry_identity};
                const auto request=handoff_deferred(endpoint,lease);
                if(result!=stock_shared_turnin::Result::delivered||!gb||!hb||!request||!nd::same_request(*request,p.request)||
                   !exclusive.clean()||!g_actor||!p.shared_before||canonical_info_rows(*g_actor)!=p.shared_before||
                   !stock_shared_turnin::sources(*source.rule)||CPhraseDialog::OXRMP_ExistingShared(source.rule->topic)!=source.graph){
                    fail_handoff();
                }else if(!stock_story_queue_idle(*g_actor)){
                    return; // physical take receipt exists; wait for its original stock queue to drain
                }else if(!gate().claim_shared_handoff(p.receipt,fresh,*journal,{*gb,*hb,old.bags.counterparty},
                           selected,Clock::now())){
                    fail_handoff();
                }else{
                    p.terminal.proof.bags={*gb,*hb,old.bags.counterparty};
                    p.terminal.shared_handoff_current=[&]{
                        const auto req=handoff_deferred(endpoint,lease);
                        return req&&nd::same_request(*req,p.request)&&g_actor&&canonical_info_rows(*g_actor)==p.shared_before&&
                            CPhraseDialog::OXRMP_ExistingShared(source.rule->topic)==source.graph&&stock_shared_turnin::sources(*source.rule)&&
                            stock_shared_turnin::observe(source)==stock_shared_turnin::Result::delivered;
                    };
                    const auto committed=execute(&p.terminal,ticket,current,p.receipt,exclusive,gs::verified_managed_dialogue_contact);
                    p.terminal.shared_handoff_current={}; // no frame references escape the owner update
                    if(committed!=Status::committed)fail_handoff();
                    else p.final=nd::Outcome{nd::Status::committed,std::move(p.contact),0,{},std::move(p.selected),std::move(p.npc_reply)};
                }
            }
#endif
            else{
                const auto checked=handoff()->remote?
                    (remote_handoff&&remote_handoff_receipt(lease)?remote_handoff->poll(host->scope,*target->object):RemoteHandoffProvider::Outcome{managed_supply::world_drop::Status::recovery}):
                    pending_inventory::managed_npc_handoff_poll(host->scope,*target->object);
                using WorldStatus=managed_supply::world_drop::Status;
                if(checked.status==WorldStatus::pending&&!checked.receipt&&exclusive.clean())return;
                if(checked.status!=WorldStatus::applied||!checked.receipt||!exclusive.clean())fail_handoff();
                else{
                    // Provider proved actual ordinary stock NPC custody, not
                    // the earlier public world appearance. Recheck immutable
                    // original graph, exact current owner and both bags.
                    const auto& delivered=*checked.receipt;
                    const Delivery arrived{delivered.item.id,delivered.npc,delivered.item.entity,delivered.npc_object,delivered.npc_entity,
                                           delivered.item.birth,delivered.item.bag,delivered.serial,delivered.item.kind};
                    host=gs::verified_managed_dialogue_contact(ticket,current);journal=canonical();
                    actor=journal&&host?current_actor(*host,journal->context):nullptr;
                    const auto found=actor?contact(*actor,journal->context,host->scope):std::nullopt;
                    auto gb=actor?bag(*actor,&host->scope):std::nullopt;
                    auto hb=g_actor&&g_actor==handoff()->terminal.story?bag(*g_actor):std::nullopt;
                    const bool unchanged=host&&journal&&actor&&found&&gb&&hb&&found->object==old.scope.contact&&found->agent==old.scope.agent&&
                        journal_unchanged(old.journal,*journal)&&exclusive.clean();
                    // Native item delivery was already independently read
                    // from the exact recipient. A transient quiescent-wallet
                    // or provider acknowledgement gap must neither reopen
                    // the physical take nor make a known delivered asset a
                    // false partial quest failure. Compare an EPHEMERAL
                    // snapshot with only the old local provider tags copied
                    // for this wait decision; never pass it to the Gate or
                    // any mutation. Re-read genuine tags on the next frame.
                    if(unchanged&&handoff()->remote&&gb->read_only_custody&&
                       (!gb->wallet_settlement||!gb->handoff_settlement)&&Clock::now()<handoff()->deadline&&
                       handoff_retained(endpoint,lease,handoff()->request)){
                        auto wait_only=*gb;
                        wait_only.wallet_settlement=old.bags.guest.wallet_settlement;
                        wait_only.handoff_settlement=old.bags.guest.handoff_settlement;
                        if(tq::delivered_bags(old.definition,old.scope,old.bags,{wait_only,*hb,old.bags.counterparty}))return;
                    }
                    if(unchanged&&waiting_handoff_output_queue(endpoint,lease,arrived,exclusive))return;
                    if(!unchanged||!recheck_handoff_source(*handoff(),*host,*journal,*gb,ticket,current)||!exclusive.clean()){
                        // The provider may already own a genuine delivered
                        // receipt; if the issued ACK aged or a stock event
                        // arrived during readback, recheck only that same
                        // delivered receipt on a later current frame.
                        if(waiting_handoff_ack(endpoint,lease)||
                           (unchanged&&waiting_handoff_output_queue(endpoint,lease,arrived,exclusive)))return;
                        fail_handoff();
                    }else{
                        const auto& s=host->scope;
                        const tq::Scope fresh{journal->context,s.peer,s.native_actor,s.native_client,found->object->ID(),found->object->story_id(),found->agent,s.member.player(),
                            s.lease_life,s.actor_life,s.scene_life,s.owner_life,found->object,s.actor,s.native_owner,visit_identity(s)};
                        const auto cash=old.bags.counterparty?personal_currency::native::managed_npc_balance(ticket,current,s,fresh):std::nullopt;
                        const auto confirmed=gs::verified_managed_dialogue_contact(ticket,current);const auto latest=canonical();
                        auto* confirmed_actor=confirmed&&latest?current_actor(*confirmed,latest->context):nullptr;
                        const auto live=confirmed_actor?contact(*confirmed_actor,latest->context,confirmed->scope):std::nullopt;
                        if(!confirmed_actor||!latest||!live||!guest_story::same_owner_scope(s,confirmed->scope)||
                           !journal_unchanged(old.journal,*latest)||live->object!=fresh.contact||live->agent!=fresh.agent||
                           !(gb==bag(*confirmed_actor,&confirmed->scope))||!g_actor||g_actor!=handoff()->terminal.story||!(hb==bag(*g_actor))||!exclusive.clean()){
                            if(waiting_handoff_ack(endpoint,lease))return;
                            fail_handoff();
                        }else{
                            const auto ready=handoff_deferred(endpoint,lease);
                            if(Clock::now()>=handoff()->deadline||!ready||!nd::same_request(*ready,handoff()->request)){
                                if(waiting_handoff_ack(endpoint,lease))return;
                                fail_handoff();return; // no fresh exact original request: never claim or mutate
                            }
                            if(waiting_handoff_output_queue(endpoint,lease,arrived,exclusive))return;
                            if(!g_actor||g_actor!=handoff()->terminal.story||!handoff_outputs_preflight(old.definition,*g_actor)||!exclusive.clean()){
                                if(waiting_handoff_ack(endpoint,lease)||waiting_handoff_output_queue(endpoint,lease,arrived,exclusive))return;
                                fail_handoff();return;
                            }
                            const auto current_request=handoff_deferred(endpoint,lease);
                            if(!current_request||!nd::same_request(*current_request,handoff()->request)||Clock::now()>=handoff()->deadline){
                                if(waiting_handoff_ack(endpoint,lease))return;
                                fail_handoff();return;
                            }
                            const Delivery proof=arrived;
                            const auto receipt=handoff()->receipt;
                            std::optional<std::uint32_t> rewarded_wallet;
                            if(old.definition.reward){
                                const auto after=projected_bags(old.definition,old.scope,old.bags);
                                if(!after){fail_handoff();return;}
                                rewarded_wallet=after->guest.money; // exact original wallet readback, not a new effect
                            }
                            if(!gate().claim_handoff(receipt,fresh,*latest,{*gb,*hb,cash},proof,Clock::now()))fail_handoff();
                            else{
                                const auto result=execute(&handoff()->terminal,ticket,current,receipt,exclusive,gs::verified_managed_dialogue_contact);
                                // Refetch the ordinary NPC after the canonical
                                // stock mutation; never dereference a stale
                                // borrowed receiver pointer after callbacks.
                                auto* npc=result==Status::committed&&g_pGameLevel?smart_cast<CGameObject*>(Level().Objects.net_Find(fresh.npc)):nullptr;
                                const bool settled=npc&&npc==fresh.contact&&(handoff()->remote?
                                    (remote_handoff&&remote_handoff_receipt(lease)&&remote_handoff->finish(s,*npc,delivered,true,rewarded_wallet)):
                                    pending_inventory::managed_npc_handoff_finish(s,*npc,delivered,true,rewarded_wallet));
                                if(!settled){
                                    fail_handoff();
                                }else{
                                    // Canonical stock journal and actual native
                                    // NPC receipt both committed. Retain the
                                    // result if ACK is temporarily unavailable;
                                    // only the network receipt may be retried.
                                    if(!stock_quest::refresh_canonical_journal())oxrmp::native::invalidate_journal_observation();
                                    handoff()->final=nd::Outcome{nd::Status::committed,std::move(handoff()->contact),0,{},
                                        std::move(handoff()->selected),std::move(handoff()->npc_reply)};
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    if(handoff()&&handoff()->final){
        if(handoff_complete(endpoint,lease,handoff()->request,*handoff()->final)||!lease.alive())handoff().reset();
        // A terminal result has already committed or entered recovery. Its
        // native deadline is irrelevant now. Never drop it merely because
        // the issued ACK is briefly unavailable; only actual transport
        // retirement/removal of the exact claimed request may discard it.
        else if(!handoff_retained(endpoint,lease,handoff()->request))handoff().reset();
    }
}
#endif
}
bool conversation_update_managed(Endpoint& endpoint,const observer_control::Lease& lease,const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness)noexcept{
    // A native callback may synchronously enter another owner frame. Never
    // borrow a different visit slot while this one is evaluating or writing.
    static thread_local bool active=false;
    if(active||remote_bag_read)return false;
    struct UpdateWindow{bool& active;explicit UpdateWindow(bool& v):active(v){active=true;}~UpdateWindow(){active=false;}} update(active);
    try{
        const auto scope=gs::verified_managed_motion_scope(ticket,witness);
        if(!scope||!managed_exact(endpoint,lease,*scope)){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
            if(handoff()&&!handoff()->remote&&retained_lease(*handoff(),lease)&&(handoff()->final||Clock::now()<handoff()->deadline)&&
               handoff_retained(endpoint,lease,handoff()->request))return false;
#endif
            conversation_cancel_managed(lease);return false;
        }
        if(!endpoint.enable_native_guest_dialogue_host())return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(handoff()&&!handoff()->remote&&retained_lease(*handoff(),lease))poll_handoff(endpoint,lease,ticket,witness);
        // Keep one host-wide native mutation/deferred handoff. A different
        // recipient may retain a read-only visit, but no new choice is
        // consumed while another guest has unresolved original stock writes.
        if(handoff())return false;
#endif
        const auto wire=endpoint.native_guest_dialogue_current(lease);
        if(auto* visit=managed_conversations().find(lease,Clock::now());visit&&
           (!conversation_owned(*scope,*visit)||!wire||!nd::has_offer(wire->status)))managed_conversations().cancel(lease);
        (void)endpoint.handle_native_guest_dialogue(lease,[&](const nd::Accepted& intent)->nd::Outcome{
            if(!intent.lease().same_lifetime(lease)||!intent.live(native_guest_motion::millis()))return {};
            // This local witness follows the actual native protection/solver
            // and independently current granted role throughout the canonical
            // stock transaction. No legacy membership or pending E callback.
            const guest_story::Book::Witness exact=[&](const Scope& s){return witness&&witness(s)&&managed_exact(endpoint,lease,s)&&
                intent.live(native_guest_motion::millis());};
            const auto admitted=gs::verified_managed_dialogue_contact(ticket,exact);if(!admitted)return {};
            const auto& req=intent.request();
            if(req.verb==nd::Verb::begin){
                auto* visit=managed_conversations().acquire(lease,Clock::now());
                if(!visit)return {};
                return outcome(begin_checked(ticket,exact,gs::verified_managed_dialogue_contact,true,visit,&intent));
            }
            auto* visit=managed_conversations().find(lease,Clock::now());
            if(!visit||!conversation_owned(admitted->scope,*visit))return {nd::Status::stale,{},{},{},{},{}};
            if(req.verb==nd::Verb::cancel){
                const auto offer=visit->offer();if(!offer||offer->token!=req.token)return {nd::Status::stale,{},{},{},{},{}};
                conversation_cancel_managed(lease);return {nd::Status::cancelled,{},{},{},{},{}};
            }
            if(req.verb==nd::Verb::choose)return outcome(choose_checked(ticket,exact,req.token,req.row,gs::verified_managed_dialogue_contact,&intent,visit));
            return {};
        });
        // Only actual accepted typed speech is displayed; canonical quest
        // progress travels in the already verified shared journal, not a card.
        for(auto& line:endpoint.take_native_guest_dialogue_events()){
            auto speaker=endpoint.dialogue_speaker_name(line);
            if(speaker.empty())speaker="P"+std::to_string(line.speaker);
            dialogue_hud::say(dialogue_feed::make(speaker,line.contact.npc,line.selected,false,line.npc_reply));
        }
        return true;
    }catch(...){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        // If copying/queuing the FINAL receipt threw before the transport
        // consumed its exact reservation, allow only its receipt retry on
        // the next owner frame. Unfinished native custody still faults via
        // ordinary cancel; an already accepted or retired reply is dropped.
        if(keep_final_handoff_receipt(endpoint,lease))return false;
#endif
        conversation_cancel_managed(lease);return false;
    }
}
void conversation_cancel_managed(const observer_control::Lease& lease)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    if(handoff()&&retained_lease(*handoff(),lease)){
        if(!npc_handoff_active()){
            if(!handoff()->final)fail_handoff();
            handoff().reset();
        }
        managed_conversations().cancel(lease);return;
    }
#endif
    managed_conversations().cancel(lease);
}

#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
bool conversation_update_remote(Endpoint& endpoint,const checkpoint_transfer::NativeReceipt& receipt,const observer_control::Lease& lease,
    const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,const RemoteBagReader& read,const RemoteWalletReader& wallet,
    const RemoteHandoffProvider& handoff_provider)noexcept{
    // No reentrant borrowed reader or parallel legacy effect window. The
    // same PartySessions and canonical Gate remain the only story owner.
    if(remote_bag_read||!read||!witness||transaction_active()||!receipt.live()||receipt.side()!=checkpoint_transfer::NativeSide::host||
       !receipt.link_lifetime().same(lease.control_lifetime()))return false;
    // Scoped to the exact synchronous owner-frame call, including failure
    // handling and immutable terminal receipt retry; never retained callback.
    RemoteBagWindow custody(read,wallet,handoff_provider,receipt);
    try{
        const auto exact_receipt=[&](const Scope& s){
            return receipt.live()&&observer_action::same(receipt.member(),s.member)&&
                receipt.link_lifetime().same(lease.control_lifetime())&&witness(s)&&managed_exact(endpoint,lease,s);
        };
        const auto scope=gs::verified_managed_motion_scope(ticket,exact_receipt);
        if(!scope){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
            if(handoff()&&handoff()->remote&&retained_lease(*handoff(),lease)&&(handoff()->final||Clock::now()<handoff()->deadline)&&
               handoff_retained(endpoint,lease,handoff()->request))return false;
#endif
            conversation_cancel_managed(lease);return false;
        }
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        // A selected paid guide route owns no old role after its verified
        // pre-fee common save. Only this fresh exact admitted member scope
        // and wallet reader can rebind and settle the original fee.
        if(wallet&&stock_route_autosave::try_paid_member(receipt,ticket,exact_receipt,*scope,wallet))return true;
        // Actual native task manager earned this amount only after its
        // original successful condition and suppressed its actor-zero
        // currency relocation. Wait for the real canonical COMPLETED root,
        // then pay this exact original role once using existing wallet proof.
        if(const auto* earned=stock_dynamic_reward::earned(*scope);earned&&wallet){
            const auto plan=*earned; // value witness; no pointer escapes provider
            const MintReward reward{"task_manager.task_complete",plan.earned_money,false,false};
            const auto before=wallet(*scope);const auto story_before=g_actor?bag(*g_actor):std::nullopt;
            stock_quest::Window exclusive(true);
            if(before&&before->money&&story_before&&exclusive.clean()&&
               personal_currency::native::managed_observed_wallet_available(ticket,exact_receipt,*scope,plan.contact,*before,{},reward,wallet)){
                EffectWindow effect;
                const bool applied=personal_currency::native::managed_observed_wallet_reward(ticket,exact_receipt,*scope,plan.contact,*before,{},reward,wallet);
                auto expected=*before;expected.money=*before->money+reward.amount;
                const auto after=wallet(*scope);const auto host_after=g_actor?bag(*g_actor):std::nullopt;
                if(!applied||!after||!(*after==expected)||!(host_after==story_before)||!exclusive.clean()||!stock_dynamic_reward::finish(plan,*scope))stock_dynamic_reward::fault();
            }
        }
        if(dynamic_reward_pending())return false; // no concurrent guest narrative write while the stock payout is unsettled
#endif
        if(!endpoint.enable_checkpoint_native_dialogue_host(receipt,lease))return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(handoff()&&handoff()->remote&&retained_lease(*handoff(),lease))poll_handoff(endpoint,lease,ticket,exact_receipt);
        if(handoff())return false; // never consume another visit during retained original effect
#endif
        const auto wire=endpoint.checkpoint_native_dialogue_current(receipt,lease);
        if(auto* visit=managed_conversations().find(lease,Clock::now());visit&&
            (!conversation_owned(*scope,*visit)||!wire||!nd::has_offer(wire->status)))managed_conversations().cancel(lease);
        (void)endpoint.handle_checkpoint_native_dialogue(receipt,lease,[&](const nd::Accepted& intent)->nd::Outcome{
            if(!intent.lease().same_lifetime(lease)||!intent.live(native_guest_motion::millis()))return {};
            const guest_story::Book::Witness live=[&](const Scope& s){return exact_receipt(s)&&intent.live(native_guest_motion::millis());};
            const auto admitted=gs::verified_managed_dialogue_contact(ticket,live);if(!admitted)return {};
            const auto& req=intent.request();
            if(req.verb==nd::Verb::begin){
                auto* visit=managed_conversations().acquire(lease,Clock::now());
                if(!visit)return {};
                auto result=outcome(begin_checked(ticket,live,gs::verified_managed_dialogue_contact,true,visit,&intent));
                if(result.status==nd::Status::denied&&story_contact_trace_due()){
                    const auto fresh=gs::verified_managed_dialogue_contact(ticket,live);
                    if(fresh&&fresh->actor)trace_story_contact(*fresh->actor);
                }
                return result;
            }
            auto* visit=managed_conversations().find(lease,Clock::now());
            if(!visit||!conversation_owned(admitted->scope,*visit))return {nd::Status::stale,{},{},{},{},{}};
            if(req.verb==nd::Verb::cancel){
                const auto offer=visit->offer();if(!offer||offer->token!=req.token)return {nd::Status::stale,{},{},{},{},{}};
                managed_conversations().cancel(lease);return {nd::Status::cancelled,{},{},{},{},{}};
            }
            if(req.verb==nd::Verb::choose)return outcome(choose_checked(ticket,live,req.token,req.row,gs::verified_managed_dialogue_contact,&intent,visit));
            return {};
        });
        for(auto& line:endpoint.take_checkpoint_native_dialogue_host_events()){
            auto speaker=endpoint.checkpoint_dialogue_speaker_name(line);
            if(speaker.empty())speaker="P"+std::to_string(line.speaker);
            dialogue_hud::say(dialogue_feed::make(speaker,line.contact.npc,line.selected,false,line.npc_reply));
        }
        return true;
    }catch(...){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(keep_final_handoff_receipt(endpoint,lease))return false;
#endif
        conversation_cancel_managed(lease);return false;
    }
}
#endif

}
