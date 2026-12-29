#pragma once
#include "Actor.h"
#include "handoff_item.hpp"
#include "host_ruck_transfer_ui.hpp"
#include "party_reserve_menu.hpp"
#include "dialogue_transport.hpp"
#include "coop_peer_view.hpp"
#include "dialogue_view.hpp"
#include "oxrmp/handoff.hpp"
#include "oxrmp/dropin_bootstrap.hpp"
#include "xrEngine/GameFont.h"
#include "xrEngine/StringTable/StringTable.h"
#include <cstdlib>
namespace oxrmp::transfer_preview {
// Tags select transient rows by index, never a borrowed script or engine pointer.
constexpr u32 tag_base=0x48540000u;
constexpr u32 stock_transfer_tag=0x48550000u;
struct Rows {std::array<std::uint64_t,8> targets{};std::uint64_t epoch{},cookie{};std::optional<handoff_item::Candidate> expected;bool ru{};std::vector<host_transfer_ui::Target> stock_targets;u16 stock_local=UINT16_MAX;u32 stock_spawned{}; bool stock_single{};};
inline Rows& menu_rows(){static Rows value;return value;}
inline bool clicked(u32 tag,CInventoryItem& item,bool single_cell){
    if(reserve_menu::clicked(tag,item))return true;
    if(tag>=stock_transfer_tag&&tag<stock_transfer_tag+bootstrap::max_managed_guests){
        auto r=menu_rows();menu_rows()={};const auto index=tag-stock_transfer_tag;
        if(r.stock_single!=single_cell||item.IsQuestItem()||!native::shared_campaign()||!native::is_host()||r.epoch!=native::connection_epoch()||
           item.object().ID()!=r.stock_local||item.object().spawn_time()!=r.stock_spawned||!native::handoff_same_item(r.stock_local,r.cookie)||
           index>=r.stock_targets.size()||!host_transfer_ui::stage(item,r.stock_targets[index],r.cookie,r.ru))
            native::talk_local(journal_view::tr(r.ru,"Transfer unavailable. Item not moved.",u8"Передача недоступна. Предмет не перемещён."));
        return true; // actual native stage, no consent-only preview path
    }
    if(tag<tag_base||tag>=tag_base+8)return false;
    auto r=menu_rows();menu_rows()={};auto index=tag-tag_base;
    auto f=peer_view::mailbox().read();auto c=single_cell?handoff_item::inspect(item):std::nullopt;
    if(!r.epoch||r.epoch!=f.epoch||!c||!r.expected||!native::handoff_same_item(c->local,r.cookie)||
       c->local!=r.expected->local||c->type!=r.expected->type||c->condition!=r.expected->condition||
       c->remaining!=r.expected->remaining||c->maximum!=r.expected->maximum||!r.targets[index]||!handoff_item::target_in_range(r.targets[index])||
       !native::handoff_offer(r.targets[index],c->local,c->type,c->condition,c->remaining,c->maximum,r.ru))
       native::talk_local(r.ru?"\xd0\x9f\xd1\x80\xd0\xb5\xd0\xb4\xd0\xbb\xd0\xbe\xd0\xb6\xd0\xb5\xd0\xbd\xd0\xb8\xd0\xb5\x20\xd0\xbd\xd0\xb5\xd0\xb4\xd0\xbe\xd1\x81\xd1\x82\xd1\x83\xd0\xbf\xd0\xbd\xd0\xbe\x2e\x20\xd0\xa0\xd1\x8e\xd0\xba\xd0\xb7\xd0\xb0\xd0\xba\x20\xd0\xbd\xd0\xb5\x20\xd0\xb8\xd0\xb7\xd0\xbc\xd0\xb5\xd0\xbd\xd1\x91\xd0\xbd\x2e":"Offer unavailable. Backpack unchanged.");
    return true;
}
inline bool add_rows(CUIPropertiesBox& box,CInventoryItem& item,bool single_cell) {
    auto& rows=menu_rows();rows={};
    if(native::shared_campaign()){
        const bool reserve_added=reserve_menu::rows(box,item);
        if(!native::is_host()||item.IsQuestItem())return reserve_added;
        auto targets=host_transfer_ui::targets(item);if(targets.empty()||targets.size()>bootstrap::max_managed_guests)return reserve_added;
        CUIListBox* list=nullptr;
        for(auto* child:box.GetChildWndList())if(auto* cand=smart_cast<CUIListBox*>(child)){if(list)return reserve_added;list=cand;}
        if(!list)return reserve_added;
        const auto lang=StringTable().GetCurrentLanguage();const std::string_view l=lang.c_str()?lang.c_str():"";
        const bool ru=l=="rus"||l=="ru"||l=="russian"||l=="Russian";
        // Both existing reserve and new transfer rows watch this SAME exact
        // stock object. Do not invalidate an existing reserve menu cookie.
        const auto& reserve=reserve_menu::choice();
        const auto local=item.object().ID();
        const auto cookie=reserve_added&&reserve.item&&reserve.item->local==local?reserve.cookie:native::handoff_watch_item(local);
        if(!cookie)return reserve_added;
        rows.epoch=native::connection_epoch();rows.stock_local=local;rows.stock_spawned=item.object().spawn_time();
        // Grouping is UI-only. Pin the displayed head and let the existing
        // physical transfer debit ONE real stock object. PopChild can swap the
        // head without changing the cell address, so never use that address.
        rows.cookie=cookie;rows.ru=ru;rows.stock_single=single_cell;rows.stock_targets=std::move(targets);
        for(std::size_t n=0;n<rows.stock_targets.size();++n){
            auto* entry=list->AddItem();auto* font=entry->GetFont();
            const auto prefix=single_cell?journal_view::tr(ru,"Transfer to player P",u8"Передать игроку P"):
                journal_view::tr(ru,"Transfer one to player P",u8"Передать 1 шт. игроку P");
            auto label=std::string(prefix)+std::to_string(rows.stock_targets[n].slot);
            if(!rows.stock_targets[n].nickname.empty())label+=" ("+rows.stock_targets[n].nickname+")";
            const auto text=dialogue_view::for_font(label,font&&font->IsMultibyte(),ru);
            entry->SetText(text.c_str());entry->SetTAG(stock_transfer_tag+static_cast<u32>(n));entry->SetTextColor(0xffb0e6cbu);
        }
        return true;
    }
    if(!native::handoff_enabled()||!single_cell)return false;
    auto c=handoff_item::inspect(item);if(!c)return false;
    auto frame=peer_view::mailbox().read();if(!frame.count||!g_pGameLevel->name().c_str()||
        !peer_view::current(frame,g_pGameLevel->name().c_str()))return false;
    const auto lang=StringTable().GetCurrentLanguage();const std::string_view l=lang.c_str()?lang.c_str():"";
    const bool ru=l=="rus"||l=="ru"||l=="russian"||l=="Russian";
    const auto actor=g_actor->Position();const auto now=peer_view::Clock::now();
    // The overlay ships only xrGame. Use existing exported methods on the
    // stock properties box's list child; no dependency on patched xrUICore.
    CUIListBox* list=nullptr;
    for(auto* child:box.GetChildWndList()){
        if(auto* candidate=smart_cast<CUIListBox*>(child)){
            if(list)return false; // unknown skin/layout: never guess
            list=candidate;
        }
    }
    if(!list)return false;
    rows.epoch=frame.epoch;rows.expected=c;rows.cookie=native::handoff_watch_item(c->local);rows.ru=ru;
    if(!rows.cookie)return false;
    bool added=false;
    for(std::size_t i=0;i<frame.count;++i){
        auto& p=frame.peers[i];if(!peer_view::nearby({actor.x,actor.y,actor.z},p,now))continue;
        std::string label=ru?"\xd0\x9f\xd1\x80\xd0\xb5\xd0\xb4\xd0\xbb\xd0\xbe\xd0\xb6\xd0\xb8\xd1\x82\xd1\x8c\x20\xd0\xb8\xd0\xb3\xd1\x80\xd0\xbe\xd0\xba\xd1\x83\x20\x50":"Offer to P";
        label+=std::to_string(p.id);label+=ru?"\x20\x28\xd0\xb1\xd0\xb5\xd0\xb7\x20\xd0\xbf\xd0\xb5\xd1\x80\xd0\xb5\xd0\xbc\xd0\xb5\xd1\x89\xd0\xb5\xd0\xbd\xd0\xb8\xd1\x8f\x29":" (consent only)";
        rows.targets[i]=p.id;
        auto* row=list->AddItem();
        auto* font=row->GetFont();
        const auto text=dialogue_view::for_font(label,font&&font->IsMultibyte(),ru);
        row->SetText(text.c_str());
        row->SetTAG(tag_base+static_cast<u32>(i));
        row->SetTextColor(0xffb0e6cbu);
        added=true;
    }
    return added;
}
}
