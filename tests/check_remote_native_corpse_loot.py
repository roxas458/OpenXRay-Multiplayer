"""Read-only actual ordinary dead stock NPC inventory source, no synthetic corpse/game."""
from pathlib import Path
import argparse
R=Path(__file__).resolve().parents[1]
def read(n):return (R/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
 p=0
 for t in tokens:
  i=s.find(t,p);assert i>=0,t;p=i+len(t)
A="adapters/openxray16/"
proof=read(A+"corpse_ruck_source.inc")
ordered(proof,"corpse_ruck_anchor","typeid(npc)!=typeid(CAI_Stalker)","npc.g_Alive()","npc.story_id()!=INVALID_STORY_ID","npc.OXRMP_NoBoundCallback(GameObject::eOnItemDrop)","dynamic_cast<CSE_ALifeHumanStalker*>","actor->g_Alive()","actor->m_story_id!=INVALID_STORY_ID","actor->m_spawn_story_id!=INVALID_SPAWN_STORY_ID","host_world_row","sim.graph().level().object","no_story_or_treasure(npc.ID())","corpse_ruck_roster","inv.m_all","entity->ID_Parent!=actor.ID","parent_ids.count(id)","CurrPlace()","condition_word(entity->m_fCondition)","alife_children!=ids","local_children!=ids","valid_host_ruck","corpse_ruck_supply","private_recipe(kind)","GetRemainingUses()!=1","GetMaxUses()!=1","npc.OXRMP_NoBoundCallback","!corpse_passive_loot_place(inv,item)","npc.attached(&item)","ordinary_metadata","server_custody(*e,*actor.owner","cop_supply::ordinary","cop_box::no_treasure","corpse_ruck_after_server","pickup_server_absent(k)","corpse_ruck_roster(*npc,*native,k.id,k.object,true)","same_host_ruck","corpse_loot_offer","corpse_ruck_roster(npc,entity,0,nullptr,true)","corpse_stock_available(npc)","for(auto* item:*available)","supply_recipes","corpse_ruck_supply","std::move(children),*roster","begin_corpse_loot","corpse_ruck_supply(*npc,*supply,*native,chosen.kind)","corpse_ruck_roster(*npc,*native,item.ID(),&item,false)","expected.remaining.erase(row)","same_host_ruck(expected,*before)","source.host_ruck","begin_corpse_ruck","item.DestroyObject()","server_returned(*key,corpse_ruck_after_server")
for t in ("u_EventGen(","Process_spawn(","m_all.erase(","F_entity_Create(","H_SetParent("):assert t not in proof,t
script=read(A+"cop_box_script.hpp");ordered(script,"story_required{}","if(out->story_required)","story_absent(vm,out->id","treasure_absent(vm,out->id","no_story_or_treasure(u16 id)","query(id,nullptr,nullptr,true)")
ledger=read(A+"managed_world_drop.hpp");ordered(ledger,"struct HostRuck","parent{}","same_host_ruck","a.parent==b.parent","a.graph==b.graph","valid_host_ruck","begin_host_ruck","k.host_ruck->parent||","begin_corpse_ruck","!k.host_ruck->parent","k.id==k.host_ruck->parent","corpse_locked","key_.host_ruck->parent==id","removing","key_.host_ruck->parent==id","destroying","key_.host_ruck->parent==id","host_detached_","parent_changing","key_.host_ruck->parent==id")
native=read(A+"ground_loot_native.inc");ordered(native,"box_offer(CActor& actor,bool include_corpses)","if(include_corpses)","corpse_ruck_anchor(*npc)","geom::visible","corpse_loot_offer","if(corpse||selected)return {}","if(corpse)return corpse","begin_box_pickup(CActor& actor","box_offer(actor,prior!=nullptr)","offer->same(*prior)","offer->corpse?offer->corpse->parent:offer->box.id","begin_corpse_loot","managed_corpse_locked","corpse_locked","poll_pickup","corpse_ruck_after_server(k)","host_detached(k)","expected_parent=source","stock_parent_changing","corpse_ruck_after_server(*k)","obj.H_Parent()==source","!item->m_pInventory","owner->inventory().m_all","owner->inventory().m_ruck","owner->inventory().m_belt","host_detach(*k")
patch=read("tools/patch_ground_loot.py");ordered(patch,"StartCarBody(CInventoryOwner* pActorInv, CInventoryOwner* pOtherOwner)","managed_corpse_locked(pOtherOwner)")
reg=read(A+"remote_inventory_registry.inc");ordered(reg,"box_offer(*r.participant->actor_,true)","begin_box_pickup(*r.participant->actor_,mark,kind,&*offered)","bool(key->host_ruck&&key->host_ruck->parent)","host_menu=key.host_ruck&&!key.host_ruck->parent","if(key.box||(key.host_ruck&&key.host_ruck->parent))","native_box_before")
print("REMOTE_NATIVE_CORPSE_LOOT_SOURCE_OK exact dead ordinary canonical NPC owner, protected mixed retained roster, original stock drop/net_Destroy before private credit, host native corpse UI lock")
ap=argparse.ArgumentParser();ap.add_argument("--engine",type=Path,required=True);args=ap.parse_args();stock=args.engine/"src/xrGame"
def native_read(n):return (stock/n).read_text(encoding="utf-8-sig",errors="replace")
ordered(native_read("ai/stalker/ai_stalker_events.cpp"),"case GE_OWNERSHIP_REJECT","just_before_destroy","SetTmpPreDestroy","on_ownership_reject(O, dont_create_shell)","void CAI_Stalker::on_ownership_reject","in_UpdateCL","CalculateBones(true)","inventory().DropItem")
ordered(native_read("Inventory.cpp"),"bool CInventory::DropItem","m_all.erase","m_pInventory = NULL","OnItemDrop","H_SetParent(0, dont_create_shell)")
ordered(native_read("ai/stalker/ai_stalker_fire.cpp"),"void CAI_Stalker::OnItemDrop","CObjectHandler::OnItemDrop","if (!g_Alive())","return;")
ordered(native_read("object_handler.cpp"),"void CObjectHandler::OnItemDrop","inherited::OnItemDrop","m_infinite_ammo && planner().object().g_Alive()","planner().remove_item","switch_torch")
ordered(native_read("InventoryOwner.cpp"),"void CInventoryOwner::OnItemDrop","eOnItemDrop","detach(inventory_item)")
ordered(native_read("ai_stalker_alife.cpp"),"bool CAI_Stalker::AllowItemToTrade","if (!g_Alive())","CTradeParameters::action_show(0)")
ordered(native_read("UIGameSP.cpp"),"StartCarBody(CInventoryOwner* pActorInv, CInventoryOwner* pOtherOwner)","SetPartner(pOtherOwner)","mmDeadBodySearch")
print("PINNED_ORIGINAL_CORPSE_CUSTODY_SOURCE_OK actual original dead reject/drop/planner, no live ammo respawn and original stock corpse UI entry")

# Opening the same stock corpse takes its partner and mode before showing
# the window. A guest may not start at that point, or with unloaded UI.
admit=proof.split('bool corpse_ruck_write_available(',1)[1].split('CSE_ALifeHumanStalker* corpse_ruck_anchor(',1)[0]
ordered(admit,'current_stock_ruck_menu()','return menu&&','GetMenuMode()!=mmDeadBodySearch','GetPartner()!=static_cast<CInventoryOwner*>(&npc)')
assert 'IsShown()' not in admit
ordered(native_read("UIGameSP.cpp"),"StartCarBody(CInventoryOwner* pActorInv, CInventoryOwner* pOtherOwner)","SetPartner(pOtherOwner)", "SetMenuMode(mmDeadBodySearch)","ShowDialog(true)")
ordered(proof,'std::optional<BoxOffer> corpse_loot_offer','!corpse_ruck_write_available(npc,entity)','corpse_ruck_roster(npc','begin_corpse_loot(','!corpse_ruck_write_available(*npc,*native)','begin_corpse_ruck(source','item.DestroyObject()')
# After original server destruction, reconcile actual identity, remaining
# children and stock detach/destroy. Do not query an unavailable UI or
# use its state as a proxy for physical custody during settlement.
for start,end in [('CSE_ALifeHumanStalker* corpse_ruck_anchor(', 'CSE_ALifeItem* corpse_ruck_supply('),
                  ('CAI_Stalker* corpse_ruck_after_server(', 'std::optional<BoxOffer> corpse_loot_offer(')]:
    section=proof.split(start,1)[1].split(end,1)[0]
    for term in ('corpse_ruck_write_available', 'current_stock_ruck_menu','GetActorMenu','GetMenuMode','CurrentGameUI'):
        assert term not in section,term

# Preserve the original script-owned corpse access flag and completion delay.
# Local/server are separate witnesses; neither a rendered corpselike pose
# nor a client-supplied time substitutes for the actual original death.
ordered(native_read("ActorInput.cpp"),"!m_pPersonWeLookingAt->deadbody_closed_status()",
    "pEntityAliveWeLookingAt->AlreadyDie()","pEntityAliveWeLookingAt->GetLevelDeathTime() + 3000 < Device.dwTimeGlobal","StartCarBody")
ordered(native_read("InventoryOwner.cpp"),"void CInventoryOwner::deadbody_closed(bool status)",
    "m_deadbody_closed = status","GE_INV_OWNER_STATUS","m_deadbody_closed")
ordered(native_read("xrServer_process_event.cpp"),"case GE_INV_OWNER_STATUS","CSE_ALifeTraderAbstract* iowner",
    "iowner->m_deadbody_closed = (closed == 1)")
ready=proof.split('bool corpse_stock_search_ready(',1)[1].split('bool corpse_ruck_write_available(',1)[0]
ordered(ready,'npc.g_Alive()','native.g_Alive()','npc.deadbody_closed_status()','native.m_deadbody_closed',
    '!npc.AlreadyDie()','Device.dwTimeGlobal-npc.GetLevelDeathTime()','age>3000u&&age<0x80000000u')
ordered(admit,'!corpse_stock_search_ready(npc,native)','current_stock_ruck_menu()')
ordered(native,'corpse_ruck_anchor(*npc)','!corpse_stock_search_ready(*npc,*native)','geom::visible','corpse_loot_offer(*npc,*native)')
after=proof.split('CAI_Stalker* corpse_ruck_after_server(',1)[1].split('std::optional<BoxOffer> corpse_loot_offer(',1)[0]
assert 'corpse_stock_search_ready' not in after # do not trap a paid debit merely because the corpse becomes closed
# Unrelated newly added stock entity, not just an already retained ID,
# must be seen if its actual parent is our pending host or corpse.
parents=native.split('void stock_parent_changing(',1)[1].split('void stock_destroying(',1)[0]
ordered(parents,'pending_host_ruck','host_detach(*k','pending_box','box_detach(*k',
    'pickup::journal().parent_changing(g_pGameLevel,obj.ID(),obj.H_Parent()?smart_cast<CGameObject*>(obj.H_Parent()):nullptr,target?smart_cast<CGameObject*>(target):nullptr)')
journal=ledger.split('void parent_changing(',1)[1].split('bool box_detach(',1)[0]
ordered(journal,'key_.scene==scene','key_.host_ruck->parent==id','retained(*key_.host_ruck,id)',
    'key_.host_ruck->object==from_parent','key_.host_ruck->object==to_parent','key_.box->object==from_parent',
    'key_.box->object==to_parent','phase_=Phase::fault')
ordered(native,'pickup::Box{static_cast<const CGameObject*>(selected)','managed_box_locked','box_locked(g_pGameLevel,box->ID(),static_cast<const CGameObject*>(box))')
# Timer edge cases, explicitly model the uint32_t policy.
def ready_age(now,death):
    age=(now-death)&0xffffffff
    return 3000<age<0x80000000
assert not ready_age(7000,4000) and ready_age(7001,4000)
assert not ready_age(100,200) and ready_age(3000,0xfffffff0)
print("CORPSE_STOCK_ACCESS_EDGE_SOURCE_OK closed and newly dying NPCs not offered or debited; canonical stock parent transitions protect source custody")

# Use the actual source-authoritative dead-body menu policy, not an
# arbitrary m_all scan or a live trade callback. Never move an active or
# selected/queued slot weapon. Original hidden passive typed/item proof
# and full old postimage still determine physical ownership.
ordered(native_read("ui/UIActorMenuDeadBodySearch.cpp"),"void CUIActorMenu::InitDeadBodySearchMode",
    "m_pPartnerInvOwner->inventory().AddAvailableItems(items_list, false, m_pPartnerInvOwner->is_alive())")
available_src=native_read("Inventory.cpp").split("void CInventory::AddAvailableItems(",1)[1].split("bool CInventory::isBeautifulForActiveSlot",1)[0]
ordered(available_src,"m_ruck.cbegin()","if (!for_trade || pIItem->CanTrade())","if (bOverride)",
    "m_bBeltUseful","m_belt.cbegin()","m_bSlotsUseful","ItemFromSlot(I)","!SlotIsPersistent(I)")
header=native_read("Inventory.h")
for marker in ("bool IsSlotsUseful() const","bool IsBeltUseful() const","SlotIsPersistent(u16 slot_id) const",
    "GetActiveSlot() const","GetNextActiveSlot() const","GetPrevActiveSlot() const",
    "AddAvailableItems(TIItemContainer& items_container, bool for_trade, bool bOverride = false) const"):
    assert marker in header,marker
item_header=native_read("inventory_item.h")
assert "u16 CurrSlot() const" in item_header and "u16 CurrPlace() const" in item_header
drop=native_read("Inventory.cpp").split("bool CInventory::DropItem(",1)[1].split("bool CInventory::Slot(",1)[0]
ordered(drop,"case eItemPlaceBelt","m_belt.erase(temp_iter)","case eItemPlaceRuck","case eItemPlaceSlot",
    "m_iActiveSlot == pIItem->CurrSlot()","Activate(NO_ACTIVE_SLOT","m_slots[pIItem->CurrSlot()].m_pIItem = NULL",
    "m_all.erase","m_pInventory = NULL","OnItemDrop","H_SetParent(0, dont_create_shell)")
ordered(proof,"bool corpse_passive_loot_place","item.m_pInventory!=&inv","eItemPlaceRuck","inv.m_ruck",
    "eItemPlaceBelt","inv.IsBeltUseful()","inv.m_belt","eItemPlaceSlot","inv.IsSlotsUseful()",
    "slot>=inv.FirstSlot()&&slot<=inv.LastSlot()&&!inv.SlotIsPersistent(slot)","inv.ItemFromSlot(slot)==&item",
    "slot!=inv.GetActiveSlot()&&slot!=inv.GetNextActiveSlot()&&slot!=inv.GetPrevActiveSlot()",
    "corpse_stock_available","npc.g_Alive()","exact_stock_ruck_places(inv)","inv.AddAvailableItems(items,false,false)","seen.insert(item).second",
    "corpse_ruck_supply","corpse_passive_loot_place(inv,item)","corpse_ruck_typed","corpse_passive_loot_place(inv,item)",
    "corpse_loot_offer","corpse_stock_available(npc)","begin_corpse_loot","corpse_stock_available(*npc)",
    "std::count(available->begin(),available->end(),supply)!=1","corpse_ruck_roster(*npc,*native,item.ID()")
ordered(parents,"pending_host_ruck","corpse_ruck_after_server(*k)","bool no_slot=false","inv.ItemFromSlot(static_cast<u16>(n))==item",
    "source&&owner&&item&&no_slot","owner->inventory().m_belt","host_detach(*k")
fixture=read("tests/managed_world_pickup.cpp")
ordered(fixture,"Original loot availability preserves all retained placements",
    "retained_placement.remaining.front().place=2","!p::same_host_ruck(retained_slot,retained_placement)",
    "retained_placement.remaining.front().slot","!p::same_host_ruck(retained_slot,retained_placement)",
    "!j.host_detach(forged_placement,true,now)")
print("CORPSE_ORIGINAL_PASSIVE_SLOT_SOURCE_OK stock available-items excludes persistent slots, only inactive native children qualify; exact detach now proves no retained belt/slot membership")
