// Optional matched owner-frame source seam. Actual registered guest required;
// no pending observer, script dispatch, invented task or personal payment.
#include "typed_stock_native.hpp"
#include "typed_stock_metadata.hpp"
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
CActor* current_actor(const Scope& s,const stock_quest::Context& c){
    if(s.role!=guest_story::Role::host_participant||s.session!=c.epoch||s.generation!=c.generation||!(s.world==c.world)||
       s.profile.manifest!=oxrmp::native::campaign_manifest()||campaign_level_id(s.profile.adapter)!=c.level)return nullptr;
    const auto peers=oxrmp::native::sync_members();if(std::find(peers.begin(),peers.end(),s.peer)==peers.end())return nullptr;
    auto* a=smart_cast<CActor*>(Level().Objects.net_Find(s.native_actor));
    return a&&a==s.actor&&static_cast<CGameObject*>(a)==s.object&&a!=g_actor?a:nullptr; // actual native role has already proved typed registry and owner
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
std::optional<Definition> derive(const shared_str& dialog,CActor& story,const stock_quest::View& view,CGameTask*& root){
    const auto* source=unique<CPhraseDialog>(dialog);if(!source||!source->_xml)return {};
    auto& xml=*source->_xml;RestoreXmlRoot restore_dialog{xml,xml.GetLocalRoot()};auto node=xml.NavigateToNode(xml.GetRoot(),"dialog",source->pos_in_file);
    const auto shape=metadata::dialogue_xml(xml,node,dialog.c_str());if(!shape)return {};
    // Only AFTER static source validation: dynamic init_func cannot run here.
    CPhraseDialog actual;actual.Load(dialog);if(!metadata::loaded_dialogue(actual,*shape))return {};
    for(const auto& info:shape->have)if(!story.HasInfo(info.c_str()))return {};
    for(const auto& info:shape->lacks)if(story.HasInfo(info.c_str()))return {};
    const auto* indexed_info=unique<CInfoPortion>(shape->info.c_str());
    if(story.HasInfo(shape->info.c_str())||!indexed_info||!indexed_info->_xml)return {};
    RestoreXmlRoot restore_info{*indexed_info->_xml,indexed_info->_xml->GetLocalRoot()};
    CInfoPortion portion;portion.Load(shape->info.c_str());const auto tasks=metadata::info(portion);if(!tasks)return {};
    const bool grant=!tasks->empty();std::string task;std::optional<JournalKey> root_key;
    auto& manager=Level().GameTaskManager();const auto* rows=manager.OXRMP_TaskRows();if(!rows)return {};
    if(grant)task=tasks->front();
    else{
        // Only one existing active root; prove actual XML and actual native
        // loaded objective metadata, never infer by label or arbitrary ID.
        for(const auto& row:*rows){auto* t=row.game_task;if(t&&t->ObjectiveState(ROOT_TASK_OBJECTIVE)==eTaskStateInProgress){if(root)return {};root=t;}}
        if(!root||!root->m_ID.c_str())return {};
        task=root->m_ID.c_str();root_key=JournalKey{journal_capture::content(task.c_str()),root->m_ReceiveTime,0};
        const auto it=view.roots.find(*root_key);if(it==view.roots.end()||it->second!=root)return {};
    }
    const auto tx=metadata::task_xml(CGameTaskManager::m_gameTaskXml,task);if(!tx||!unique<CInfoPortion>(tx->complete_info.c_str()))return {};
    if(grant&&(story.HasInfo(tx->complete_info.c_str())||(CGameTaskManager::m_gameTaskXml.GetLocalRoot()&&CGameTaskManager::m_gameTaskXml.GetLocalRoot()!=CGameTaskManager::m_gameTaskXml.GetRoot())))return {};
    if(!grant&&(tx->complete_info!=shape->info||!metadata::loaded_task(*root,*tx)))return {};
    // User-facing exact local static caption; no script_text evaluation.
    const auto* data=actual.get_sd();const auto* text=data&&data->m_sCaption.size()?data->m_sCaption.c_str():shape->text.c_str();
    const auto label=dialogue_view::label(StringTable().translate(text).c_str(),dialogue_hud::russian(),dialogue_label_max);
    auto unlocks=metadata::strings(portion.DialogNames());if(!unlocks)return {};
    std::vector<std::string> identity{shape->text,text,tx->title,tx->text,std::to_string(tx->priority)};
    identity.insert(identity.end(),unlocks->begin(),unlocks->end());
    Definition d{grant?Kind::grant:Kind::finish,shape->dialogue,"0",shape->info,task,tx->complete_info,label,shape->have,shape->lacks,root_key,std::move(identity)};
    return compatible(d,view)?std::optional<Definition>(std::move(d)):std::nullopt;
}
std::optional<Inspection> inspect(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,Status& why){
    why=Status::unavailable;const auto s=gs::verified_scope(ticket,witness);auto view=canonical();if(!s||!view||!g_actor||!callbacks_clear(*g_actor)){
        if(s&&view)why=Status::unsupported_effect;
        return {};
    }
    auto* actor=current_actor(*s,view->context);if(!actor)return {};
    auto near=contact(*actor,view->context);if(!near){why=Status::no_target;return {};}
    why=Status::unsupported_effect;const auto& names=near->owner->CharacterInfo().ActorDialogs();if(names.empty()||names.size()>64)return {};
    auto guest_bag=bag(*actor),host_bag=bag(*g_actor);if(!guest_bag||!host_bag)return {};
    std::optional<Definition> definition;CGameTask* selected_root=nullptr;
    std::set<std::string> seen;
    for(const auto& name:names){if(!name.c_str()||!seen.insert(name.c_str()).second)continue;CGameTask* root=nullptr;
        auto candidate=derive(name,*g_actor,*view,root);if(candidate){if(definition)return {};definition=std::move(candidate);selected_root=root;}}
    if(!definition)return {};
    const auto check=gs::verified_scope(ticket,witness);if(!check||check->actor!=s->actor||!check->lease_life.same(s->lease_life))return {};
    typed_stock_quest::Scope proof{view->context,s->peer,s->native_actor,s->native_client,near->object->ID(),near->object->story_id(),near->agent,s->member.player(),
        s->lease_life,s->actor_life,s->scene_life,s->owner_life,near->object,s->actor,s->native_owner};
    Snapshot snapshot{proof,std::move(*definition),std::move(*view),BagStamp{std::move(*guest_bag),std::move(*host_bag)}};
    if(!valid(snapshot))return {};
    why=Status::offered;return Inspection{std::move(snapshot),g_actor,selected_root};
}
void quarantine(const Gate::Receipt& receipt)noexcept{
    gate().fail(receipt);corrupt.store(true);oxrmp::native::invalidate_journal_observation();oxrmp::native::fence_dropin_base();
    Msg("! OXRMP: typed stock quest postcondition failed; shared campaign frozen. Verified common recovery required.");
}
}
bool poisoned()noexcept{return corrupt.load();}
Result offer(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness)noexcept{
    if(poisoned())return {Status::requires_recovery,{}};
    try{Status why;const auto v=inspect(ticket,witness,why);if(!v)return {why,{}};auto o=gate().publish(v->proof,Clock::now());return {o?Status::offered:Status::unavailable,std::move(o)};}catch(...){return {};}
}
Status commit(const guest_story::Book::Ticket& ticket,const guest_story::Book::Witness& witness,std::uint64_t token)noexcept{
    if(poisoned())return Status::requires_recovery;
    std::optional<Gate::Receipt> receipt;
    try{
        stock_quest::Window exclusive(true);if(!exclusive.permitted())return Status::unavailable;
        Status why;auto v=inspect(ticket,witness,why);if(!v){gate().cancel(token);return why;}
        receipt=gate().take(token,v->proof,Clock::now());if(!receipt)return Status::stale;
        const auto& d=v->proof.definition;auto* story=v->story;
        // One exact stock host actor0 info operation, no original guest Lua,
        // no task ID from wire, no payment or reward. Stock duplicate info
        // check guards the event echo and repeat across reconnect/save.
        oxrmp::native::invalidate_journal_observation();
        story->TransferInfo(d.give_info.c_str(),true);
        const auto immediate=canonical();
        if(!exclusive.clean()||!immediate||!(immediate->context==v->proof.scope.context)||g_actor!=story||!story->HasInfo(d.give_info.c_str())||!callbacks_clear(*story)){quarantine(*receipt);return Status::requires_recovery;}
        if(d.kind==Kind::finish){
            // Exactly the original loaded native info-only completion predicate,
            // not a manufactured completion event or a guest's local script.
            const auto& checked=immediate;
            const auto current_xml=metadata::task_xml(CGameTaskManager::m_gameTaskXml,d.task);
            if(!d.root||!v->root||!checked->roots.count(*d.root)||checked->roots.at(*d.root)!=v->root||!current_xml||
               current_xml->complete_info!=d.complete_info||!metadata::loaded_task(*v->root,*current_xml)||
               v->root->Objective(ROOT_TASK_OBJECTIVE).UpdateState()!=eTaskStateCompleted){quarantine(*receipt);return Status::requires_recovery;}
            Level().GameTaskManager().SetTaskState(v->root,eTaskStateCompleted,ROOT_TASK_OBJECTIVE);
        }
        auto after=canonical();const auto scope=gs::verified_scope(ticket,witness);
        auto* guest=after&&scope?current_actor(*scope,after->context):nullptr;
        if(!after||!scope||!guest||!exclusive.clean()||scope->actor!=v->proof.scope.actor_object||!scope->lease_life.same(v->proof.scope.lease)||
           !scope->owner_life.same(v->proof.scope.owner_life)||!scope->scene_life.same(v->proof.scope.scene_life)||!scope->actor_life.same(v->proof.scope.actor_life)){
            quarantine(*receipt);return Status::requires_recovery;}
        // Reconfirm the exact actual native root from loaded stock metadata.
        const auto tx=metadata::task_xml(CGameTaskManager::m_gameTaskXml,d.task);const auto* rows=Level().GameTaskManager().OXRMP_TaskRows();
        CGameTask* task=nullptr;if(rows)for(const auto& row:*rows)if(row.game_task&&row.game_task->m_ID==d.task.c_str()){if(task){quarantine(*receipt);return Status::requires_recovery;}task=row.game_task;}
        if(!tx||!task||!metadata::loaded_task(*task,*tx)){quarantine(*receipt);return Status::requires_recovery;}
        const auto near=contact(*guest,after->context);
        if(!near||near->object!=v->proof.scope.contact||near->agent!=v->proof.scope.agent||near->object->story_id()!=v->proof.scope.story){quarantine(*receipt);return Status::requires_recovery;}
        const typed_stock_quest::Scope fresh{after->context,scope->peer,scope->native_actor,scope->native_client,near->object->ID(),near->object->story_id(),near->agent,scope->member.player(),scope->lease_life,scope->actor_life,scope->scene_life,scope->owner_life,near->object,scope->actor,scope->native_owner};
        const auto gb=bag(*guest),hb=bag(*story);if(!gb||!hb||!gate().finish(*receipt,fresh,*after,{*gb,*hb})){
            quarantine(*receipt);return Status::requires_recovery;}
        // Existing canonical owner-frame journal updater publishes the actual
        // native postcondition only. No synthetic guest dialogue/reward card.
        if(!stock_quest::refresh_canonical_journal())oxrmp::native::invalidate_journal_observation();
        return Status::committed;
    }catch(...){if(receipt){quarantine(*receipt);return Status::requires_recovery;}gate().cancel(token);return Status::unavailable;}
}
}
