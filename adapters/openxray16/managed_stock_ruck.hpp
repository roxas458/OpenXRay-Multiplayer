#pragma once
#include "managed_supply_checkpoint.hpp"
#include "resident_medkit.hpp"
#include "native_guest_lifecycle.hpp"
#include "Actor.h"
#include "Inventory.h"
#include "medkit.h"
#include "FoodItem.h"
#include "antirad.h"

namespace oxrmp::managed_supply {
// A protected stock supply has an actual local game object and actual CSE.
// No net_Spawn, callback, global scene registration, stock Take/Drop, or Lua.
class LocalUnit {
public:
    virtual ~LocalUnit()=default;
    virtual CInventoryItem& item()=0;
    virtual CGameObject& object()=0;
    virtual bool ordinary_flags()const=0;
    virtual void parent(IGameObject*)=0;
};
template<class T> class Local final:public T,public LocalUnit {
public:
    Local(const resident_inventory::SupplyRecipe& r){
        this->GetClassId()=r.cls;this->setID(UINT16_MAX);
        this->cName_set(r.section);this->cNameSect_set(r.section);
        // Bind native CInventoryItem / attachable cross-casts only. The stock
        // full game object constructor/Load would install unrelated resources.
        this->CEatableItem::_construct();this->m_section_id=r.section;
        this->CInventoryItem::m_flags.zero();
        this->CInventoryItem::m_flags.set(this->FCanTake|this->FCanTrade|this->Fruck|this->FRuckDefault,TRUE);
        this->m_weight=pSettings->r_float(r.section,"inv_weight");this->m_cost=pSettings->r_u32(r.section,"cost");
        this->m_fWeightFull=this->m_weight;this->m_fWeightEmpty=0.f;
    }
    bool ordinary_flags()const override{
        // CanTrade() invokes the owner's dynamic merchant/ALife trade policy;
        // a private ruck is not a trader. Check only flags of this exact item.
        return this->CInventoryItem::m_flags.get()==(this->FCanTake|this->FCanTrade|this->Fruck|this->FRuckDefault);
    }
    CInventoryItem& item() override{return *this;}
    CGameObject& object() override{return static_cast<CGameObject&>(*this);}
    void parent(IGameObject* p) override{this->Parent=p;}
};
class StockRuck final {
public:
    using Gate=native_guest_lifecycle::Gate;
    using Assign=std::function<bool(CSE_ALifeItem&,const lifetime::Mark&,std::optional<Gate::ChildTicket>&)>;
    using Remove=std::function<bool(CSE_ALifeItem&,const Gate::ChildTicket&)>;
    using Exact=std::function<bool(const CSE_ALifeItem&)>;
    // A one-shot local receipt only for a native owner-thread transaction.
    // Not a wire ID, a render token, or proof of a world item.
    class Withdrawal {
        friend class StockRuck;
        lifetime::Mark transaction_,unit_;
        Withdrawal(lifetime::Mark tx,lifetime::Mark u):transaction_(tx),unit_(u){}
    };
private:
    struct Unit {
        personal::Kind kind;u16 logical;
        std::unique_ptr<LocalUnit> local;
        std::unique_ptr<CSE_ALifeItem> entity;
        lifetime::Owner born;std::optional<Gate::ChildTicket> ticket;
    };
    CActor& actor_;CInventory& inv_;CSE_ALifeCreatureActor& se_;xrClientData& client_;u32& money_;
    struct Pending {std::size_t index; lifetime::Owner transaction;};
    std::optional<Pending> pending_;
    std::vector<Unit> units_; bool attached_{};
    personal::State source_;
    const CInifile* settings_{pSettings};
    static std::unique_ptr<LocalUnit> create_local(const resident_inventory::SupplyRecipe& r){
        switch(r.kind){
        case personal::Kind::medkit:case personal::Kind::bandage:return std::make_unique<Local<CMedkit>>(r);
        case personal::Kind::antirad:return std::make_unique<Local<CAntirad>>(r);
        case personal::Kind::bread:case personal::Kind::sausage:case personal::Kind::tin:return std::make_unique<Local<CFoodItem>>(r);
        default:return {};
        }
    }
    bool shape_empty() const {
        if(inv_.GetOwner()!=static_cast<CInventoryOwner*>(&actor_)||!inv_.m_ruck.empty()||!inv_.m_all.empty()||!se_.children.empty()||
           !inv_.m_belt.empty()||actor_.get_money()!=0||se_.m_dwMoney||inv_.GetActiveSlot()!=NO_ACTIVE_SLOT||inv_.GetNextActiveSlot()!=NO_ACTIVE_SLOT)return false;
        if(inv_.LastSlot()>personal::capacity)return false;
        for(u16 slot=inv_.FirstSlot();slot<=inv_.LastSlot();++slot)if(inv_.ItemFromSlot(slot))return false;
        return true;
    }
    bool unit_ok(const Unit& u,bool linked,bool in_escrow=false) const {
        if(!u.local||!u.entity||!u.born.mark().alive())return false;
        const auto* r=resident_inventory::recipe(u.kind);if(!r||settings_!=pSettings)return false; // config checked at stock construction
        auto& i=u.local->item();auto& o=u.local->object();const auto& e=*u.entity;
        auto* eat=i.cast_eatable_item();if(!eat||eat->GetMaxUses()!=1||eat->GetRemainingUses()!=1||i.IsQuestItem()||!i.CanTake()||!u.local->ordinary_flags()||
           i.is_helper_item()||i.has_any_upgrades()||i.GetCondition()!=1.f||i.GetDropManual()||o.GetScriptBinderObject()||o.getDestroy()||
           o.getReady()||o.is_spawned()||o.getEnabled()||o.getVisible()||o.spatial.node_ptr||o.physics_shell()||o.story_id()!=INVALID_STORY_ID||
           &i.object()!=static_cast<CPhysicsShellHolder*>(&o)||i.Weight()!=e.m_fMass||i.Cost()!=e.m_dwCost||
           o.GetClassId()!=r->cls||o.cNameSect()!=r->section||settings_!=pSettings||!e.s_name.c_str()||std::strcmp(e.s_name.c_str(),r->section)||
           e.m_tClassID!=r->cls||e.m_fCondition!=1.f||!e.m_upgrades.empty()||e.m_self!=&e||e.ID_Phantom!=UINT16_MAX||!e.children.empty()||
           e.m_bALifeControl||e.m_bDirectControl||e.m_bOnline||e.net_Ready||e.can_save()||e.m_alife_simulator||
           e.m_story_id!=INVALID_STORY_ID||e.m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e.m_tSpawnID!=ALife::_SPAWN_ID(-1)||
           !e.client_data.empty()||e.m_ini_file||e.m_ini_string.size())return false;
        if(!linked)return !u.ticket&&e.ID==UINT16_MAX&&!e.owner&&e.ID_Parent==UINT16_MAX&&!o.H_Parent()&&!i.m_pInventory&&i.CurrPlace()==eItemPlaceUndefined;
        if(!u.ticket||!e.ID||e.ID==UINT16_MAX||o.ID()!=e.ID||e.owner!=&client_)return false;
        if(in_escrow)return e.ID_Parent==UINT16_MAX&&!o.H_Parent()&&!i.m_pInventory&&i.CurrPlace()==eItemPlaceUndefined;
        return e.ID_Parent==se_.ID&&o.H_Parent()==&actor_&&i.m_pInventory==&inv_&&i.CurrPlace()==eItemPlaceRuck;
    }
public:
    StockRuck(CActor& a,CSE_ALifeCreatureActor& se,xrClientData& c,u32& money):actor_(a),inv_(a.inventory()),se_(se),client_(c),money_(money){}
    StockRuck(const StockRuck&)=delete;StockRuck& operator=(const StockRuck&)=delete;
    ~StockRuck(){if(attached_)std::terminate();}
    // Minimize intervals during which native fields are linked. Allocate local
    // resources, child slots and all vectors before publishing any ownership.
    bool prepare(const personal::State& s){
        if(attached_||!units_.empty()||!managed_state_ok(s)||!shape_empty()||se_.owner!=&client_||client_.owner!=&se_||
           actor_.ID()!=se_.ID||actor_.ID()==0||actor_.ID()==UINT16_MAX||&actor_==g_actor)return false;
        source_=s;std::vector<Unit> next;unsigned n=0;float weight=0;
        for(const auto& row:s.items)n+=row.count;
        next.reserve(n);inv_.m_ruck.reserve(n);inv_.m_all.reserve(n);se_.children.reserve(n);
        for(const auto& row:s.items){
            const auto* r=resident_inventory::recipe(row.kind);
            if(!r||!resident_inventory::NativeSupply::config(row.kind))return false;
            for(unsigned k=0;k<row.count;++k){
                auto local=create_local(*r);auto e=std::make_unique<CSE_ALifeItem>(r->section);
                e->init();e->m_wVersion=SPAWN_VERSION;e->m_bALifeControl=false;e->m_bDirectControl=false;
                e->m_flags.set(e->flCanSave|e->flInteractive|e->flUsefulForAI|e->flVisibleForAI,false);
                e->s_flags.set(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM,false);
                next.push_back({row.kind,row.id,std::move(local),std::move(e),{},{}});
                if(!unit_ok(next.back(),false))return false;
                weight+=next.back().local->item().Weight();
            }
        }
        if(!std::isfinite(weight)||!std::isfinite(inv_.GetMaxWeight())||weight>inv_.GetMaxWeight())return false;
        units_=std::move(next);return true;
    }
    static bool managed_state_ok(const personal::State& s){return pending_inventory::managed_state(s);}
    bool link(const Assign& put,const Remove& remove){
        if(!shape_empty()||attached_||!put||!remove||!managed_state_ok(source_))return false;
        std::size_t n=0;
        for(;n<units_.size();++n){
            auto& u=units_[n];
            if(!put(*u.entity,u.born.mark(),u.ticket))break;
        }
        if(n!=units_.size()){
            while(n){auto& u=units_[--n];if(!u.ticket||!remove(*u.entity,*u.ticket))std::terminate();u.ticket.reset();}
            return false;
        }
        for(auto& u:units_){
            auto& e=*u.entity;auto& i=u.local->item();u.local->object().setID(e.ID);
            u.local->parent(&actor_);i.m_pInventory=&inv_;i.m_ItemCurrPlace.type=eItemPlaceRuck;
            e.owner=&client_;e.ID_Parent=se_.ID;inv_.m_all.push_back(&i);inv_.m_ruck.push_back(&i);se_.children.push_back(e.ID);
        }
        money_=*source_.money;se_.m_dwMoney=money_;inv_.CalcTotalWeight();inv_.InvalidateState();attached_=true;return true;
    }
    bool shape(const CSE_ALifeCreatureActor& row)const{
        if(pending_&&(pending_->index>=units_.size()||!pending_->transaction.mark().alive()))return false;
        const auto carried=units_.size()-(pending_?1u:0u);
        if(!attached_||&row!=&se_||settings_!=pSettings||row.owner!=&client_||client_.owner!=&row||se_.m_dwMoney!=money_||
           actor_.get_money()!=money_||inv_.GetOwner()!=static_cast<const CInventoryOwner*>(&actor_)||
           actor_.ID()!=se_.ID||inv_.m_all.size()!=carried||inv_.m_ruck.size()!=carried||row.children.size()!=carried||
           !inv_.m_belt.empty()||inv_.GetActiveSlot()!=NO_ACTIVE_SLOT||inv_.GetNextActiveSlot()!=NO_ACTIVE_SLOT)return false;
        if(inv_.LastSlot()>personal::capacity)return false;
        for(u16 slot=inv_.FirstSlot();slot<=inv_.LastSlot();++slot)if(inv_.ItemFromSlot(slot))return false;
        for(std::size_t n=0,k=0;n<units_.size();++n){
            const auto& u=units_[n];bool outside=pending_&&n==pending_->index;
            if(!unit_ok(u,true,outside))return false;
            if(!outside){if(inv_.m_all[k]!=&u.local->item()||inv_.m_ruck[k]!=&u.local->item()||se_.children[k]!=u.entity->ID)return false;++k;}
        }
        return true;
    }
    bool local_shape(const CActor& a)const{return &a==&actor_&&shape(se_);}
    // Checkout removes exactly one *existing* unit of a logical stack. The
    // entry stays privately owned and Gate-filtered while both sides prepare.
    // There is NO world representation, durable debit or observer event yet.
    std::optional<Withdrawal> begin_withdrawal(u16 logical,personal::Kind kind,const Exact& actual){
        if(pending_||!logical||!actual||!shape(se_))return {};
        const auto found=std::find_if(units_.begin(),units_.end(),[&](const Unit& u){return u.logical==logical&&u.kind==kind;});
        if(found==units_.end()||!actual(*found->entity))return {};
        const auto n=std::size_t(found-units_.begin());auto& item=found->local->item();
        pending_.emplace(Pending{n,{}}); // allocate the new one-shot generation before relinquishing custody
        inv_.m_all.erase(inv_.m_all.begin()+n);inv_.m_ruck.erase(inv_.m_ruck.begin()+n);se_.children.erase(se_.children.begin()+n);
        found->local->parent(nullptr);item.m_pInventory=nullptr;item.m_ItemCurrPlace.type=eItemPlaceUndefined;found->entity->ID_Parent=UINT16_MAX;
        inv_.CalcTotalWeight();inv_.InvalidateState();
        return Withdrawal(pending_->transaction.mark(),found->born.mark());
    }
    bool restore_withdrawal(const Withdrawal& receipt,const Exact& actual){
        if(!pending_||!pending_->transaction.mark().same(receipt.transaction_)||!actual||!shape(se_))return false;
        const auto n=pending_->index;auto& u=units_[n];auto& item=u.local->item();
        if(!u.born.mark().same(receipt.unit_)||!actual(*u.entity)||inv_.m_all.capacity()<units_.size()||
           inv_.m_ruck.capacity()<units_.size()||se_.children.capacity()<units_.size())return false;
        // Exact inverse, retaining native ID, life, pointer, count, order and
        // origin. Erasing above preserves vector capacity, no allocations here.
        u.local->parent(&actor_);item.m_pInventory=&inv_;item.m_ItemCurrPlace.type=eItemPlaceRuck;u.entity->ID_Parent=se_.ID;
        inv_.m_all.insert(inv_.m_all.begin()+n,&item);inv_.m_ruck.insert(inv_.m_ruck.begin()+n,&item);se_.children.insert(se_.children.begin()+n,u.entity->ID);
        pending_.reset();inv_.CalcTotalWeight();inv_.InvalidateState();return true;
    }
    bool cancel_pending(const Exact& actual){
        if(!pending_)return true;
        if(pending_->index>=units_.size())return false;
        return restore_withdrawal(Withdrawal(pending_->transaction.mark(),units_[pending_->index].born.mark()),actual);
    }
    std::optional<personal::State> capture(const Exact& actual) const {
        if(pending_||!actual||!shape(se_))return {};
        const auto living_permille=[](float hp)->u16{
            if(!std::isfinite(hp)||hp<=0.f||hp>1.f)return 0;
            return static_cast<u16>((std::max)(1l,std::lround(1000.*hp)));
        };
        // The solver and the CSE share *wire* precision, not float identity.
        // Tiny positive live values encode as 1, never as terminal zero.
        personal::State s;s.health=living_permille(actor_.GetfHealth());
        if(!s.health||s.health!=living_permille(se_.get_health()))return {};
        s.money=money_;
        for(const auto& u:units_){if(!actual(*u.entity))return {};
            if(!s.items.empty()&&s.items.back().id==u.logical)++s.items.back().count;
            else s.items.push_back({u.logical,u.kind,1,1000,0});}
        return managed_state_ok(s)?std::optional<personal::State>{std::move(s)}:std::nullopt;
    }
    bool unlink(const Remove& remove,const Exact& exact){
        if(!remove||!exact||!cancel_pending(exact)||!shape(se_))return false;
        for(const auto& u:units_)if(!exact(*u.entity))return false;
        inv_.m_all.clear();inv_.m_ruck.clear();se_.children.clear();
        for(auto& u:units_){auto& e=*u.entity;auto& i=u.local->item();u.local->parent(nullptr);
            i.m_pInventory=nullptr;i.m_ItemCurrPlace.type=eItemPlaceUndefined;e.owner=nullptr;e.ID_Parent=UINT16_MAX;
            if(!remove(e,*u.ticket))std::terminate();
            u.ticket.reset();u.born.retire();u.local->object().setID(UINT16_MAX);
        }
        inv_.CalcTotalWeight();inv_.InvalidateState();money_=0;se_.m_dwMoney=0;units_.clear();attached_=false;return shape_empty();
    }
};
}
