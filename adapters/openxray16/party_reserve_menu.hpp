#pragma once
#include "party_reserve_native.hpp"
#include "runtime_api.hpp"
#include "dialogue_view.hpp"
#include "journal_view.hpp"
#include "xrEngine/GameFont.h"
#include "xrEngine/StringTable/StringTable.h"
namespace oxrmp::reserve_menu {
inline constexpr u32 first=0x50520000u;
struct Choice {std::uint64_t epoch{},generation{},cookie{};std::optional<reserve::Item> item;std::optional<JournalKey> task;bool remove=false;};
inline Choice& choice(){static Choice state;return state;}
inline bool clicked(u32 tag,CInventoryItem& item){
    if(tag<first||tag>first+2)return false;
    auto c=choice();choice()={};auto& store=reserve::local_store();
    if(!native::shared_campaign()||!native::is_host()||runtime::campaign_actions_blocked()||c.epoch!=native::connection_epoch()||c.generation!=store.generation())return true;
    auto now=reserve_native::inspect(item);
    if(!c.item||!now||!(*now==*c.item)||!native::handoff_same_item(now->local,c.cookie))return true;
    if(tag==first+2 && c.remove)store.erase(now->local);
    else if(tag==first && !c.remove)store.mark(*now,{});
    else if(tag==first+1 && !c.remove && c.task && reserve_native::tracked()==c.task)store.mark(*now,*c.task);
    reserve_native::update(true);return true;
}
// A grouped UI cell represents a stack of native items, not one item with a
// manipulable count. This menu marks only its actual displayed representative.
inline bool rows(CUIPropertiesBox& box,CInventoryItem& item){
    auto& c=choice();c={};if(!native::shared_campaign()||!native::is_host()||runtime::campaign_actions_blocked())return false;
    reserve_native::update(true);
    c.item=reserve_native::inspect(item);if(!c.item)return false;
    CUIListBox* list=nullptr;
    for(auto* child:box.GetChildWndList())if(auto* cand=smart_cast<CUIListBox*>(child)){
        if(list)return false;
        list=cand;
    }
    if(!list)return false;
    const auto language=StringTable().GetCurrentLanguage();const std::string_view lang=language.c_str()?language.c_str():"";
    const bool ru=lang=="rus"||lang=="ru"||lang=="russian"||lang=="Russian";
    c.epoch=native::connection_epoch();c.generation=reserve::local_store().generation();
    c.cookie=native::handoff_watch_item(c.item->local);if(!c.cookie)return false;
    auto add=[&](u32 tag,const char* en,auto translated){
        auto* row=list->AddItem();auto* font=row->GetFont();
        auto label=dialogue_view::for_font(journal_view::tr(ru,en,translated),font&&font->IsMultibyte(),ru);
        row->SetText(label.c_str());row->SetTAG(tag);row->SetTextColor(0xffb0e6cbu);};
    c.remove=reserve::local_store().marked(c.item->local);
    if(c.remove)add(first+2,"Release reserve (1 item)",u8"Снять резерв (1 предмет)");
    else {
        add(first,"Reserve for squad (1 item)",u8"В резерв отряда (1 предмет)");
        c.task=reserve_native::tracked();
        if(c.task)add(first+1,"Reserve for tracked task (1 item)",u8"В резерв задания (1 предмет)");
    }
    return true;
}
}
