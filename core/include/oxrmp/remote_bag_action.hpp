#pragma once
#include "oxrmp/remote_native_bag.hpp"
#include "oxrmp/remote_native_inventory.hpp"
#include <algorithm>
#include <vector>
// The stock-looking detached bag can request existing typed own actions, not
// mutate a local item. OH is the current signed full personal bag; OI is the
// exact native action/readback. A click cannot name an unsupported native
// pointer or turn a stale/ambiguous row into another kind's action.
namespace oxrmp::remote_bag_action {
namespace na=native_guest_action;namespace rb=remote_native_bag;
using Verb=na::Verb;using Kind=personal::Kind;
inline std::vector<Verb> choices(const rb::Image& image,const na::Outcome& actual,std::uint16_t logical){
    std::vector<Verb> result;
    if(!logical||!rb::valid(image)||!na::valid(actual)||!actual.inventory_known||actual.status==na::Status::waiting||
       actual.status==na::Status::recovery||actual.status==na::Status::stale)return result;
    // Currency belongs to the independently signed OH Image, not OI Outcome.
    // Ordinary consume/drop/equip never authorize a payment; the separate
    // exact current native repair quote must independently match OH cash.
    const auto row=std::find_if(image.rows.begin(),image.rows.end(),[&](const auto& r){return r.id==logical;});
    if(row==image.rows.end())return result;
    const auto unique=std::count_if(image.rows.begin(),image.rows.end(),[&](const auto& r){return r.kind==row->kind;})==1;
    const bool match_medkit=actual.medkits&&row->count==actual.medkits;
    const auto add=[&](Verb v){if(remote_native_inventory::available(v,actual))result.push_back(v);};
    // The independently signed OH active equipment must agree with OI.
    // The original mechanic menu can repair an item without moving its slot.
    if(actual.repair_quote&&!image.detector&&!actual.echo_active&&row->id!=image.belt&&
       bool(image.outfit)==actual.jacket_active&&bool(image.belt)==actual.medusa_belt_active&&
       bool(image.hand)==actual.weapon.hand&&native_repair::matches(*actual.repair_quote,*row,image.money))add(Verb::repair_passive);
    switch(row->kind){
    case Kind::medkit:if(unique&&match_medkit){add(Verb::use_medkit);add(Verb::drop_medkit);}break;
    case Kind::bandage:if(unique&&actual.bandages_known&&row->count==actual.bandages){add(Verb::use_bandage);add(Verb::drop_bandage);}break;
    case Kind::antirad:case Kind::bread:case Kind::sausage:case Kind::tin:
        for(unsigned n=0;n<na::extended_kinds.size();++n)if(row->kind==na::extended_kinds[n]&&unique&&actual.extended.known&&row->count==actual.extended.counts[n]){
            add(na::consume_action(n));add(na::extended_action(n,true));break;}
        break;
    case Kind::jacket:if(unique&&actual.jacket_known&&actual.jacket_carried&&(row->id==image.outfit)==actual.jacket_active){
        add(actual.jacket_active?Verb::deactivate_jacket:Verb::activate_jacket);
        if(!image.outfit&&!image.detector&&row->count==1&&row->condition==1000&&
            personal::condition_float(*row)==std::optional<float>{1.f})add(Verb::drop_jacket);
    }break;
    case Kind::echo:if(unique&&actual.echo_known&&actual.echo_carried&&(row->id==image.detector)==actual.echo_active){
        add(actual.echo_active?Verb::deactivate_echo:Verb::activate_echo);
        if(!image.outfit&&!image.detector&&row->count==1&&row->condition==1000&&!row->condition_bits)add(Verb::drop_echo);
    }break;
    case Kind::medusa:if(unique&&actual.medusa_known&&actual.medusa_carried&&(row->id==image.belt)==actual.medusa_belt_active)
        add(actual.medusa_belt_active?Verb::unbelt_medusa:Verb::belt_medusa);break;
    case Kind::pm:case Kind::weapon:{
        // Equip/reload/holster only the real current selected weapon. The
        // existing carrier-cycling action is deliberately NOT a requested
        // arbitrary row selection, so clicking a different carrier cannot
        // silently operate on the weapon actually selected by the host.
        personal::State s;s.money=image.money;s.hand=image.hand;s.outfit=image.outfit;s.detector=image.detector;s.belt=image.belt;s.items=image.rows;
        const auto w=na::weapon_state(s);const auto& a=actual.weapon;
        if(!w||!w->known||!w->present||!a.present||!a.known||w->hand!=a.hand||w->rounds!=a.rounds||w->section!=a.section||w->capacity!=a.capacity||
           w->owned!=a.owned||w->selected!=a.selected||w->fire_mode!=a.fire_mode||w->reserve!=a.reserve||!na::same_reserves(*w,a))break;
        if(w->selected?row->id!=w->selected:na::weapon_count(*w)!=1)break;
        if(w->hand){if(row->id!=image.hand)break;add(Verb::reload_pm);add(Verb::holster_pm);}
        else if(!image.hand)add(Verb::equip_pm);
        break;}
    default:break;
    }
    return result;
}
struct Choice{std::uint64_t serial{},edition{};std::uint16_t logical{};Verb verb{};std::optional<native_repair::Quote> repair{};};
inline bool allowed(const Choice& choice,const rb::View& view,const na::Outcome& actual){
    if(!(choice.serial&&choice.edition==view.edition&&choice.logical))return false;
    if(na::repair_verb(choice.verb)?(!choice.repair||!actual.repair_quote||!(*choice.repair==*actual.repair_quote)):bool(choice.repair))return false;
    const auto available=choices(view.image,actual,choice.logical);
    return std::find(available.begin(),available.end(),choice.verb)!=available.end();
}
// Returned only after reusing the actual typed endpoint send. A view/status
// from another owner or another action ordinal cannot finish this click.
struct Ticket{std::uint32_t ordinal{};Verb verb{};};
}
