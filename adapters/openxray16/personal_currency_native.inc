// Real optional native CInventoryOwner money and server CSE mirrors. This
// path is not a candidate/managed actor admission or currency initializer.
#include "personal_currency_native.hpp"
#include "oxrmp/campaign.hpp"
#include "stock_script_shape_lua.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
#include "managed_supply_hooks.hpp"
#include "typed_stock_native.hpp"
#endif
#include "InventoryOwner.h"
#include "Inventory.h"
#include "xrServer.h"
#include "alife_story_registry.h"
#include "alife_object_registry.h"
#include "alife_simulator.h"
#include "xrServer_Objects_ALife_Monsters.h"
namespace oxrmp::personal_currency {
namespace tq=::oxrmp::typed_stock_quest;
class NativeFields final {
    using Scope=guest_story::Scope;
    using Intent=native::Intent;
    static bool finite(CInventoryOwner* owner)noexcept{
        if(!owner||!owner->m_pCharacterInfo)return false;
        const auto* data=owner->SpecificCharacter().get_sd();
        return data&&data->IsLoaded()&&!data->money_def.inf_money;
    }
    struct Match{CInventoryOwner* member{};CSE_ALifeCreatureActor* actor{};CInventoryOwner* npc{};CSE_ALifeHumanStalker* stalker{};};
    static std::optional<Match> exact(const Scope& s,const Intent& in){
        // IMPORTANT: managed quarantined Registry requires zero money and
        // childless CSE even at retirement. Only ordinary independently
        // registered host roles can use this provider at this stage.
        if(!live_inventory::host(s)||s.role!=guest_story::Role::host_participant||!valid(in.context)||!in.npc.birth.same(in.context.npc_birth)||
           !in.npc.story||in.npc.story==INVALID_STORY_ID||!in.npc.object||!in.npc.entity||
           !g_pGameLevel||&Level()!=s.scene||!Level().Server||!g_actor||g_actor->ID()!=0||!g_actor->g_Alive()||!g_ai_space||!ai().get_alife()||
           in.context.npc==s.native_actor||in.context.npc==g_actor->ID())return {};
        for(const auto& mark:{s.scene_life,s.actor_life,s.owner_life,s.lease_life})if(mark.same(in.npc.birth))return {};
        auto& server=*Level().Server;auto& sim=ai().alife();auto* local=server.GetServerClient();
        auto* member=smart_cast<CActor*>(Level().Objects.net_Find(s.native_actor));
        auto* actor=smart_cast<CSE_ALifeCreatureActor*>(server.ID_to_entity(s.native_actor));
        auto* member_owner=member?smart_cast<CInventoryOwner*>(member):nullptr;
        if(!member||member!=s.actor||member==g_actor||!member->getReady()||!member->g_Alive()||member->getDestroy()||
           !actor||actor->ID!=s.native_actor||!actor->owner||actor->owner==local||actor->owner!=s.native_owner||actor->owner->owner!=actor||
           !actor->owner->flags.bConnected||server.ID_to_client(actor->owner->ID)!=actor->owner||actor->m_bALifeControl||sim.objects().object(actor->ID,true)||
           !member_owner||member_owner!=s.info_owner||&member_owner->inventory()!=s.inventory||member_owner->inventory().GetOwner()!=member_owner||
           !finite(member_owner)||member_owner->get_money()!=actor->m_dwMoney)return {};
        auto* npc_object=smart_cast<CGameObject*>(Level().Objects.net_Find(in.context.npc));
        auto* npc= npc_object?smart_cast<CInventoryOwner*>(npc_object):nullptr;
        auto* stalker=dynamic_cast<CSE_ALifeHumanStalker*>(server.ID_to_entity(in.context.npc));
        if(!local||!local->flags.bLocal||!local->flags.bConnected||server.ID_to_client(local->ID)!=local||
           !npc_object||npc_object!=in.npc.object||npc_object==g_actor||npc_object->getDestroy()||!npc_object->getReady()||!npc_object->getEnabled()||
           npc_object->H_Parent()||npc_object->story_id()!=in.npc.story||!npc_object->cast_stalker()||!npc_object->cast_entity_alive()||
           !npc_object->cast_entity_alive()->g_Alive()||!npc||npc==member_owner||!npc->m_inventory||npc->inventory().GetOwner()!=npc||
           !stalker||stalker!=in.npc.entity||stalker->ID!=in.context.npc||stalker->owner!=local||!stalker->m_bOnline||!stalker->m_bALifeControl||
           !stalker->g_Alive()||stalker->m_story_id!=in.npc.story||stalker->ID_Parent!=UINT16_MAX||stalker->ID_Phantom!=UINT16_MAX||
           sim.objects().object(stalker->ID,true)!=stalker||sim.story_objects().object(stalker->m_story_id,true)!=stalker||
           !npc_object->cNameSect().c_str()||!stalker->s_name.c_str()||npc_object->cNameSect()!=stalker->s_name||
           npc->get_money()!=stalker->m_dwMoney||(in.change.kind!=Kind::mint_credit&&!finite(npc)))return {};
        return Match{member_owner,actor,npc,stalker};
    }
    const Match match_;std::unique_ptr<BalanceFields> fields_;
    NativeFields(Match match,std::unique_ptr<BalanceFields> fields):match_(match),fields_(std::move(fields)){}
public:
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    // Native source cannot be obtained from a role token alone. The protected
    // actor/CSE, current motion ACK and actual complete durable ruck must all
    // resolve on this owner frame. No stock lookup of the hidden actor.
    static std::optional<guest_story::native::HostActorView> managed_source(
        const native::Ticket& ticket,const native::Proof& proof,const Scope& exact,const personal::State& expected,
        const native::WalletRead* read=nullptr){
        const auto first=guest_story::native::verified_managed_dialogue_contact(ticket,proof);
        if(!first||!guest_story::same_owner_scope(first->scope,exact)||!expected.money||!personal::valid(expected)||
           !first->actor||!first->entity||!first->inventory_owner||!first->client||!first->level||first->actor==g_actor||
           exact.role!=guest_story::Role::managed_host_participant||
           first->inventory_owner!=exact.info_owner||first->actor!=exact.actor||first->entity->ID!=exact.native_actor)return {};
        const auto sampled=read?(*read)(exact):pending_inventory::sample_managed(exact);
        if(!sampled||!(*sampled==expected))return {};
        const auto fresh=guest_story::native::verified_managed_dialogue_contact(ticket,proof);
        if(!fresh||!guest_story::same_owner_scope(fresh->scope,exact)||fresh->actor!=first->actor||fresh->entity!=first->entity||
           fresh->inventory_owner!=first->inventory_owner||fresh->client!=first->client||fresh->level!=first->level||
           fresh->inventory_owner->m_money!=*expected.money||fresh->entity->m_dwMoney!=*expected.money||
           !finite(fresh->inventory_owner)||fresh->entity->owner!=fresh->client)return {};
        return fresh;
    }
    struct ManagedNpc {
        CInventoryOwner* owner{};
        CSE_ALifeHumanStalker* stalker{};
        tq::NpcBalance stamp;
    };
    static std::optional<ManagedNpc> managed_npc_source(const Scope& s,const tq::Scope& contact,CActor& member){
        if(!guest_story::valid(s)||s.role!=guest_story::Role::managed_host_participant||!tq::valid(contact)||
           !s.managed||!contact.managed||contact.managed->birth!=s.managed->birth||contact.managed->grant!=s.managed->grant||
           contact.managed->role!=s.managed->role||contact.managed->row!=s.managed->row||
           contact.peer!=s.peer||contact.actor!=s.native_actor||contact.client!=s.native_client||
           contact.member!=s.member.player()||contact.actor_object!=s.actor||contact.native_owner!=s.native_owner||
           !contact.lease.same(s.lease_life)||!contact.actor_life.same(s.actor_life)||!contact.owner_life.same(s.owner_life)||!contact.scene_life.same(s.scene_life)||
           contact.context.epoch!=s.session||contact.context.generation!=s.generation||!(contact.context.world==s.world)||
           contact.context.level!=campaign_level_id(s.profile.adapter)||!g_actor||g_actor!=contact.context.actor||
           !g_pGameLevel||&Level()!=s.scene||!Level().Server||!g_ai_space||!ai().get_alife())return {};
        auto& server=*Level().Server;auto& sim=ai().alife();auto* local=server.GetServerClient();
        auto* npc_object=smart_cast<CGameObject*>(Level().Objects.net_Find(contact.npc));
        auto* npc=npc_object?smart_cast<CInventoryOwner*>(npc_object):nullptr;
        auto* stalker=dynamic_cast<CSE_ALifeHumanStalker*>(server.ID_to_entity(contact.npc));
        // Re-resolve the actual contacted stock NPC (never a peer label or
        // arbitrary trader). Require the same local+CSE object and finite cash.
        if(!local||!local->flags.bLocal||!local->flags.bConnected||server.ID_to_client(local->ID)!=local||
           !npc_object||npc_object!=contact.contact||npc_object==g_actor||npc_object==s.object||
           npc_object->getDestroy()||!npc_object->getReady()||!npc_object->getEnabled()||npc_object->H_Parent()||
           npc_object->story_id()!=contact.story||!npc_object->cast_stalker()||!npc_object->cast_entity_alive()||
           !npc_object->cast_entity_alive()->g_Alive()||!npc||!npc->m_inventory||npc->inventory().GetOwner()!=npc||
           !stalker||stalker->ID!=contact.npc||stalker->owner!=local||!stalker->m_bOnline||!stalker->m_bALifeControl||
           !stalker->g_Alive()||stalker->m_story_id!=contact.story||stalker->ID_Parent!=UINT16_MAX||stalker->ID_Phantom!=UINT16_MAX||
           sim.objects().object(stalker->ID,true)!=stalker||
           !npc_object->cNameSect().c_str()||!stalker->s_name.c_str()||npc_object->cNameSect()!=stalker->s_name||
           !finite(npc)||npc->m_money!=stalker->m_dwMoney)return {};
        // Numeric story registry or the sole independently re-proven named
        // script-registered native contact. Never use INVALID_STORY_ID as
        // a real story lookup, and never trust the wire/NPC caption alone.
        if(contact.story==INVALID_STORY_ID){
            if(!tq::native::registered_wallet_contact(s,contact,member))return {};
        }else if(contact.script!=script_dialogue::Person::none||sim.story_objects().object(stalker->m_story_id,true)!=stalker)return {};
        if(Level().Objects.net_Find(contact.npc)!=npc_object||server.ID_to_entity(contact.npc)!=stalker||
           sim.objects().object(stalker->ID,true)!=stalker||!finite(npc)||npc->m_money!=stalker->m_dwMoney)return {};
        return ManagedNpc{npc,stalker,tq::NpcBalance{contact.npc,contact.story,contact.agent,npc_object,static_cast<const CSE_Abstract*>(stalker),npc->m_money}};
    }
    static std::optional<tq::NpcBalance> managed_npc_balance(const native::Ticket& ticket,const native::Proof& proof,const Scope& s,const tq::Scope& contact){
        const auto verified=guest_story::native::verified_managed_dialogue_contact(ticket,proof);
        if(!verified||!verified->actor||!guest_story::same_owner_scope(verified->scope,s))return {};
        const auto npc=managed_npc_source(s,contact,*verified->actor);return npc?std::optional<tq::NpcBalance>(npc->stamp):std::nullopt;
    }
    static bool managed_transfer(const native::Ticket& ticket,const native::Proof& proof,const Scope& exact,
        const tq::Scope& contact,const personal::State& expected,const tq::NpcBalance& counterparty,std::uint32_t amount,bool to_contact,bool apply,
        const native::WalletRead* read=nullptr){
        const Change change{to_contact?Kind::npc_debit:Kind::npc_credit,amount};
        const auto next=plan(expected.money,change);
        const auto counter=plan(counterparty.money,{to_contact?Kind::npc_credit:Kind::npc_debit,amount});
        if(!next||!counter||amount>20000u)return false;
        // Allocate both conserved postconditions before mutation; neither
        // source can run out of money or receive a clamped/overflow credit.
        auto member_after=expected;member_after.money=next->after;
        auto npc_after=counterparty;npc_after.money=counter->after;
        const auto member=managed_source(ticket,proof,exact,expected,read);
        const auto npc=member&&member->actor?managed_npc_source(exact,contact,*member->actor):std::nullopt;
        if(!member||!npc||!(npc->stamp==counterparty))return false;
        auto fields=BalanceFields::prepare_pair(member->inventory_owner->m_money,member->entity->m_dwMoney,*next,
            npc->owner->m_money,npc->stalker->m_dwMoney,change);
        if(!fields||!fields->counterparty()||fields->counterparty()->before!=counterparty.money||
           fields->counterparty()->after!=npc_after.money)return false;
        if(!apply)return true;
        if(!fields->commit())return false;
        const auto audited=managed_source(ticket,proof,exact,member_after,read);
        const auto audited_npc=audited&&audited->actor?managed_npc_source(exact,contact,*audited->actor):std::nullopt;
        return audited&&audited_npc&&audited->entity==member->entity&&audited->inventory_owner==member->inventory_owner&&
            audited_npc->owner==npc->owner&&audited_npc->stalker==npc->stalker&&audited_npc->stamp==npc_after&&fields->after();
    }
    static bool managed_mint(const native::Ticket& ticket,const native::Proof& proof,const Scope& exact,
        const personal::State& expected,std::uint32_t amount,bool apply,const native::WalletRead* read=nullptr){
        const auto next=plan(expected.money,{Kind::mint_credit,amount});
        if(!next||amount>20000u)return false;
        const auto current=managed_source(ticket,proof,exact,expected,read);if(!current)return false;
        auto fields=BalanceFields::prepare(current->inventory_owner->m_money,current->entity->m_dwMoney,*next);
        if(!fields)return false;
        if(!apply)return true;
        auto after=expected;after.money=next->after;
        // No callback, Lua, allocations or packet between the verified field
        // witness and its two-field non-throwing commit.
        if(!fields->commit())return false;
        const auto audited=managed_source(ticket,proof,exact,after,read);
        return audited&&audited->entity==current->entity&&audited->inventory_owner==current->inventory_owner&&fields->after();
    }
#endif
    static bool current(const Scope& s,const Intent& in)noexcept{try{return bool(exact(s,in));}catch(...){return false;}}
    bool same_owner(const Scope& s,const Intent& in)const noexcept{
        try{const auto now=exact(s,in);return now&&now->member==match_.member&&now->actor==match_.actor&&now->npc==match_.npc&&now->stalker==match_.stalker;}catch(...){return false;}
    }
    BalanceFields& fields()noexcept{return *fields_;}
    static std::unique_ptr<NativeFields> prepare(const Scope& s,const Intent& in,Amounts amounts)noexcept{
        try{
            const auto owners=exact(s,in);if(!owners)return {};
            // Preallocated object retains fields only within the still current
            // owner/canonical identity window. No event, stock setter or Lua.
            auto fields=in.change.kind==Kind::mint_credit?
                BalanceFields::prepare(owners->member->m_money,owners->actor->m_dwMoney,amounts):
                BalanceFields::prepare_pair(owners->member->m_money,owners->actor->m_dwMoney,amounts,
                    owners->npc->m_money,owners->stalker->m_dwMoney,in.change);
            return fields?std::unique_ptr<NativeFields>(new NativeFields(*owners,std::move(fields))):nullptr;
        }catch(...){return {};}
    }
};
namespace native {
namespace {
namespace li=live_inventory;
namespace gs=guest_story;
// Single host role today; a pending currency effect must never publish an
// incomplete private group. A lost pending owner leaves this latch blocked.
std::atomic<bool> blocked{false},owned{false};
struct Reservation {
    bool keep=false;
    ~Reservation(){if(!keep)owned.store(false,std::memory_order_release);}
};
std::optional<Change> reviewed(const stock_script_shape::Plan& p)noexcept{
    // The old optional stock-role provider is not the managed typed-quest
    // payment path. Do not silently interpret its new direction as credit.
    if(p.required||p.debit||p.credit||!p.money||p.to_contact||p.minimum_money||p.info_test||p.info_give||p.absent||p.community_test)return {};
    return Change{p.money_transfer?Kind::npc_credit:Kind::mint_credit,p.money};
}
bool accepted(const Proof& witness,const gs::Scope& exact){return witness&&witness(exact)&&li::host(exact);}
}
bool checkpoint_blocked()noexcept{return blocked.load(std::memory_order_acquire);}
std::optional<std::uint32_t> managed_wallet(const Ticket& ticket,const Proof& proof,const gs::Scope& exact,const personal::State& expected)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    try{
        const auto actual=NativeFields::managed_source(ticket,proof,exact,expected);
        return actual?expected.money:std::nullopt;
    }catch(...){return {};}
#else
    (void)ticket;(void)proof;(void)exact;(void)expected;return {};
#endif
}

std::optional<std::uint32_t> managed_wallet_observed(const Ticket& ticket,const Proof& proof,const gs::Scope& exact,
    const personal::State& expected,const WalletRead& read)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    try{return read&&NativeFields::managed_source(ticket,proof,exact,expected,&read)?expected.money:std::nullopt;}catch(...){return {};}
#else
    (void)ticket;(void)proof;(void)exact;(void)expected;(void)read;return {};
#endif
}

