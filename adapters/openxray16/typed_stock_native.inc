// Optional matched owner-frame source seam. Actual registered guest required;
// no pending observer, script dispatch, invented task or personal payment.
#include "typed_stock_native.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
#include "managed_supply_hooks.hpp"
#include "personal_currency_native.hpp"
#endif
#include "managed_relation_native.hpp"
#include "prepared_guest_view_contract.hpp"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
extern float cammera_into_collision_shift;
#include "oxrmp/endpoint.hpp"
#include "typed_stock_metadata.hpp"
#include "alife_registry_wrappers.h"
#include "stock_script_shape_lua.hpp"
#include "xrServer_Objects_ALife_Items.h"
#include "pending_observer_reach.hpp"
#include "xrScriptEngine/script_callback_ex.h"
#include <atomic>
bool CGameObject::OXRMP_NoBoundCallback(GameObject::ECallbackType type)const noexcept{
    // Stock callback(type) uses operator[] and would create a slot merely to
    // inspect it. Refuse missing registry, otherwise read an existing record.
    if(!m_callbacks)return false;
    const auto it=m_callbacks->find(type);return it==m_callbacks->end()||!it->second;
}
namespace oxrmp::typed_stock_quest::native {
namespace {
using guest_story::Scope;
namespace gs=guest_story::native;
namespace geom=resident::reach_geometry;
std::atomic_bool corrupt{false};
Gate& gate(){static Gate g;return g;}
struct Contact{CGameObject* object{};CInventoryOwner* owner{};std::uint64_t agent{};};
struct Inspection{Snapshot proof;CActor* story{};CGameTask* root{};};
struct RestoreXmlRoot{CUIXml& xml;XML_NODE saved;~RestoreXmlRoot(){xml.SetLocalRoot(saved);}};
std::optional<stock_quest::View> canonical(){
    const auto c=stock_quest::canonical_context();if(!c)return {};
    const auto& registry=ai().alife().registry(static_cast<CGameTaskRegistry*>(nullptr));
    auto& manager=Level().GameTaskManager();const auto* rows=stock_quest::owner_rows(registry);
    // No new/fallback actor-0 registry/cache merely to inspect or grant.
    if(!rows||manager.OXRMP_TaskRows()!=rows)return {};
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
std::optional<Contact> contact(CActor& a,const stock_quest::Context& c,const Scope& s){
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
    std::optional<Contact> hit;
    for(u32 j=0;j<count;++j){
        auto* npc=smart_cast<CGameObject*>(objects.o_get_by_iterator(j));
        if(!npc||npc==&a||npc==g_actor||!npc->getReady()||npc->getDestroy()||!npc->getEnabled()||npc->H_Parent()||
           !npc->cast_stalker()||!npc->cast_entity_alive()||!npc->cast_entity_alive()->g_Alive()||npc->story_id()==INVALID_STORY_ID||
           npc->ID()==UINT16_MAX||objects.net_Find(npc->ID())!=npc||!geom::in_range(eye,npc->Position())||!resident::dynamic_walk::stock_blocker(*npc))continue;
        auto* owner=smart_cast<CInventoryOwner*>(npc);if(!owner||!owner->IsTalkEnabled()||owner->IsTalking())continue;
        const auto* ns=dynamic_cast<const CSE_ALifeHumanStalker*>(host.ID_to_entity(npc->ID()));
        if(!ns||ns->ID!=npc->ID()||ns->owner!=local||!ns->m_bOnline||!ns->m_bALifeControl||ns->ID_Parent!=UINT16_MAX||ns->ID_Phantom!=UINT16_MAX||
           !ns->g_Alive()||ns->m_story_id!=npc->story_id()||sim.objects().object(ns->ID,true)!=ns||sim.story_objects().object(ns->m_story_id,true)!=ns||
           !ns->s_name.c_str()||!npc->cNameSect().c_str()||std::strcmp(ns->s_name.c_str(),npc->cNameSect().c_str())||
           !resident::dynamic_walk::bounded_point(ns->o_Position)||ns->o_Position.distance_to_sqr(npc->Position())>1.f)continue;
        const auto slot=state.agents.slots.find(npc->ID());const auto agent=runtime::talk_agent(npc->ID());
        if(slot==state.agents.slots.end()||!agent||slot->second.id!=agent||slot->second.story!=npc->story_id()||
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
        if(pending_inventory::managed_requested()){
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
        if(stamped.inventory!=s.inventory||stamped.actor!=a.ID()||!verified_supply_bag(stamped))return {};
        Supplies out;
        for(const auto& item:stamped.custody->items){
            using K=personal::Kind;using S=stock_script_shape::Supply;
            switch(item.kind){case K::medkit:out.insert(S::medkit);break;case K::bandage:out.insert(S::bandage);break;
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
bool callbacks_clear(CActor& story){
    return !story.IsTalking()&&!gs::blocked_object(&story)&&story.OXRMP_NoBoundCallback(GameObject::eInventoryInfo)&&
           story.OXRMP_NoBoundCallback(GameObject::eTaskStateChange)&&CurrentGameUI()&&!CurrentGameUI()->TopInputReceiver();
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
std::optional<Definition> derive_info(const std::string& dialogue,const std::string& phrase,const std::string& info_id,const std::string& label,
    const std::string& raw,const std::string& caption,const std::vector<std::string>& have,const std::vector<std::string>& lacks,
    CActor& story,const stock_quest::View& view,CGameTask*& root){
    const auto* indexed_info=unique<CInfoPortion>(info_id.c_str());
    if(story.HasInfo(info_id.c_str())||!indexed_info||!indexed_info->_xml)return {};
    RestoreXmlRoot restore_info{*indexed_info->_xml,indexed_info->_xml->GetLocalRoot()};
    CInfoPortion portion;portion.Load(info_id.c_str());const auto tasks=metadata::info(portion);if(!tasks)return {};
    const bool grant=!tasks->empty();std::string task;std::optional<JournalKey> root_key;
    auto& manager=Level().GameTaskManager();const auto* rows=manager.OXRMP_TaskRows();if(!rows)return {};
    std::vector<Sibling> siblings;
    if(grant)task=tasks->front();
    for(const auto& row:*rows){
        auto* t=row.game_task;if(!t||!t->m_ID.c_str())return {};
        if(t->ObjectiveState(ROOT_TASK_OBJECTIVE)!=eTaskStateInProgress)continue;
        // A compiled script, timed or compound objective could also respond
        // to the info change. Only commute known, dormant native info roots.
        const auto info=metadata::dormant_info(*t,[&](const std::string& flag){return story.HasInfo(flag.c_str());});
        if(!info)return {};
        const JournalKey key{journal_capture::content(t->m_ID.c_str()),t->m_ReceiveTime,0};
        const auto actual=view.roots.find(key);if(actual==view.roots.end()||actual->second!=t)return {};
        if(*info==info_id){
            if(grant||root)return {}; // cannot cause a second task transition
            root=t;root_key=key;task=t->m_ID.c_str();
        }else{
            if(siblings.size()>=sibling_limit)return {};
            siblings.push_back({key,*info});
        }
    }
    if(!grant&&!root)return {};
    std::sort(siblings.begin(),siblings.end(),[](const Sibling& x,const Sibling& y){return x.key<y.key;});
    const auto tx=metadata::task_xml(CGameTaskManager::m_gameTaskXml,task);if(!tx||!unique<CInfoPortion>(tx->complete_info.c_str()))return {};
    if(grant&&(story.HasInfo(tx->complete_info.c_str())||(CGameTaskManager::m_gameTaskXml.GetLocalRoot()&&CGameTaskManager::m_gameTaskXml.GetLocalRoot()!=CGameTaskManager::m_gameTaskXml.GetRoot())))return {};
    if(!grant&&(tx->complete_info!=info_id||!metadata::loaded_task(*root,*tx)))return {};
    auto unlocks=metadata::strings(portion.DialogNames());if(!unlocks)return {};
    std::vector<std::string> identity{raw,caption,tx->title,tx->text,std::to_string(tx->priority)};
    identity.insert(identity.end(),unlocks->begin(),unlocks->end());
    Definition d{grant?Kind::grant:Kind::finish,dialogue,phrase,info_id,task,tx->complete_info,label,have,lacks,root_key,std::move(identity),std::move(siblings)};
    return compatible(d,view)?std::optional<Definition>(std::move(d)):std::nullopt;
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
struct GraphInspection{sd::Frame frame;CActor* story{};std::map<std::string,CGameTask*> roots;std::string npc;};
std::optional<bool> graph_predicate(const sd::InfoFlags& known,sd::InfoReads& reads,const std::vector<std::string>& have,const std::vector<std::string>& lacks,
    const std::string& callback,const std::optional<Supplies>& member,const Bag& stamped,
    std::optional<std::uint32_t> wallet,std::string& identity){
    bool allowed=true;
    for(const auto& flag:have){const auto pass=sd::info_predicate(known,reads,flag,true);if(!pass)return {};if(!*pass)allowed=false;}
    for(const auto& flag:lacks){const auto pass=sd::info_predicate(known,reads,flag,false);if(!pass)return {};if(!*pass)allowed=false;}
    if(callback.empty())return allowed;
    if(!GEnv.ScriptEngine)return {};
    const auto checked=stock_script_shape::review(GEnv.ScriptEngine->lua(),callback,stock_script_shape::Role::dialogue_condition);
    if(!checked||checked->debit||checked->credit||checked->money||checked->money_transfer||checked->to_contact||
       unsigned(bool(checked->required))+unsigned(bool(checked->minimum_money))+unsigned(bool(checked->info_test))!=1)return {};
    if(checked->info_test){
        const auto& source=*checked->info_test;
        const auto pass=sd::info_predicate(known,reads,source.id,source.expects_present());
        if(!pass)return {};
        identity=source.identity();
        return allowed&&*pass;
    }
    if(checked->minimum_money){
        const auto enough=verified_money_at_least(stamped,wallet,*checked->minimum_money);
        if(!enough)return {}; // unknown source is not an insufficient balance
        identity="money_at_least="+std::to_string(*checked->minimum_money);
        return allowed&&*enough;
    }
    if(!member)return {};
    identity=std::string(stock_script_shape::section(*checked->required));
    return allowed&&member->count(*checked->required);
}
std::optional<GraphInspection> inspect_graph(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,ActorReader read_actor,const std::string* topic=nullptr,std::vector<sd::Frame>* other_topics=nullptr){
    const auto host=read_actor(ticket,witness);const auto* s=host?&host->scope:nullptr;auto view=canonical();if(!s||!view||!g_actor||!callbacks_clear(*g_actor))return {};
    auto* actor=current_actor(*host,view->context);if(!actor)return {};
    const auto contact_match=contact(*actor,view->context,*s);if(!contact_match)return {};
    const auto npc_label=dialogue_view::label(contact_match->owner->Name(),dialogue_hud::russian(),dialogue_name_max);if(npc_label.empty())return {};
    const auto known=canonical_info(*g_actor);if(!known)return {};
    const auto names=available_topics(*g_actor,*contact_match->owner);if(!names||names->empty())return {};
    const auto gb=bag(*actor,s),hb=bag(*g_actor);if(!gb||!hb)return {};
    const auto member=member_supplies(*actor,*s,*gb);
    const tq::Scope proof{view->context,s->peer,s->native_actor,s->native_client,contact_match->object->ID(),contact_match->object->story_id(),contact_match->agent,s->member.player(),
        s->lease_life,s->actor_life,s->scene_life,s->owner_life,contact_match->object,s->actor,s->native_owner,visit_identity(*s)};
    std::optional<NpcBalance> npc_cash;std::optional<std::uint32_t> wallet;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    if(s->managed){
        npc_cash=personal_currency::native::managed_npc_balance(ticket,witness,*s,proof);
        if(gb->custody)wallet=personal_currency::native::managed_wallet(ticket,witness,*s,*gb->custody);
    }
#endif
    std::optional<GraphInspection> result;std::set<std::string> seen;
    for(const auto& name:*names){
        if(!name.c_str()||!seen.insert(name.c_str()).second||(topic&&*topic!=name.c_str()))continue;
        const auto* source=unique<CPhraseDialog>(name);if(!source||!source->_xml)continue;
        auto& xml=*source->_xml;RestoreXmlRoot restore{xml,xml.GetLocalRoot()};
        auto graph=metadata::dialogue_graph_xml(xml,xml.NavigateToNode(xml.GetRoot(),"dialog",source->pos_in_file),name.c_str());
        if(!graph)continue;
        CPhraseDialog actual;actual.Load(name);if(!metadata::loaded_graph(actual,*graph))continue;
        const auto roles=sd::roles(*graph);if(!roles)continue;
        sd::Frame frame{proof,std::move(*graph),*view,{*gb,*hb,npc_cash},{},{},{},npc_label};
        std::string topic_shape;const auto allowed=graph_predicate(*known,frame.info_reads,frame.graph.have,frame.graph.lacks,frame.graph.condition,member,*gb,wallet,topic_shape);
        if(!allowed||!*allowed)continue;
        if(!frame.graph.condition.empty())frame.reviewed.emplace("",std::move(topic_shape));
        std::map<std::string,CGameTask*> roots;bool unsupported=false;
        for(auto& n:frame.graph.nodes){
            const auto& raw=(n.id=="0"&&!frame.graph.caption.empty())?frame.graph.caption:n.text;
            n.label=dialogue_view::label(StringTable().translate(raw.c_str()).c_str(),dialogue_hud::russian(),dialogue_label_max);
            if(!valid_dialogue_label(n.label)){unsupported=true;break;}
            std::string condition_shape;const auto pass=graph_predicate(*known,frame.info_reads,n.have,n.lacks,n.condition,member,*gb,wallet,condition_shape);
            if(!pass){unsupported=true;break;}
            if(!n.condition.empty())frame.reviewed.emplace(n.id,std::move(condition_shape));
            if(*pass)frame.eligible.insert(n.id);
            if(!n.info.empty()&&*pass){CGameTask* root=nullptr;auto d=derive_info(frame.graph.id,n.id,n.info,n.label,n.text,raw,n.have,n.lacks,*g_actor,*view,root);
                if(!d)continue;
                if(!n.action.empty()){
                    // Exact original terminal member speech and sole stock
                    // task change only. A direct mint or finite conserved cash
                    // reward/payment may be reviewed. Item custody changes
                    // and unknown Lua remain unavailable; never execute Lua.
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
                    if(!s->managed||!roles->at(n.id)||!n.next.empty()||!gb->custody||!GEnv.ScriptEngine)continue;
                    const auto shape=stock_script_shape::review(GEnv.ScriptEngine->lua(),n.action,stock_script_shape::Role::root_action);
                    if(!shape||shape->required||shape->debit||shape->credit||!shape->money||shape->minimum_money||shape->info_test||
                       (shape->to_contact&&!shape->money_transfer)||(d->kind!=Kind::finish&&!shape->to_contact))continue;
                    if(shape->money_transfer){
                        if(!npc_cash||!personal_currency::native::managed_transfer_available(ticket,witness,*s,proof,*gb->custody,*npc_cash,shape->money,shape->to_contact))continue;
                    }else if(!personal_currency::native::managed_mint_available(ticket,witness,*s,*gb->custody,shape->money))continue;
                    d->reward=MintReward{n.action,shape->money,shape->money_transfer&&!shape->to_contact,shape->to_contact};
                    if(!projected_bags(*d,frame.scope,frame.bags))continue;
#else
                    continue;
#endif
                }
                frame.effects.emplace(n.id,std::move(*d));roots.emplace(n.id,root);
            }
        }
        // The narrow managed UI has eight selection keys. Keep only original
        // supported topics; never collapse an overflow into an implicit first.
        // The old single-topic normal transport is unchanged.
        if(unsupported||frame.effects.empty()||!sd::valid(frame))continue;
        if(result){
            if(!other_topics||other_topics->size()>=7)return {};
            other_topics->push_back(std::move(frame));continue;
        }
        result=GraphInspection{std::move(frame),g_actor,std::move(roots),npc_label};
    }
    const auto check=read_actor(ticket,witness);
    if(!result||!check||!guest_story::same_owner_scope(*s,check->scope)||check->actor!=actor)return {};
    const auto fresh_bag=bag(*actor,&check->scope);
    if(!fresh_bag||!(gb==fresh_bag)||member!=member_supplies(*actor,check->scope,*fresh_bag)||!(hb==bag(*g_actor)))return {};
    const auto fresh_contact=contact(*actor,view->context,*s);
    if(!fresh_contact||fresh_contact->object!=contact_match->object||fresh_contact->agent!=contact_match->agent||
       dialogue_view::label(fresh_contact->owner->Name(),dialogue_hud::russian(),dialogue_name_max)!=result->npc)return {};
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    if(s->managed){
        if(!(npc_cash==personal_currency::native::managed_npc_balance(ticket,witness,check->scope,proof)))return {};
        const auto fresh_wallet=fresh_bag->custody?personal_currency::native::managed_wallet(ticket,witness,check->scope,*fresh_bag->custody):std::nullopt;
        if(wallet!=fresh_wallet)return {};
    }
#endif
    // The info snapshot belongs to the same canonical story owner and
    // inspected frame. The available-topic scan, native source reads and
    // graph inspection must not race an intervening stock info change.
    if(!g_actor||g_actor!=result->story||known!=canonical_info(*g_actor))return {};
    return result;
}
void quarantine(const Gate::Receipt& receipt)noexcept{
    gate().fail(receipt);corrupt.store(true);oxrmp::native::invalidate_journal_observation();oxrmp::native::fence_dropin_base();
    Msg("! OXRMP: typed stock quest postcondition failed; shared campaign frozen. Verified common recovery required.");
}
// Both one-root and multi-phrase final choices pass through the SAME stock
// canonical transaction; no native script dispatch and no new quest registry.
Status execute(Inspection* v,const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,const Gate::Receipt& receipt,stock_quest::Window& exclusive,ActorReader read_actor=gs::verified_host_actor){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    // An offline adopted world supply and private profile must become one
    // verified public ownership before another original stock mutation.
    // This does not block the motion/ACK or the world-confirmation poll.
    if(pending_inventory::managed_world_drop_blocked()){gate().deny_unstarted(receipt);return Status::unavailable;}
#endif

    const auto& d=v->proof.definition;auto* story=v->story;
    if(d.reward){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        const auto own=read_actor(ticket,witness);
        if(!own||own->actor!=v->proof.scope.actor_object||!(visit_identity(own->scope)==v->proof.scope.managed)||
           !v->proof.bags.guest.custody){
            gate().deny_unstarted(receipt);return Status::personal_effect_unavailable;
        }
        const auto& bags=v->proof.bags;
        const bool available=(d.reward->from_contact||d.reward->to_contact)?
            (bags.counterparty&&personal_currency::native::managed_transfer_available(ticket,witness,own->scope,v->proof.scope,*bags.guest.custody,*bags.counterparty,d.reward->amount,d.reward->to_contact)):
            personal_currency::native::managed_mint_available(ticket,witness,own->scope,*bags.guest.custody,d.reward->amount);
        if(!available){gate().deny_unstarted(receipt);return Status::personal_effect_unavailable;}
#else
        gate().deny_unstarted(receipt);return Status::personal_effect_unavailable;
#endif
    }
    // Same native game-owner frame: no common save/travel or participant
    // destruction while a stock task and its private reward are being sealed.
    struct EffectWindow{EffectWindow(){effect_window=true;}~EffectWindow(){effect_window=false;}} effect;
    // One exact stock host actor0 info operation, no original guest Lua,
    // no task ID from wire. Stock duplicate info
    // check guards the event echo and repeat across reconnect/save.
    oxrmp::native::invalidate_journal_observation();
    story->TransferInfo(d.give_info.c_str(),true);
    const auto immediate=canonical();
    if(!exclusive.clean()||!immediate||!(immediate->context==v->proof.scope.context)||g_actor!=story||!story->HasInfo(d.give_info.c_str())||!callbacks_clear(*story)){quarantine(receipt);return Status::requires_recovery;}
    if(d.kind==Kind::finish){
        // Exactly the original loaded native info-only completion predicate,
        // not a manufactured completion event or a guest's local script.
        const auto& checked=immediate;
        const auto current_xml=metadata::task_xml(CGameTaskManager::m_gameTaskXml,d.task);
        if(!d.root||!v->root||!checked->roots.count(*d.root)||checked->roots.at(*d.root)!=v->root||!current_xml||
           current_xml->complete_info!=d.complete_info||!metadata::loaded_task(*v->root,*current_xml)||
           v->root->Objective(ROOT_TASK_OBJECTIVE).UpdateState()!=eTaskStateCompleted){quarantine(receipt);return Status::requires_recovery;}
        Level().GameTaskManager().SetTaskState(v->root,eTaskStateCompleted,ROOT_TASK_OBJECTIVE);
    }
    auto after=canonical();const auto host=read_actor(ticket,witness);const auto* scope=host?&host->scope:nullptr;
    auto* guest=after&&host?current_actor(*host,after->context):nullptr;
    if(!after||!scope||!guest||!exclusive.clean()||scope->actor!=v->proof.scope.actor_object||!scope->lease_life.same(v->proof.scope.lease)||
       !scope->owner_life.same(v->proof.scope.owner_life)||!scope->scene_life.same(v->proof.scope.scene_life)||!scope->actor_life.same(v->proof.scope.actor_life)){
        quarantine(receipt);return Status::requires_recovery;}
    // Reconfirm the exact actual native root from loaded stock metadata.
    const auto tx=metadata::task_xml(CGameTaskManager::m_gameTaskXml,d.task);const auto* rows=Level().GameTaskManager().OXRMP_TaskRows();
    CGameTask* task=nullptr;if(rows)for(const auto& row:*rows)if(row.game_task&&row.game_task->m_ID==d.task.c_str()){if(task){quarantine(receipt);return Status::requires_recovery;}task=row.game_task;}
    if(!tx||!task||!metadata::loaded_task(*task,*tx)){quarantine(receipt);return Status::requires_recovery;}
    const auto contact_match=contact(*guest,after->context,*scope);
    if(!contact_match||contact_match->object!=v->proof.scope.contact||contact_match->agent!=v->proof.scope.agent||contact_match->object->story_id()!=v->proof.scope.story){quarantine(receipt);return Status::requires_recovery;}
    const typed_stock_quest::Scope fresh{after->context,scope->peer,scope->native_actor,scope->native_client,contact_match->object->ID(),contact_match->object->story_id(),contact_match->agent,scope->member.player(),scope->lease_life,scope->actor_life,scope->scene_life,scope->owner_life,contact_match->object,scope->actor,scope->native_owner,visit_identity(*scope)};
    auto gb=bag(*guest,scope),hb=bag(*story);if(!gb||!hb){quarantine(receipt);return Status::requires_recovery;}
    std::optional<NpcBalance> npc_cash;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    if(v->proof.bags.counterparty){
        npc_cash=personal_currency::native::managed_npc_balance(ticket,witness,*scope,fresh);
        if(!npc_cash){quarantine(receipt);return Status::requires_recovery;}
    }
#endif
    if(d.reward){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        // No money until the actual canonical stock transition is complete,
        // other tasks and both bags are unchanged, and our owner receipt
        // has been consumed once for exactly the original reward.
        const auto mint=gate().claim_reward(receipt,fresh,*after,{*gb,*hb,npc_cash});
        if(!mint||!gb->custody||!exclusive.clean()){quarantine(receipt);return Status::requires_recovery;}
        const bool paid=(mint->from_contact||mint->to_contact)?
            (npc_cash&&personal_currency::native::managed_transfer_reward(ticket,witness,*scope,fresh,*gb->custody,*npc_cash,mint->amount,mint->to_contact)):
            personal_currency::native::managed_mint_reward(ticket,witness,*scope,*gb->custody,mint->amount);
        if(!paid){quarantine(receipt);return Status::requires_recovery;}
        if(npc_cash)npc_cash=personal_currency::native::managed_npc_balance(ticket,witness,*scope,fresh);
        gb=bag(*guest,scope);hb=bag(*story);after=canonical();
        if(!after||!exclusive.clean()||!gb||!hb){quarantine(receipt);return Status::requires_recovery;}
#else
        quarantine(receipt);return Status::requires_recovery;
#endif
    }
    if(!gate().finish(receipt,fresh,*after,{*gb,*hb,npc_cash})){
        quarantine(receipt);return Status::requires_recovery;}
    // Existing canonical owner-frame journal updater publishes the actual
    // native postcondition only. No synthetic guest dialogue/reward card.
    if(!stock_quest::refresh_canonical_journal())oxrmp::native::invalidate_journal_observation();
    return Status::committed;
 }

}
bool poisoned()noexcept{return corrupt.load();}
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
        const auto link=normal();
        if(conversation().expired(Clock::now())||(link.peer&&
           (oxrmp::native::talk_offer_owner()!=link.peer||oxrmp::native::talk_offer().generation!=link.generation))){
            conversation().clear();close_normal();
        }
        return conversation().active();
    }catch(...){conversation().clear();close_normal();return false;}
}
void conversation_cancel()noexcept{conversation().clear();close_normal();}
static ConversationResult begin_checked(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,ActorReader read_actor,bool allow_catalogue=false)noexcept{
    if(poisoned())return {Status::requires_recovery,{},{},{},{}};
    if(conversation_active())return {};
    try{
        stock_quest::Window exclusive(true);if(!exclusive.permitted())return {};
        std::vector<sd::Frame> candidates;
        auto inspected=inspect_graph(ticket,witness,read_actor,nullptr,allow_catalogue?&candidates:nullptr);
        if(!inspected||!exclusive.clean())return {};
        const auto bound=inspected->frame.scope;
        candidates.push_back(std::move(inspected->frame));
        auto offer=conversation().begin_topics(std::move(candidates),Clock::now());if(offer)gate().cancel_pending();
        return offer?ConversationResult{Status::offered,std::move(offer),inspected->npc,{},{},{bound.npc,bound.story,bound.agent,inspected->npc}}:ConversationResult{};
    }catch(...){conversation().clear();return {};}
}
static ConversationResult choose_checked(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,std::uint64_t token,std::size_t row,ActorReader read_actor)noexcept{
    if(poisoned())return {Status::requires_recovery,{},{},{},{}};
    std::optional<Gate::Receipt> receipt;
    try{
        stock_quest::Window exclusive(true);if(!exclusive.permitted()||!conversation_active())return {};
        const auto options=conversation().offer();const auto* held=conversation().frame();
        if(!options||!held||options->token!=token||row>=options->options.size())return {Status::stale,{},{},{},{}};
        // Copy immutable identity before calling any owner-supplied witness;
        // it must not leave a dangling pointer if native teardown intervenes.
        const auto expected=held->scope;const auto topic=conversation().selecting_topic()?options->options[row].id:held->graph.id;
        const auto view=read_actor(ticket,witness);const auto* owner=view?&view->scope:nullptr;
        const auto still=conversation().offer();
        if(!owner||!still||still->token!=token||owner->peer!=expected.peer||owner->member.player()!=expected.member||!owner->lease_life.same(expected.lease))return {Status::stale,{},{},{},{}};
        auto inspected=inspect_graph(ticket,witness,read_actor,&topic);
        if(!inspected||!exclusive.clean()){conversation().clear();return {Status::stale,{},{},{},{}};}
        auto step=conversation().choose(inspected->frame,token,options->options[row].id,Clock::now());
        if(!step)return {Status::stale,{},{},{},{}};
        const auto& bound=inspected->frame.scope;
        const native_guest_dialogue::Contact exact{bound.npc,bound.story,bound.agent,inspected->npc};
        if(!step->quest)return {step->next?Status::spoken:Status::closed,std::move(step->next),inspected->npc,std::move(step->selected),std::move(step->npc_reply),exact};
        const auto native=inspected->roots.find(step->quest->phrase);if(native==inspected->roots.end())return {Status::stale,{},{},{},{}};
        Inspection terminal{{inspected->frame.scope,*step->quest,inspected->frame.journal,inspected->frame.bags},inspected->story,native->second};
        const auto staged=gate().publish(terminal.proof,Clock::now());if(!staged)return {};
        receipt=gate().take(staged->token,terminal.proof,Clock::now());if(!receipt)return {Status::stale,{},{},{},{}};
        const auto outcome=execute(&terminal,ticket,witness,*receipt,exclusive,read_actor);
        if(outcome!=Status::committed)return {outcome,{},{},{},{}};
        return {outcome,{},inspected->npc,std::move(step->selected),std::move(step->npc_reply),exact};
    }catch(...){conversation().clear();if(receipt){quarantine(*receipt);return {Status::requires_recovery,{},{},{},{}};}return {};}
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
bool conversation_owned(const Scope& s){
    const auto* f=conversation().frame();
    return f&&f->scope.managed&&s.managed&&f->scope.managed==visit_identity(s)&&f->scope.peer==s.peer&&f->scope.member==s.member.player()&&
        f->scope.lease.same(s.lease_life)&&f->scope.actor_life.same(s.actor_life)&&f->scope.owner_life.same(s.owner_life)&&
        f->scope.scene_life.same(s.scene_life);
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
    default:return out;
    }
    out.contact=std::move(result.contact);
    out.selected=std::move(result.selected);out.npc_reply=std::move(result.npc_reply);
    if(result.offer){out.token=result.offer->token;for(auto& row:result.offer->options)out.options.push_back(std::move(row.label));}
    return nd::valid(out)?out:nd::Outcome{}; // never sends host-local source IDs
}
}
bool conversation_update_managed(Endpoint& endpoint,const observer_control::Lease& lease,const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness)noexcept{
    try{
        const auto scope=gs::verified_managed_motion_scope(ticket,witness);
        if(!scope||!managed_exact(endpoint,lease,*scope)){conversation_cancel_managed(lease);return false;}
        if(!endpoint.enable_native_guest_dialogue_host())return false;
        const auto wire=endpoint.native_guest_dialogue_current(lease);
        if(conversation_owned(*scope)&&(!wire||!nd::has_offer(wire->status)))conversation_cancel_managed(lease);
        (void)endpoint.handle_native_guest_dialogue(lease,[&](const nd::Accepted& intent)->nd::Outcome{
            if(!intent.lease().same_lifetime(lease)||!intent.live(native_guest_motion::millis()))return {};
            // This local witness follows the actual native protection/solver
            // and independently current granted role throughout the canonical
            // stock transaction. No legacy membership or pending E callback.
            const guest_story::Book::Witness exact=[&](const Scope& s){return witness&&witness(s)&&managed_exact(endpoint,lease,s)&&
                intent.live(native_guest_motion::millis());};
            const auto admitted=gs::verified_managed_dialogue_contact(ticket,exact);if(!admitted)return {};
            const auto& req=intent.request();
            if(req.verb==nd::Verb::begin)return outcome(begin_checked(ticket,exact,gs::verified_managed_dialogue_contact,true));
            if(!conversation_owned(admitted->scope))return {nd::Status::stale,{},{},{},{},{}};
            if(req.verb==nd::Verb::cancel){
                const auto offer=conversation().offer();if(!offer||offer->token!=req.token)return {nd::Status::stale,{},{},{},{},{}};
                conversation_cancel_managed(lease);return {nd::Status::cancelled,{},{},{},{},{}};
            }
            if(req.verb==nd::Verb::choose)return outcome(choose_checked(ticket,exact,req.token,req.row,gs::verified_managed_dialogue_contact));
            return {};
        });
        // Only actual accepted typed speech is displayed; canonical quest
        // progress travels in the already verified shared journal, not a card.
        for(auto& line:endpoint.take_native_guest_dialogue_events()){
            dialogue_hud::say(dialogue_feed::make("P"+std::to_string(line.speaker),line.contact.npc,line.selected,false));
            if(!line.npc_reply.empty())dialogue_hud::push(line.contact.npc+": "+line.npc_reply);
        }
        return true;
    }catch(...){conversation_cancel_managed(lease);return false;}
}
void conversation_cancel_managed(const observer_control::Lease& lease)noexcept{
    if(!conversation_active())return;
    const auto* f=conversation().frame();
    if(f&&f->scope.managed&&f->scope.peer==lease.peer()&&f->scope.context.epoch==lease.session()&&
       f->scope.context.generation==lease.world()&&f->scope.lease.same(lease.body_lifetime()))conversation_cancel();
}

}
