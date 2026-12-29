"""Pinned native container, stock detach/delete and private credit; source oracle only."""
import argparse
from pathlib import Path
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);args=p.parse_args()
stock=args.engine/'src'/'xrGame'
def source(name): return (root/'adapters'/'openxray16'/name).read_text()
def ordered(text,*needles):
    pos=0
    for needle in needles: pos=text.index(needle,pos)+len(needle)
server=(stock/'xrServer_process_event_destroy.cpp').read_text(encoding='utf-8-sig')
ordered(server,'R_ASSERT(c_dest == c_from)','Process_event_reject(P, sender, time, parent_id, ID, false)','GE_OWNERSHIP_REJECT, parent_id','tmpP.w_u8(1)','GE_DESTROY, id_dest','_game->alife().release(e_dest, false)','entity_Destroy(e_dest)')
reject=(stock/'xrServer_process_event_reject.cpp').read_text(encoding='utf-8-sig')
ordered(reject,'game->OnDetach(id_parent, id_entity)','e_entity->ID_Parent = 0xffff','C.erase(c)')
box=(stock/'InventoryBox.cpp').read_text(encoding='utf-8-sig')
ordered(box[box.index('case GE_TRADE_SELL:'):],'std::find(m_items.begin(), m_items.end(), id)','m_items.erase(it)','just_before_destroy','itm->H_SetParent(NULL, dont_create_shell)','if (m_in_use)','eInvBoxItemTake')
ui=(stock/'UIGameSP.cpp').read_text(encoding='utf-8-sig');ordered(ui[ui.index('void CUIGameSP::StartCarBody(CInventoryOwner* pActorInv, CInventoryBox* pBox)'):],'TopInputReceiver()','ActorMenu->SetInvBox(pBox)','mmDeadBodySearch')
patch=(root/'tools'/'patch_ground_loot.py').read_text();assert 'managed_box_locked(pBox)' in patch and 'stock_parent_changing(*this,new_parent,just_before_destroy)' in patch
native=source('ground_loot_native.inc');proof=native[native.index('CSE_ALifeInventoryBox* ordinary_box'):native.index('Status poll_pickup(')]
for token in ('CLSID_INVENTORY_BOX','handoff::generated_name','box.GetScriptBinderObject()','box.spawn_ini()','box.closed()','box.can_take()','box.in_use()','OXRMP_NoBoundCallback(GameObject::eUseObject)','m_tSpawnID!=ALife::_SPAWN_ID(-1)','sim.graph().level().object','server_custody(*e,*container.owner','m_items.size()!=container->children.size()','local_children!=ids','alife_children!=ids'): assert token in proof, token
ordered(proof,'box_offer(CActor&','pickup::journal().blocked()','psNET_direct_connect','geom::visible','selected->m_items','box_child(*selected,*container','begin_box_pickup(CActor&','offer->same(*prior)','source.box=offer->box','pickup::journal().begin_box','item->DestroyObject()','server_returned(*key,box_after_server(*key)')
for forbidden in ('u_EventGen(', 'Process_spawn(', 'H_SetParent(', 'u_EventSend('): assert forbidden not in proof, forbidden
parent=native[native.index('void stock_parent_changing('):native.index('void stock_destroying(')]
ordered(parent,'pending_box(g_pGameLevel,obj.ID())','box_after_server(*k)','obj.H_Parent()==box&&!target&&just_before_destroy','std::count(box->m_items.begin(),box->m_items.end(),obj.ID())==0','box_detach(*k,exact')
poll=native[native.index('Status poll_pickup('):native.index('namespace handoff_npc=')];ordered(poll,'pickup_server_absent(k)','box_after_server(k)','pickup::journal().detached(k)','box->m_items','complete_removal(k,true')
ledger=source('managed_world_drop.hpp');assert 'k.box||k.host_ruck||!placement.alive()' in ledger and 'key_.box&&!box_detached_' in ledger
runtime=source('pending_inventory_native.inc');ordered(runtime,'box_available(const guest_story::Scope& exact)','begin_pickup(const guest_story::Scope& exact','world_busy()','begin(exact,*before,kind,box)','bool(key->box)!=box','poll_pickup(const guest_story::Scope& exact','movement_receipt(*after,key.kind,wd::count_kind(before,key.kind),false,bool(key.box))','receipt.status!=wd::Status::applied','journal().credited','return receipt')
provider=source('managed_ruck_registry.inc');ordered(provider,'bag.can_pickup(state','ground_native::begin_box_pickup','ground_native::begin_pickup','ground_native::poll_pickup','bag.grant_removed_supply')
handler=source('managed_medkit_registry.inc');ordered(handler,'managed_world_box_available(exact)','na::box_caps','managed_world_bandage_available(exact)','na::supply_caps','na::box_verb(verb)','managed_world_box_available(*admitted)','begin_managed_box_pickup(*admitted,kind)','begin_managed_world_pickup(*admitted,kind)','drop_pending=outcome.status==na::Status::pending')
print('MANAGED_BOX_PICKUP_SOURCE_OK exact stock parent roster/reject+destroy/one verified private credit; ordinary ground route unchanged')