// The exact local typed stock Gate owns both the original choice and this
// money-only call. This is intentionally separate from the legacy provider
// and from generic personal_currency::Owner. The supplied native reader
// is called immediately before and after the direct finite mirror write.
static bool managed_observed_wallet_change(const Ticket& ticket,const Proof& proof,const gs::Scope& exact,const tq::Scope& contact,
    const personal::State& expected,const std::optional<tq::NpcBalance>& npc,const tq::MintReward& reward,
    const WalletRead& read,bool apply)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    try{
        if(!read||checkpoint_blocked()||!reward.amount||reward.amount>20000u||
           (reward.from_contact&&reward.to_contact)||(apply&&!tq::native::transaction_active()))return false;
        // Both directions use the actual finite contacted NPC mirrors,
        // never mint when a counterparty is absent, stale or short of funds.
        if(reward.from_contact||reward.to_contact){
            return npc&&NativeFields::managed_transfer(ticket,proof,exact,contact,expected,*npc,reward.amount,reward.to_contact,apply,&read);
        }
        return NativeFields::managed_mint(ticket,proof,exact,expected,reward.amount,apply,&read);
    }catch(...){return false;}
#else
    (void)ticket;(void)proof;(void)exact;(void)contact;(void)expected;(void)npc;(void)reward;(void)read;(void)apply;return false;
