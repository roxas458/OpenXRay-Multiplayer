// Actual stock host-side carried item transaction. Compiled only in the
// matched native role source. No raw ownership event, Lua, UI, world detachment,
// player admission or stock actor0 inventory changes.
#include "native_ruck_transfer_runtime.hpp"
#include "medkit.h"
#include "Inventory.h"
#include "GameObject.h"
#include "xrServer.h"
#include "xrServer_Objects_ALife_Monsters.h"
#include "xrServer_Objects_ALife_Items.h"
#include "xrServerEntities/clsid_game.h"
#include <typeinfo>
#include <type_traits>
namespace oxrmp::native_item_move {
class RuckTransfer final {
    friend class native::Pair;
    using Scope=guest_story::Scope;
    using Fields=NativeFields<TIItemContainer,xr_vector<u16>,CInventory,IGameObject,xrClientData,CInventoryItem>;
    const Scope from_,to_;const live_inventory::Child child_;
    CActor* a_{};CActor* b_{};CMedkit* med_{};CGameObject* object_{};CInventoryItem* item_{};
    CSE_ALifeCreatureActor* sa_{};CSE_ALifeCreatureActor* sb_{};CSE_ALifeItem* e_{};xrServer* server_{};
    std::unique_ptr<Fields> fields_;float expected_aw_{},expected_bw_{};
    RuckTransfer(const Scope& a,const Scope& b,const live_inventory::Child& item):from_(a),to_(b),child_(item){}
    bool active_marks()const{return pair(from_,to_)&&child_.birth.alive();}
    static bool close_enough(const CActor& a,const CActor& b){
        const auto& x=a.Position();const auto& y=b.Position();
        for(float c:{x.x,x.y,x.z,y.x,y.y,y.z})if(!std::isfinite(c)||std::abs(c)>1000000.f)return false;
        return x.distance_to_sqr(y)<=4.f;
    }
    bool unattached()const{
        // Stock attachable-item enabled defaults true even for medkits with
        // no attachment position. Check actual actor attachment allowlists
        // directly, independent of the current inventory's belt options.
        const auto sect=object_->cNameSect();
        if(!sect.c_str()||!pSettings||pSettings->line_exist(sect.c_str(),"attach_angle_offset")||pSettings->line_exist(sect.c_str(),"attach_position_offset")||
           pSettings->line_exist(sect.c_str(),"attach_bone_name"))return false;
        return std::find(a_->m_attach_item_sections.begin(),a_->m_attach_item_sections.end(),sect)==a_->m_attach_item_sections.end()&&
            std::find(b_->m_attach_item_sections.begin(),b_->m_attach_item_sections.end(),sect)==b_->m_attach_item_sections.end()&&
            !a_->attached(item_)&&!b_->attached(item_);
    }
    bool inert()const{
        return med_&&object_&&item_&&object_->getReady()&&object_->is_spawned()&&!object_->getDestroy()&&!object_->GetTmpPreDestroy()&&
            !object_->getVisible()&&!object_->getEnabled()&&!object_->processing_enabled()&&!object_->AmICrow()&&!object_->spatial.node_ptr&&
            !object_->physics_shell()&&object_->Remote()&&item_->CurrPlace()==eItemPlaceRuck&&!item_->GetDropManual()&&unattached()&&!item_->IsQuestItem()&&!item_->is_helper_item()&&!item_->has_any_upgrades()&&
            item_->CanTake()&&item_->CanTrade()&&item_->GetCondition()==1.f&&med_->GetMaxUses()==1&&med_->GetRemainingUses()==1;
    }
    bool native_owner(bool moved)const{
        if(!active_marks()||!g_pGameLevel||&Level()!=from_.scene||Level().Server!=server_||!a_||!b_||!sa_||!sb_||!e_||!object_||!item_||
           server_->ID_to_entity(from_.native_actor)!=sa_||server_->ID_to_entity(to_.native_actor)!=sb_||
           server_->ID_to_entity(child_.id)!=e_||Level().Objects.net_Find(from_.native_actor)!=a_||Level().Objects.net_Find(to_.native_actor)!=b_||
           Level().Objects.net_Find(child_.id)!=object_||a_==g_actor||b_==g_actor||a_==b_||!a_->getReady()||!b_->getReady()||
           a_->getDestroy()||b_->getDestroy()||!a_->g_Alive()||!b_->g_Alive()||!a_->Remote()||!b_->Remote()||
           &a_->inventory()!=from_.inventory||&b_->inventory()!=to_.inventory||a_->inventory().GetOwner()!=static_cast<CInventoryOwner*>(a_)||
           b_->inventory().GetOwner()!=static_cast<CInventoryOwner*>(b_)||sa_->owner!=from_.native_owner||sb_->owner!=to_.native_owner||
           !sa_->owner||!sb_->owner||sa_->owner==sb_->owner||sa_->owner->flags.bLocal||sb_->owner->flags.bLocal||
           !sa_->owner->flags.bConnected||!sb_->owner->flags.bConnected||sa_->owner->owner!=sa_||sb_->owner->owner!=sb_||
           server_->ID_to_client(sa_->owner->ID)!=sa_->owner||server_->ID_to_client(sb_->owner->ID)!=sb_->owner||
           e_->ID!=child_.id||e_->m_tClassID!=CLSID_IITEM_MEDKIT||e_->m_bALifeControl||e_->ID_Phantom!=UINT16_MAX||!e_->children.empty()||
           !e_->s_name.c_str()||std::string_view(e_->s_name.c_str())!="medkit"||e_->m_fCondition!=1.f||
           !object_->cNameSect().c_str()||std::string_view(object_->cNameSect().c_str())!="medkit"||!inert())return false;
        auto* actor=moved?b_:a_;auto* se=moved?sb_:sa_;
        return &actor->inventory()==item_->m_pInventory&&object_->H_Parent()==actor&&e_->ID_Parent==se->ID&&e_->owner==se->owner;
    }
    static bool clean_lists(const CInventory& i,const CInventoryItem* item){
        if(std::find(i.m_activ_last_items.begin(),i.m_activ_last_items.end(),item)!=i.m_activ_last_items.end()||
           i.m_next_items_exceptions.find(const_cast<CInventoryItem*>(item))!=i.m_next_items_exceptions.end()||
           std::find(i.m_belt.begin(),i.m_belt.end(),item)!=i.m_belt.end()||i.GetActiveSlot()!=i.GetNextActiveSlot())return false;
        for(const auto& s:i.m_slots)if(s.m_pIItem==item)return false;
        return true;
    }
    static bool weights(const CInventory& i,CInventoryItem* moving,bool source,float& next){
        float old=0.f;next=0.f;
        for(auto* item:i.m_all){if(!item)return false;const float w=item->Weight();if(!std::isfinite(w)||w<0.f)return false;
            old+=w;if(!source||item!=moving)next+=w;}
        if(!source)next+=moving->Weight();
        if(!std::isfinite(old)||!std::isfinite(next)||next<0.f||i.m_fTotalWeight!=old)return false;
        return source|| (std::isfinite(i.GetMaxWeight())&&i.GetMaxWeight()>0.f&&next<=i.GetMaxWeight());
    }
    static std::unique_ptr<RuckTransfer> prepare(const Scope& a,const Scope& b,const live_inventory::Child& child)noexcept{
        try{
            auto t=std::unique_ptr<RuckTransfer>(new RuckTransfer(a,b,child));if(!t->active_marks()||!g_pGameLevel||&Level()!=a.scene||!Level().Server)return {};
            t->server_=Level().Server;t->a_=smart_cast<CActor*>(Level().Objects.net_Find(a.native_actor));t->b_=smart_cast<CActor*>(Level().Objects.net_Find(b.native_actor));
            t->med_=smart_cast<CMedkit*>(Level().Objects.net_Find(child.id));
            if(!t->a_||!t->b_||!t->med_||typeid(*t->med_)!=typeid(CMedkit)||t->a_!=a.actor||t->b_!=b.actor)return {};
            t->object_=static_cast<CGameObject*>(t->med_);t->item_=static_cast<CInventoryItem*>(t->med_);
            t->sa_=smart_cast<CSE_ALifeCreatureActor*>(t->server_->ID_to_entity(a.native_actor));t->sb_=smart_cast<CSE_ALifeCreatureActor*>(t->server_->ID_to_entity(b.native_actor));
            t->e_=smart_cast<CSE_ALifeItem*>(t->server_->ID_to_entity(child.id));
            if(!t->e_||typeid(*t->e_)!=typeid(CSE_ALifeItem)||t->object_!=child.object||t->e_!=child.entity||!t->native_owner(false)||!close_enough(*t->a_,*t->b_))return {};
            auto& ai=t->a_->inventory();auto& bi=t->b_->inventory();float aw=0,bw=0;
            if(!clean_lists(ai,t->item_)||!clean_lists(bi,t->item_)||!weights(ai,t->item_,true,aw)||!weights(bi,t->item_,false,bw))return {};
            t->expected_aw_=aw;t->expected_bw_=bw;
            // All vector allocations/copies and weight reads happen HERE. The
            // private field swap is legal only for an inert carried ruck item:
            // H_SetParent(0) would create world physics and stock callbacks.
            t->fields_=Fields::prepare({ai.m_all,ai.m_ruck,bi.m_all,bi.m_ruck,t->sa_->children,t->sb_->children,t->item_,child.id,
                t->item_->m_pInventory,&ai,&bi,t->object_->Parent,static_cast<IGameObject*>(t->a_),static_cast<IGameObject*>(t->b_),
                t->e_->ID_Parent,t->sa_->ID,t->sb_->ID,t->e_->owner,t->sa_->owner,t->sb_->owner,
                ai.m_fTotalWeight,bi.m_fTotalWeight,aw,bw,ai.m_dwModifyFrame,bi.m_dwModifyFrame,Device.dwFrame});
            return t->fields_?std::move(t):nullptr;
        }catch(...){return {};}
    }
    bool commit()noexcept{
        try{
            float aw=0,bw=0;
            if(!fields_||!native_owner(false)||!close_enough(*a_,*b_)||!clean_lists(a_->inventory(),item_)||!clean_lists(b_->inventory(),item_)||
               !weights(a_->inventory(),item_,true,aw)||!weights(b_->inventory(),item_,false,bw)||aw!=expected_aw_||bw!=expected_bw_||!fields_->commit())return false;
            live_inventory::Events::note();return true;
        }catch(...){return false;}
    }
    bool after()const noexcept{try{return fields_&&active_marks()&&fields_->after()&&native_owner(true);}catch(...){return false;}}
    bool rollback()noexcept{
        // If a lifetime/registry/field has changed, do not dereference an old
        // owner or guess an inverse. Caller fences both bags for common recovery.
        try{if(!fields_||!active_marks()||!native_owner(true)||!fields_->rollback())return false;
            live_inventory::Events::note();return native_owner(false);
        }catch(...){return false;}
    }
};
}
namespace oxrmp::native_item_move::native {
namespace {
using Scope=guest_story::Scope;using Source=live_inventory::Source;
struct Member {Ticket ticket;Proof admission;Scope scope;live_inventory::Map map;Source source;personal::State state;};
bool same_source(const Source& a,const Source& b){return live_inventory::same_profile(a.profile,b.profile)&&a.campaign==b.campaign&&
    a.key.level==b.key.level&&a.key.receipt==b.key.receipt&&a.key.byte_count==b.key.byte_count&&live_inventory::same_binding(a.member,b.member)&&
    a.expected_revision==b.expected_revision&&a.state==b.state;}
std::optional<std::array<Source,2>> group(const personal::Store& store,const Scope& a,const Scope& b,personal::CheckpointKey key){
    if(!pair(a,b)||key.level!=campaign_level_id(a.profile.adapter))return {};
    auto saved=store.load_checkpoint(a.profile,a.member.campaign(),key);
    if(saved.status!=personal::Status::restored||saved.members.size()!=2)return {};
    const auto find=[&](const Scope& s)->std::optional<Source>{for(const auto& row:saved.members)if(live_inventory::same_binding(row.key,s.member)){
        Source source{s.profile,s.member.campaign(),key,row.key,row.expected_revision,row.state};if(live_inventory::source_for(source,s))return source;
    }return {};};
    auto first=find(a),second=find(b);if(!first||!second)return {};
    return std::array<Source,2>{{std::move(*first),std::move(*second)}};
}
bool accepted(const Proof& p,const Scope& s){return p&&p(s)&&live_inventory::host(s);}
bool sample(const Member& m,const live_inventory::Map& map,const personal::State& expected){
    const auto read=live_inventory::native::sample(m.ticket,m.admission,map);
    return read&&live_inventory::same_scope(read->owner,m.scope)&&read->state==expected;
}
bool current(const Member& m){return sample(m,m.map,m.state);}
}
struct Pair::Impl {Member a,b;OneUse requests;ReplicaGate replicas;const std::thread::id thread=std::this_thread::get_id();bool poisoned=false;
    Impl(Member aa,Member bb):a(std::move(aa)),b(std::move(bb)){}
    void fence()noexcept{requests.fence();replicas.fence();poisoned=true;}
};
Pair::Pair(std::unique_ptr<Impl> p):p_(std::move(p)){}
Pair::~Pair()=default;
std::unique_ptr<Pair> Pair::restore(const Ticket& at,Proof ap,live_inventory::Map am,const Ticket& bt,Proof bp,live_inventory::Map bm,
    const personal::Store& store,personal::CheckpointKey key,const Proof& checkpoint,const ReplicaProof& applied)noexcept{
    try{
        live_inventory::Events::Watch events;
        const auto a=guest_story::native::verified_scope(at,ap),b=guest_story::native::verified_scope(bt,bp);
        if(!a||!b||!pair(*a,*b)||!accepted(checkpoint,*a)||!accepted(checkpoint,*b)||!events.current())return {};
        auto source=group(store,*a,*b,key);if(!source)return {};
        Member first{at,std::move(ap),*a,std::move(am),(*source)[0],(*source)[0].state};
        Member second{bt,std::move(bp),*b,std::move(bm),(*source)[1],(*source)[1].state};
        if(!applied||!current(first)||!current(second)||!accepted(checkpoint,*a)||!accepted(checkpoint,*b)||
           !applied(first.scope,first.map,first.state)||!applied(second.scope,second.map,second.state)||!events.current()||!current(first)||!current(second))return {};
        return std::unique_ptr<Pair>(new Pair(std::make_unique<Impl>(std::move(first),std::move(second))));
    }catch(...){return {};}
}
Status Pair::apply(std::uint64_t serial,Op op,bool from_first,std::uint16_t id,const Proof& frozen,const Reach& reach,const ReplicaProof& applied)noexcept{
    if(!p_||p_->thread!=std::this_thread::get_id()||p_->poisoned)return Status::fenced;
    const auto request=p_->requests.begin(serial,op);if(request!=Status::prepared)return request;
    if(p_->replicas.waiting())return Status::waiting_replica;
    try{
        Member& a=from_first?p_->a:p_->b;Member& b=from_first?p_->b:p_->a;
        std::optional<Plan> next;std::unique_ptr<RuckTransfer> stage;
        {
            live_inventory::Events::Watch events;
            if(!pair(a.scope,b.scope)||!accepted(frozen,a.scope)||!accepted(frozen,b.scope)||!current(a)||!current(b)||!reach||!applied||
               !applied(a.scope,a.map,a.state)||!applied(b.scope,b.map,b.state)||!events.current())return Status::denied;
            next=plan(a.scope,b.scope,a.map,b.map,a.state,b.state,id);if(!next||!reach(a.scope,b.scope,next->moved)||!events.current())return Status::denied;
            stage=RuckTransfer::prepare(a.scope,b.scope,next->moved);
            if(!stage||!accepted(frozen,a.scope)||!accepted(frozen,b.scope)||!reach(a.scope,b.scope,next->moved)||!current(a)||!current(b)||!applied(a.scope,a.map,a.state)||!applied(b.scope,b.map,b.state)||!events.current())return Status::denied;
        }
        if(!stage->commit())return Status::denied;
        // Native mutation completed in one owner stack with no callback. Do
        // NOT make new receipt/map visible before both complete real bags agree.
        bool verified=false;
        try{verified=stage->after()&&accepted(frozen,a.scope)&&accepted(frozen,b.scope)&&
            sample(a,next->from,next->from_state)&&sample(b,next->to,next->to_state)&&stage->after();}catch(...){}
        if(!verified){const bool reversed=stage->rollback();p_->fence();return reversed?Status::rolled_back:Status::fenced;}
        static_assert(std::is_nothrow_swappable_v<live_inventory::Map> && std::is_nothrow_swappable_v<personal::State>);
        using std::swap;swap(a.map,next->from);swap(b.map,next->to);swap(a.state,next->from_state);swap(b.state,next->to_state);
        if(!p_->replicas.stage(serial)){p_->fence();return Status::fenced;}
        return Status::host_committed;
    }catch(...){p_->fence();return Status::fenced;}
}
bool Pair::confirm_replicas(std::uint64_t serial,const Proof& frozen,const ReplicaProof& applied)noexcept{
    if(!p_||p_->thread!=std::this_thread::get_id()||p_->poisoned||!p_->replicas.matches(serial))return false;
    try{
        live_inventory::Events::Watch events;const auto& a=p_->a;const auto& b=p_->b;
        if(!accepted(frozen,a.scope)||!accepted(frozen,b.scope)||!current(a)||!current(b)){p_->fence();return false;}
        if(!applied||!applied(a.scope,a.map,a.state)||!applied(b.scope,b.map,b.state))return false; // still pending
        if(!accepted(frozen,a.scope)||!accepted(frozen,b.scope)||!current(a)||!current(b)||!events.current()){p_->fence();return false;}
        return p_->replicas.confirm(serial);
    }catch(...){p_->fence();return false;}
}
void Pair::fail_replicas(std::uint64_t serial)noexcept{
    if(p_&&p_->thread==std::this_thread::get_id()&&p_->replicas.matches(serial))p_->fence();
}
std::optional<personal_checkpoint_native::Capture> Pair::stage_checkpoint(const personal::Store& store,personal::CheckpointKey key,const Proof& frozen,const ReplicaProof& applied)noexcept{
    if(!p_||p_->thread!=std::this_thread::get_id()||p_->poisoned||!p_->replicas.idle())return {};
    try{
        live_inventory::Events::Watch events;const auto& a=p_->a;const auto& b=p_->b;
        const auto prior=group(store,a.scope,b.scope,key);
        if(!prior||!same_source((*prior)[0],a.source)||!same_source((*prior)[1],b.source)||
           !accepted(frozen,a.scope)||!accepted(frozen,b.scope)||!current(a)||!current(b)||!applied||
           !applied(a.scope,a.map,a.state)||!applied(b.scope,b.map,b.state)||!accepted(frozen,a.scope)||!accepted(frozen,b.scope)||
           !events.current()||!current(a)||!current(b))return {};
        return personal_checkpoint_native::Capture{personal_checkpoint_native::CaptureState::captured,a.scope.profile,a.scope.member.campaign(),
            {{a.scope.member,a.source.expected_revision,a.state},{b.scope.member,b.source.expected_revision,b.state}}};
    }catch(...){return {};}
}
}