# Exact independent box recipe, and the separately verified six ordinary
# NPC handoff recipes. Neither admits gear or reinterprets player wire operations.
assert 'bool box_supported(personal::Kind kind)noexcept{return supported(kind);}' in ledger
assert 'bool reviewed_handoff(personal::Kind kind)noexcept{return kind==personal::Kind::medkit||kind==personal::Kind::bandage||kind==personal::Kind::antirad||food(kind);}' in ledger
assert '!world_drop::box_supported(k.kind)' in ledger and '!world_drop::reviewed_handoff(t.kind)' in ledger
assert '(box&&(!wd::box_supported(kind)||!box_available(exact)))' in runtime
item=proof[proof.index('CSE_ALifeItem* box_item('):proof.index('bool box_roster_after(const pickup::Key& k,')]
for token in ('world_drop::box_supported(recipe.kind)','obj.is_spawned()','!exact_antirad(obj,*item,*e)','!exact_food(obj,*item,*e,recipe)',
              'item->GetCondition()!=1.f','e->m_fCondition!=1.f','GetRemainingUses()!=1','GetMaxUses()!=1','e->m_tSpawnID!=ALife::_SPAWN_ID(-1)'):
    assert token in item, token
ordered(proof,'box_offer(CActor&','box_child(*selected,*container','children.push_back','std::sort(children.begin()','selected->spawn_time()','begin_box_pickup(CActor&','world_drop::box_supported(kind)','offer->same(*prior)','source.box=offer->box','source.box->remaining.push_back(child)','pickup::valid(*source.box)','pickup::journal().begin_box','item->DestroyObject()')
# The actual stock target callback can span a transient server/client
# parent mismatch for that target only. Every other child is immutable
# until full private credit, and unrelated changes fence the journal.
post=proof[proof.index('bool box_roster_after(const pickup::Key& k,'):proof.index('std::optional<pickup::Key> begin_box_pickup(')]
for token in ('container.children.size()!=k.box->remaining.size()','obj!=old.object','obj->spawn_time()!=old.spawned','box_child(box,container,*obj)',
              '!(*actual==old)','local_roster!=expected','local_children!=expected','alife_children==expected','removed_entry>1','removed_child>1'):
    assert token in post, token
assert 'box->spawn_time()!=k.box->spawned' in proof and '!box_roster_after(k,*box,*e)' in proof
assert 'a.remaining==b.remaining' in ledger and 'retained(*key_.box,id)' in ledger and 'key_.box->object==from_parent||key_.box->object==to_parent' in ledger
assert 'pickup::journal().parent_changing(g_pGameLevel,obj.ID(),obj.H_Parent()?' in parent
assert 'expanded_box_verb(verb)' in handler and 'na::box_verb(verb)||expanded_box' in handler
print('MANAGED_BOX_SUPPLY_SOURCE_OK six exact native boxed supply kinds, retained stock child roster, separate expanded box operation')

# Distinguish the maximum observed stock source from the receiver's personal
# ledger. A full-size source still journals every non-target native identity.
corpse=(root/'adapters/openxray16/corpse_ruck_source.inc').read_text(encoding='utf-8-sig')
host=(root/'adapters/openxray16/host_ruck_transfer_source.inc').read_text(encoding='utf-8-sig')
assert 'inline constexpr std::size_t stock_box_capacity=256;' in ledger
source_rows=proof.split('if(corpse)return corpse;',1)[1].split('pickup::journal().begin_box',1)[0]
assert 'personal::capacity' not in source_rows and 'personal::capacity' not in corpse.split('std::optional<BoxOffer> corpse_loot_offer',1)[1].split('begin_corpse_loot',1)[0]
ordered(source_rows,'selected->m_items.size()>pickup::stock_box_capacity','local_children!=ids','alife_children!=ids','offer->same(*prior)',
        'children.size()>pickup::stock_box_capacity','remaining.reserve(children.size()-1)','if(child.id!=source.id)source.box->remaining.push_back(child)',
        'source.box->remaining.size()+1u!=children.size()','pickup::valid(*source.box)')
ordered(ledger,'b.remaining.size()>=stock_box_capacity','2*stock_box_capacity','identities[used++]=c.object','identities[used++]=c.entity',
        'std::less<const void*>','std::adjacent_find')
places=host.split('bool exact_stock_ruck_places(',1)[1].split('std::optional<pickup::HostRuck> host_ruck_roster(',1)[0]
ordered(places,'inv.m_ruck.size()>inv.m_all.size()','places.emplace','item:inv.m_ruck','item:inv.m_belt','inv.FirstSlot();n<=inv.LastSlot()',
        'inv.ItemFromSlot(slot)','places.size()!=inv.m_all.size()','places.find(item)','item->CurrPlace()','item->CurrSlot()','places.erase(it)','places.empty()')
for src in (host.split('std::optional<pickup::HostRuck> host_ruck_roster(',1)[1],corpse.split('std::optional<pickup::HostRuck> corpse_ruck_roster(',1)[1]):
    ordered(src,'!exact_stock_ruck_places(inv)','parent_ids(actor.children.begin(),actor.children.end())','parent_ids.size()!=actor.children.size()','!parent_ids.count(id)','local_children!=ids')
native_inventory=(stock/'Inventory.cpp').read_text(encoding='utf-8-sig')
ordered(native_inventory,'PIItem CInventory::ItemFromSlot(u16 slot) const','VERIFY(NO_ACTIVE_SLOT != slot)','return m_slots[slot].m_pIItem;')
print('DENSE_STOCK_LOOT_SOURCE_OK bounded 256-item box with whole-source receipts, personal capacity independent, both owner rosters audited in both directions')