#endif
}
bool managed_observed_wallet_available(const Ticket& ticket,const Proof& proof,const gs::Scope& exact,const tq::Scope& contact,
    const personal::State& expected,const std::optional<tq::NpcBalance>& npc,const tq::MintReward& reward,const WalletRead& read)noexcept{
    return managed_observed_wallet_change(ticket,proof,exact,contact,expected,npc,reward,read,false);
}
bool managed_observed_wallet_reward(const Ticket& ticket,const Proof& proof,const gs::Scope& exact,const tq::Scope& contact,
    const personal::State& expected,const std::optional<tq::NpcBalance>& npc,const tq::MintReward& reward,const WalletRead& read)noexcept{
    return managed_observed_wallet_change(ticket,proof,exact,contact,expected,npc,reward,read,true);
}

bool managed_mint_available(const Ticket& ticket,const Proof& proof,const gs::Scope& exact,const personal::State& expected,std::uint32_t amount)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    try{return !checkpoint_blocked()&&NativeFields::managed_mint(ticket,proof,exact,expected,amount,false);}catch(...){return false;}
#else
    (void)ticket;(void)proof;(void)exact;(void)expected;(void)amount;return false;
#endif
}
bool managed_mint_reward(const Ticket& ticket,const Proof& proof,const gs::Scope& exact,const personal::State& expected,std::uint32_t amount)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    try{return typed_stock_quest::native::transaction_active()&&!checkpoint_blocked()&&NativeFields::managed_mint(ticket,proof,exact,expected,amount,true);}catch(...){return false;}
#else
    (void)ticket;(void)proof;(void)exact;(void)expected;(void)amount;return false;
