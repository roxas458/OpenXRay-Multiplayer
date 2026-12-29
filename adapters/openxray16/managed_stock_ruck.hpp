#pragma once
#include "oxrmp/native_repair.hpp"
#include "managed_supply_checkpoint.hpp"
#include "managed_supply_debit.hpp"
#include "managed_world_drop.hpp"
#include "resident_medkit.hpp"
#include "native_guest_lifecycle.hpp"
#include "native_guest_motion.hpp"
#include "Actor.h"
#include "Inventory.h"
#include "medkit.h"
#include "FoodItem.h"
#include "antirad.h"
#include "managed_stock_local.hpp"
#include "managed_stock_pm.hpp"
#include "managed_stock_ammo.hpp"
#include "managed_stock_jacket.hpp"
#include "managed_stock_echo.hpp"
#include "managed_stock_medusa.hpp"
#include "managed_echo_active.hpp"
#include "managed_pm_reload.hpp"
#include "managed_pm_hand.hpp"
#include "managed_ruck_layout.hpp"
#include "oxrmp/remote_native_bag.hpp"
#include "oxrmp/remote_native_gift.hpp"
#include <type_traits>
#include <typeinfo>

namespace oxrmp::native_guest {class Registry;}
namespace oxrmp::managed_supply {
// A protected stock supply has an actual local game object and actual CSE.
// No net_Spawn, callback, global scene registration, stock Take/Drop, or Lua.
template<class T> class Local final:public T,public LocalUnit {
public:
    Local(const resident_inventory::SupplyRecipe& r){
        this->GetClassId()=r.cls;this->setID(UINT16_MAX);
        this->cName_set(r.section);this->cNameSect_set(r.section);
        // Bind native CInventoryItem / attachable cross-casts only. The stock
        // full game object constructor/Load would install unrelated resources.
        this->CEatableItem::_construct();this->m_section_id=r.section;this->m_ready_to_destroy=false;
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
    // Outer failure blocks the actual bag read. An engaged inner nullopt
    // is legacy unknown, not a proof of clear wounds or a V3 migration.
    using WoundCapture=std::function<std::optional<std::optional<managed_wound::Snapshot>>() >;
    using MetabolismCapture=std::function<std::optional<std::optional<managed_metabolism::Snapshot>>() >;
    using PsyCapture=std::function<std::optional<std::optional<u32>>() >;
    using SurvivalCapture=std::function<std::optional<std::optional<managed_survival::Snapshot>>() >;
    using Own=std::function<bool(const CSE_ALifeItem&,const Gate::ChildTicket&,const lifetime::Mark&)>;
    using WornCapture=std::function<std::optional<personal::NativeWornOutfit>(LocalJacket&,const CSE_ALifeItem&,u16)>;
    using Promote=std::function<std::optional<world_drop::Key>(CSE_ALifeItem&,const Gate::ChildTicket&,const lifetime::Mark&,const lifetime::Mark&,u32)>;
    // A one-shot local receipt only for a native owner-thread transaction.
    // Not a wire ID, a render token, or proof of a world item.
    class Withdrawal {
        friend class StockRuck;
        lifetime::Mark transaction_,unit_;
        Withdrawal(lifetime::Mark tx,lifetime::Mark u):transaction_(tx),unit_(u){}
    };
    struct TransferScope {
        Gate& gate;lifetime::Mark owner;Gate::RowTicket source,target;
    };
    class TransferReceipt {
        friend class StockRuck;
        lifetime::Mark source_,target_,unit_;
        Gate::ChildTicket ticket_;
        u16 original_{},destination_{},native_{};std::size_t original_index_{};
        TransferReceipt(lifetime::Mark source,lifetime::Mark target,lifetime::Mark unit,Gate::ChildTicket ticket,
                        u16 original,u16 destination,u16 native,std::size_t index)
            :source_(source),target_(target),unit_(unit),ticket_(ticket),original_(original),destination_(destination),native_(native),original_index_(index){}
    };
private:
    struct EntityDelete{void operator()(CSE_ALifeItem* p)const noexcept{xr_delete(p);}};
    using EntityOwner=std::unique_ptr<CSE_ALifeItem,EntityDelete>;
    struct Unit {
        personal::Kind kind;u16 logical;
        std::unique_ptr<LocalUnit> local;
        EntityOwner entity;
        lifetime::Owner born;std::optional<Gate::ChildTicket> ticket;u32 world_flags{};
    };
    CActor& actor_;CInventory& inv_;CSE_ALifeCreatureActor& se_;xrClientData& client_;u32& money_;
    struct Pending {std::size_t index; lifetime::Owner transaction;std::optional<personal::Item> host_ammo{},host_gear{};};
    std::optional<Pending> pending_;
    std::vector<Unit> units_; lifetime::Owner identity_;bool attached_{};
    personal::State source_;
    WoundCapture wound_capture_;
    MetabolismCapture metabolism_capture_;
    PsyCapture psy_capture_;
    SurvivalCapture survival_capture_;
    WornCapture worn_capture_;
    bool medusa_clock_bound_{};std::optional<managed_medusa_belt::Clock> medusa_clock_;
    const CInifile* settings_{pSettings};
    static std::unique_ptr<LocalUnit> create_local(const resident_inventory::SupplyRecipe& r){
        if(r.cls==resident_inventory::NativeSupply::cop_food)return std::make_unique<Local<CFoodItem>>(r);
        switch(r.kind){
        case personal::Kind::medkit:case personal::Kind::bandage:return std::make_unique<Local<CMedkit>>(r);
        case personal::Kind::antirad:return std::make_unique<Local<CAntirad>>(r);
        case personal::Kind::bread:case personal::Kind::sausage:case personal::Kind::tin:return std::make_unique<Local<CFoodItem>>(r);
        default:return {};
        }
    }
    bool shape_empty() const {
        if(inv_.GetOwner()!=static_cast<CInventoryOwner*>(&actor_)||!inv_.m_ruck.empty()||!inv_.m_all.empty()||!se_.children.empty()||
           !inv_.m_belt.empty()||!inv_.m_activ_last_items.empty()||actor_.get_money()!=0||se_.m_dwMoney||inv_.GetActiveSlot()!=NO_ACTIVE_SLOT||inv_.GetNextActiveSlot()!=NO_ACTIVE_SLOT||
           inv_.GetPrevActiveSlot()!=NO_ACTIVE_SLOT)return false;
        if(inv_.LastSlot()>personal::capacity)return false;
        for(u16 slot=inv_.FirstSlot();slot<=inv_.LastSlot();++slot)if(inv_.ItemFromSlot(slot))return false;
        return true;
    }
    bool unit_ok(const Unit& u,bool linked,bool in_escrow=false,bool held=false,bool worn=false,bool belted=false) const {
        if(!u.local||!u.entity||!u.born.mark().alive()||settings_!=pSettings)return false;
        const bool pm=personal::weapon_kind(u.kind),ammo=personal::ammo_kind(u.kind),jacket=u.kind==personal::Kind::jacket,echo=u.kind==personal::Kind::echo,medusa=u.kind==personal::Kind::medusa;
        // The immutable installed recipe was checked at construction. On every
        // bag census recheck only live factory/section identity plus actual native state.
        const auto r=resident_inventory::NativeSupply::private_identity(u.kind);if((!pm&&!ammo&&!jacket&&!echo&&!medusa&&!r)||(pm&&in_escrow&&(!pending_||!pending_->host_gear||!remote_native_gift::public_carrier_row(*pending_->host_gear)))||(ammo&&in_escrow&&(!pending_||!pending_->host_ammo))||(held&&((!pm&&!echo)||!linked||in_escrow))||(worn&&(!jacket||!linked||in_escrow||held))||(belted&&(!medusa||!linked||in_escrow||held||worn)))return false;
        constexpr u32 stripped=CSE_ALifeObject::flCanSave|CSE_ALifeObject::flInteractive|CSE_ALifeObject::flUsefulForAI|CSE_ALifeObject::flVisibleForAI;
        if(u.entity->m_flags.get()!=(u.world_flags&~stripped))return false;
        // Same complete real private object/CSE ownership proof for every
        // unit, including a PM. Resource-specific native state is checked
        // separately; a gun may carry real loaded magazine mass and wear.
        auto& i=u.local->item();auto& o=u.local->object();const auto& e=*u.entity;
        if(i.IsQuestItem()||!i.CanTake()||!u.local->ordinary_flags()||i.is_helper_item()||i.has_any_upgrades()||i.GetDropManual()||
           o.GetScriptBinderObject()||o.getDestroy()||o.getReady()||o.is_spawned()||o.getEnabled()||o.getVisible()||o.spatial.node_ptr||
           o.physics_shell()||o.story_id()!=INVALID_STORY_ID||&i.object()!=static_cast<CPhysicsShellHolder*>(&o)||!e.s_name.c_str()||
           e.m_tClassID!=o.GetClassId()||o.cNameSect()!=e.s_name.c_str()||!e.m_upgrades.empty()||e.m_self!=&e||e.ID_Phantom!=UINT16_MAX||!e.children.empty()||
           e.m_bALifeControl||e.m_bDirectControl||e.m_bOnline||e.net_Ready||e.can_save()||e.m_alife_simulator||
           e.m_story_id!=INVALID_STORY_ID||e.m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e.m_tSpawnID!=ALife::_SPAWN_ID(-1)||e.RespawnTime||
           !e.client_data.empty()||e.m_ini_file||e.m_ini_string.size())return false;
        if(pm){
            // Exact native CWeaponPM and its real slot/magazine/condition
            // must agree with the native CSE, never the source profile alone.
            const auto actual=pm_exact(*u.local,e,u.logical);
            if(!actual||actual->kind!=u.kind||actual->id!=u.logical||actual->count!=1||
               (in_escrow&&!(actual==pending_->host_gear)))return false;
        }else if(ammo){
            const auto actual=ammo_exact(*u.local,e,u.logical);
            if(!actual||actual->kind!=u.kind||actual->id!=u.logical||!actual->count||
               (in_escrow&&!(actual==pending_->host_ammo)))return false;
        }else if(jacket){
            // Native item/CSE and exact stock protection table if actually worn;
            // live profile admission remains closed until all condition lanes are safe.
            const auto actual=jacket_exact(*u.local,e,u.logical);
            if(!actual||!jacket_recipe::owned_item(*actual)||
               (in_escrow&&pending_&&pending_->host_gear&&!(actual==pending_->host_gear)))return false;
        }else if(echo){
            const auto actual=echo_exact(*u.local,e,u.logical);
            if(!actual||!echo_recipe::item(*actual)||
               (in_escrow&&pending_&&pending_->host_gear&&!(actual==pending_->host_gear)))return false;
        }else if(medusa){
            const auto actual=medusa_exact(*u.local,e,u.logical);
            if(!actual||!medusa_recipe::item(*actual))return false;
        }else{
            auto* eat=i.cast_eatable_item();if(!eat||eat->GetMaxUses()!=1||eat->GetRemainingUses()!=1||i.GetCondition()!=1.f||
               i.Weight()!=e.m_fMass||i.Cost()!=e.m_dwCost||o.GetClassId()!=r->cls||o.cNameSect()!=r->section||
               std::strcmp(e.s_name.c_str(),r->section)||e.m_fCondition!=1.f)return false;
        }
        if(!linked)return !u.ticket&&e.ID==UINT16_MAX&&!e.owner&&e.ID_Parent==UINT16_MAX&&!o.H_Parent()&&!i.m_pInventory&&i.CurrPlace()==eItemPlaceUndefined;
        if(!u.ticket||!e.ID||e.ID==UINT16_MAX||o.ID()!=e.ID||e.owner!=&client_)return false;
        if(in_escrow)return e.ID_Parent==UINT16_MAX&&!o.H_Parent()&&!i.m_pInventory&&i.CurrPlace()==eItemPlaceUndefined;
        const auto* actual_weapon=pm?dynamic_cast<const LocalPM*>(u.local.get()):nullptr;
        if(pm&&(!actual_weapon||i.BaseSlot()!=actual_weapon->native_weapon_slot()))return false;
        const auto held_slot=actual_weapon?actual_weapon->native_weapon_slot():DETECTOR_SLOT;
        return e.ID_Parent==se_.ID&&o.H_Parent()==&actor_&&i.m_pInventory==&inv_&&
            (held?(i.CurrPlace()==eItemPlaceSlot&&i.CurrSlot()==held_slot&&inv_.GetActiveSlot()==(pm?held_slot:NO_ACTIVE_SLOT)&&inv_.ItemFromSlot(i.CurrSlot())==&i):
             worn?(i.CurrPlace()==eItemPlaceSlot&&i.CurrSlot()==OUTFIT_SLOT&&inv_.ItemFromSlot(OUTFIT_SLOT)==&i):belted?(i.CurrPlace()==eItemPlaceBelt&&inv_.m_belt.size()==1&&inv_.m_belt.front()==&i):i.CurrPlace()==eItemPlaceRuck);
    }
    // Derive independently the real held/offhand unit and outfit from the
    // native slots, not the serialized profile. No unknown slot or local
    // pointer is admitted; native unit_ok verifies each actual provider.
    std::optional<RuckLayout> stock_layout()const{
        RuckLayout layout{units_.size(),{},pending_?std::optional<std::size_t>(pending_->index):std::nullopt,{}};
        const auto active=inv_.GetActiveSlot();
        if(inv_.LastSlot()>personal::capacity||inv_.GetNextActiveSlot()!=active||inv_.GetPrevActiveSlot()!=NO_ACTIVE_SLOT||
           (active!=NO_ACTIVE_SLOT&&active!=INV_SLOT_2&&active!=INV_SLOT_3)||(active!=NO_ACTIVE_SLOT&&active>inv_.LastSlot()))return {};
        auto* pm=active!=NO_ACTIVE_SLOT?inv_.ItemFromSlot(active):nullptr;
        const auto* native=pm?dynamic_cast<const LocalPM*>(pm):nullptr;
        if(pm&&(!native||native->native_weapon_slot()!=active||pm->BaseSlot()!=active))return {};
        auto* echo=inv_.LastSlot()>=DETECTOR_SLOT?inv_.ItemFromSlot(DETECTOR_SLOT):nullptr;
        if((active!=NO_ACTIVE_SLOT&&!pm)||(pm&&echo))return {};
        auto* held=pm?pm:echo;const auto slot_id=pm?active:echo?DETECTOR_SLOT:NO_ACTIVE_SLOT;
        const auto* outfit=inv_.LastSlot()>=OUTFIT_SLOT?inv_.ItemFromSlot(OUTFIT_SLOT):nullptr;
        if(held&&outfit==held)return {};
        if(inv_.m_belt.size()>1)return {};
        const auto* belt=inv_.m_belt.empty()?nullptr:inv_.m_belt.front();
        if(belt&&(!outfit||belt==held||belt==outfit||!private_medusa_belt_rate(&actor_)))return {};
        for(u16 slot=inv_.FirstSlot();slot<=inv_.LastSlot();++slot){
            const auto* item=inv_.ItemFromSlot(slot);
            if(item&&((slot!=slot_id||item!=held)&&(slot!=OUTFIT_SLOT||item!=outfit)))return {};
        }
        for(std::size_t n=0;n<units_.size();++n){const auto& u=units_[n];
            if(u.local&&&u.local->item()==held){if(layout.held||(pm?!personal::weapon_kind(u.kind):u.kind!=personal::Kind::echo))return {};layout.held=n;}
            if(u.local&&&u.local->item()==outfit){if(layout.outfit||u.kind!=personal::Kind::jacket)return {};layout.outfit=n;}
            if(u.local&&&u.local->item()==belt){if(layout.belt||u.kind!=personal::Kind::medusa)return {};layout.belt=n;}}
        if((held&&!layout.held)||(outfit&&!layout.outfit)||(belt&&!layout.belt))return {};
        return layout.valid()?std::optional<RuckLayout>(layout):std::nullopt;
    }
    bool change_native_hand(std::size_t at,bool equip,const personal::Item& expected,const Exact& actual){
        if(!actual||pending_||!shape(se_)||at>=units_.size())return false;
        auto layout=stock_layout();auto& u=units_[at];auto* pm=dynamic_cast<LocalPM*>(u.local.get());
        if(!layout||!pm||!u.ticket||!personal::weapon_kind(u.kind)||u.logical!=expected.id||!actual(*u.entity)||
           (equip?bool(layout->held):(layout->held!=std::optional<std::size_t>(at))))return false;
        const auto row=pm_exact(*u.local,*u.entity,u.logical);if(!row||!(*row==expected))return false;
        const auto offset=layout->ruck_before(at);
        if(equip?(offset>=inv_.m_ruck.size()||inv_.m_ruck[offset]!=&u.local->item()):
            (offset>inv_.m_ruck.size()||inv_.m_ruck.capacity()<layout->all_count()))return false;
        // Real private native slot change; LocalPM checks exact stock owner,
        // slot flags and active state, and supplies a precise same-unit inverse.
        if(!pm->set_hand(inv_,*u.entity,expected,equip,layout->all_before(at),offset))return false;
        try{if(shape(se_)&&actual(*u.entity))return true;}catch(...){ }
        // If a later exact bag proof fails, return the actual same slot/item
        // to its previous state before allowing a refused operation.
        try{if(!pm->set_hand(inv_,*u.entity,expected,!equip,layout->all_before(at),offset)||!shape(se_))std::terminate();}
        catch(...){std::terminate();}
        return false;
    }
    bool change_native_echo(std::size_t at,bool equip,const personal::Item& expected,const Exact& actual){
        if(!actual||pending_||!shape(se_)||at>=units_.size())return false;
        const auto layout=stock_layout();auto& u=units_[at];auto* echo=dynamic_cast<LocalEcho*>(u.local.get());
        if(!layout||!echo||!u.ticket||u.kind!=personal::Kind::echo||u.logical!=expected.id||!actual(*u.entity)||
           (equip?bool(layout->held):(layout->held!=std::optional<std::size_t>(at))))return false;
        const auto row=echo_exact(*u.local,*u.entity,u.logical);if(!row||!(*row==expected))return false;
        const auto offset=layout->ruck_before(at);
        if(!echo->set_active(inv_,*u.entity,expected,equip,layout->all_before(at),offset))return false;
        try{if(shape(se_)&&actual(*u.entity))return true;}catch(...){}
        try{if(!echo->set_active(inv_,*u.entity,expected,!equip,layout->all_before(at),offset)||!shape(se_))std::terminate();}
        catch(...){std::terminate();}
        return false;
    }
    bool change_native_medusa_belt(std::size_t at,bool equip,const personal::Item& expected,const Exact& actual){
        if(!actual||pending_||!shape(se_)||at>=units_.size())return false;
        const auto layout=stock_layout();auto& u=units_[at];auto* medusa=dynamic_cast<LocalMedusa<CGraviArtefact>*>(u.local.get());
        if(!layout||!layout->outfit||!medusa||!u.ticket||u.kind!=personal::Kind::medusa||
           u.logical!=expected.id||!actual(*u.entity)||(equip?bool(layout->belt):(layout->belt!=std::optional<std::size_t>(at))))return false;
        const auto row=medusa_exact(*u.local,*u.entity,u.logical);if(!row||!(*row==expected))return false;
        const auto all=layout->all_before(at),ruck=layout->ruck_before(at);
        if(!medusa->set_private_belt(inv_,*u.entity,*row,equip,all,ruck))return false;
        try{if(shape(se_)&&actual(*u.entity))return true;}catch(...){}
        try{if(!medusa->set_private_belt(inv_,*u.entity,*row,!equip,all,ruck)||!shape(se_))std::terminate();}
        catch(...){std::terminate();}
        return false;
    }
    // Native slot primitive only; the verified skin transaction and complete
    // condition/wear owner must still precede any live invocation. It does
    // not permit an active outfit to enter managed_state or a public receipt.
    bool change_native_outfit(std::size_t at,bool equip,const personal::Item& expected,const Exact& actual){
        if(!actual||pending_||!shape(se_)||at>=units_.size())return false;
        const auto layout=stock_layout();auto& u=units_[at];auto* jacket=dynamic_cast<LocalJacket*>(u.local.get());
        if(!layout||layout->belt||!jacket||!u.ticket||u.kind!=personal::Kind::jacket||u.logical!=expected.id||!actual(*u.entity)||
           (equip?bool(layout->outfit):(layout->outfit!=std::optional<std::size_t>(at))))return false;
        const auto row=jacket_exact(*u.local,*u.entity,u.logical);if(!row||!(*row==expected))return false;
        const auto all=layout->all_before(at),offset=layout->ruck_before(at);
        if(!jacket->set_outfit_slot(inv_,*u.entity,expected,equip,all,offset))return false;
        try{if(shape(se_)&&actual(*u.entity))return true;}catch(...){}
        try{if(!jacket->set_outfit_slot(inv_,*u.entity,expected,!equip,all,offset)||!shape(se_))std::terminate();}
        catch(...){std::terminate();}
        return false;
    }
    std::optional<TransferReceipt> move_unit(StockRuck& target,std::size_t n,u16 keep_logical,
        const TransferScope& scope,const Exact& exact,const std::function<bool()>& current,std::optional<std::size_t> put_back={}){
        // Trusted native live callers must prove two current admitted roles,
        // same scene, full grouped save eligibility and no action/recovery
        // fence before moving the exact same object and child ticket.
        if(this==&target||&actor_==&target.actor_||&se_==&target.se_||&client_==&target.client_||
           &actor_==g_actor||&target.actor_==g_actor||!current||!exact||n>=units_.size()||!scope.owner.alive())return {};
        if(!units_[n].ticket||(!debit::supply(units_[n].kind)&&!remote_native_gift::private_passive_gear(units_[n].kind)&&!remote_native_gift::private_stock_item(units_[n].kind)))return {};
        const auto src=identity_.mark(),dst=target.identity_.mark(),chosen=units_[n].born.mark();
        const auto before_ticket=*units_[n].ticket;
        // A trusted owner proof can withdraw a participant while checking.
        // Re-read the weak births and exact ticket before any native use.
        bool proven=false;try{proven=current();}catch(...){return {};}
        if(!proven||!src.alive()||!dst.alive()||n>=units_.size()||!units_[n].born.mark().same(chosen)||
           !units_[n].ticket||!units_[n].ticket->same(before_ticket))return {};
        try{if(!capture(exact)||!target.capture(exact)||target.units_.size()>=personal::capacity)return {};}
        catch(...){return {};}

        const auto& a=actor_.Position();const auto& b=target.actor_.Position();
        for(float c:{a.x,a.y,a.z,b.x,b.y,b.z})if(!std::isfinite(c)||std::abs(c)>1000000.f)return {};
        if(a.distance_to_sqr(b)>4.f)return {};
        auto& candidate=units_[n];const auto old=candidate.logical;const auto kind=candidate.kind;
        if(!candidate.ticket||!exact(*candidate.entity)||!unit_ok(candidate,true)||
           (remote_native_gift::private_passive_gear(kind)&&std::any_of(target.units_.begin(),target.units_.end(),[kind](const Unit& u){return u.kind==kind;})))return {};
        float weight=candidate.local->item().Weight();
        for(const auto& u:target.units_)weight+=u.local->item().Weight();
        if(!std::isfinite(weight)||!std::isfinite(target.inv_.GetMaxWeight())||weight>target.inv_.GetMaxWeight())return {};
        u16 logical=keep_logical;
        const bool typed=remote_native_gift::private_stock_item(kind);
        if(typed){
            // Exact source is ONE actual carrier/box. Resolve the legal
            // recipient's free row from the same complete native bags.
            const auto prior=capture(exact),destination=target.capture(exact);
            if(!prior||!destination||!world_pickup::debit_private_stock_gift(*prior,old))return {};
            const auto selected=std::find_if(prior->items.begin(),prior->items.end(),[&](const auto& row){return row.id==old;});
            if(selected==prior->items.end()||selected->kind!=kind||!remote_native_gift::private_stock_row(*selected))return {};
            auto projected=world_pickup::project_private_stock_gift(*destination,*selected);
            if(!projected)return {};
            const auto* received=world_pickup::received_private_stock_gift(*destination,*projected,*selected);
            if(!received)return {};
            if(!logical)logical=received->id;
            else{
                // Exact reverse move restores its actual original logical
                // identity, even when a smaller free row now exists.
                if(std::any_of(destination->items.begin(),destination->items.end(),[&](const auto& row){return row.id==logical;}))return {};
                auto restore=std::find_if(projected->items.begin(),projected->items.end(),[&](const auto& row){return row.id==received->id;});
                if(restore==projected->items.end())return {};
                restore->id=logical;
                std::sort(projected->items.begin(),projected->items.end(),[](const auto& a,const auto& b){return a.id<b.id;});
                if(!pending_inventory::managed_checkpoint_state(*projected))return {};
            }
        }
        if(!logical){
            for(const auto& u:target.units_)if(u.kind==kind){logical=u.logical;break;}
            // At most 64 items are carried; there is always a free small
            // profile ID. This is not a native server ID.
            if(!logical)for(u16 i=1;i<=personal::capacity+1;++i){
                if(std::none_of(target.units_.begin(),target.units_.end(),[i](const Unit& u){return u.logical==i;})){logical=i;break;}
            }
        }
        if(!logical||std::any_of(target.units_.begin(),target.units_.end(),[&](const Unit& u){return u.logical==logical&&(typed||u.kind!=kind);}))return {};
        auto at=static_cast<std::size_t>(std::upper_bound(target.units_.begin(),target.units_.end(),logical,
            [](u16 id,const Unit& u){return id<u.logical;})-target.units_.begin());
        if(put_back){
            const auto first=static_cast<std::size_t>(std::lower_bound(target.units_.begin(),target.units_.end(),logical,
                [](const Unit& u,u16 id){return u.logical<id;})-target.units_.begin());
            if(*put_back<first||*put_back>at)return {};
            at=*put_back;
        }
        const auto size=target.units_.size()+1;
        // Reserve all possible growth BEFORE the one-way ownership change.
        // On failed allocations no item, ticket or parent has changed.
        try{target.units_.reserve(size);target.inv_.m_all.reserve(size);target.inv_.m_ruck.reserve(size);target.se_.children.reserve(size);}
        catch(...){return {};}
        if(!scope.owner.alive()||!shape(se_)||!target.shape(target.se_)||!exact(*candidate.entity))return {};
        const auto source_layout=stock_layout(),target_layout=target.stock_layout();
        if(!source_layout||!target_layout||source_layout->held==n||source_layout->outfit==n||source_layout->belt==n||source_layout->escrow==n)return {};
        // LocalJacket carries its own logical ID (unlike ordinary supplies
        // and passive artefacts). Precheck the same physical row before
        // moving the ticket; rekey only this metadata with the no-fail
        // owning-vector edits, including a reverse move.
        auto* jacket=kind==personal::Kind::jacket?dynamic_cast<LocalJacket*>(candidate.local.get()):nullptr;
        try{if(kind==personal::Kind::jacket&&(!jacket||jacket->row_.id!=old||!jacket->wear_capture_ready()||
           !jacket->exact(*candidate.entity,old)))return {};}catch(...){return {};}
        auto* pm=personal::weapon_kind(kind)?dynamic_cast<LocalPM*>(candidate.local.get()):nullptr;
        try{
            if(personal::weapon_kind(kind)&&(!pm||pm->equipped_native()||!pm_exact(*pm,*candidate.entity,old)))return {};
            if(personal::ammo_kind(kind)&&!ammo_exact(*candidate.local,*candidate.entity,old))return {};
        }catch(...){return {};}
        const auto source_ruck=source_layout->ruck_before(n),target_ruck=target_layout->ruck_before(at);
        const auto native=candidate.entity->ID;const auto unit=candidate.born.mark();
        auto ticket=scope.gate.move_child(scope.owner,
            {scope.source,se_.ID,static_cast<CSE_Abstract*>(&se_),static_cast<IClient*>(&client_)},
            {scope.target,target.se_.ID,static_cast<CSE_Abstract*>(&target.se_),static_cast<IClient*>(&target.client_)},
            *candidate.ticket,native,static_cast<const CSE_Abstract*>(candidate.entity.get()),unit);
        if(!ticket)return {}; // no post-move callback, allocation or script
        static_assert(std::is_nothrow_move_constructible_v<Unit>&&std::is_nothrow_move_assignable_v<Unit>);
        auto moved=std::move(candidate);units_.erase(units_.begin()+n);
        inv_.m_all.erase(inv_.m_all.begin()+n);inv_.m_ruck.erase(inv_.m_ruck.begin()+source_ruck);se_.children.erase(se_.children.begin()+n);
        auto& item=moved.local->item();auto& entity=*moved.entity;
        if(jacket)jacket->row_.id=logical;
        if(pm)pm->rekey_after_private_gift(logical);
        moved.logical=logical;moved.ticket=*ticket;moved.local->parent(&target.actor_);
        item.m_pInventory=&target.inv_;entity.owner=&target.client_;entity.ID_Parent=target.se_.ID;
        target.inv_.m_all.insert(target.inv_.m_all.begin()+at,&item);target.inv_.m_ruck.insert(target.inv_.m_ruck.begin()+target_ruck,&item);
        target.se_.children.insert(target.se_.children.begin()+at,native);target.units_.insert(target.units_.begin()+at,std::move(moved));
        inv_.CalcTotalWeight();inv_.InvalidateState();target.inv_.CalcTotalWeight();target.inv_.InvalidateState();
        if(!shape(se_)||!target.shape(target.se_))std::terminate(); // impossible after the prechecked synchronous pointer edits
        return TransferReceipt(src,dst,unit,*ticket,old,logical,native,n);
    }
public:
    // Only native trusted host code may choose a carried supply by its
    // *logical* row. Failure leaves both memberships and their Gate tickets
    // unchanged. The stock CSE and game-object pointer/ID never leave custody.
    std::optional<TransferReceipt> transfer_one(StockRuck& to,u16 logical,personal::Kind kind,
        const TransferScope& scope,const Exact& exact,const std::function<bool()>& current){
        if(!debit::supply(kind)&&!remote_native_gift::private_passive_gear(kind)&&!remote_native_gift::private_stock_item(kind))return {};
        auto it=std::find_if(units_.begin(),units_.end(),[&](const Unit& u){return u.logical==logical&&u.kind==kind;});
        return it==units_.end()?std::nullopt:move_unit(to,it-units_.begin(),0,scope,exact,current);
    }
    // A precise inverse moves THAT actual unit, not an arbitrary matching
    // item from a stack. Returning it generates a new ownership ticket. An
    // ABA/reused ID or already-consumed receipt cannot replay the move.
    bool return_exact(StockRuck& original,const TransferReceipt& receipt,const TransferScope& scope,
        const Exact& exact,const std::function<bool()>& current){
        if(!original.identity_.mark().same(receipt.source_)||!identity_.mark().same(receipt.target_))return false;
        auto it=std::find_if(units_.begin(),units_.end(),[&](const Unit& u){return u.entity&&u.local&&u.ticket&&
            u.ticket->same(receipt.ticket_)&&u.born.mark().same(receipt.unit_)&&u.entity->ID==receipt.native_&&u.logical==receipt.destination_;});
        return it!=units_.end()&&bool(move_unit(original,it-units_.begin(),receipt.original_,scope,exact,current,receipt.original_index_));
    }
    StockRuck(CActor& a,CSE_ALifeCreatureActor& se,xrClientData& c,u32& money):actor_(a),inv_(a.inventory()),se_(se),client_(c),money_(money){}
    StockRuck(const StockRuck&)=delete;StockRuck& operator=(const StockRuck&)=delete;
    ~StockRuck(){if(attached_)std::terminate();}
    // Minimize intervals during which native fields are linked. Allocate local
    // resources, child slots and all vectors before publishing any ownership.
    bool prepare(const personal::State& s){
        if(attached_||!units_.empty()||!managed_state_ok(s)||!shape_empty()||se_.owner!=&client_||client_.owner!=&se_||
           actor_.ID()!=se_.ID||actor_.ID()==0||actor_.ID()==UINT16_MAX||&actor_==g_actor)return false;
        source_=s;std::vector<Unit> next;unsigned n=0;float weight=0;
        for(const auto& row:s.items)n+=pending_inventory::managed_unit_count(row);
        next.reserve(n);inv_.m_ruck.reserve(n);inv_.m_all.reserve(n);se_.children.reserve(n);
        for(const auto& row:s.items){
            const bool pm=personal::weapon_kind(row.kind),ammo=personal::ammo_kind(row.kind),jacket=row.kind==personal::Kind::jacket,echo=row.kind==personal::Kind::echo,medusa=row.kind==personal::Kind::medusa;
            const auto r=resident_inventory::NativeSupply::private_recipe(row.kind);
            if(pm?row.count!=1:ammo?!ammo_recipe::item(row):jacket?!jacket_recipe::owned_item(row):echo?!echo_recipe::item(row):medusa?!medusa_recipe::item(row):!r)return false;
            for(unsigned k=0;k<pending_inventory::managed_unit_count(row);++k){
                std::unique_ptr<LocalUnit> local;EntityOwner e;
                if(pm){
                    local=create_pm_local(row);if(!local)return false;
                    e.reset(create_pm_entity(row)); // native PM factory initializes magazine/condition once
                    if(!e)return false;
                }else if(ammo){
                    local=create_ammo_local(row);if(!local)return false;
                    e.reset(create_ammo_entity(row));if(!e)return false;
                }else if(jacket){
                    local=create_jacket_local(row);if(!local)return false;
                    e.reset(create_jacket_entity(row));if(!e)return false;
                }else if(echo){
                    local=create_echo_local(row);if(!local)return false;
                    e.reset(create_echo_entity(row));if(!e)return false;
                }else if(medusa){
                    local=create_medusa_local(row);if(!local)return false;
                    e.reset(create_medusa_entity(row));if(!e)return false;
                }else {
                    local=create_local(*r);if(!local)return false;
                    e.reset(xr_new<CSE_ALifeItem>(r->section));if(!e)return false;e->init();
                }
                e->State.position=e->o_Position;const auto flags=e->m_flags.get();e->m_wVersion=SPAWN_VERSION;e->m_bALifeControl=false;e->m_bDirectControl=false;
                e->m_flags.set(e->flCanSave|e->flInteractive|e->flUsefulForAI|e->flVisibleForAI,false);
                e->s_flags.set(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM,false);
                next.push_back({row.kind,row.id,std::move(local),std::move(e),{},{},flags});
                if(!unit_ok(next.back(),false))return false;
                if(pm){const auto restored=pm_exact(*next.back().local,*next.back().entity,row.id);if(!restored||!(*restored==row))return false;}
                if(ammo){const auto restored=ammo_exact(*next.back().local,*next.back().entity,row.id);if(!restored||!(*restored==row))return false;}
                if(jacket){const auto restored=jacket_exact(*next.back().local,*next.back().entity,row.id);if(!restored||!(*restored==row))return false;}
                if(echo){const auto restored=echo_exact(*next.back().local,*next.back().entity,row.id);if(!restored||!(*restored==row))return false;}
                if(medusa){const auto restored=medusa_exact(*next.back().local,*next.back().entity,row.id);if(!restored||!(*restored==row))return false;}
                weight+=next.back().local->item().Weight();
            }
        }
        if(!std::isfinite(weight)||!std::isfinite(inv_.GetMaxWeight())||weight>inv_.GetMaxWeight())return false;
        units_=std::move(next);return true;
    }
    static bool managed_state_ok(const personal::State& s){return pending_inventory::managed_state(s);}
    bool bind_wound_capture(WoundCapture read){
        if(!attached_||wound_capture_||!read)return false;
        wound_capture_=std::move(read);return true;
    }
    bool bind_metabolism_capture(MetabolismCapture read){
        if(!attached_||!wound_capture_||metabolism_capture_||!read)return false;
        metabolism_capture_=std::move(read);return true;
    }
    bool bind_psy_capture(PsyCapture read){
        if(!attached_||!metabolism_capture_||psy_capture_||!read)return false;
        psy_capture_=std::move(read);return true;
    }
    bool bind_survival_capture(SurvivalCapture read){
        if(!attached_||!psy_capture_||survival_capture_||!read)return false;
        survival_capture_=std::move(read);return true;
    }
    bool bind_medusa_clock(const std::optional<managed_medusa_belt::Clock>& restored){
        if(!attached_||medusa_clock_bound_||(restored&&!managed_medusa_belt::valid(*restored))||!shape(se_))return false;
        medusa_clock_=restored;medusa_clock_bound_=true;return true;
    }
    struct MedusaTick {
        std::optional<managed_medusa_belt::Clock> before,next;
        std::uint16_t belt{};float due{};
    };
    // This exact stock bag/custody owns the only per-role radiation pulse.
    // Preview changes neither the real local slot nor the saved clock.
    std::optional<MedusaTick> plan_medusa_tick(float seconds,unsigned sleep_hours=0)const{
        if(!medusa_clock_bound_||!shape(se_))return {};
        const auto layout=stock_layout();if(!layout)return {};
        const auto belt=layout->belt?units_[*layout->belt].logical:0u;
        if(!medusa_clock_)return belt?std::nullopt:std::optional<MedusaTick>{MedusaTick{}};
        const auto rate=private_medusa_belt_rate(&actor_);if(!rate)return {};
        const auto tick=sleep_hours?managed_medusa_belt::advance_sleep(*medusa_clock_,seconds,sleep_hours,*rate):
            managed_medusa_belt::advance(*medusa_clock_,seconds,*rate);if(!tick)return {};
        return MedusaTick{medusa_clock_,tick->next,u16(belt),tick->due};
    }
    bool commit_medusa_tick(const MedusaTick& tick){
        if(!medusa_clock_bound_||medusa_clock_!=tick.before||!shape(se_)||(tick.next&&!managed_medusa_belt::valid(*tick.next)))return false;
        const auto layout=stock_layout();if(!layout||(layout->belt?units_[*layout->belt].logical:0u)!=tick.belt)return false;
        medusa_clock_=tick.next;return true;
    }
    // A logical belt identity comes from the actual same-owner protected
    // stock child and its valid native V13 radiation clock, never a request.
    std::optional<u16> exact_active_medusa_belt()const noexcept{
        try{
        if(!medusa_clock_bound_||!medusa_clock_||!managed_medusa_belt::valid(*medusa_clock_)||!shape(se_))return {};
        const auto layout=stock_layout();const auto rate=private_medusa_belt_rate(&actor_);
        if(!layout||!layout->belt||!rate||*rate!=managed_medusa_belt::stock_rate)return {};
        const auto logical=units_[*layout->belt].logical;
        return logical?std::optional<u16>{logical}:std::nullopt;
        }catch(...){return {};}
    }
    bool medusa_clock_known()const noexcept{return medusa_clock_.has_value();}
    std::optional<std::optional<managed_medusa_belt::Clock>> capture_medusa_clock()const{
        if(!medusa_clock_bound_||!shape(se_)||(medusa_clock_&&!managed_medusa_belt::valid(*medusa_clock_)))return {};
        return std::optional<std::optional<managed_medusa_belt::Clock>>(std::in_place,medusa_clock_);
    }
    bool medusa_delta_pending()const noexcept{return medusa_clock_&&medusa_clock_->pending_bits!=0;}
    // Readiness from this exact installed private child, not section or
    // possession alone. The real bounded stock grid is rechecked at commit.
    bool can_change_medusa_belt(const personal::State& before,bool equip,const Exact& actual,const Own& owned){
        if(!actual||!owned||!medusa_clock_bound_||!before.native_worn||!before.wounds||!before.metabolism||
           !before.psy_health_bits||before.detector||!pending_inventory::managed_worn_checkpoint_state(before)||
           !shape(se_)||(equip?before.belt!=0:before.belt==0)||pending_)return false;
        const auto current=capture(actual);if(!current||!(*current==before))return false;
        const auto row=std::find_if(before.items.begin(),before.items.end(),[](const auto& item){return item.kind==personal::Kind::medusa;});
        if(row==before.items.end()||(!equip&&before.belt!=row->id))return false;
        const auto it=std::find_if(units_.begin(),units_.end(),[&](const auto& unit){return unit.logical==row->id&&unit.kind==personal::Kind::medusa;});
        if(it==units_.end()||!it->ticket||!owned(*it->entity,*it->ticket,it->born.mark())||!actual(*it->entity))return false;
        auto* local=dynamic_cast<LocalMedusa<CGraviArtefact>*>(it->local.get());
        return local&&local->belt_owner(actor_)&&local->belt_logical()==before.belt&&
            local->exact(*it->entity,row->id)==std::optional<personal::Item>(*row);
    }
    managed_supply::reload::Outcome set_medusa_belt(const personal::State& before,bool equip,const Exact& actual,const Own& owned){
        using S=managed_supply::reload::Status;
        if(!actual||!owned||!medusa_clock_bound_||!before.native_worn||!before.wounds||!before.metabolism||
           !before.psy_health_bits||before.detector||!pending_inventory::managed_worn_checkpoint_state(before)||
           !shape(se_)||(equip?before.belt!=0:before.belt==0))return {S::denied,before};
        const auto current=capture(actual);if(!current||!(*current==before))return {S::denied,before};
        const auto row=std::find_if(before.items.begin(),before.items.end(),[](const auto& item){return item.kind==personal::Kind::medusa;});
        if(row==before.items.end()||(!equip&&before.belt!=row->id))return {S::denied,before};
        const auto it=std::find_if(units_.begin(),units_.end(),[&](const auto& unit){return unit.logical==row->id&&unit.kind==personal::Kind::medusa;});
        if(it==units_.end()||!it->ticket||!owned(*it->entity,*it->ticket,it->born.mark()))return {S::denied,before};
        const auto at=std::size_t(it-units_.begin());const auto prior=medusa_clock_;
        if(!change_native_medusa_belt(at,equip,*row,actual))return {S::denied,before};
        if(equip&&!medusa_clock_)medusa_clock_=managed_medusa_belt::Clock{};
        auto expected=before;expected.belt=equip?row->id:0;expected.medusa_clock=medusa_clock_;
        const auto after=capture(actual);
        if(after&&*after==expected&&owned(*it->entity,*it->ticket,it->born.mark()))return {S::applied,after};
        medusa_clock_=prior;
        if(!change_native_medusa_belt(at,!equip,*row,actual)||!(capture(actual)==std::optional<personal::State>(before)))return {S::recovery,{}};
        return {S::denied,before};
    }

    bool bind_worn_capture(WornCapture read){
        if(!attached_||!survival_capture_||worn_capture_||!read)return false;
        worn_capture_=std::move(read);return true;
    }
    bool link(const Assign& put,const Remove& remove,const Exact& actual={}){
        if(!shape_empty()||attached_||!put||!remove||!managed_state_ok(source_)||((source_.hand||source_.detector)&&!actual))return false;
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
        money_=*source_.money;se_.m_dwMoney=money_;inv_.CalcTotalWeight();inv_.InvalidateState();attached_=true;
        if(source_.hand){
            const auto unit=std::find_if(units_.begin(),units_.end(),[&](const Unit& u){return personal::weapon_kind(u.kind)&&u.logical==source_.hand;});
            const auto row=std::find_if(source_.items.begin(),source_.items.end(),[&](const personal::Item& i){return personal::weapon_kind(i.kind)&&i.id==source_.hand;});
            bool equipped=false;
            try{equipped=unit!=units_.end()&&row!=source_.items.end()&&change_native_hand(unit-units_.begin(),true,*row,actual);}catch(...){ }
            if(!equipped){
                // No partially attached restore ever leaves prepare/link.
                // Only the same exact native child inverse may undo it.
                if(!unlink(remove,actual))std::terminate();return false;
            }
        }
        if(source_.detector){
            const auto unit=std::find_if(units_.begin(),units_.end(),[&](const Unit& u){return u.kind==personal::Kind::echo&&u.logical==source_.detector;});
            const auto row=std::find_if(source_.items.begin(),source_.items.end(),[&](const auto& i){return i.kind==personal::Kind::echo&&i.id==source_.detector;});
            bool equipped=false;
            try{equipped=unit!=units_.end()&&row!=source_.items.end()&&change_native_echo(unit-units_.begin(),true,*row,actual);}catch(...){}
            if(!equipped){if(!unlink(remove,actual))std::terminate();return false;}
        }
        return true;
    }
    bool shape(const CSE_ALifeCreatureActor& row)const{
        if(pending_&&(pending_->index>=units_.size()||!pending_->transaction.mark().alive()))return false;
        const auto layout=stock_layout();if(!layout)return false;
        if(!attached_||&row!=&se_||settings_!=pSettings||row.owner!=&client_||client_.owner!=&row||se_.m_dwMoney!=money_||
           actor_.get_money()!=money_||inv_.GetOwner()!=static_cast<const CInventoryOwner*>(&actor_)||actor_.ID()!=se_.ID||
           inv_.m_all.size()!=layout->all_count()||inv_.m_ruck.size()!=layout->ruck_count()||row.children.size()!=layout->all_count()||inv_.m_belt.size()!=unsigned(bool(layout->belt))||!inv_.m_activ_last_items.empty())return false;
        for(std::size_t n=0;n<units_.size();++n){
            const auto& u=units_[n];const bool outside=layout->escrow&&*layout->escrow==n,held=layout->held&&*layout->held==n,worn=layout->outfit&&*layout->outfit==n,belted=layout->belt&&*layout->belt==n;
            if(!unit_ok(u,true,outside,held,worn,belted))return false;
            if(outside)continue;
            const auto k=layout->all_before(n),r=layout->ruck_before(n);
            if(inv_.m_all[k]!=&u.local->item()||se_.children[k]!=u.entity->ID||(!held&&!worn&&!belted&&inv_.m_ruck[r]!=&u.local->item()))return false;
        }
        return true;
    }
    bool local_shape(const CActor& a)const{return &a==&actor_&&shape(se_);}
    // Checkout removes exactly one *existing* unit of a logical stack. The
    // entry stays privately owned and Gate-filtered while both sides prepare.
    // There is NO world representation, durable debit or observer event yet.
private:
    std::optional<personal::Item> exact_host_gear(const Unit& u)const{
        if(personal::weapon_kind(u.kind)){
            const auto* local=dynamic_cast<const LocalPM*>(u.local.get());
            if(!local||local->equipped_native())return {};
            return pm_exact(*u.local,*u.entity,u.logical);
        }
        if(u.kind==personal::Kind::jacket){
            const auto* local=dynamic_cast<const LocalJacket*>(u.local.get());
            if(!local||!local->wear_capture_ready())return {};
            return jacket_exact(*u.local,*u.entity,u.logical);
        }
        if(u.kind==personal::Kind::echo)return echo_exact(*u.local,*u.entity,u.logical);
        return {};
    }
    std::optional<Withdrawal> checkout_world(u16 logical,personal::Kind kind,const Exact& actual,bool passive_world,
            const std::optional<personal::Item>& host_ammo={},const std::optional<personal::Item>& host_gear={}){
        if(pending_||!logical||(!debit::supply(kind)&&!(passive_world&&(kind==personal::Kind::jacket||kind==personal::Kind::echo))&&
               !host_ammo&&!host_gear)||!actual||!shape(se_))return {};
        if(host_ammo&&(!remote_native_gift::public_ammo_row(*host_ammo)||host_ammo->id!=logical||host_ammo->kind!=kind||passive_world||host_gear))return {};
        if(host_gear&&(!remote_native_gift::public_equipment_row(*host_gear)||host_gear->id!=logical||host_gear->kind!=kind||passive_world))return {};
        const auto found=std::find_if(units_.begin(),units_.end(),[&](const Unit& u){return u.logical==logical&&u.kind==kind;});
        if(found==units_.end()||!actual(*found->entity)||
           (host_ammo&&!(ammo_exact(*found->local,*found->entity,logical)==host_ammo))||
           (host_gear&&!(exact_host_gear(*found)==host_gear)))return {};
        const auto n=std::size_t(found-units_.begin());auto& item=found->local->item();
        const auto layout=stock_layout();if(!layout||layout->held==n||layout->outfit==n||layout->belt==n)return {};const auto ruck_at=layout->ruck_before(n);
        pending_.emplace(Pending{n,{},host_ammo,host_gear}); // allocate the new one-shot generation before relinquishing custody
        inv_.m_all.erase(inv_.m_all.begin()+n);inv_.m_ruck.erase(inv_.m_ruck.begin()+ruck_at);se_.children.erase(se_.children.begin()+n);
        found->local->parent(nullptr);item.m_pInventory=nullptr;item.m_ItemCurrPlace.type=eItemPlaceUndefined;found->entity->ID_Parent=UINT16_MAX;
        inv_.CalcTotalWeight();inv_.InvalidateState();
        return Withdrawal(pending_->transaction.mark(),found->born.mark());
    }
public:
    std::optional<Withdrawal> begin_withdrawal(u16 logical,personal::Kind kind,const Exact& actual){
        if(!debit::supply(kind))return {}; // never grant generic equipment escrow/transfer
        return checkout_world(logical,kind,actual,false);
    }
    std::optional<Withdrawal> begin_host_ammo_withdrawal(const personal::Item& row,const Exact& actual){
        if(!remote_native_gift::public_ammo_row(row))return {};
        return checkout_world(row.id,row.kind,actual,false,row);
    }
    std::optional<Withdrawal> begin_host_gear_withdrawal(const personal::Item& row,const Exact& actual){
        if(!remote_native_gift::public_equipment_row(row))return {};
        return checkout_world(row.id,row.kind,actual,false,{},row);
    }
    // Host-bound conversion paid exactly once, only after the actual
    // original public actor0 supply has settled. The private stock unit was
    // already removed from both owner lists in begin_withdrawal; native
    // child ticket and exact same escrow birth must still be held here.
    bool host_supply_escrow_matches(const Withdrawal& receipt,u16 logical,personal::Kind kind,const lifetime::Mark& born,
        const Exact& actual,const Own& owned)const{
        if(!pending_||pending_->host_ammo||pending_->host_gear||!logical||!born.alive()||!actual||!owned||!shape(se_)||
           !pending_->transaction.mark().same(receipt.transaction_)||pending_->index>=units_.size())return false;
        const auto& u=units_[pending_->index];
        return debit::supply(kind)&&u.kind==kind&&u.logical==logical&&u.born.mark().same(receipt.unit_)&&u.born.mark().same(born)&&
            u.ticket&&u.entity&&u.entity->owner==&client_&&u.entity->ID_Parent==UINT16_MAX&&actual(*u.entity)&&
            owned(*u.entity,*u.ticket,u.born.mark());
    }
    // A public CoP factory birth is a physically different CSE from the
    // protected private original. Never retire an item by the public ID or
    // mistake direct promotion of the same object for the two-owner escrow.
    bool distinct_public_supply(const Withdrawal& receipt,u16 logical,personal::Kind kind,const lifetime::Mark& born,
        const world_drop::Key& key,const Exact& actual,const Own& owned)const{
        if(!world_drop::valid(key)||key.kind!=kind||!key.birth.same(born)||!key.bag.same(identity_.mark())||
           !host_supply_escrow_matches(receipt,logical,kind,born,actual,owned))return false;
        const auto& u=units_[pending_->index];
        return u.entity->ID!=key.id&&static_cast<const CSE_Abstract*>(u.entity.get())!=key.entity;
    }
    bool distinct_public_gear(const Withdrawal& receipt,const personal::Item& row,const lifetime::Mark& born,
        const world_drop::Key& key,const Exact& actual,const Own& owned)const{
        if(!world_drop::public_passive_gear(row)||!world_drop::valid(key)||key.kind!=row.kind||!key.birth.same(born)||
           !key.bag.same(identity_.mark())||!host_gear_escrow_matches(receipt,row,born,actual,owned))return false;
        const auto& u=units_[pending_->index];
        return u.entity->ID!=key.id&&static_cast<const CSE_Abstract*>(u.entity.get())!=key.entity;
    }
    bool host_ammo_escrow_matches(const Withdrawal& receipt,const personal::Item& row,const lifetime::Mark& born,
        const Exact& actual,const Own& owned)const{
        if(!pending_||pending_->host_gear||!remote_native_gift::public_ammo_row(row)||!(pending_->host_ammo==std::optional<personal::Item>{row})||
           !born.alive()||!actual||!owned||!shape(se_)||
           !pending_->transaction.mark().same(receipt.transaction_)||pending_->index>=units_.size())return false;
        const auto& u=units_[pending_->index];
        return u.kind==row.kind&&u.logical==row.id&&u.born.mark().same(receipt.unit_)&&u.born.mark().same(born)&&
            u.ticket&&u.entity&&u.entity->owner==&client_&&u.entity->ID_Parent==UINT16_MAX&&actual(*u.entity)&&
            owned(*u.entity,*u.ticket,u.born.mark())&&ammo_exact(*u.local,*u.entity,row.id)==pending_->host_ammo;
    }
bool host_gear_escrow_matches(const Withdrawal& receipt,const personal::Item& row,const lifetime::Mark& born,
        const Exact& actual,const Own& owned)const{
        if(!pending_||pending_->host_ammo||!remote_native_gift::public_equipment_row(row)||!(pending_->host_gear==std::optional<personal::Item>{row})||
           !born.alive()||!actual||!owned||!shape(se_)||
           !pending_->transaction.mark().same(receipt.transaction_)||pending_->index>=units_.size())return false;
        const auto& u=units_[pending_->index];
        return u.kind==row.kind&&u.logical==row.id&&u.born.mark().same(receipt.unit_)&&u.born.mark().same(born)&&
            u.ticket&&u.entity&&u.entity->owner==&client_&&u.entity->ID_Parent==UINT16_MAX&&actual(*u.entity)&&
            owned(*u.entity,*u.ticket,u.born.mark())&&exact_host_gear(u)==pending_->host_gear;
    }
private:
    // Only the exact public credit escrow verifiers may retire this child.
    bool commit_host_escrow_unit(const Remove& remove){
        const auto n=pending_->index;auto& u=units_[n];auto& e=*u.entity;
        // Already in private escrow: no Take, Drop, script, new native
        // supply, arbitrary ID or restoration to the carried inventory.
        e.owner=nullptr;
        try{if(!remove(e,*u.ticket))std::terminate();}catch(...){std::terminate();}
        u.ticket.reset();u.born.retire();u.local->object().setID(UINT16_MAX);
        pending_.reset();units_.erase(units_.begin()+n);
        return shape(se_);
    }
public:
    bool commit_host_supply_escrow(const Withdrawal& receipt,u16 logical,personal::Kind kind,const lifetime::Mark& born,
        const Exact& actual,const Own& owned,const Remove& remove){
        return remove&&host_supply_escrow_matches(receipt,logical,kind,born,actual,owned)&&commit_host_escrow_unit(remove);
    }
    bool commit_host_ammo_escrow(const Withdrawal& receipt,const personal::Item& row,const lifetime::Mark& born,
        const Exact& actual,const Own& owned,const Remove& remove){
        return remove&&host_ammo_escrow_matches(receipt,row,born,actual,owned)&&commit_host_escrow_unit(remove);
    }
    bool commit_host_gear_escrow(const Withdrawal& receipt,const personal::Item& row,const lifetime::Mark& born,
        const Exact& actual,const Own& owned,const Remove& remove){
        return remove&&host_gear_escrow_matches(receipt,row,born,actual,owned)&&commit_host_escrow_unit(remove);
    }
    bool restore_withdrawal(const Withdrawal& receipt,const Exact& actual){
        if(!pending_||!pending_->transaction.mark().same(receipt.transaction_)||!actual||!shape(se_))return false;
        const auto n=pending_->index;auto& u=units_[n];auto& item=u.local->item();
        if(!u.born.mark().same(receipt.unit_)||!actual(*u.entity)||inv_.m_all.capacity()<units_.size()||
           inv_.m_ruck.capacity()<units_.size()||se_.children.capacity()<units_.size())return false;
        const auto layout=stock_layout();if(!layout)return false;const auto ruck_at=layout->ruck_before(n);
        // Exact inverse, retaining native ID, life, pointer, count, order and
        // origin. Erasing above preserves vector capacity, no allocations here.
        u.local->parent(&actor_);item.m_pInventory=&inv_;item.m_ItemCurrPlace.type=eItemPlaceRuck;u.entity->ID_Parent=se_.ID;
        inv_.m_all.insert(inv_.m_all.begin()+n,&item);inv_.m_ruck.insert(inv_.m_ruck.begin()+ruck_at,&item);se_.children.insert(se_.children.begin()+n,u.entity->ID);
        pending_.reset();inv_.CalcTotalWeight();inv_.InvalidateState();return true;
    }
    // Price quoted from a reborrowed complete private native inventory.
    // Use the original unmodded base item cost, never its loaded magazine
    // value, peer claim, display permille or a reconstructed stock child.
    std::optional<native_repair::Quote> repair_quote(const personal::State& prior,double discount,native_repair::Provider provider,const Exact& actual,const Own& owned)const{
        if(!prior.money||prior.detector||bool(prior.outfit)!=bool(prior.native_worn)||
           (prior.belt&&(!prior.native_worn||!prior.medusa_clock))||!actual||!owned||pending_||!shape(se_)||
           &actor_==g_actor||!pSettings)return {};
        const auto* character=actor_.SpecificCharacter().get_sd();
        if(!character||!character->IsLoaded()||actor_.InfinitiveMoney())return {};
        const auto sampled=capture(actual);if(!sampled||!(*sampled==prior))return {};
        for(const auto& u:units_)if(!u.entity||!u.ticket||!actual(*u.entity)||!owned(*u.entity,*u.ticket,u.born.mark()))return {};
        const auto layout=stock_layout();if(!layout)return {};
        for(const auto& row:prior.items){
            if(!native_repair::supported(row))continue;
            const auto at=std::find_if(units_.begin(),units_.end(),[&](const auto& u){return u.logical==row.id&&u.kind==row.kind;});
            if(at==units_.end()||!at->local||!at->entity)return {};
            const auto index=std::size_t(at-units_.begin());
            const bool held=prior.hand==row.id,worn=prior.outfit==row.id,active=held||worn;
            if((layout->held==index)!=held||(layout->outfit==index)!=worn||layout->belt==index)return {};
            auto& item=at->local->item();auto& obj=at->local->object();
            const auto* section=obj.cNameSect().c_str();
            // stock_layout and capture already prove exact native slot
            // objects. Recheck the selected cell's native placement, not
            // a fake unequip or transfer to a temporary repair inventory.
            if(item.m_pInventory!=&inv_||item.CurrPlace()!=(active?eItemPlaceSlot:eItemPlaceRuck)||obj.H_Parent()!=&actor_||at->entity->ID_Parent!=se_.ID||
               std::count(inv_.m_ruck.begin(),inv_.m_ruck.end(),&item)!=(active?0:1)||!item.IsUsingCondition()||item.IsQuestItem()||item.has_any_upgrades()||
               !section||!pSettings->section_exist(section)||!pSettings->line_exist(section,"cost")||
               personal::condition_word(item.GetCondition())!=row.condition_bits||personal::condition_word(at->entity->m_fCondition)!=row.condition_bits)return {};
            const auto cost=pSettings->r_u32(section,"cost");
            if(cost!=item.CInventoryItem::Cost()||cost!=at->entity->m_dwCost)return {};
            const auto price=native_repair::price(cost,*row.condition_bits,discount,provider);if(!price||*price>*prior.money)continue;
            const native_repair::Quote quote{row.id,*row.condition_bits,*price,*prior.money,provider,discount==0.};
            if(native_repair::project(prior,quote))return quote;
        }
        return {};
    }
    reload::Outcome repair_passive(const personal::State& prior,const native_repair::Quote& quote,double discount,const Exact& actual,const Own& owned){
        using S=reload::Status;
        const auto current=repair_quote(prior,discount,quote.provider,actual,owned);
        if(!current||!(*current==quote))return {S::denied,prior};
        auto next=native_repair::project(prior,quote);if(!next)return {S::denied,prior};
        const auto old=std::find_if(prior.items.begin(),prior.items.end(),[&](const auto& row){return row.id==quote.logical;});
        const auto target=std::find_if(next->items.begin(),next->items.end(),[&](const auto& row){return row.id==quote.logical;});
        auto unit=std::find_if(units_.begin(),units_.end(),[&](const auto& u){return u.logical==quote.logical;});
        if(old==prior.items.end()||target==next->items.end()||unit==units_.end()||!unit->ticket||
           !owned(*unit->entity,*unit->ticket,unit->born.mark()))return {S::denied,prior};
        const auto condition=[&](const personal::Item& from,const personal::Item& to){
            if(auto* pm=dynamic_cast<LocalPM*>(unit->local.get()))return pm->set_repair_condition(*unit->entity,from,to);
            auto* jacket=dynamic_cast<LocalJacket*>(unit->local.get());
            const auto wear=personal::condition_float(to),original=personal::condition_float(from);
            if(!jacket||!wear||!original||bool(jacket->worn_entity_)!=(prior.outfit==from.id)||
               (jacket->worn_entity_&&jacket->worn_entity_!=unit->entity.get())||
               !jacket->wear_capture_ready()||!(jacket->row_==from)||!jacket->exact(*unit->entity,from.id))return false;
            auto projected=from;if(!personal::exact_jacket_condition(projected,*wear)||!(projected==to))return false;
            jacket->SetCondition(*wear);unit->entity->m_fCondition=jacket->GetCondition();jacket->row_=to;
            try{const auto row=jacket->exact(*unit->entity,to.id);if(row&&*row==to)return true;}catch(...){}
            jacket->SetCondition(*original);unit->entity->m_fCondition=jacket->GetCondition();jacket->row_=from;return false;
        };
        // One genuine original repair condition mutation and stock local
        // finite-money setter, without GE_MONEY to the quarantined actor.
        // No NPC/host wallet or item is ever moved, minted or consumed.
        if(!condition(*old,*target)){
            const auto still=capture(actual);return still&&*still==prior?reload::Outcome{S::denied,prior}:reload::Outcome{S::recovery,{}};
        }
        actor_.set_money(*next->money,false);se_.m_dwMoney=money_;
        try{const auto after=capture(actual);if(after&&*after==*next)return {S::applied,*after};}catch(...){}
        // Exact inverse if a real postimage cannot be proved. The caller
        // fences checkpoint/retry when either physical side is unresolved.
        actor_.set_money(*prior.money,false);se_.m_dwMoney=money_;
        if(!condition(*target,*old))return {S::recovery,{}};
        const auto restored=capture(actual);return restored&&*restored==prior?reload::Outcome{S::denied,prior}:reload::Outcome{S::recovery,{}};
    }
    bool cancel_pending(const Exact& actual){
        if(!pending_)return true;
        if(pending_->index>=units_.size())return false;
        return restore_withdrawal(Withdrawal(pending_->transaction.mark(),units_[pending_->index].born.mark()),actual);
    }
private:
    // Exact physical native bag readback shared by the public passive/slot
    // profile and the strictly private worn-projectile settlement. No body
    // physiology is synthesized and no active outfit is admitted here.
    std::optional<personal::State> capture_inventory(const Exact& actual) const {
        if(pending_||!actual||!shape(se_))return {};
        // Use the identical quantizer as OV8: e.g. 0.0025f rounds to 3
        // permille in the solver's float arithmetic, not 2 as in double.
        const auto alive=guest_motion::living_health(actor_.GetfHealth());
        if(!alive||alive!=guest_motion::living_health(se_.get_health()))return {};
        const auto layout=stock_layout();if(!layout)return {};
        personal::State s;s.health=*alive;s.money=money_;
        if(layout->held){const auto& held=units_[*layout->held];
            if(personal::weapon_kind(held.kind))s.hand=held.logical;else if(held.kind==personal::Kind::echo)s.detector=held.logical;else return {};}
        if(layout->outfit){const auto& outfit=units_[*layout->outfit];if(outfit.kind!=personal::Kind::jacket)return {};s.outfit=outfit.logical;}
        if(layout->belt){const auto& medusa=units_[*layout->belt];if(medusa.kind!=personal::Kind::medusa)return {};s.belt=medusa.logical;}
        for(const auto& u:units_){if(!actual(*u.entity))return {};
            if(personal::weapon_kind(u.kind)){
                const auto row=pm_exact(*u.local,*u.entity,u.logical);
                if(!row||(!s.items.empty()&&s.items.back().id==u.logical))return {};
                s.items.push_back(*row); // actual native condition and loaded rounds
            }else if(personal::ammo_kind(u.kind)){
                const auto row=ammo_exact(*u.local,*u.entity,u.logical);
                if(!row||(!s.items.empty()&&s.items.back().id==u.logical))return {};
                s.items.push_back(*row); // actual single box's remaining cartridges
            }else if(u.kind==personal::Kind::jacket){
                const auto* jacket=dynamic_cast<const LocalJacket*>(u.local.get());
                if(!jacket||!jacket->wear_capture_ready())return {};
                const auto row=jacket_exact(*u.local,*u.entity,u.logical);
                if(!row||(!s.items.empty()&&s.items.back().id==u.logical))return {};
                s.items.push_back(*row); // actual native CStalkerOutfit/CSE in the passive ruck
            }else if(u.kind==personal::Kind::echo){
                const auto row=echo_exact(*u.local,*u.entity,u.logical);
                if(!row||(!s.items.empty()&&s.items.back().id==u.logical))return {};
                s.items.push_back(*row); // actual native CSimpleDetector/CSE; slot separately proved above
            }else if(u.kind==personal::Kind::medusa){
                const auto row=medusa_exact(*u.local,*u.entity,u.logical);
                if(!row||(!s.items.empty()&&s.items.back().id==u.logical))return {};
                s.items.push_back(*row); // actual pristine native CElectricBall/CSE, never a belt slot
            }else if(!s.items.empty()&&s.items.back().id==u.logical){
                if(s.items.back().kind!=u.kind)return {};++s.items.back().count;
            }else s.items.push_back({u.logical,u.kind,1,1000,0});}
        return s;
    }
    LocalJacket* exact_worn_jacket(const Exact& actual,const Own& owned){
        if(!actual||!owned||pending_||!shape(se_))return nullptr;
        const auto layout=stock_layout();if(!layout||!layout->outfit)return nullptr;
        // Full private native child-ticket census, not just the selected item.
        for(const auto& u:units_)if(!u.entity||!u.ticket||!actual(*u.entity)||!owned(*u.entity,*u.ticket,u.born.mark()))return nullptr;
        auto& u=units_[*layout->outfit];auto* jacket=dynamic_cast<LocalJacket*>(u.local.get());
        if(!jacket||!jacket->wear_capture_ready()||!jacket_exact(*u.local,*u.entity,u.logical)||
           actor_.GetOutfit()!=static_cast<CCustomOutfit*>(jacket))return nullptr;
        return jacket;
    }
public:
    std::optional<personal::NativeWornOutfit> capture_worn_identity(const Exact& actual)const{
        if(!actual||!worn_capture_||!shape(se_))return {};
        const auto layout=stock_layout();if(!layout||!layout->outfit)return {};
        const auto& u=units_[*layout->outfit];auto* jacket=dynamic_cast<LocalJacket*>(u.local.get());
        if(!jacket||!u.ticket||!actual(*u.entity))return {};
        try{return worn_capture_(*jacket,*u.entity,u.logical);}catch(...){return {};}
    }
    std::optional<personal::State> capture(const Exact& actual) const {
        auto inventory=capture_inventory(actual);if(!inventory)return {};
        auto& s=*inventory;
        if(wound_capture_){
            // Native Registry supplies this owner-bound read only after the
            // actual body and original wound snapshot have been proved.
            try{
                const auto wound=wound_capture_();if(!wound||!shape(se_))return {};
                s.wounds=*wound;
            }catch(...){return {};}
        }
        if(metabolism_capture_){
            try{
                const auto actual_metabolism=metabolism_capture_();if(!actual_metabolism||!shape(se_))return {};
                s.metabolism=*actual_metabolism;
            }catch(...){return {};}
        }
        if(psy_capture_){
            try{
                const auto actual_psy=psy_capture_();if(!actual_psy||!shape(se_))return {};
                s.psy_health_bits=*actual_psy;
            }catch(...){return {};}
        }
        if(survival_capture_){
            try{
                const auto survival=survival_capture_();if(!survival||!shape(se_))return {};
                s.survival=*survival;
            }catch(...){return {};}
        }
        if(s.outfit){
            const auto layout=stock_layout();
            if(!layout||!layout->outfit||!worn_capture_)return {};
            const auto& u=units_[*layout->outfit];auto* jacket=dynamic_cast<LocalJacket*>(u.local.get());
            if(!jacket||!actual(*u.entity)||!u.ticket)return {};
            try{s.native_worn=worn_capture_(*jacket,*u.entity,u.logical);}catch(...){return {};}
            if(!s.native_worn||!shape(se_))return {};
        }
        if(medusa_clock_){if(!medusa_clock_bound_||!s.metabolism||!s.psy_health_bits||!shape(se_))return {};s.medusa_clock=medusa_clock_;}
        if(s.belt&&!s.medusa_clock)return {};
        return pending_inventory::managed_checkpoint_state(s)?std::optional<personal::State>{std::move(s)}:std::nullopt;
    }
private:
    friend class oxrmp::native_guest::Registry;
    // The exact native projectile condition owner holds this proof across one
    // real stock ConditionHit call. Mark expiry never permits a duplicate
    // wear settlement: capture fails closed and teardown abandons it.
    struct ArmorWearProof {
        lifetime::Owner transaction;
        lifetime::Mark owner,bag,child;
        Gate::ChildTicket ticket;
        std::size_t index{};CSE_ALifeItem* entity{};u16 native{};armor_wear::Kind kind{};
        personal::Item before;std::optional<LocalJacket::ArmorPreview> preview;bool finished{};
        ArmorWearProof(lifetime::Mark o,lifetime::Mark b,lifetime::Mark c,Gate::ChildTicket t,std::size_t at,CSE_ALifeItem* e,personal::Item row,armor_wear::Kind k)
            :owner(o),bag(b),child(c),ticket(t),index(at),entity(e),native(e->ID),kind(k),before(row){}
        ArmorWearProof(const ArmorWearProof&)=delete;ArmorWearProof& operator=(const ArmorWearProof&)=delete;
    };
    // Independent read-only preflight of the exact original repeat surge
    // armor branch, before the complete party consumes any condition hit.
    bool preview_scripted_telepatic(const Exact& actual,const Own& owned,float power,bool protected_zero=false){
        if(!std::isfinite(power)||power<0.f||(power==0.f)!=protected_zero||power>1.f)return false;
        auto* jacket=exact_worn_jacket(actual,owned);const auto layout=stock_layout();
        if(!jacket||!layout||!layout->outfit||!jacket->wear_capture_ready()||!jacket->worn_rig_)return false;
        auto& u=units_[*layout->outfit];if(!u.entity||!u.ticket||!actual(*u.entity)||!owned(*u.entity,*u.ticket,u.born.mark()))return false;
        const auto preview=jacket->preview_stock_armor(*u.entity,u.logical,*jacket->worn_rig_,power,0,0.f,true,ALife::eHitTypeTelepatic);
        return preview&&preview->add_wound&&preview->wear_power&&*preview->wear_power==power;
    }
    // A real original CRadioactiveZone field uses BI_NONE,
    // unlike the scripted surge's bone 0. Preview its exact one dose only.
    bool preview_stock_field(const Exact& actual,const Own& owned,float power,ALife::EHitType type){
        if(type!=ALife::eHitTypeRadiation&&type!=ALife::eHitTypeTelepatic&&type!=ALife::eHitTypeLightBurn&&type!=ALife::eHitTypeChemicalBurn)return false;
        if(!std::isfinite(power)||power<=0.f||power>1000.f)return false;
        auto* jacket=exact_worn_jacket(actual,owned);const auto layout=stock_layout();
        if(!jacket||!layout||!layout->outfit||!jacket->wear_capture_ready()||!jacket->worn_rig_)return false;
        auto& u=units_[*layout->outfit];if(!u.entity||!u.ticket||!actual(*u.entity)||!owned(*u.entity,*u.ticket,u.born.mark()))return false;
        const auto preview=jacket->preview_stock_armor(*u.entity,u.logical,*jacket->worn_rig_,power,static_cast<s16>(BI_NONE),0.f,true,type);
        return preview&&preview->add_wound&&preview->wear_power&&*preview->wear_power==power;
    }
    std::unique_ptr<ArmorWearProof> prepare_stock_armor_wear(const lifetime::Mark& owner,const Exact& actual,const Own& owned,
            float power,s16 bone,float ap,bool add_wound,ALife::EHitType type,bool original_scripted=false,bool original_field=false,bool original_material=false,bool protected_zero=false){
        using K=armor_wear::Kind;K kind{};
        if(protected_zero&&(!original_scripted||original_field||original_material||power!=0.f||type!=ALife::eHitTypeTelepatic))return {};
        switch(type){
        case ALife::eHitTypeFireWound:kind=K::fire_wound;break;
        case ALife::eHitTypeWound:kind=K::wound;break;
        case ALife::eHitTypeStrike:kind=K::strike;break;
        case ALife::eHitTypeBurn:kind=K::burn;break;
        case ALife::eHitTypeLightBurn:kind=original_field?K::thermal_field:K::light_burn;break;
        case ALife::eHitTypeChemicalBurn:kind=original_field?K::acidic_field:K::chemical_burn;break;
        case ALife::eHitTypeRadiation:
            if(original_field==original_material)return {};
            kind=original_material?K::radiation_material:K::radiation_field;break;
        case ALife::eHitTypeShock:kind=K::shock;break;
        case ALife::eHitTypeTelepatic:
            if(original_scripted==original_field||ap!=0.f||!std::isfinite(power)||power<0.f||(power==0.f)!=protected_zero)return {};
            if(original_scripted){if(bone!=0||power>1.f)return {};kind=K::scripted_telepatic;}
            else{if(bone!=static_cast<s16>(BI_NONE)||power>1000.f)return {};kind=K::psychic_field;}
            break;
        default:return {};
        }
        if((original_field||original_material)&&((original_field&&original_material)||original_scripted||bone!=static_cast<s16>(BI_NONE)||ap!=0.f||!std::isfinite(power)||power<=0.f||power>1000.f))return {};
        if(original_scripted!=(kind==K::scripted_telepatic)||original_field!=armor_wear::is_stock_field(kind)||original_material!=(kind==K::radiation_material)||add_wound!=armor_wear::stock_wound_flag(kind)||!owner.alive()||!actual||!owned||pending_||!shape(se_))return {};
        const auto layout=stock_layout();if(!layout||!layout->outfit)return {};
        const auto at=*layout->outfit;auto& u=units_[at];auto* jacket=dynamic_cast<LocalJacket*>(u.local.get());
        if(!jacket||!u.ticket||!jacket->wear_capture_ready()||!actual(*u.entity)||!owned(*u.entity,*u.ticket,u.born.mark()))return {};
        const auto row=jacket_exact(*u.local,*u.entity,u.logical);if(!row)return {};
        // All lifetime/receipt allocations occur before arming the native
        // wear observation. Only the exact owned local jacket/CSE may arm it.
        auto proof=std::make_unique<ArmorWearProof>(owner,identity_.mark(),u.born.mark(),*u.ticket,at,u.entity.get(),*row,kind);
        proof->preview=jacket->begin_stock_wear(*u.entity,proof->transaction.mark(),power,bone,ap,add_wound,type);
        return proof->preview?std::move(proof):nullptr;
    }
    LocalJacket* armor_wear_current(const ArmorWearProof& proof,const Exact& actual,const Own& owned){
        if(proof.finished||!proof.preview||!proof.owner.alive()||!proof.transaction.mark().alive()||!identity_.mark().same(proof.bag)||
           !actual||!owned||pending_||!shape(se_)||proof.index>=units_.size())return nullptr;
        const auto layout=stock_layout();if(!layout||layout->outfit!=std::optional<std::size_t>(proof.index))return nullptr;
        auto& u=units_[proof.index];auto* jacket=dynamic_cast<LocalJacket*>(u.local.get());
        if(!jacket||u.logical!=proof.before.id||u.entity.get()!=proof.entity||u.entity->ID!=proof.native||!u.born.mark().same(proof.child)||
           !u.ticket||!u.ticket->same(proof.ticket)||!actual(*u.entity)||!owned(*u.entity,*u.ticket,proof.child))return nullptr;
        return jacket;
    }
    std::optional<armor_wear::Receipt> finish_stock_armor_wear(ArmorWearProof& proof,const Exact& actual,const Own& owned){
        auto* jacket=armor_wear_current(proof,actual,owned);if(!jacket)return {};
        const auto post=jacket->finish_stock_wear(*proof.entity,proof.transaction.mark());
        proof.finished=true;
        if(!post||!shape(se_)||!actual(*proof.entity)||!owned(*proof.entity,proof.ticket,proof.child)){
            jacket->wear_fault_=true;return {};}
        // The only issuer, after the genuine stock virtual Hit (or exact
        // stock no-Hit branch) and native CSE mirror have both been proved.
        return armor_wear::Receipt(proof.owner,proof.bag,proof.child,proof.transaction.mark(),proof.native,proof.kind,proof.before,*post,proof.preview->wear_power.has_value());
    }
    bool cancel_stock_armor_wear(ArmorWearProof& proof,const Exact& actual,const Own& owned){
        auto* jacket=armor_wear_current(proof,actual,owned);if(!jacket)return false;
        const bool ok=jacket->cancel_stock_wear(*proof.entity,proof.transaction.mark());proof.finished=true;
        return ok&&shape(se_);
    }
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    // A projectile already paid for may outlive its fired slot and original
    // motion step. Reborrow the same existing native child (never a new
    // cartridge grant). No raw address retained by the flight is dereferenced.
    bool flight_pm_current(const managed_projectile::GuestBirth& source,const Exact& actual,const Own& owned)const{
        if(!source.valid()||!actual||!owned||!identity_.mark().alive()||pending_||!shape(se_)||
           source.actor_id!=se_.ID||source.native_client!=client_.ID.value()||
           source.actor!=reinterpret_cast<std::uintptr_t>(static_cast<const CGameObject*>(&actor_))||
           source.actor_entity!=reinterpret_cast<std::uintptr_t>(static_cast<const CSE_Abstract*>(&se_)))return false;
        const auto layout=stock_layout();if(!layout)return false;
        unsigned matched=0;
        for(std::size_t n=0;n<units_.size();++n){
            const auto& u=units_[n];if(!u.entity||!u.local||!actual(*u.entity)||!u.ticket||
                !owned(*u.entity,*u.ticket,u.born.mark()))return false;
            if(!personal::weapon_kind(u.kind)||u.entity->ID!=source.weapon_id)continue;
            const auto* pm=dynamic_cast<const LocalPM*>(u.local.get());
            if(++matched!=1||!pm||!(pm->native_identity()==source.weapon_record)||u.entity->ID!=source.weapon_id||
               source.weapon!=reinterpret_cast<std::uintptr_t>(&u.local->object())||
               source.weapon_entity!=reinterpret_cast<std::uintptr_t>(static_cast<const CSE_Abstract*>(u.entity.get()))||
               !source.child.same(u.born.mark())||!unit_ok(u,true,false,layout->held==n))return false;
        }
        // The magazine may now be empty, and the same PM may be holstered.
        // Confirm only actual current ownership, not a second shot permit.
        return matched==1&&source.valid()&&shape(se_);
    }
    // Native only, no presently admitted caller. This is the inventory half
    // of a future exclusive, real stock projectile transaction, NOT a trigger
    // permission. Registry must prove actual role, scene, source, and real
    // stock projectile admission separately. Abandoning a prepared mutation
    // fences all shared writes until common-world recovery, never a retry.
    struct StockPopProof {
        personal::State before;
        LocalPM::StockPop native;
        managed_projectile::GuestBirth source;
        lifetime::Mark owner,bag,child;
        Gate::ChildTicket ticket;
        std::size_t index;
        lifetime::Owner transaction;
        std::optional<LocalPM::ActualStockProjectile> projectile;
        std::optional<personal::State> settled;
        lifetime::Mark settled_flight;
        std::uint64_t settled_serial{};
        bool source_only=false,armed=false,settlement_attempted=false;
        StockPopProof(personal::State state,LocalPM::StockPop pop,managed_projectile::GuestBirth birth,lifetime::Mark bag_life,
                      lifetime::Mark child_life,Gate::ChildTicket child_ticket,std::size_t at)
            :before(std::move(state)),native(std::move(pop)),source(birth),owner(birth.role),bag(bag_life),child(child_life),ticket(child_ticket),index(at){}
        StockPopProof(const StockPopProof&)=delete;StockPopProof& operator=(const StockPopProof&)=delete;
        ~StockPopProof(){if(armed&&reload::journal().owns(transaction.mark()))reload::journal().fail();}
    };
    std::unique_ptr<StockPopProof> prepare_stock_pm_mirror(const managed_projectile::GuestBirth& source,float accuracy,const Exact& actual,const Own& owned){
        if(!source.valid()||source.scene!=reinterpret_cast<std::uintptr_t>(g_pGameLevel)||source.actor_id!=actor_.ID()||
           source.actor!=reinterpret_cast<std::uintptr_t>(static_cast<const CGameObject*>(&actor_))||
           source.actor_entity!=reinterpret_cast<std::uintptr_t>(static_cast<const CSE_Abstract*>(&se_))||
           source.native_client!=client_.ID.value()||se_.owner!=&client_||client_.owner!=&se_||!actual||!owned||pending_||world_drop::journal().blocked()||world_pickup::journal().blocked()||
           npc_handoff::journal().blocked()||reload::journal().blocked())return {};
        try{
            auto before=capture(actual);const auto layout=stock_layout();
            if(!before||!before->hand||!layout||!layout->held)return {};
            const auto at=*layout->held;auto& u=units_[at];auto* pm=dynamic_cast<LocalPM*>(u.local.get());
            if(!pm||!u.entity||!u.ticket||!personal::weapon_kind(u.kind)||!(pm->native_identity()==source.weapon_record)||u.logical!=before->hand||
               source.weapon_id!=u.entity->ID||source.weapon!=reinterpret_cast<std::uintptr_t>(&u.local->object())||
               source.weapon_entity!=reinterpret_cast<std::uintptr_t>(static_cast<const CSE_Abstract*>(u.entity.get()))||
               !source.child.same(u.born.mark())||!actual(*u.entity)||!owned(*u.entity,*u.ticket,u.born.mark()))return {};
            auto native=pm->prepare_stock_pop(*u.entity);if(!native||!pm->stock_pop_ready(*u.entity,*native))return {};
            const auto row=std::find_if(before->items.begin(),before->items.end(),[&](const auto& i){return i.id==before->hand;});
            if(row==before->items.end()||!(*row==native->prior))return {};
            auto proof=std::make_unique<StockPopProof>(std::move(*before),std::move(*native),source,identity_.mark(),u.born.mark(),*u.ticket,at);
            const auto current=capture(actual);
            if(!current||!(*current==proof->before)||!proof->owner.alive()||!proof->bag.alive()||!proof->child.alive()||at>=units_.size())return {};
            const auto& retained=units_[at];
            if(retained.entity.get()!=proof->native.entity||dynamic_cast<const LocalPM*>(retained.local.get())!=proof->native.object||
               !retained.ticket||!retained.ticket->same(proof->ticket)||!retained.born.mark().same(proof->child)||
               !owned(*retained.entity,*retained.ticket,proof->child)||!reload::journal().begin(proof->transaction.mark(),proof->owner))return {};
            proof->armed=true;
            // Exactly one fresh real stock RNG draw for the admitted intent;
            // diagnostics never call this. No target, wear or ammo mutation.
            proof->projectile=pm->actual_stock_projectile(actor_,*retained.entity,source,accuracy,proof->native);
            if(!proof->projectile){(void)cancel_stock_pm_mirror(std::move(proof),source,actual,owned);return {};}
            return proof;
        }catch(...){return {};}
    }
    // While the receiver owns the real target/attribution transaction, the
    // same exact gear transaction remains active. Before settlement require
    // the whole old bag; after it require the whole actual settled bag.
    bool stock_pm_mirror_current(const StockPopProof& proof,const managed_projectile::GuestBirth& source,const Exact& actual,const Own& owned){
        if(!proof.armed||!proof.source.same(source)||!proof.owner.same(source.role)||!reload::journal().owns(proof.transaction.mark())||!proof.bag.same(identity_.mark())||
           !proof.child.alive()||!actual||!owned||pending_||world_drop::journal().blocked()||world_pickup::journal().blocked()||
           npc_handoff::journal().blocked()||(proof.settlement_attempted&&!proof.settled)||(proof.source_only&&!proof.settled_flight.alive())||proof.index>=units_.size())return false;
        try{
            const auto layout=stock_layout();if(!layout||layout->held!=std::optional<std::size_t>(proof.index))return false;
            const auto& u=units_[proof.index];const auto* pm=dynamic_cast<const LocalPM*>(u.local.get());
            if(!pm||pm!=proof.native.object||!u.entity||u.entity.get()!=proof.native.entity||u.logical!=proof.before.hand||!personal::weapon_kind(u.kind)||
               !u.ticket||!u.ticket->same(proof.ticket)||!u.born.mark().same(proof.child)||!actual(*u.entity)||!owned(*u.entity,*u.ticket,proof.child))return false;
            const auto current=capture(actual);
            return current&&*current==(proof.settled?*proof.settled:proof.before)&&proof.owner.alive()&&proof.bag.alive()&&proof.child.alive();
        }catch(...){return false;}
    }
    // Only the separate real native receiver can issue the sealed token.
    // Its actual target effect has succeeded; settle one stock cartridge,
    // then retain the journal until actual target reborrow and ledger commit.
    std::optional<personal::State> settle_stock_pm_mirror(StockPopProof& proof,
                                                          std::unique_ptr<managed_projectile::GuestDischargeReceipt> receipt,
                                                          const managed_projectile::GuestBirth& source,const Exact& actual,const Own& owned){
        if(!receipt||!proof.projectile||proof.settlement_attempted||!stock_pm_mirror_current(proof,source,actual,owned))return {};
        try{
            auto& u=units_[proof.index];auto* pm=dynamic_cast<LocalPM*>(u.local.get());
            auto expected=proof.before;
            const auto row=std::find_if(expected.items.begin(),expected.items.end(),[&](const auto& i){return i.id==expected.hand;});
            if(!pm||row==expected.items.end()||!(*row==proof.native.prior)||!pm->stock_pop_ready(*u.entity,proof.native)||
               !receipt->claim(source,proof.transaction.mark(),Device.dwFrame,proof.native.condition_before,
                               proof.native.condition_after,proof.native.prior.rounds))return {};
            proof.settlement_attempted=true;
            proof.settled_serial=receipt->receiver_serial_;proof.source_only=receipt->source_only_;proof.settled_flight=receipt->flight_;
            const auto& shot=*proof.projectile;
            const auto observed=pm->commit_stock_pop(*u.entity,proof.native,shot.draft.bullet,shot.sampled,shot.at,shot.prior);if(!observed)return {};
            *row=*observed;
            inv_.CalcTotalWeight();inv_.InvalidateState();
            const auto after=capture(actual);
            if(!after||!(*after==expected)||!proof.owner.alive()||!proof.bag.alive()||!proof.child.alive()||proof.index>=units_.size())return {};
            const auto& retained=units_[proof.index];
            if(retained.entity.get()!=proof.native.entity||dynamic_cast<const LocalPM*>(retained.local.get())!=proof.native.object||
               !retained.ticket||!retained.ticket->same(proof.ticket)||!retained.born.mark().same(proof.child)||
               !owned(*retained.entity,*retained.ticket,proof.child))return {};
            proof.settled=*after;return after;
        }catch(...){return {};}
    }
    // Only an actual receiver+ledger applied result can ask to release the
    // settled gear fence; a denied unchanged result uses the distinct inverse
    // below. Abandon or any incoherent result leaves prior checkpoint fenced.
    std::optional<personal::State> finish_stock_pm_mirror(StockPopProof& proof,
                                                          const managed_projectile::GuestBirth& source,const Exact& actual,const Own& owned){
        // Keep the unique transaction lifetime alive for the receiver's
        // exact postcommit attribution fault authentication, if release fails.
        if(!proof.settlement_attempted||!proof.settled||!stock_pm_mirror_current(proof,source,actual,owned)||
           !reload::journal().finish(proof.transaction.mark()))return {};
        proof.armed=false;return std::move(proof.settled);
    }
    std::optional<personal::State> cancel_stock_pm_mirror(std::unique_ptr<StockPopProof> proof,
                                                          const managed_projectile::GuestBirth& source,const Exact& actual,const Own& owned){
        if(!proof||proof->settlement_attempted||proof->settled||!stock_pm_mirror_current(*proof,source,actual,owned)||
           !reload::journal().finish(proof->transaction.mark()))return {};
        proof->armed=false;return std::move(proof->before);
    }
#endif
public:
    // Read-only, short-lived native shot SOURCE prerequisite. A genuine
    // exact current owner may inspect this one actually held and loaded PM;
    // no stock discharge, hit, round debit or durable mutation occurs here.
    // A visitor must not retain native addresses for a later owner frame.
    using HeldPMVisit=std::function<bool(const LocalPM&,const CSE_ALifeItem&,const lifetime::Mark&)>;
    bool visit_held_pm(const Exact& actual,const Own& owned,const HeldPMVisit& visit)const{
        if(!actual||!owned||!visit||pending_||world_drop::journal().blocked()||world_pickup::journal().blocked()||npc_handoff::journal().blocked()||reload::journal().blocked())return false;
        try{
            const auto before=capture(actual);const auto layout=stock_layout();
            if(!before||!before->hand||!layout||!layout->held)return false;
            const auto at=*layout->held;const auto& u=units_[at];const auto* pm=dynamic_cast<const LocalPM*>(u.local.get());
            if(!pm||!u.entity||!u.ticket||!personal::weapon_kind(u.kind)||u.logical!=before->hand||
               !actual(*u.entity)||!owned(*u.entity,*u.ticket,u.born.mark()))return false;
            const auto row=pm_exact(*u.local,*u.entity,u.logical);
            if(!row||!row->rounds||!pm->held_exact(*u.entity))return false;
            const auto found=std::find_if(before->items.begin(),before->items.end(),[&](const auto& i){return i.id==before->hand;});
            if(found==before->items.end()||!(*found==*row))return false;
            const auto bag=identity_.mark(),birth=u.born.mark();const auto ticket=*u.ticket;
            const auto* entity=u.entity.get();const auto id=entity->ID;
            if(!visit(*pm,*entity,birth)||!bag.alive()||!birth.alive())return false;
            // Revalidate after the caller's independent local proof. No
            // stale native pointer/role or ABA ticket may authorize a shot.
            if(at>=units_.size()||pending_||world_drop::journal().blocked()||world_pickup::journal().blocked()||npc_handoff::journal().blocked()||reload::journal().blocked())return false;
            const auto current=stock_layout();if(!current||current->held!=layout->held)return false;
            const auto& retained=units_[at];
            if(!retained.entity||retained.entity.get()!=entity||retained.entity->ID!=id||!retained.born.mark().same(birth)||
               !retained.ticket||!retained.ticket->same(ticket)||dynamic_cast<const LocalPM*>(retained.local.get())!=pm||
               !actual(*retained.entity)||!owned(*retained.entity,*retained.ticket,birth))return false;
            const auto after=capture(actual);return after&&*after==*before&&identity_.mark().same(bag);
        }catch(...){return false;}
    }
    // Plan from the actual original native bag. An item predicate/count or a
    // reported kind is not a destruction authority. Exact native owner/child
    // witnesses are required for every one of the selected existing objects.
    std::optional<debit::Plan> debit_plan(const personal::State& expected,personal::Kind kind,u16 count,
                                         const Exact& actual,const Own& owned,debit::Mode mode=debit::Mode::ordinary) const{
        if(!owned||(mode!=debit::Mode::ordinary&&mode!=debit::Mode::worn_medicine&&mode!=debit::Mode::worn_consumable&&mode!=debit::Mode::belt_food&&mode!=debit::Mode::belt_antirad&&mode!=debit::Mode::belt_medicine))return {};
        const auto before=capture(actual);if(!before||!(*before==expected))return {};
        const auto after=mode==debit::Mode::belt_medicine?debit::project_belt_medicine(*before,kind,count):
            mode==debit::Mode::belt_antirad?debit::project_belt_antirad(*before,kind,count):
            mode==debit::Mode::belt_food?debit::project_belt_food(*before,kind,count):
            mode==debit::Mode::worn_consumable?debit::project_worn_consumable(*before,kind,count):
            mode==debit::Mode::worn_medicine?debit::project_worn_medicine(*before,kind,count):debit::project(*before,kind,count);if(!after)return {};
        debit::Plan plan{kind,count,*before,*after,{},identity_.mark(),mode};plan.units.reserve(count);
        for(const auto& u:units_){
            if(u.kind!=kind)continue;
            if(!u.ticket||!owned(*u.entity,*u.ticket,u.born.mark()))return {};
            // Use the very same CPhysicsShellHolder subobject as the typed quest bag stamp.
            plan.units.push_back({u.logical,u.entity->ID,&u.local->item().object(),static_cast<const CSE_Abstract*>(u.entity.get()),u.born.mark(),*u.ticket});
            if(plan.units.size()==count)break;
        }
        return debit::valid(plan,mode)?std::optional<debit::Plan>{std::move(plan)}:std::nullopt;
    }
    bool commit_debit(const debit::Plan& plan,const Exact& actual,const Own& owned,const Remove& remove,debit::Mode mode=debit::Mode::ordinary){
        if(!remove||plan.mode!=mode||!debit::valid(plan,mode)||!identity_.mark().same(plan.owner))return false;
        const auto fresh=debit_plan(plan.before,plan.kind,plan.count,actual,owned,mode);
        if(!fresh||!debit::same(plan,*fresh,mode))return false;
        // Preflight all exact child tickets and every index before touching
        // any owner list. No stock Take, Drop, script, spawn, reward or world
        // projection. The only commit point is actual local+CSE destruction.
        std::array<std::size_t,personal::capacity> selected{};std::size_t n=0;
        for(std::size_t at=0;at<units_.size()&&n<plan.units.size();++at){
            const auto& u=units_[at];const auto& wanted=plan.units[n];
            if(!u.born.mark().same(wanted.birth))continue;
            if(!u.ticket||!wanted.ticket.same(*u.ticket)||u.logical!=wanted.logical||u.entity->ID!=wanted.native||
               &u.local->item().object()!=wanted.object||static_cast<const CSE_Abstract*>(u.entity.get())!=wanted.entity||
               !owned(*u.entity,*u.ticket,u.born.mark())||!actual(*u.entity))return false;
            selected[n++]=at;
        }
        if(n!=plan.units.size())return false;
        // No allocations or callbacks into scripts here. Remove in descending
        // index order; untouched local pointers, order, ID and money remain.
        while(n){
            const auto at=selected[--n];auto& u=units_[at];auto& item=u.local->item();auto& entity=*u.entity;
            const auto layout=stock_layout();if(!layout)std::terminate();const auto ruck_at=layout->ruck_before(at);
            inv_.m_all.erase(inv_.m_all.begin()+at);inv_.m_ruck.erase(inv_.m_ruck.begin()+ruck_at);se_.children.erase(se_.children.begin()+at);
            u.local->parent(nullptr);item.m_pInventory=nullptr;item.m_ItemCurrPlace.type=eItemPlaceUndefined;
            entity.owner=nullptr;entity.ID_Parent=UINT16_MAX;
            // Under the exclusive owner-frame witness this must be the same
            // nonthrowing inverse used in unlink. A partial native removal
            // must never be treated as an ordinary refused/rollback-safe act.
            try{if(!remove(entity,*u.ticket))std::terminate();}
            catch(...){std::terminate();}
            u.ticket.reset();u.born.retire();u.local->object().setID(UINT16_MAX);units_.erase(units_.begin()+at);
        }
        inv_.CalcTotalWeight();inv_.InvalidateState();
        const auto after=capture(actual);
        return after&&*after==plan.after;
    }
    // Exact private hand transaction. A real existing PM is moved between
    // the native ruck and the sole reviewed native active idle slot. Never
    // initiates stock firing, global HUD, or a new weapon/equipment grant.
    hand::Outcome set_carried_pm_hand(const personal::State& expected,bool equip,const Exact& actual,const Own& owned){
        using S=hand::Status;
        if(!actual||!owned||pending_||world_drop::journal().blocked()||world_pickup::journal().blocked()||npc_handoff::journal().blocked())return {};
        try{
            auto before=capture(actual);if(!before||!(*before==expected))return {};
            const auto projected=before->native_worn?hand::project_worn(*before,equip):hand::project(*before,equip);if(!projected)return {S::denied,std::move(before)};
            const u16 id=equip?projected->hand:before->hand;
            auto it=std::find_if(units_.begin(),units_.end(),[&](const Unit& u){return personal::weapon_kind(u.kind)&&u.logical==id;});
            if(it==units_.end()||!it->ticket||!owned(*it->entity,*it->ticket,it->born.mark())||!actual(*it->entity))return {};
            const auto row=pm_exact(*it->local,*it->entity,it->logical);if(!row)return {};
            const auto at=static_cast<std::size_t>(it-units_.begin());
            if(!change_native_hand(at,equip,*row,actual)){
                auto unchanged=capture(actual);return unchanged&&*unchanged==*before?hand::Outcome{S::denied,std::move(unchanged)}:hand::Outcome{S::recovery,{}};
            }
            auto after=capture(actual);
            if(after&&*after==*projected&&owned(*it->entity,*it->ticket,it->born.mark()))return {S::applied,std::move(after)};
            if(!change_native_hand(at,!equip,*row,actual))return {S::recovery,{}};
            auto restored=capture(actual);return restored&&*restored==*before?hand::Outcome{S::denied,std::move(restored)}:hand::Outcome{S::recovery,{}};
        }catch(...){return {S::recovery,{}};}
    }
    // Native checkpoint binder only. Reproduce the exact saved logical
    // weapon after the actual original outfit rig and belt are installed.
    // Normal equip/holster remains deterministic and targetless; no wire or
    // new slot request reaches this restore-only same-child transaction.
    hand::Outcome restore_saved_worn_hand(const personal::State& expected,const personal::State& saved,const Exact& actual,const Own& owned){
        using S=hand::Status;
        if(!actual||!owned||pending_||world_drop::journal().blocked()||world_pickup::journal().blocked()||npc_handoff::journal().blocked())return {};
        try{
            auto before=capture(actual);if(!before||!(*before==expected))return {};
            const auto projected=hand::project_worn_restore(*before,saved);if(!projected)return {S::denied,std::move(before)};
            const auto it=std::find_if(units_.begin(),units_.end(),[&](const Unit& u){return personal::weapon_kind(u.kind)&&u.logical==saved.hand;});
            if(it==units_.end()||!it->ticket||!owned(*it->entity,*it->ticket,it->born.mark())||!actual(*it->entity))return {};
            const auto row=pm_exact(*it->local,*it->entity,it->logical);
            const auto expected_item=std::find_if(saved.items.begin(),saved.items.end(),[&](const auto& item){return item.id==saved.hand;});
            if(!row||expected_item==saved.items.end()||!(*row==*expected_item))return {};
            const auto at=static_cast<std::size_t>(it-units_.begin());
            if(!change_native_hand(at,true,*row,actual)){
                auto unchanged=capture(actual);return unchanged&&*unchanged==*before?hand::Outcome{S::denied,std::move(unchanged)}:hand::Outcome{S::recovery,{}};
            }
            auto after=capture(actual);
            if(after&&*after==*projected&&*after==saved&&owned(*it->entity,*it->ticket,it->born.mark()))return {S::applied,std::move(after)};
            if(!change_native_hand(at,false,*row,actual))return {S::recovery,{}};
            auto restored=capture(actual);return restored&&*restored==*before?hand::Outcome{S::denied,std::move(restored)}:hand::Outcome{S::recovery,{}};
        }catch(...){return {S::recovery,{}};}
    }
    // One exclusive owner-frame transaction, two exact private stock slot
    // changes. Neither child is recreated; the old hand is restored on a
    // refused second equip or failed complete native bag readback.
    hand::Outcome cycle_carried_weapon(const personal::State& expected,const Exact& actual,const Own& owned){
        using S=hand::Status;
        if(!actual||!owned||pending_||world_drop::journal().blocked()||world_pickup::journal().blocked()||npc_handoff::journal().blocked())return {};
        try{
            const auto before=capture(actual);if(!before||!(*before==expected))return {};
            const auto projected=hand::project_cycle(*before);if(!projected)return {S::denied,before};
            const auto owned_at=[&](u16 id)->std::optional<std::size_t>{
                const auto it=std::find_if(units_.begin(),units_.end(),[&](const Unit& u){return personal::weapon_kind(u.kind)&&u.logical==id;});
                if(it==units_.end()||!it->ticket||!actual(*it->entity)||!owned(*it->entity,*it->ticket,it->born.mark()))return {};
                return std::size_t(it-units_.begin());
            };
            const auto old=owned_at(before->hand),next=owned_at(projected->hand);if(!old||!next||*old==*next)return {};
            auto& from=units_[*old];auto& to=units_[*next];
            const auto prior=pm_exact(*from.local,*from.entity,from.logical),candidate=pm_exact(*to.local,*to.entity,to.logical);
            if(!prior||!candidate)return {};
            const auto deny=[&](){auto restored=capture(actual);return restored&&*restored==*before?hand::Outcome{S::denied,std::move(restored)}:hand::Outcome{S::recovery,{}};};
            if(!change_native_hand(*old,false,*prior,actual))return deny();
            if(!change_native_hand(*next,true,*candidate,actual)){
                if(!change_native_hand(*old,true,*prior,actual))return {S::recovery,{}};return deny();
            }
            const auto after=capture(actual);
            if(after&&*after==*projected&&owned_at(from.logical)==old&&owned_at(to.logical)==next)return {S::applied,after};
            if(!change_native_hand(*next,false,*candidate,actual)||!change_native_hand(*old,true,*prior,actual))return {S::recovery,{}};
            return deny();
        }catch(...){return {S::recovery,{}};}
    }
    bool can_cycle_weapon_mode(const personal::State& expected,const Exact& actual,const Own& owned){
        if(!actual||!owned||pending_)return false;
        const auto before=capture(actual);if(!before||!(*before==expected)||!hand::project_mode(*before))return false;
        const auto layout=stock_layout();if(!layout||!layout->held)return false;
        auto& u=units_[*layout->held];const auto* pm=dynamic_cast<const LocalPM*>(u.local.get());
        const auto row=pm&&u.entity?pm_exact(*u.local,*u.entity,u.logical):std::nullopt;
        return pm&&row&&u.logical==before->hand&&u.ticket&&actual(*u.entity)&&owned(*u.entity,*u.ticket,u.born.mark())&&pm->mode_ready(*u.entity,*row);
    }
    hand::Outcome cycle_carried_weapon_mode(const personal::State& expected,const Exact& actual,const Own& owned){
        using S=hand::Status;
        if(!actual||!owned||pending_||world_drop::journal().blocked()||world_pickup::journal().blocked()||npc_handoff::journal().blocked())return {};
        try{
            const auto before=capture(actual);if(!before||!(*before==expected))return {};
            const auto projected=hand::project_mode(*before);if(!projected)return {S::denied,before};
            const auto layout=stock_layout();if(!layout||!layout->held)return {};
            auto& u=units_[*layout->held];auto* pm=dynamic_cast<LocalPM*>(u.local.get());
            if(!pm||u.logical!=before->hand||!u.ticket||!actual(*u.entity)||!owned(*u.entity,*u.ticket,u.born.mark()))return {};
            const auto prior=pm_exact(*u.local,*u.entity,u.logical);if(!prior)return {};
            const auto deny=[&](){auto restored=capture(actual);return restored&&*restored==*before?hand::Outcome{S::denied,std::move(restored)}:hand::Outcome{S::recovery,{}};};
            if(!pm->set_mode(*u.entity,*prior,true))return deny();
            auto after=capture(actual);
            if(after&&*after==*projected&&actual(*u.entity)&&owned(*u.entity,*u.ticket,u.born.mark()))return {S::applied,std::move(after)};
            const auto changed=pm_exact(*u.local,*u.entity,u.logical);
            if(!changed||!pm->set_mode(*u.entity,*changed,false))return {S::recovery,{}};
            return deny();
        }catch(...){return {S::recovery,{}};}
    }
    bool can_change_echo(const personal::State& expected,bool equip,const Exact& actual,const Own& owned){
        if(!actual||!owned||pending_)return false;
        const auto before=capture(actual);if(!before||!(*before==expected)||!echo_active::project(*before,equip))return false;
        for(auto& u:units_)if(u.kind==personal::Kind::echo){
            auto* echo=dynamic_cast<LocalEcho*>(u.local.get());
            return echo&&u.ticket&&actual(*u.entity)&&owned(*u.entity,*u.ticket,u.born.mark())&&
                (equip?echo->can_activate(*u.entity,u.logical):echo->active_exact(*u.entity,u.logical));
        }
        return false;
    }
    echo_active::Outcome set_carried_echo_active(const personal::State& expected,bool equip,const Exact& actual,const Own& owned){
        using S=echo_active::Status;
        if(!actual||!owned||pending_||world_drop::journal().blocked()||world_pickup::journal().blocked()||npc_handoff::journal().blocked())return {};
        try{
            auto before=capture(actual);if(!before||!(*before==expected))return {};
            const auto projected=echo_active::project(*before,equip);if(!projected)return {S::denied,std::move(before)};
            const u16 id=equip?projected->detector:before->detector;
            auto it=std::find_if(units_.begin(),units_.end(),[&](const Unit& u){return u.kind==personal::Kind::echo&&u.logical==id;});
            if(it==units_.end()||!it->ticket||!owned(*it->entity,*it->ticket,it->born.mark())||!actual(*it->entity))return {};
            const auto row=echo_exact(*it->local,*it->entity,it->logical);if(!row)return {};
            const auto at=static_cast<std::size_t>(it-units_.begin());
            if(!change_native_echo(at,equip,*row,actual)){
                auto unchanged=capture(actual);return unchanged&&*unchanged==*before?echo_active::Outcome{S::denied,std::move(unchanged)}:echo_active::Outcome{S::recovery,{}};
            }
            auto after=capture(actual);
            if(after&&*after==*projected&&owned(*it->entity,*it->ticket,it->born.mark()))return {S::applied,std::move(after)};
            if(!change_native_echo(at,!equip,*row,actual))return {S::recovery,{}};
            auto restored=capture(actual);return restored&&*restored==*before?echo_active::Outcome{S::denied,std::move(restored)}:echo_active::Outcome{S::recovery,{}};
        }catch(...){return {S::recovery,{}};}
    }
    // A native body/armor resource preflight borrows only the exact existing
    // passive owned item. No unowned item, profile-only row, guessed model,
    // generic stock inventory event or public slot is exposed. Verify the
    // whole bag and the exact native child again after its synchronous inverse.
    using JacketSlotChange=std::function<bool(bool)>;
    using JacketVisit=std::function<bool(LocalJacket&,const CSE_ALifeItem&,u16,const JacketSlotChange&)>;
    bool visit_passive_jacket(const Exact& actual,const Own& owned,const JacketVisit& visit,bool retain=false,lifetime::Mark transaction={}){
        if(!actual||!owned||!visit||pending_||world_drop::journal().blocked()||world_pickup::journal().blocked()||
           npc_handoff::journal().blocked()||(reload::journal().blocked()&&!reload::journal().owns(transaction)))return false;
        const auto before=capture(actual);if(!before||before->outfit||before->hand||before->detector)return false;
        const auto found=std::find_if(units_.begin(),units_.end(),[](const Unit& u){return u.kind==personal::Kind::jacket;});
        if(found==units_.end())return false;
        const auto at=static_cast<std::size_t>(found-units_.begin());auto& u=*found;auto* jacket=dynamic_cast<LocalJacket*>(u.local.get());
        if(!jacket||!u.ticket||!actual(*u.entity)||!owned(*u.entity,*u.ticket,u.born.mark()))return false;
        const auto logical=u.logical;const auto bag=identity_.mark(),birth=u.born.mark();const auto ticket=*u.ticket;
        const auto* entity=u.entity.get();const auto id=entity->ID;
        const auto row=jacket_exact(*u.local,*entity,logical);if(!row)return false;
        bool entered=false,left=false;
        const JacketSlotChange slot=[&](bool equip){
            // Only this one owner visit may move this exact native child.
            // No second equip, and no "success" after an invalid owner/birth.
            if((equip?entered:!entered||left)||!identity_.mark().same(bag)||!birth.alive()||at>=units_.size()||pending_)return false;
            auto& current=units_[at];
            if(current.entity.get()!=entity||current.entity->ID!=id||current.logical!=logical||!current.born.mark().same(birth)||
               !current.ticket||!current.ticket->same(ticket)||dynamic_cast<LocalJacket*>(current.local.get())!=jacket||
               !actual(*current.entity)||!owned(*current.entity,*current.ticket,birth))return false;
            if(!change_native_outfit(at,equip,*row,actual))return false;
            if(equip)entered=true;else left=true;
            return true;
        };
        if(!visit(*jacket,*entity,logical,slot)||!entered||(retain?left:!left)||!bag.alive()||!birth.alive()||at>=units_.size()||pending_)return false;
        const auto& retained=units_[at];
        if(!retained.entity||retained.entity.get()!=entity||retained.entity->ID!=id||retained.logical!=logical||!retained.born.mark().same(birth)||
           !retained.ticket||!retained.ticket->same(ticket)||dynamic_cast<const LocalJacket*>(retained.local.get())!=jacket||
           !actual(*retained.entity)||!owned(*retained.entity,*retained.ticket,birth))return false;
        if(retain){
            if(exact_worn_jacket(actual,owned)!=jacket||!identity_.mark().same(bag))return false;
            // Keep the first measured native binary32 condition permanently;
            // no item replacement, repair, debit, or changed physical float.
            auto precise=*row;if(!personal::exact_jacket_condition(precise,jacket->GetCondition()))return false;
            jacket->row_=precise;
            return jacket_exact(*retained.local,*retained.entity,logical)==std::optional<personal::Item>(precise);
        }
        const auto after=capture(actual);return after&&*after==*before&&identity_.mark().same(bag);
    }
    bool visit_worn_jacket(const Exact& actual,const Own& owned,const JacketVisit& visit,lifetime::Mark transaction){
        if(!visit||!reload::journal().owns(transaction)||pending_||world_drop::journal().blocked()||
           world_pickup::journal().blocked()||npc_handoff::journal().blocked())return false;
        const auto before=capture(actual);auto* jacket=exact_worn_jacket(actual,owned);
        const auto layout=stock_layout();if(!before||!before->native_worn||before->belt||!jacket||!layout||!layout->outfit||layout->belt)return false;
        const auto at=*layout->outfit;auto& u=units_[at];const auto* entity=u.entity.get();
        const auto logical=u.logical, id=entity->ID;const auto birth=u.born.mark(),bag=identity_.mark();const auto ticket=*u.ticket;
        const auto row=jacket_exact(*u.local,*entity,logical);if(!row)return false;
        bool left=false,reentered=false;
        const auto current=[&]{
            if(!reload::journal().owns(transaction)||!bag.alive()||!identity_.mark().same(bag)||!birth.alive()||at>=units_.size()||pending_)return false;
            const auto& unit=units_[at];return unit.entity.get()==entity&&unit.entity->ID==id&&unit.logical==logical&&unit.born.mark().same(birth)&&
                unit.ticket&&unit.ticket->same(ticket)&&dynamic_cast<const LocalJacket*>(unit.local.get())==jacket&&actual(*unit.entity)&&owned(*unit.entity,*unit.ticket,birth);
        };
        const JacketSlotChange slot=[&](bool equip){
            if(!current()||(equip?(!left||reentered):left)||!change_native_outfit(at,equip,*row,actual))return false;
            if(equip)reentered=true;else left=true;return true;
        };
        if(!visit(*jacket,*entity,logical,slot)||!left||reentered||!current())return false;
        auto projected=*before;projected.outfit=0;projected.native_worn.reset();
        const auto after=capture(actual);return after&&*after==projected;
    }
    using EchoVisit=std::function<bool(LocalEcho&,const CSE_ALifeItem&,u16)>;
    bool visit_active_echo(const Exact& actual,const Own& owned,const EchoVisit& visit){
        if(!actual||!owned||!visit||pending_||world_drop::journal().blocked()||world_pickup::journal().blocked()||
           npc_handoff::journal().blocked()||reload::journal().blocked())return false;
        const auto before=capture(actual);const auto layout=stock_layout();
        if(!before||!before->detector||!layout||!layout->held)return false;
        const auto at=*layout->held;auto& u=units_[at];auto* echo=dynamic_cast<LocalEcho*>(u.local.get());
        if(!echo||u.kind!=personal::Kind::echo||u.logical!=before->detector||!u.ticket||!actual(*u.entity)||
           !owned(*u.entity,*u.ticket,u.born.mark())||!echo->active_exact(*u.entity,u.logical))return false;
        const auto bag=identity_.mark(),birth=u.born.mark();const auto ticket=*u.ticket;
        const auto* entity=u.entity.get();const auto id=entity->ID;const auto logical=u.logical;
        if(!visit(*echo,*entity,logical)||!bag.alive()||!birth.alive()||at>=units_.size()||pending_)return false;
        const auto next_layout=stock_layout();if(!next_layout||next_layout->held!=layout->held)return false;
        const auto& retained=units_[at];
        if(!retained.entity||retained.entity.get()!=entity||retained.entity->ID!=id||!retained.born.mark().same(birth)||
           !retained.ticket||!retained.ticket->same(ticket)||dynamic_cast<const LocalEcho*>(retained.local.get())!=echo||
           !actual(*retained.entity)||!owned(*retained.entity,*retained.ticket,birth))return false;
        const auto after=capture(actual);return after&&*after==*before&&identity_.mark().same(bag);
    }
    // Genuine PRIVATE owner-frame refill. No active slot, animation,
    // generic stock reload/script/shot, peer-selected item or ammo grant.
    // The future admitted provider must retain/fence any recovery outcome.
    reload::Outcome reload_carried_pm(const personal::State& expected,const Exact& actual,const Own& owned,const Remove& remove){
        using S=reload::Status;
        if(!actual||!owned||!remove||pending_||world_drop::journal().blocked()||world_pickup::journal().blocked()||npc_handoff::journal().blocked())return {};
        std::optional<personal::State> before;std::optional<reload::Plan> plan;
        try{before=capture(actual);if(!before||!(*before==expected))return {};plan=reload::project(*before);}
        catch(...){return {};}
        if(!plan)return {S::denied,std::move(before)};
        std::size_t weapon_at=units_.size(),ammo_at=units_.size();
        for(std::size_t n=0;n<units_.size();++n){const auto& u=units_[n];
            if(personal::weapon_kind(u.kind)&&u.logical==plan->pm_before.id)weapon_at=n;
            if(personal::ammo_kind(u.kind)&&u.logical==plan->ammo_before.id)ammo_at=n;}
        if(weapon_at>=units_.size()||ammo_at>=units_.size()||weapon_at==ammo_at)return {};
        auto& weapon=units_[weapon_at];auto& ammo=units_[ammo_at];
        auto* pm=dynamic_cast<LocalPM*>(weapon.local.get());auto* box=dynamic_cast<LocalAmmo*>(ammo.local.get());
        auto* entity=dynamic_cast<CSE_ALifeItemAmmo*>(ammo.entity.get());
        if(!pm||!box||!entity||!weapon.ticket||!ammo.ticket)return {};
        std::array<CCartridge,pm_recipe::max_private_magazine> cartridges;
        std::optional<cartridge_recipe::Recipe> recipe;
        u8 fmj_index{};
        const auto pm_before=plan->pm_before,ammo_before=plan->ammo_before,pm_after=plan->pm_after;
        try{
            if(!owned(*weapon.entity,*weapon.ticket,weapon.born.mark())||!owned(*ammo.entity,*ammo.ticket,ammo.born.mark())||
               !actual(*weapon.entity)||!actual(*ammo.entity)||!shape(se_))return {};
            const auto w=pm_exact(*weapon.local,*weapon.entity,weapon.logical),a=ammo_exact(*ammo.local,*ammo.entity,ammo.logical);
            if(!w||!a||!(*w==pm_before)||!(*a==ammo_before))return {};
            recipe=ammo_recipe::read(ammo_before);if(!recipe||recipe->loaded!=pm_recipe::loaded_ammo(pm_before))return {};
            const auto* section=native_weapon::ammo_section(recipe->loaded);if(!section)return {};
            fmj_index=pm->stock_weapon().GetAmmoType();
            // Preload genuine homogeneous stock cartridges with the exact
            // locally installed PM FMJ index. CWeaponAmmo::Get keeps some
            // cartridge fields; independently require the COMPLETE actual
            // stock output before any cartridge can credit the magazine.
            for(unsigned n=0;n<plan->moved;++n){cartridges[n].Load(section,fmj_index);
                if(!cartridge_recipe::matches(cartridges[n],*recipe,fmj_index))return {};}
        }catch(...){return {};}
        bool magazine_changed=false,committed_empty=false;
        auto inverse=[&]()->reload::Outcome{
            try{
                if(committed_empty)return {S::recovery,{}};
                if(magazine_changed&&!pm->set_rounds(*weapon.entity,pm_after,pm_before.rounds))return {S::recovery,{}};
                // The actual stock Get has only changed this exact native
                // box count and inventory invalidation. Retain the same box,
                // child ticket and CSE; a refused refill never creates a box.
                box->m_boxCurr=ammo_before.count;entity->a_elapsed=ammo_before.count;
                inv_.CalcTotalWeight();inv_.InvalidateState();
                auto restored=capture(actual);if(!restored||!(*restored==*before))return {S::recovery,{}};
                return {S::denied,std::move(restored)};
            }catch(...){return {S::recovery,{}};}
        };
        try{
            // Native actual decrement is the ordinary stock CWeaponAmmo
            // operation on the privately owned box. Nothing is credited from
            // an untrusted count or the persisted source profile alone.
            for(unsigned n=0;n<plan->moved;++n){
                if(!box->Get(cartridges[n])||box->m_boxCurr!=ammo_before.count-n-1||
                   !cartridge_recipe::matches(cartridges[n],*recipe,fmj_index))return inverse();
            }
            entity->a_elapsed=box->m_boxCurr; // exact native CSE mirror
            if(plan->ammo_after){
                const auto a=ammo_exact(*ammo.local,*ammo.entity,ammo.logical);
                if(!a||!(*a==*plan->ammo_after))return inverse();
            }else if(box->m_boxCurr||entity->a_elapsed||box->Useful())return inverse();
            // Stock SetAmmoElapsed inside the friend-only LocalPM transaction
            // creates the matching native magazine cartridges. Its native
            // CSE mirror and retained immutable PM state update together.
            if(!pm->set_rounds(*weapon.entity,pm_before,pm_after.rounds))return inverse();
            magazine_changed=true;
            const auto p=pm_exact(*weapon.local,*weapon.entity,weapon.logical);
            if(!p||!(*p==pm_after)||unsigned(p->rounds)+box->m_boxCurr!=unsigned(pm_before.rounds)+ammo_before.count||
               !actual(*weapon.entity)||!actual(*ammo.entity)||!owned(*weapon.entity,*weapon.ticket,weapon.born.mark())||
               !owned(*ammo.entity,*ammo.ticket,ammo.born.mark()))return inverse();
            if(!plan->ammo_after){
                // Only an ACTUALLY empty box is retired. Same exact stock
                // private parent/child inverse as ordinary supply debit;
                // the weapon and every unrelated native object remain.
                const auto layout=stock_layout();if(!layout)return inverse();const auto ruck_at=layout->ruck_before(ammo_at);
                if(box->m_boxCurr||entity->a_elapsed||box->Useful()||inv_.m_all[ammo_at]!=&ammo.local->item()||
                   ruck_at>=inv_.m_ruck.size()||inv_.m_ruck[ruck_at]!=&ammo.local->item()||se_.children[ammo_at]!=entity->ID)return inverse();
                committed_empty=true;
                auto& item=ammo.local->item();inv_.m_all.erase(inv_.m_all.begin()+ammo_at);inv_.m_ruck.erase(inv_.m_ruck.begin()+ruck_at);
                se_.children.erase(se_.children.begin()+ammo_at);ammo.local->parent(nullptr);item.m_pInventory=nullptr;item.m_ItemCurrPlace.type=eItemPlaceUndefined;
                entity->owner=nullptr;entity->ID_Parent=UINT16_MAX;
                // A failed exact native registry inverse cannot be replayed
                // as a new refill or misrepresented as a recoverable denial.
                try{if(!remove(*entity,*ammo.ticket))std::terminate();}catch(...){std::terminate();}
                ammo.ticket.reset();ammo.born.retire();ammo.local->object().setID(UINT16_MAX);units_.erase(units_.begin()+ammo_at);
            }
            inv_.CalcTotalWeight();inv_.InvalidateState();
            auto after=capture(actual);
            if(!after||!(*after==plan->after))return committed_empty?reload::Outcome{S::recovery,{}}:inverse();
            return {S::applied,std::move(after)}; // actual native conserved assets, not a projected result
        }catch(...){return committed_empty?reload::Outcome{S::recovery,{}}:inverse();}
    }
    bool can_pickup(const personal::State& expected,const Exact& exact,personal::Kind kind=personal::Kind::medkit,const std::optional<personal::Item>& weapon={},std::optional<personal::OutfitSection> outfit={},const std::optional<personal::Item>& ammo={})const{
        const bool jacket=kind==personal::Kind::jacket,echo=kind==personal::Kind::echo,medusa=kind==personal::Kind::medusa;const auto* recipe=resident_inventory::recipe(kind);
        if(!world_pickup::supported(kind)||(!jacket&&!echo&&!medusa&&!weapon&&!ammo&&!recipe))return false;
        auto now=capture(exact);const auto projected=world_pickup::project_ruck_pickup(expected,kind,weapon,outfit,ammo);
        if(!now||!(*now==expected)||!projected)return false;
        float weight{};
        if(weapon){
            const auto* row=world_pickup::acquired_weapon(expected,*projected);
            if(!row)return false;
            auto local=create_pm_local(*row);EntityOwner e(create_pm_entity(*row));
            if(!local||!e)return false;const auto readback=pm_exact(*local,*e,row->id);
            if(!readback||!(*readback==*row))return false;weight=local->item().Weight();
        }else if(ammo){
            const auto* row=world_pickup::acquired_ammo(expected,*projected);if(!row)return false;
            auto local=create_ammo_local(*row);EntityOwner e(create_ammo_entity(*row));
            if(!local||!e)return false;const auto readback=ammo_exact(*local,*e,row->id);
            if(!readback||!(*readback==*row))return false;weight=local->item().Weight();
        }else if(jacket){
            // Before destroying a real public jacket, prove the exact next
            // detached private native resource/CSE and full capacity. No
            // child registration or durable grant in this preflight.
            const auto row=std::find_if(projected->items.begin(),projected->items.end(),[](const auto& item){return item.kind==personal::Kind::jacket;});
            if(row==projected->items.end())return false;
            auto local=create_jacket_local(*row);EntityOwner e(create_jacket_entity(*row));
            if(!local||!e)return false;const auto readback=jacket_exact(*local,*e,row->id);
            if(!readback||!(*readback==*row))return false;weight=local->item().Weight();
        }else if(echo){
            // Genuine detached stock detector and server child preflight
            // before deleting that actual public source; no grant yet.
            const auto row=std::find_if(projected->items.begin(),projected->items.end(),[](const auto& item){return item.kind==personal::Kind::echo;});
            if(row==projected->items.end())return false;
            auto local=create_echo_local(*row);EntityOwner e(create_echo_entity(*row));
            if(!local||!e)return false;const auto readback=echo_exact(*local,*e,row->id);
            if(!readback||!(*readback==*row))return false;weight=local->item().Weight();
        }else if(medusa){
            const auto row=std::find_if(projected->items.begin(),projected->items.end(),[](const auto& item){return item.kind==personal::Kind::medusa;});
            if(row==projected->items.end())return false;
            auto local=create_medusa_local(*row);EntityOwner e(create_medusa_entity(*row));
            if(!local||!e)return false;const auto readback=medusa_exact(*local,*e,row->id);
            if(!readback||!(*readback==*row))return false;weight=local->item().Weight();
        }else{
            const auto installed=resident_inventory::NativeSupply::private_recipe(kind);if(!installed)return false;
            weight=pSettings->r_float(installed->section,"inv_weight");
            if(installed->cls==resident_inventory::NativeSupply::cop_food){
                auto local=create_local(*installed);EntityOwner e(xr_new<CSE_ALifeItem>(installed->section));
                if(!local||!e)return false;e->init();
                e->State.position=e->o_Position;const auto flags=e->m_flags.get();e->m_wVersion=SPAWN_VERSION;
                e->m_bALifeControl=false;e->m_bDirectControl=false;e->m_flags.set(e->flCanSave|e->flInteractive|e->flUsefulForAI|e->flVisibleForAI,false);
                e->s_flags.set(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM,false);
                Unit trial{kind,1,std::move(local),std::move(e),{},{},flags};
                if(!unit_ok(trial,false)||trial.local->item().Weight()!=weight)return false;
            }
        }
        for(const auto& u:units_)weight+=u.local->item().Weight();
        return std::isfinite(weight)&&std::isfinite(inv_.GetMaxWeight())&&weight<=inv_.GetMaxWeight();
    }
    // Actual row projection owns every constituent local unit and native
    // server child ticket. This is read-only and cannot create inventory.
    std::optional<remote_native_bag::Source> private_bag_edition(const personal::State& expected,const Exact& actual,const Own& owned) const {
        if(!actual||!owned||pending_||!shape(se_))return {};
        const auto reread=capture(actual);if(!reread||!(*reread==expected))return {};
        remote_native_bag::Source source;source.bag=identity_.mark();source.units.reserve(units_.size());
        auto display=expected; // exact native OH projection, not a save/custody edit
        float weight=0.f;
        for(const auto& u:units_){
            if(!u.entity||!u.local||!u.ticket||!actual(*u.entity)||!owned(*u.entity,*u.ticket,u.born.mark()))return {};
            // Identical stock Weight() sum/order as CInventory::CalcTotalWeight.
            const float one=u.local->item().Weight();if(!std::isfinite(one)||one<0.f)return {};
            weight+=one;source.units.push_back({u.logical,u.born.mark()});
            if(personal::weapon_kind(u.kind)||u.kind==personal::Kind::jacket){
                auto row=std::find_if(display.items.begin(),display.items.end(),[&](const auto& item){return item.id==u.logical&&item.kind==u.kind;});
                if(row==display.items.end())return {};
                const auto observed=remote_native_bag::observed_gear_row(*row,u.local->item().GetCondition(),u.entity->m_fCondition);
                if(!observed)return {};*row=*observed;
            }
        }
        const auto image=remote_native_bag::project(display,weight);if(!image)return {};
        source.image=*image;
        return source.valid()?std::optional<remote_native_bag::Source>{std::move(source)}:std::nullopt;
    }
    lifetime::Mark pickup_bag()const noexcept{return identity_.mark();}
    bool grant_removed_supply(const world_pickup::Key& key,const personal::State& expected,const Exact& exact,const Assign& assign,const Remove& remove){
        if(!assign||!remove||!key.bag.same(identity_.mark())||!can_pickup(expected,exact,key.kind,key.weapon,key.outfit,key.ammo))return false;
        const auto result=world_pickup::project_ruck_pickup(expected,key);if(!result)return false;
        u16 logical=0;
        if(key.weapon){const auto* row=world_pickup::acquired_weapon(expected,*result);if(row)logical=row->id;}
        else if(key.ammo){const auto* row=world_pickup::acquired_ammo(expected,*result);if(row)logical=row->id;}
        else for(const auto& row:result->items)if(row.kind==key.kind){logical=row.id;break;}
        if(!logical)return false;
        if(!world_pickup::journal().claim(key,identity_.mark(),world_pickup::Clock::now()))return false;
        // Construct the private unit only after real public source removal.
        // No public spawn, stock actor inventory call or cloning old CSE.
        std::unique_ptr<LocalUnit> local;EntityOwner e;
        if(key.kind==personal::Kind::weapon){
            const auto row=std::find_if(result->items.begin(),result->items.end(),[&](const auto& item){return item.id==logical&&item.kind==key.kind;});
            if(row==result->items.end())return false;local=create_pm_local(*row);e.reset(create_pm_entity(*row));
            if(!local||!e)return false;const auto actual=pm_exact(*local,*e,logical);if(!actual||!(*actual==*row))return false;
        }else if(key.kind==personal::Kind::ammo){
            const auto row=std::find_if(result->items.begin(),result->items.end(),[&](const auto& item){return item.id==logical&&item.kind==key.kind;});
            if(row==result->items.end())return false;local=create_ammo_local(*row);e.reset(create_ammo_entity(*row));
            if(!local||!e)return false;const auto actual=ammo_exact(*local,*e,logical);if(!actual||!(*actual==*row))return false;
        }else if(key.kind==personal::Kind::jacket){
            const auto row=std::find_if(result->items.begin(),result->items.end(),[&](const auto& item){return item.id==logical&&item.kind==key.kind;});
            if(row==result->items.end())return false;local=create_jacket_local(*row);e.reset(create_jacket_entity(*row));
            if(!local||!e)return false;const auto actual=jacket_exact(*local,*e,logical);if(!actual||!(*actual==*row))return false;
        }else if(key.kind==personal::Kind::echo){
            const auto row=std::find_if(result->items.begin(),result->items.end(),[&](const auto& item){return item.id==logical&&item.kind==key.kind;});
            if(row==result->items.end())return false;local=create_echo_local(*row);e.reset(create_echo_entity(*row));
            if(!local||!e)return false;const auto actual=echo_exact(*local,*e,logical);if(!actual||!(*actual==*row))return false;
        }else if(key.kind==personal::Kind::medusa){
            const auto row=std::find_if(result->items.begin(),result->items.end(),[&](const auto& item){return item.id==logical&&item.kind==key.kind;});
            if(row==result->items.end())return false;local=create_medusa_local(*row);e.reset(create_medusa_entity(*row));
            if(!local||!e)return false;const auto actual=medusa_exact(*local,*e,logical);if(!actual||!(*actual==*row))return false;
        }else{
            const auto recipe=resident_inventory::NativeSupply::private_recipe(key.kind);if(!recipe)return false;local=create_local(*recipe);e.reset(xr_new<CSE_ALifeItem>(recipe->section));
            if(!local||!e)return false;e->init();
        }
        e->State.position=e->o_Position;const auto flags=e->m_flags.get();e->m_wVersion=SPAWN_VERSION;e->m_bALifeControl=false;e->m_bDirectControl=false;
        e->m_flags.set(e->flCanSave|e->flInteractive|e->flUsefulForAI|e->flVisibleForAI,false);
        e->s_flags.set(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM,false);
        Unit u{key.kind,logical,std::move(local),std::move(e),{},{},flags};
        if(!unit_ok(u,false))return false;
        const auto n=units_.size()+1;units_.reserve(n);inv_.m_all.reserve(n);inv_.m_ruck.reserve(n);se_.children.reserve(n);
        if(!assign(*u.entity,u.born.mark(),u.ticket))return false;
        if(!u.ticket||u.entity->ID==key.id){if(!u.ticket||!remove(*u.entity,*u.ticket))std::terminate();return false;}
        const auto at=static_cast<std::size_t>(std::upper_bound(units_.begin(),units_.end(),logical,
            [](u16 id,const Unit& value){return id<value.logical;})-units_.begin());
        const auto layout=stock_layout();if(!layout){if(!remove(*u.entity,*u.ticket))std::terminate();return false;}
        const auto ruck_at=layout->ruck_before(at);
        auto& i=u.local->item();auto& entity=*u.entity;
        u.local->object().setID(entity.ID);u.local->parent(&actor_);i.m_pInventory=&inv_;i.m_ItemCurrPlace.type=eItemPlaceRuck;
        entity.owner=&client_;entity.ID_Parent=se_.ID;
        inv_.m_all.insert(inv_.m_all.begin()+at,&i);inv_.m_ruck.insert(inv_.m_ruck.begin()+ruck_at,&i);se_.children.insert(se_.children.begin()+at,entity.ID);
        units_.insert(units_.begin()+at,std::move(u));inv_.CalcTotalWeight();inv_.InvalidateState();
        const auto after=capture(exact);return after&&*after==*result;
    }
    bool grant_removed_medkit(const world_pickup::Key& key,const personal::State& expected,const Exact& exact,const Assign& assign,const Remove& remove){
        return key.kind==personal::Kind::medkit&&grant_removed_supply(key,expected,exact,assign,remove);
    }
private:
    std::optional<debit::Unit> select_jacket_drop(const personal::State& expected,const Exact& actual,const Own& owned) const{
        if(!actual||!owned)return {};
        const auto before=capture(actual);if(!before||!(*before==expected)||!world_drop::project_jacket(*before))return {};
        const auto row=std::find_if(before->items.begin(),before->items.end(),[](const auto& item){return item.kind==personal::Kind::jacket;});
        if(row==before->items.end())return {};
        const auto u=std::find_if(units_.begin(),units_.end(),[&](const auto& unit){return unit.logical==row->id&&unit.kind==personal::Kind::jacket;});
        if(u==units_.end()||!u->ticket||!actual(*u->entity)||!owned(*u->entity,*u->ticket,u->born.mark()))return {};
        auto* jacket=dynamic_cast<LocalJacket*>(u->local.get());const auto exact_row=jacket_exact(*u->local,*u->entity,u->logical);
        if(!exact_row||!(*exact_row==*row)||!jacket||!jacket->public_drop_ready(*u->entity,u->logical))return {};
        return debit::Unit{u->logical,u->entity->ID,&u->local->item().object(),static_cast<const CSE_Abstract*>(u->entity.get()),u->born.mark(),*u->ticket};
    }
    std::optional<debit::Unit> select_echo_drop(const personal::State& expected,const Exact& actual,const Own& owned,bool stock_load=true) const{
        if(!actual||!owned)return {};
        const auto before=capture(actual);if(!before||!(*before==expected)||!world_drop::project_echo(*before))return {};
        const auto row=std::find_if(before->items.begin(),before->items.end(),[](const auto& item){return item.kind==personal::Kind::echo;});
        if(row==before->items.end())return {};
        const auto u=std::find_if(units_.begin(),units_.end(),[&](const auto& unit){return unit.logical==row->id&&unit.kind==personal::Kind::echo;});
        if(u==units_.end()||!u->ticket||!actual(*u->entity)||!owned(*u->entity,*u->ticket,u->born.mark()))return {};
        auto* echo=dynamic_cast<LocalEcho*>(u->local.get());const auto exact_row=echo_exact(*u->local,*u->entity,u->logical);
        if(!exact_row||!(*exact_row==*row)||!echo||!echo->public_drop_ready(*u->entity,u->logical,stock_load))return {};
        return debit::Unit{u->logical,u->entity->ID,&u->local->item().object(),static_cast<const CSE_Abstract*>(u->entity.get()),u->born.mark(),*u->ticket};
    }
public:
    bool can_drop_echo(const personal::State& expected,const Exact& actual,const Own& owned)const{
        return bool(select_echo_drop(expected,actual,owned,false)); // no installed sound/list scan in each readiness frame
    }
    bool can_drop_jacket(const personal::State& expected,const Exact& actual,const Own& owned)const{
        return bool(select_jacket_drop(expected,actual,owned));
    }
    // Actual world handoff: the *same* CSE and reserved server ID become
    // owned by the stock ALife registry, not a private ground proxy or a
    // second spawn. The former inert local carried representation retires.
    // The promoter must restore all private native fields if it refuses.
    std::optional<world_drop::Promotion> drop_first(const personal::State& expected,personal::Kind kind,
        const Exact& actual,const Own& owned,const Promote& promote){
        if(!promote||!owned||world_drop::journal().blocked()||world_pickup::journal().blocked())return {};
        std::optional<debit::Unit> selection;personal::State projected;
        const bool jacket=kind==personal::Kind::jacket,echo=kind==personal::Kind::echo;
        if(jacket){
            // No jacket in the consuming debit or generic transfer allowlist.
            // Select the real sole passive native child from a complete bag
            // readback, not a peer-provided logical or engine ID.
            const auto after=world_drop::project_jacket(expected);if(!after)return {};
            selection=select_jacket_drop(expected,actual,owned);if(!selection)return {};
            projected=*after;
        }else if(echo){
            // Same actual protected Echo CSE, not a generic consuming debit
            // or a new stock detector, and no active detector/HUD callback.
            const auto after=world_drop::project_echo(expected);if(!after)return {};
            selection=select_echo_drop(expected,actual,owned);if(!selection)return {};
            projected=*after;
        }else{
            const auto plan=debit_plan(expected,kind,1,actual,owned);if(!plan)return {};
            selection.emplace(plan->units.front());projected=plan->after;
        }
        const auto& wanted=*selection; // all state growth before native transfer
        const auto hold=(jacket||echo)?checkout_world(wanted.logical,kind,actual,true):begin_withdrawal(wanted.logical,kind,actual);
        if(!hold)return {};
        auto& u=units_[pending_->index];const auto key_id=u.entity->ID;const auto birth=u.born.mark(),bag=identity_.mark();
        auto undo=[&](){
            try{if(!restore_withdrawal(*hold,actual))std::terminate();}
            catch(...){std::terminate();}
            return std::optional<world_drop::Promotion>{};
        };
        bool ready=false;
        try{ready=wanted.birth.same(birth)&&u.ticket&&wanted.ticket.same(*u.ticket)&&wanted.native==key_id&&
            wanted.entity==static_cast<const CSE_Abstract*>(u.entity.get())&&wanted.object==&u.local->item().object()&&
            shape(se_)&&actual(*u.entity)&&owned(*u.entity,*u.ticket,birth);}
        catch(...){return undo();}
        if(!ready)return undo();
        std::optional<world_drop::Key> key;
        try{key=promote(*u.entity,*u.ticket,birth,bag,u.world_flags);}
        catch(...){return undo();}
        if(!key)return undo();
        if(!world_drop::valid(*key)||key->kind!=kind||key->id!=key_id||key->entity!=static_cast<const CSE_Abstract*>(u.entity.get())||
           !key->birth.same(birth)||!key->bag.same(bag)||u.entity->ID!=key_id||
           !world_drop::journal().owns_awaiting(*key))std::terminate();
        // Irreversible adoption is already proved by the native promoter.
        // Do not call erase/FreeID on the new world entity. The next stock
        // ALife switch will create the ordinary online local representation.
        auto retained=std::move(u.born);u.entity.release();u.ticket.reset();u.local->object().setID(UINT16_MAX);
        const auto at=pending_->index;pending_.reset();units_.erase(units_.begin()+at);
        if(!shape(se_))std::terminate();
        return world_drop::Promotion{*key,std::move(projected),std::move(retained)};
    }
    bool unlink(const Remove& remove,const Exact& exact){
        if(!remove||!exact||!cancel_pending(exact)||!shape(se_))return false;
        for(const auto& u:units_)if(!exact(*u.entity))return false;
        const auto layout=stock_layout();if(!layout)return false;
        if(layout->belt){const auto at=*layout->belt;auto& u=units_[at];const auto row=medusa_exact(*u.local,*u.entity,u.logical);
            if(!row||!change_native_medusa_belt(at,false,*row,exact))return false;}
        if(layout->held){const auto at=*layout->held;auto& u=units_[at];
            if(personal::weapon_kind(u.kind)){const auto row=pm_exact(*u.local,*u.entity,u.logical);if(!row||!change_native_hand(at,false,*row,exact))return false;}
            else if(u.kind==personal::Kind::echo){const auto row=echo_exact(*u.local,*u.entity,u.logical);if(!row||!change_native_echo(at,false,*row,exact))return false;}
            else return false;}
        if(layout->outfit){const auto at=*layout->outfit;auto& u=units_[at];
            auto* jacket=dynamic_cast<LocalJacket*>(u.local.get());if(!jacket)return false;
            jacket->abandon_stock_wear(); // old durable group survives any uncertain native wear
            const auto row=jacket_exact(*u.local,*u.entity,u.logical);
            if(!row||!change_native_outfit(at,false,*row,exact))return false;}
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
