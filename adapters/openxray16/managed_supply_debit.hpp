#pragma once
#include "pending_inventory_activation.hpp"
#include "native_guest_lifecycle.hpp"
#include <algorithm>
#include <vector>
#include <optional>

namespace oxrmp::managed_supply::debit {
// Host-only receipt. No stock/peer ID passed as a selector. A native debit
// must first prove an original *consuming* action, NOT a trade or transfer.
inline bool supply(personal::Kind kind)noexcept{
    return std::find(resident_inventory::supplies.begin(),resident_inventory::supplies.end(),kind)!=resident_inventory::supplies.end();
}
inline std::optional<personal::State> project(const personal::State& before,personal::Kind kind,std::uint16_t count){
    if(!pending_inventory::managed_state(before)||!supply(kind)||!count||count>personal::capacity)return {};
    auto after=before;auto left=count;
    // Logical stack identity is stable within a personal profile. Spend the
    // earliest matching logical stack(s), never a choice of native world ID.
    for(auto at=after.items.begin();at!=after.items.end()&&left;){
        if(at->kind!=kind){++at;continue;}
        const auto n=(std::min)(at->count,left);left-=n;at->count-=n;
        if(!at->count)at=after.items.erase(at);else ++at;
    }
    return !left&&pending_inventory::managed_state(after)?std::optional<personal::State>{std::move(after)}:std::nullopt;
}
// Distinct narrow paid treatment of a fully captured worn stock owner.
// No quest debit, food, transfer, belt or generic worn inventory grant.
enum class Mode{ordinary,worn_medicine,worn_consumable,belt_food,belt_antirad,belt_medicine};
inline std::optional<personal::State> project_worn_medicine(const personal::State& before,personal::Kind kind,std::uint16_t count){
    if(!pending_inventory::managed_worn_checkpoint_state(before)||before.belt||before.detector||
       (kind!=personal::Kind::medkit&&kind!=personal::Kind::bandage)||count!=1||
       (kind==personal::Kind::bandage&&before.wounds->rows.empty()))return {};
    auto after=before;
    const auto at=std::find_if(after.items.begin(),after.items.end(),[&](const auto& item){return item.kind==kind;});
    if(at==after.items.end()||!at->count)return {};
    if(!--at->count)after.items.erase(at);
    return pending_inventory::managed_worn_checkpoint_state(after)?std::optional<personal::State>{std::move(after)}:std::nullopt;
}
inline std::optional<personal::State> project_worn_consumable(const personal::State& before,personal::Kind kind,std::uint16_t count){
    if(!pending_inventory::managed_worn_checkpoint_state(before)||before.belt||before.detector||
       (kind!=personal::Kind::antirad&&kind!=personal::Kind::bread&&kind!=personal::Kind::sausage&&kind!=personal::Kind::tin)||count!=1)return {};
    auto after=before;
    const auto at=std::find_if(after.items.begin(),after.items.end(),[&](const auto& item){return item.kind==kind;});
    if(at==after.items.end()||!at->count)return {};
    if(!--at->count)after.items.erase(at);
    return pending_inventory::managed_worn_checkpoint_state(after)?std::optional<personal::State>{std::move(after)}:std::nullopt;
}
// Distinct paid HP food with an actual Sunrise/Medusa belt.
// This projection preserves the entire current belt and pending native dose.
inline bool food_kind(personal::Kind kind)noexcept{
    return kind==personal::Kind::bread||kind==personal::Kind::sausage||kind==personal::Kind::tin;
}
inline std::optional<personal::State> project_belt_food(const personal::State& before,personal::Kind kind,std::uint16_t count){
    if(!pending_inventory::managed_worn_checkpoint_state(before)||!before.belt||!before.medusa_clock||before.detector||
       !food_kind(kind)||count!=1)return {};
    auto after=before;
    const auto at=std::find_if(after.items.begin(),after.items.end(),[&](const auto& item){return item.kind==kind;});
    if(at==after.items.end()||!at->count)return {};
    if(!--at->count)after.items.erase(at);
    return pending_inventory::managed_worn_checkpoint_state(after)?std::optional<personal::State>{std::move(after)}:std::nullopt;
}
// Separate original timed anti-rad transaction. It retains the full
// pending artifact clock; no other consumable or quest debit is admitted.
inline std::optional<personal::State> project_belt_antirad(const personal::State& before,personal::Kind kind,std::uint16_t count){
    if(!pending_inventory::managed_worn_checkpoint_state(before)||!before.belt||!before.medusa_clock||before.detector||
       kind!=personal::Kind::antirad||count!=1)return {};
    auto after=before;
    const auto at=std::find_if(after.items.begin(),after.items.end(),[&](const auto& item){return item.kind==kind;});
    if(at==after.items.end()||!at->count)return {};
    if(!--at->count)after.items.erase(at);
    return pending_inventory::managed_worn_checkpoint_state(after)?std::optional<personal::State>{std::move(after)}:std::nullopt;
}
// Exact original timed wound medicine with the same protected V13 belt.
// Retain the independent artifact clock even when its dose is pending.
inline std::optional<personal::State> project_belt_medicine(const personal::State& before,personal::Kind kind,std::uint16_t count){
    if(!pending_inventory::managed_worn_checkpoint_state(before)||!before.belt||!before.medusa_clock||before.detector||
       (kind!=personal::Kind::medkit&&kind!=personal::Kind::bandage)||count!=1||
       (kind==personal::Kind::bandage&&before.wounds->rows.empty()))return {};
    auto after=before;
    const auto at=std::find_if(after.items.begin(),after.items.end(),[&](const auto& item){return item.kind==kind;});
    if(at==after.items.end()||!at->count)return {};
    if(!--at->count)after.items.erase(at);
    return pending_inventory::managed_worn_checkpoint_state(after)?std::optional<personal::State>{std::move(after)}:std::nullopt;
}
using Ticket=native_guest_lifecycle::Gate::ChildTicket;
struct Unit{
    std::uint16_t logical,native;
    const void* object;const void* entity;
    lifetime::Mark birth;
    Ticket ticket;
    bool same(const Unit& rhs)const noexcept{
        return logical==rhs.logical&&native==rhs.native&&object==rhs.object&&entity==rhs.entity&&
            birth.same(rhs.birth)&&ticket.same(rhs.ticket);
    }
};
struct Plan{
    personal::Kind kind;std::uint16_t count;
    personal::State before,after;
    std::vector<Unit> units;
    lifetime::Mark owner;
    Mode mode=Mode::ordinary;
};
inline bool valid(const Plan& p,Mode expected=Mode::ordinary){
    if(p.mode!=expected||(p.mode!=Mode::ordinary&&p.mode!=Mode::worn_medicine&&p.mode!=Mode::worn_consumable&&p.mode!=Mode::belt_food&&p.mode!=Mode::belt_antirad&&p.mode!=Mode::belt_medicine))return false;
    const auto after=p.mode==Mode::belt_medicine?project_belt_medicine(p.before,p.kind,p.count):
        p.mode==Mode::belt_antirad?project_belt_antirad(p.before,p.kind,p.count):
        p.mode==Mode::belt_food?project_belt_food(p.before,p.kind,p.count):
        p.mode==Mode::worn_consumable?project_worn_consumable(p.before,p.kind,p.count):
        p.mode==Mode::worn_medicine?project_worn_medicine(p.before,p.kind,p.count):project(p.before,p.kind,p.count);
    if(!p.owner.alive()||!after||!(*after==p.after)||p.units.size()!=p.count)return false;
    std::size_t n=0;
    for(const auto& row:p.before.items){
        if(row.kind!=p.kind)continue;
        for(unsigned k=0;k<row.count&&n<p.units.size();++k,++n){
            const auto& u=p.units[n];
            if(u.logical!=row.id||!u.native||u.native==UINT16_MAX||!u.object||!u.entity||
               u.object==u.entity||!u.birth.alive()||p.owner.same(u.birth))return false;
            for(std::size_t earlier=0;earlier<n;++earlier){
                const auto& a=p.units[earlier];
                if(a.native==u.native||a.object==u.object||a.entity==u.entity||a.birth.same(u.birth)||a.ticket.same(u.ticket))return false;
            }
        }
    }
    return n==p.units.size();
}
inline bool same(const Plan& a,const Plan& b,Mode expected=Mode::ordinary){
    return valid(a,expected)&&valid(b,expected)&&a.owner.same(b.owner)&&a.mode==b.mode&&a.kind==b.kind&&a.count==b.count&&a.before==b.before&&a.after==b.after&&
        a.units.size()==b.units.size()&&std::equal(a.units.begin(),a.units.end(),b.units.begin(),
            [](const Unit& x,const Unit& y){return x.same(y);});
}
}