#endif
}

struct Owner::Impl{
    const Ticket ticket;const Proof admission,checkpoint;const li::Map map;const li::Source source;
    const li::native::Restored restored;const gs::Scope scope;
    std::unique_ptr<Ledger> ledger;personal::State expected;
    bool busy=false;
    const std::thread::id thread=std::this_thread::get_id();
    struct Pending{Intent intent;Ledger::Ticket ticket;std::unique_ptr<NativeFields> fields;std::optional<Ledger::Receipt> receipt;};
    std::optional<Pending> pending;
    struct Busy{bool& flag;explicit Busy(bool& f):flag(f){flag=true;}~Busy(){flag=false;}};
    Impl(const Ticket& t,Proof a,Proof ck,li::Map m,li::Source src,li::native::Restored r,gs::Scope s,std::unique_ptr<Ledger> l)
        :ticket(t),admission(std::move(a)),checkpoint(std::move(ck)),map(std::move(m)),source(std::move(src)),restored(std::move(r)),scope(std::move(s)),ledger(std::move(l)),expected(source.state){}
    bool current_thread()const noexcept{return thread==std::this_thread::get_id()&&!busy;}
    bool audit(const personal::State& wanted)const{
        const auto actual=li::native::sample(ticket,admission,map);
        return actual&&li::same_scope(actual->owner,scope)&&actual->state==wanted;
    }
    bool checked(const Intent& in,const Witness& w,const personal::State& wanted)const{
        li::Events::Watch watch;
        if(!w||!valid(in.context)||!li::host(scope)||!accepted(checkpoint,scope)||!w(scope,in,source)||!watch.current()||!audit(wanted)||!watch.current())return false;
        // Final direct native identity check AFTER every external callback.
        return (pending?pending->fields->same_owner(scope,in):NativeFields::current(scope,in))&&watch.current();
    }
    Ledger::Witness verify(const Intent& in,const Witness& w,const personal::State& wanted)const{
        return [&](const gs::Scope& s,const Context& c,const Change& change){
            return li::same_scope(s,scope)&&same(c,in.context)&&change==in.change&&checked(in,w,wanted);
        };
    }
};
std::optional<tq::NpcBalance> managed_npc_balance(const Ticket& ticket,const Proof& proof,const gs::Scope& exact,const tq::Scope& contact)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    try{return NativeFields::managed_npc_balance(ticket,proof,exact,contact);}catch(...){return {};}
#else
    (void)ticket;(void)proof;(void)exact;(void)contact;return {};
