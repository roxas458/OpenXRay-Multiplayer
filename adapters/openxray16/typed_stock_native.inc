// Optional matched owner-frame source seam. Actual registered guest required;
// no pending observer, script dispatch, invented task or personal payment.
#include "typed_stock_native.hpp"
#include "oxrmp/endpoint.hpp"
#include "typed_stock_metadata.hpp"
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
std::optional<Contact> contact(CActor& a,const stock_quest::Context& c){
    if(!oxrmp::native::agent_scan_verified()||!g_pGamePersistent||!Level().Server||!g_ai_space||!ai().get_alife()||a.IsTalking())return {};
    auto& host=*Level().Server;auto& sim=ai().alife();auto* local=host.GetServerClient();auto& objects=Level().Objects;
    const auto count=objects.o_count();const auto& state=campaign_native::state();
    if(!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local||count>8192||
       !state.local_scan_complete||state.epoch!=c.epoch||state.level!=c.level)return {};
    geom::Eye eye;eye.foot=a.Position();a.Center(eye.origin);eye.direction=a.Direction();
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
           slot->second.section!=section_id(npc->cNameSect().c_str())||slot->second.hostile_to_host)continue;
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
std::optional<Bag> bag(CActor& a){
    auto& inv=a.inventory();auto* owner=smart_cast<CInventoryOwner*>(&a);if(!owner||inv.GetOwner()!=owner||inv.m_all.size()>512)return {};
    Bag b{&inv,a.ID(),owner->get_money(),inv.ModifyFrame(),{}};b.items.reserve(inv.m_all.size());
    for(const auto* item:inv.m_all){if(!item||item->m_pInventory!=&inv)return {};const auto& obj=item->object();
        if(obj.H_Parent()!=&a||Level().Objects.net_Find(obj.ID())!=&obj||obj.getDestroy())return {};
        b.items.push_back({obj.ID(),&obj,item->GetCondition()});}
    std::sort(b.items.begin(),b.items.end(),[](const auto& x,const auto& y){return x.id<y.id;});return b;
}
// Read-only member-owned inventory predicate. No global Actor()/host bag
// lookup. Require a complete actual local CInventory + CSE parent/owner mirror,
// not a peer count, detached supplies or inventory name guessed from Lua.
using Supplies=std::set<stock_script_shape::Supply>;
std::optional<Supplies> member_supplies(CActor& a,const Scope& s){
    // Managed host body ownership alone does not prove initialized personal
    // item custody. Wait for the mapped native inventory provider; an empty
    // constructor bag is not evidence that a guest lacks the quest item.
    if(s.role==guest_story::Role::managed_host_participant)return {};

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
    const auto max=Indexed::GetMaxIndex();if(max<0||max>=8192)return nullptr;
    const ITEM_DATA* one=nullptr;
    for(int i=0;i<=max;++i){const auto* r=Indexed::GetByIndex(i,true);if(r&&r->id==key){if(one)return nullptr;one=r;}}
    return one;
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
        if(t->GetObjectivesCount(false)!=1||t->OXRMP_TypedSideEffects()||
           t->m_ReceiveTime!=t->m_TimeToComplete||t->m_ReceiveTime!=t->m_timer_finish)return {};
        const auto infos=metadata::strings(t->OXRMP_TypedCompleteInfos());
        if(!infos||infos->size()!=1||story.HasInfo(infos->front().c_str()))return {};
        const JournalKey key{journal_capture::content(t->m_ID.c_str()),t->m_ReceiveTime,0};
        const auto actual=view.roots.find(key);if(actual==view.roots.end()||actual->second!=t)return {};
        if(infos->front()==info_id){
            if(grant||root)return {}; // cannot cause a second task transition
            root=t;root_key=key;task=t->m_ID.c_str();
        }else{
            if(siblings.size()>=sibling_limit)return {};
            siblings.push_back({key,infos->front()});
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
    auto near=contact(*actor,view->context);if(!near){why=Status::no_target;return {};}
    why=Status::unsupported_effect;const auto& names=near->owner->CharacterInfo().ActorDialogs();if(names.empty()||names.size()>64)return {};
    auto guest_bag=bag(*actor),host_bag=bag(*g_actor);if(!guest_bag||!host_bag)return {};
    const auto member=member_supplies(*actor,*s);
    std::optional<Definition> definition;CGameTask* selected_root=nullptr;
    std::set<std::string> seen;
    for(const auto& name:names){if(!name.c_str()||!seen.insert(name.c_str()).second)continue;CGameTask* root=nullptr;
        Status denied=Status::unsupported_effect;auto candidate=derive(name,*g_actor,*view,root,member,denied);
        if(denied==Status::personal_effect_unavailable)why=denied;
        else if(denied==Status::missing_member_item&&why==Status::unsupported_effect)why=denied;
        if(candidate){if(definition)return {};definition=std::move(candidate);selected_root=root;}}
    if(!definition||why==Status::personal_effect_unavailable)return {};
    const auto check=gs::verified_host_actor(ticket,witness);if(!check||!guest_story::same_owner_scope(*s,check->scope)||check->actor!=actor)return {};
    // Reconfirm after native callback inspection. No stale/local fallback for
    // required supply or member-owned child identities.
    if(member!=member_supplies(*actor,check->scope)||!(guest_bag==bag(*actor))||!(host_bag==bag(*g_actor)))return {};
    const auto fresh_contact=contact(*actor,view->context);if(!fresh_contact||fresh_contact->object!=near->object||fresh_contact->agent!=near->agent)return {};
    typed_stock_quest::Scope proof{view->context,s->peer,s->native_actor,s->native_client,near->object->ID(),near->object->story_id(),near->agent,s->member.player(),
        s->lease_life,s->actor_life,s->scene_life,s->owner_life,near->object,s->actor,s->native_owner,visit_identity(*s)};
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
struct GraphInspection{sd::Frame frame;CActor* story{};std::map<std::string,CGameTask*> roots;std::string npc;};
std::optional<bool> graph_predicate(CActor& story,const std::vector<std::string>& have,const std::vector<std::string>& lacks,
    const std::string& callback,const std::optional<Supplies>& member,std::string& identity){
    bool allowed=true;
    for(const auto& info:have)if(!story.HasInfo(info.c_str()))allowed=false;
    for(const auto& info:lacks)if(story.HasInfo(info.c_str()))allowed=false;
    if(callback.empty())return allowed;
    if(!GEnv.ScriptEngine||!member)return {};
    const auto checked=stock_script_shape::review(GEnv.ScriptEngine->lua(),callback,stock_script_shape::Role::dialogue_condition);
    if(!checked||!checked->required)return {};
    identity=std::string(stock_script_shape::section(*checked->required));
    return allowed&&member->count(*checked->required);
}
std::optional<GraphInspection> inspect_graph(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,const std::string* topic=nullptr){
    const auto host=gs::verified_host_actor(ticket,witness);const auto* s=host?&host->scope:nullptr;auto view=canonical();if(!s||!view||!g_actor||!callbacks_clear(*g_actor))return {};
    auto* actor=current_actor(*host,view->context);if(!actor)return {};
    const auto near=contact(*actor,view->context);if(!near)return {};
    const auto npc_label=dialogue_view::label(near->owner->Name(),dialogue_hud::russian(),dialogue_name_max);if(npc_label.empty())return {};
    const auto& names=near->owner->CharacterInfo().ActorDialogs();if(names.empty()||names.size()>64)return {};
    const auto gb=bag(*actor),hb=bag(*g_actor);if(!gb||!hb)return {};
    const auto member=member_supplies(*actor,*s);
    const tq::Scope proof{view->context,s->peer,s->native_actor,s->native_client,near->object->ID(),near->object->story_id(),near->agent,s->member.player(),
        s->lease_life,s->actor_life,s->scene_life,s->owner_life,near->object,s->actor,s->native_owner,visit_identity(*s)};
    std::optional<GraphInspection> result;std::set<std::string> seen;
    for(const auto& name:names){
        if(!name.c_str()||!seen.insert(name.c_str()).second||(topic&&*topic!=name.c_str()))continue;
        const auto* source=unique<CPhraseDialog>(name);if(!source||!source->_xml)continue;
        auto& xml=*source->_xml;RestoreXmlRoot restore{xml,xml.GetLocalRoot()};
        auto graph=metadata::dialogue_graph_xml(xml,xml.NavigateToNode(xml.GetRoot(),"dialog",source->pos_in_file),name.c_str());
        if(!graph)continue;
        CPhraseDialog actual;actual.Load(name);if(!metadata::loaded_graph(actual,*graph))continue;
        const auto roles=sd::roles(*graph);if(!roles)continue;
        sd::Frame frame{proof,std::move(*graph),*view,{*gb,*hb},{},{},{},npc_label};
        std::string topic_shape;const auto allowed=graph_predicate(*g_actor,frame.graph.have,frame.graph.lacks,frame.graph.condition,member,topic_shape);
        if(!allowed||!*allowed)continue;
        if(!frame.graph.condition.empty())frame.reviewed.emplace("",std::move(topic_shape));
        std::map<std::string,CGameTask*> roots;bool unsupported=false;
        for(auto& n:frame.graph.nodes){
            const auto& raw=(n.id=="0"&&!frame.graph.caption.empty())?frame.graph.caption:n.text;
            n.label=dialogue_view::label(StringTable().translate(raw.c_str()).c_str(),dialogue_hud::russian(),dialogue_label_max);
            if(!valid_dialogue_label(n.label)){unsupported=true;break;}
            std::string condition_shape;const auto pass=graph_predicate(*g_actor,n.have,n.lacks,n.condition,member,condition_shape);
            if(!pass){unsupported=true;break;}
            if(!n.condition.empty())frame.reviewed.emplace(n.id,std::move(condition_shape));
            if(*pass)frame.eligible.insert(n.id);
            if(!n.info.empty()&&*pass){CGameTask* root=nullptr;auto d=derive_info(frame.graph.id,n.id,n.info,n.label,n.text,raw,n.have,n.lacks,*g_actor,*view,root);
                if(d){frame.effects.emplace(n.id,std::move(*d));roots.emplace(n.id,root);}}
        }
        // Only a supported original quest topic. Mere dialogue chatter is not
        // a reason to run another stock task, and multiple topics are ambiguous
        // at this narrow targetless entry point.
        if(unsupported||frame.effects.empty()||!sd::valid(frame))continue;
        if(result)return {};
        result=GraphInspection{std::move(frame),g_actor,std::move(roots),npc_label};
    }
    const auto check=gs::verified_host_actor(ticket,witness);
    if(!result||!check||!guest_story::same_owner_scope(*s,check->scope)||check->actor!=actor||member!=member_supplies(*actor,check->scope)||
       !(gb==bag(*actor))||!(hb==bag(*g_actor)))return {};
    const auto fresh_contact=contact(*actor,view->context);
    if(!fresh_contact||fresh_contact->object!=near->object||fresh_contact->agent!=near->agent||
       dialogue_view::label(fresh_contact->owner->Name(),dialogue_hud::russian(),dialogue_name_max)!=result->npc)return {};
    return result;
}
void quarantine(const Gate::Receipt& receipt)noexcept{
    gate().fail(receipt);corrupt.store(true);oxrmp::native::invalidate_journal_observation();oxrmp::native::fence_dropin_base();
    Msg("! OXRMP: typed stock quest postcondition failed; shared campaign frozen. Verified common recovery required.");
}
// Both one-root and multi-phrase final choices pass through the SAME stock
// canonical transaction; no native script dispatch and no new quest registry.
Status execute(Inspection* v,const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,const Gate::Receipt& receipt,stock_quest::Window& exclusive){
    const auto& d=v->proof.definition;auto* story=v->story;
    // One exact stock host actor0 info operation, no original guest Lua,
    // no task ID from wire, no payment or reward. Stock duplicate info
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
    auto after=canonical();const auto host=gs::verified_host_actor(ticket,witness);const auto* scope=host?&host->scope:nullptr;
    auto* guest=after&&host?current_actor(*host,after->context):nullptr;
    if(!after||!scope||!guest||!exclusive.clean()||scope->actor!=v->proof.scope.actor_object||!scope->lease_life.same(v->proof.scope.lease)||
       !scope->owner_life.same(v->proof.scope.owner_life)||!scope->scene_life.same(v->proof.scope.scene_life)||!scope->actor_life.same(v->proof.scope.actor_life)){
        quarantine(receipt);return Status::requires_recovery;}
    // Reconfirm the exact actual native root from loaded stock metadata.
    const auto tx=metadata::task_xml(CGameTaskManager::m_gameTaskXml,d.task);const auto* rows=Level().GameTaskManager().OXRMP_TaskRows();
    CGameTask* task=nullptr;if(rows)for(const auto& row:*rows)if(row.game_task&&row.game_task->m_ID==d.task.c_str()){if(task){quarantine(receipt);return Status::requires_recovery;}task=row.game_task;}
    if(!tx||!task||!metadata::loaded_task(*task,*tx)){quarantine(receipt);return Status::requires_recovery;}
    const auto near=contact(*guest,after->context);
    if(!near||near->object!=v->proof.scope.contact||near->agent!=v->proof.scope.agent||near->object->story_id()!=v->proof.scope.story){quarantine(receipt);return Status::requires_recovery;}
    const typed_stock_quest::Scope fresh{after->context,scope->peer,scope->native_actor,scope->native_client,near->object->ID(),near->object->story_id(),near->agent,scope->member.player(),scope->lease_life,scope->actor_life,scope->scene_life,scope->owner_life,near->object,scope->actor,scope->native_owner,visit_identity(*scope)};
    const auto gb=bag(*guest),hb=bag(*story);if(!gb||!hb||!gate().finish(receipt,fresh,*after,{*gb,*hb})){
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
ConversationResult conversation_begin(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness)noexcept{
    if(poisoned())return {Status::requires_recovery,{},{},{},{}};
    if(conversation_active())return {};
    try{
        stock_quest::Window exclusive(true);if(!exclusive.permitted())return {};
        const auto inspected=inspect_graph(ticket,witness);if(!inspected||!exclusive.clean())return {};
        auto offer=conversation().begin(inspected->frame,Clock::now());if(offer)gate().cancel_pending();
        const auto& bound=inspected->frame.scope;
        return offer?ConversationResult{Status::offered,std::move(offer),inspected->npc,{},{},{bound.npc,bound.story,bound.agent,inspected->npc}}:ConversationResult{};
    }catch(...){conversation().clear();return {};}
}
ConversationResult conversation_choose(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,std::uint64_t token,std::size_t row)noexcept{
    if(poisoned())return {Status::requires_recovery,{},{},{},{}};
    std::optional<Gate::Receipt> receipt;
    try{
        stock_quest::Window exclusive(true);if(!exclusive.permitted()||!conversation_active())return {};
        const auto options=conversation().offer();const auto* held=conversation().frame();
        if(!options||!held||options->token!=token||row>=options->options.size())return {Status::stale,{},{},{},{}};
        // Copy immutable identity before calling any owner-supplied witness;
        // it must not leave a dangling pointer if native teardown intervenes.
        const auto expected=held->scope;const auto topic=held->graph.id;
        const auto owner=gs::verified_scope(ticket,witness);
        const auto still=conversation().offer();
        if(!owner||!still||still->token!=token||owner->peer!=expected.peer||owner->member.player()!=expected.member||!owner->lease_life.same(expected.lease))return {Status::stale,{},{},{},{}};
        auto inspected=inspect_graph(ticket,witness,&topic);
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
        const auto outcome=execute(&terminal,ticket,witness,*receipt,exclusive);
        if(outcome!=Status::committed)return {outcome,{},{},{},{}};
        return {outcome,{},inspected->npc,std::move(step->selected),std::move(step->npc_reply),exact};
    }catch(...){conversation().clear();if(receipt){quarantine(*receipt);return {Status::requires_recovery,{},{},{},{}};}return {};}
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
        const auto near=contact(*actor,expected.context);
        if(!near||near->object!=expected.contact||near->agent!=expected.agent){conversation_cancel();return {};}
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
        const auto host=gs::verified_host_actor(ticket,witness);
        if(!host||!managed_exact(endpoint,lease,host->scope)){conversation_cancel_managed(lease);return false;}
        if(!endpoint.enable_native_guest_dialogue_host())return false;
        const auto wire=endpoint.native_guest_dialogue_current(lease);
        if(conversation_owned(host->scope)&&(!wire||!nd::has_offer(wire->status)))conversation_cancel_managed(lease);
        (void)endpoint.handle_native_guest_dialogue(lease,[&](const nd::Accepted& intent)->nd::Outcome{
            if(!intent.lease().same_lifetime(lease)||!intent.live(native_guest_motion::millis()))return {};
            // This local witness follows the actual native protection/solver
            // and independently current granted role throughout the canonical
            // stock transaction. No legacy membership or pending E callback.
            const guest_story::Book::Witness exact=[&](const Scope& s){return witness&&witness(s)&&managed_exact(endpoint,lease,s)&&
                intent.live(native_guest_motion::millis());};
            const auto admitted=gs::verified_host_actor(ticket,exact);if(!admitted)return {};
            const auto& req=intent.request();
            if(req.verb==nd::Verb::begin)return outcome(conversation_begin(ticket,exact));
            if(!conversation_owned(admitted->scope))return {nd::Status::stale,{},{},{},{},{}};
            if(req.verb==nd::Verb::cancel){
                const auto offer=conversation().offer();if(!offer||offer->token!=req.token)return {nd::Status::stale,{},{},{},{},{}};
                conversation_cancel_managed(lease);return {nd::Status::cancelled,{},{},{},{},{}};
            }
            if(req.verb==nd::Verb::choose)return outcome(conversation_choose(ticket,exact,req.token,req.row));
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
