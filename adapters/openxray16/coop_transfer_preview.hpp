#pragma once
#include "Actor.h"
#include "coop_peer_view.hpp"
#include "dialogue_view.hpp"
#include "oxrmp/handoff.hpp"
#include "xrEngine/GameFont.h"
#include "xrEngine/StringTable/StringTable.h"
#include <cstdlib>
namespace oxrmp::transfer_preview {
inline bool add_rows(CUIPropertiesBox& box,CInventoryItem& item,bool single_cell) {
    const char* opt=std::getenv("OXRMP_TRANSFER_PREVIEW");
    if(!opt || std::string_view(opt)!="1" || !single_cell || !g_actor || !g_pGameLevel)return false;
    const auto frame=peer_view::mailbox().read();
    if(!frame.count || !g_pGameLevel->name().c_str() || !peer_view::current(frame,g_pGameLevel->name().c_str()))return false;
    auto& object=item.object();
    const auto* name=object.cNameSect().c_str();
    if(!name || !pSettings || !pSettings->section_exist(name) || !pSettings->line_exist(name,"class") ||
       !g_actor->getReady() || !g_actor->g_Alive() || g_actor->getDestroy() || g_actor!=Level().CurrentEntity() ||
       object.getDestroy() || !object.getReady())return false;
    handoff::Facts facts;
    facts.type=handoff::section(name);
    if(facts.type==handoff::Section::unknown)return false;
    auto& inv=g_actor->inventory();
    facts.in_own_ruck=object.H_Parent()==g_actor && item.m_pInventory==&inv &&
        item.CurrPlace()==eItemPlaceRuck && std::find(inv.m_all.begin(),inv.m_all.end(),&item)!=inv.m_all.end();
    if(!facts.in_own_ruck)return false;
    const auto* edible=item.cast_eatable_item();
    const float condition=item.GetCondition();
    facts.metadata_complete=edible && edible->GetRemainingUses()>0 && edible->GetRemainingUses()<=edible->GetMaxUses()
        && std::isfinite(condition) && condition>=0.f && condition<=1.f;
    facts.quest=item.IsQuestItem()!=0 || (pSettings->line_exist(name,"quest_item")&&pSettings->r_bool(name,"quest_item"));
    facts.story=object.story_id()!=INVALID_STORY_ID;
    facts.script=object.GetScriptBinderObject()!=nullptr || object.spawn_ini()!=nullptr || pSettings->line_exist(name,"script_binding");
    facts.special=item.is_helper_item() || item.has_any_upgrades();
    facts.trading_allowed=item.CanTake() && item.CanTrade();
    if(!handoff::previewable(facts))return false;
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
    bool added=false;
    for(std::size_t i=0;i<frame.count;++i){
        auto& p=frame.peers[i];if(!peer_view::nearby({actor.x,actor.y,actor.z},p,now))continue;
        std::string label=ru?"\xd0\x9f\xd0\xb5\xd1\x80\xd0\xb5\xd0\xb4\xd0\xb0\xd1\x82\xd1\x8c\x20\xd0\xb8\xd0\xb3\xd1\x80\xd0\xbe\xd0\xba\xd1\x83\x20\x50":"Give to player P";
        label+=std::to_string(p.id);label+=ru?"\x20\x28\xd0\xbd\xd0\xb5\xd0\xb4\xd0\xbe\xd1\x81\xd1\x82\xd1\x83\xd0\xbf\xd0\xbd\xd0\xbe\x29":" (unavailable)";
        // This is a read-only status row, not a clickable inventory operation.
        auto* row=list->AddItem();
        auto* font=row->GetFont();
        const auto text=dialogue_view::for_font(label,font&&font->IsMultibyte(),ru);
        row->SetText(text.c_str());
        row->SetTAG(0xffffffffu);
        row->SetTextColor(0xff9ca5a5u);
        row->Enable(false);
        added=true;
    }
    return added;
}
}