#endif
}
bool managed_transfer_available(const Ticket& ticket,const Proof& proof,const gs::Scope& exact,const tq::Scope& contact,
        const personal::State& expected,const tq::NpcBalance& counterparty,std::uint32_t amount,bool to_contact)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    try{return !checkpoint_blocked()&&NativeFields::managed_transfer(ticket,proof,exact,contact,expected,counterparty,amount,to_contact,false);}catch(...){return false;}
#else
    (void)ticket;(void)proof;(void)exact;(void)contact;(void)expected;(void)counterparty;(void)amount;(void)to_contact;return false;
#endif
}
bool managed_transfer_reward(const Ticket& ticket,const Proof& proof,const gs::Scope& exact,const tq::Scope& contact,
        const personal::State& expected,const tq::NpcBalance& counterparty,std::uint32_t amount,bool to_contact)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    try{return tq::native::transaction_active()&&!checkpoint_blocked()&&NativeFields::managed_transfer(ticket,proof,exact,contact,expected,counterparty,amount,to_contact,true);}catch(...){return false;}
#else
    (void)ticket;(void)proof;(void)exact;(void)contact;(void)expected;(void)counterparty;(void)amount;(void)to_contact;return false;
#endif
}
Owner::Owner(std::unique_ptr<Impl> p):p_(std::move(p)){}
Owner::~Owner(){
    // A discarded but successfully idle provider can be installed from the
    // next exact restored checkpoint; a pending/poisoned one cannot.
    if(p_&&!checkpoint_blocked()&&!p_->pending)owned.store(false,std::memory_order_release);
}
std::unique_ptr<Owner> Owner::restore(const Ticket& ticket,Proof admission,li::Map map,const personal::Store& store,
        personal::CheckpointKey key,const Proof& exact_checkpoint,const Proof& frontend)noexcept{
    bool free=false;
    if(checkpoint_blocked()||!owned.compare_exchange_strong(free,true,std::memory_order_acq_rel))return {};
    Reservation reserve;
    try{
        li::Events::Watch watch;const auto s=gs::native::verified_scope(ticket,admission);
        if(!s||!li::host(*s)||!accepted(exact_checkpoint,*s)||!accepted(frontend,*s)||!watch.current())return {};
        const auto source=li::load_single(store,*s,key);if(!source||!source->state.money)return {};
        auto restored=li::native::verify_restored(ticket,admission,map,store,key,exact_checkpoint);
        auto actual=li::native::sample(ticket,admission,map);
        if(!restored||!actual||!li::same_scope(actual->owner,*s)||!restored->matches(*s,map,*source)||!watch.current())return {};
        auto ledger=Ledger::restore(*s,*source,actual->state,[&](const gs::Scope& own,const li::Source& prior){
            if(!restored->matches(own,map,prior)||!accepted(frontend,own)||!watch.current())return false;
            const auto again=li::native::sample(ticket,admission,map);
            return again&&li::same_scope(again->owner,own)&&again->state==prior.state&&watch.current();
        });
        if(!ledger||checkpoint_blocked())return {};
        auto result=std::unique_ptr<Owner>(new Owner(std::make_unique<Impl>(ticket,std::move(admission),exact_checkpoint,std::move(map),*source,std::move(*restored),*s,std::move(ledger))));
        reserve.keep=true;return result;
    }catch(...){return {};}
}
std::optional<Ledger::Receipt> Owner::commit(Context context,const stock_script_shape::Plan& plan,NpcAnchor npc,
        const Witness& metadata,const Witness& frontend)noexcept{
    if(!p_||!p_->current_thread()||p_->pending)return {};
    bool clear=false;
    if(!blocked.compare_exchange_strong(clear,true,std::memory_order_acq_rel))return {};
    try{
        Impl::Busy hold(p_->busy);const auto change=reviewed(plan);
        if(!change){blocked.store(false,std::memory_order_release);return {};}
        const Intent in{std::move(context),*change,std::move(npc)};
        const auto frozen=[&](const gs::Scope& s,const Intent& exact,const li::Source& src){
            return metadata&&frontend&&metadata(s,exact,src)&&frontend(s,exact,src);
        };
        auto t=p_->ledger->prepare(p_->scope,in.context,in.change,p_->verify(in,frozen,p_->expected));
        if(!t){
            // A stale/denied sequence consumes the request, never pays it.
            if(p_->ledger->checkpoint_balance(p_->scope,p_->expected))blocked.store(false,std::memory_order_release);
            return {};
        }
        // Code after prepare is native-only until the commit witness rechecks
        // exact identities. All allocations/receipt storage precede mutation.
        const auto amounts=p_->ledger->amounts(*t);
        auto fields=amounts?NativeFields::prepare(p_->scope,in,*amounts):nullptr;
        if(!fields){
            if(p_->ledger->cancel_before_write(*t,p_->scope,p_->verify(in,frozen,p_->expected)))blocked.store(false,std::memory_order_release);
            return {};
        }
        p_->pending.emplace(Impl::Pending{in,*t,std::move(fields),{}});
        auto& pending=*p_->pending;
        pending.receipt=p_->ledger->commit(pending.ticket,p_->scope,pending.fields->fields(),p_->verify(pending.intent,frozen,p_->expected));
        if(!pending.receipt){
            if(p_->ledger->cancel_before_write(pending.ticket,p_->scope,p_->verify(pending.intent,frozen,p_->expected))){
                p_->pending.reset();blocked.store(false,std::memory_order_release);}
            return {};
        }
        li::Events::note();
        return pending.receipt; // global fence stays closed
    }catch(...){return {};}
}
bool Owner::finish(std::uint64_t sequence,const Witness& canonical,const Witness& replica)noexcept{
    try{
        if(!p_||!p_->current_thread()||!p_->pending||!p_->pending->receipt||p_->pending->intent.context.sequence!=sequence)return false;
        Impl::Busy hold(p_->busy);auto& pending=*p_->pending;
        const auto amounts=plan(p_->expected.money,pending.intent.change);if(!amounts)return false;
        auto after=p_->expected;after.money=amounts->after;
        // The ledger first reads fields, so independently establish current
        // CSE/object identity even when the later canonical witness refuses.
        if(!p_->checked(pending.intent,canonical,after))return false;
        if(!p_->ledger->finish(pending.ticket,*pending.receipt,p_->scope,pending.fields->fields(),
            p_->verify(pending.intent,canonical,after),p_->verify(pending.intent,replica,after)))return false;
        p_->expected=std::move(after);p_->pending.reset();blocked.store(false,std::memory_order_release);return true;
    }catch(...){return false;}
}
bool Owner::fail(std::uint64_t sequence,const Witness& no_other_commit)noexcept{
    try{
        if(!p_||!p_->current_thread()||!p_->pending||!p_->pending->receipt||p_->pending->intent.context.sequence!=sequence)return false;
        Impl::Busy hold(p_->busy);auto& pending=*p_->pending;
        const auto amounts=plan(p_->expected.money,pending.intent.change);if(!amounts)return false;
        auto after=p_->expected;after.money=amounts->after;
        if(!p_->checked(pending.intent,no_other_commit,after))return false;
        const bool reversed=p_->ledger->fail(pending.ticket,p_->scope,pending.fields->fields(),p_->verify(pending.intent,no_other_commit,after));
        if(reversed)li::Events::note();
        p_->pending.reset();return reversed; // latch intentionally remains blocked
    }catch(...){return false;}
}
std::optional<personal_checkpoint_native::Capture> Owner::stage_checkpoint(const personal::Store& store,personal::CheckpointKey key,
        const Proof& frozen,const Proof& frontend)noexcept{
    try{
        if(!p_||!p_->current_thread()||p_->pending||checkpoint_blocked())return {};
        Impl::Busy hold(p_->busy);li::Events::Watch watch;
        const auto checked=[&](const gs::Scope& s){return li::same_scope(s,p_->scope)&&accepted(frozen,s)&&accepted(frontend,s)&&watch.current();};
        if(!accepted(p_->checkpoint,p_->scope)||!checked(p_->scope)||!p_->audit(p_->expected)||!p_->ledger->checkpoint_balance(p_->scope,p_->expected)||!watch.current())return {};
        auto result=li::native::stage_checkpoint(p_->ticket,p_->admission,p_->map,p_->restored,store,key,checked);
        if(!result||result->members.size()!=1||!(result->members.front().state==p_->expected)||!watch.current()||checkpoint_blocked())return {};
        return result;
    }catch(...){return {};}
}
}
}
