"""Original stock host menu -> exact native supply source debit and private credit. Source only."""
import argparse
from pathlib import Path
r=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);args=p.parse_args()
def read(n):return (r/n).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    at=0
    for token in tokens:
        i=s.find(token,at);assert i>=0,token;at=i+len(token)
ui=read('adapters/openxray16/coop_transfer_preview.hpp')
ordered(ui,'stock_transfer_tag','stock_targets','reserve_menu::clicked','tag>=stock_transfer_tag','r.stock_single!=single_cell','item.IsQuestItem()','item.object().ID()!=r.stock_local','item.object().spawn_time()!=r.stock_spawned','native::handoff_same_item','host_transfer_ui::stage','native::handoff_offer','if(native::shared_campaign())','reserve_menu::rows','item.IsQuestItem()','host_transfer_ui::targets','reserve.item->local==local','reserve.cookie','rows.stock_targets','Передать игроку P','entry->SetTAG(stock_transfer_tag')
patch=read('tools/patch_transfer_preview.py');assert 'oxrmp::transfer_preview::clicked' in patch and 'oxrmp::transfer_preview::add_rows' in patch
registry=read('adapters/openxray16/native_guest_registry.hpp')
ordered(registry,'stock_menu_transfer_targets','frame_active_','remote_inventory_new_writes_allowed()','ground_native::host_ruck_transfer_source(item)','remote_host_transfer_target','remote_inventory_capture','can_pickup','role_life.mark()','pickup_bag','stage_stock_menu_transfer','native::handoff_same_item','stock_menu_transfer_targets','candidate.role.same(target.role)','candidate.bag.same(target.bag)','action.emplace')
reg=read('adapters/openxray16/remote_inventory_registry.inc')
ordered(reg,'remote_inventory_new_writes_allowed','checkpoint_native_load_vote_active()','remote_inventory_mutation_ready','remote_inventory_new_writes_allowed()')
ordered(reg,'remote_host_transfer_target','acknowledged_motion','remote_inventory_capture','remote_inventory_mutation_ready','world_pickup::project','managed_pickup_origin','cam_FirstEye','reach::visible','stock_blocker','remote_host_transfer_begin','host_menu_transfer.reset()','intent.expires','intent.role','intent.bag','remote_inventory_peers','Objects.net_Find(intent.item)','obj->spawn_time()!=intent.spawned','handoff_same_item','bag.can_pickup','ground_native::begin_host_ruck_transfer','key->host_ruck','inventory_pickup.emplace')
ordered(reg,'remote_inventory_pickup_step','remote_inventory_capture','ground_native::poll_pickup','bag.grant_removed_supply','same_independent_equipment_peers','wp::journal().credited','host_menu=key.host_ruck&&!key.host_ruck->parent','if(host_menu){active.inventory_pickup.reset();remote_host_transfer_notice(ru,true)')
ordered(reg,'remote_inventory_frame','handle_checkpoint_native_inventory','if(!handled&&!active.inventory_medkit&&!active.inventory_pickup&&!active.inventory_drop&&!active.inventory_receipt)remote_host_transfer_begin')
source=read('adapters/openxray16/host_ruck_transfer_source.inc')
ordered(source,'host_ruck_anchor','CurrentEntity()!=g_actor','sim.graph().actor()','sim.objects().object(0,true)','actor->owner!=local','host_ruck_roster','inv.m_all','obj.H_Parent()!=g_actor','m_pInventory!=&inv','objects().object(id,true)','entity->ID_Parent!=0','parent_ids.count(id)','CurrPlace','personal::condition_word','alife_children','local_children','valid_host_ruck')
ordered(source,'host_ruck_supply','private_recipe(kind)','world_drop::supported(kind)','eat->GetRemainingUses()!=1','eat->GetMaxUses()!=1','item.GetCondition()!=1.f','OXRMP_EmptyItemDropCallback','OXRMP_StockMayAttach','CurrPlace()!=eItemPlaceRuck','attached(&item)','ordinary_metadata','server_custody','m_story_id!=INVALID_STORY_ID','m_spawn_story_id!=INVALID_SPAWN_STORY_ID','cop_supply::ordinary','cop_box::no_treasure','host_ruck_after_server','pickup_server_absent','host_ruck_roster','current->remaining==source.remaining')
ordered(source,'begin_host_ruck_transfer','sync_context()','recipient==g_actor','distance_to_sqr(b)>4.f','host_ruck_supply','host_ruck_roster','source.host_ruck','journal().begin_host_ruck','obj.DestroyObject()','server_returned(*key,host_ruck_after_server')
for forbidden in ('u_EventGen(', 'Process_spawn(', 'H_SetParent(', 'm_all.erase(', 'ID_Parent='):
    assert forbidden not in source,forbidden
native=read('adapters/openxray16/ground_loot_native.inc')
ordered(native,'OXRMP_EmptyItemDropCallback','current_thread','OXRMP_CallbackFunctor','OXRMP_CallbackReceiver','lua_gethook','return function(self,item) end','cop::code','lua_cpcall','cop::code','*actual==*p->expected')
ordered(native,'poll_pickup','k.host_ruck','host_ruck_after_server(k)','host_detached(k)','complete_removal(k,true','stock_parent_changing','pending_host_ruck','host_ruck_after_server(*k)','obj.H_Parent()==source','just_before_destroy','!item->m_pInventory','owner->inventory().m_all','owner->inventory().m_ruck','host_detach(*k','stock_destroying','journal().destroying')
ledger=read('adapters/openxray16/managed_world_drop.hpp')
ordered(ledger,'struct HostRuck','remaining','valid_host_ruck','host_ruck','a.host_ruck==b.host_ruck','begin(Key','k.box||k.host_ruck','begin_box','k.host_ruck','begin_host_ruck','retained(*k.host_ruck,k.id)','start(k,t)','pending_host_ruck','host_detach','registry_removed_','host_detached_=true','destroying','key_.host_ruck&&!host_detached_','complete_removal','key_.host_ruck&&!host_detached_','claim','bag.same(key_.bag)','credited')
fixture=read('tests/managed_world_pickup.cpp');ordered(fixture,'p::HostRuck host','!j.begin(host_source','!j.begin_host_ruck(fake_host','pending_host_ruck','j.destroying','!j.complete_removal','!j.host_detach(replaced_host','j.host_detach(*host_key,true','!j.claim(*host_key,wrong.mark()','j.credited(*host_key,now)')
stock=args.engine/'src/xrGame'
inv=(stock/'Inventory.cpp').read_text(encoding='utf-8-sig');ordered(inv,'bool CInventory::DropItem','m_ruck.erase','m_all.erase','pIItem->m_pInventory = NULL','m_pOwner->OnItemDrop','OnInventoryAction(pIItem, GE_OWNERSHIP_REJECT)','pObj->H_SetParent(0, dont_create_shell)')
event=(stock/'Actor_Events.cpp').read_text(encoding='utf-8-sig');ordered(event,'case GE_OWNERSHIP_REJECT','bool just_before_destroy','SetTmpPreDestroy','inventory().DropItem(GO, just_before_destroy, dont_create_shell)')
owner=(stock/'InventoryOwner.cpp').read_text(encoding='utf-8-sig');ordered(owner,'void CInventoryOwner::OnItemDrop','object->callback(GameObject::eOnItemDrop)','detach(inventory_item)')
print('HOST_STOCK_INVENTORY_TRANSFER_SOURCE_OK real selected ordinary supply, exact near NativeReceipt role, original empty callback and complete host roster, stock reject/destroy before single actual receiving bag credit')

# A click schedules a write on a later owner frame. At debit time,
# actor0 may already be selling, repairing or searching another inventory.
# In stock code StartTrading() is called on the PARTNER, not on actor0.
def part(s, start, end):
    return s.split(start,1)[1].split(end,1)[0]
menu=(stock/'ui/UIActorMenu.cpp').read_text(encoding='utf-8-sig')
trade=(stock/'ui/UIActorMenuTrade.cpp').read_text(encoding='utf-8-sig')
upgrade=(stock/'ui/UIActorMenuUpgrade.cpp').read_text(encoding='utf-8-sig')
for mode, start, end in ((trade,'InitTradeMode()','bool is_item_in_list'),(upgrade,'InitUpgradeMode()','::DeInitUpgradeMode()')):
    init=part(mode,start,end)
    assert 'm_pPartnerInvOwner->StartTrading()' in init and 'm_pActorInvOwner->StartTrading()' not in init
ordered(menu,'case mmTrade: InitTradeMode();','case mmUpgrade: InitUpgradeMode();','case mmDeadBodySearch: InitDeadBodySearchMode();')
ordered(part(menu,'void CUIActorMenu::Show(bool status)','void CUIActorMenu::ShowDialog'), 'else','SetMenuMode(mmUndefined)')
safe=part(source,'bool host_ruck_write_available()', 'CSE_ALifeCreatureActor* host_ruck_anchor()')
ordered(safe,'current_stock_ruck_menu()','!menu||!g_actor||g_actor->IsTrading()','menu->GetMenuMode()','return mode==mmUndefined||mode==mmInventory;')
assert 'IsShown()' not in safe # a mode can already own stock lists before the window is shown
inspect=part(source,'std::optional<pickup::HostTransferItem> host_ruck_transfer_source(', 'std::optional<pickup::Key> begin_host_ruck_transfer(')
ordered(inspect,'!host_ruck_write_available()', 'host_ruck_anchor()', 'host_ruck_supply(')
debit=part(source,'std::optional<pickup::Key> begin_host_ruck_transfer(', 'struct HostTakeWitness')
ordered(debit,'!host_ruck_write_available()', 'journal().begin_host_ruck', 'obj.DestroyObject()')
prepare=part(source,'std::optional<HostCreditPlan> prepare_host_supply_credit(', 'HostCreditBegin begin_host_supply_credit(')
ordered(prepare,'!host_ruck_write_available()', 'host_ruck_roster(', 'return HostCreditPlan')
incoming=part(source,'HostCreditBegin begin_host_supply_credit(', 'HostCreditStatus poll_host_supply_credit(')
ordered(incoming,'prepare_host_supply_credit(sender,plan.bag,plan.kind,plan.ammo,plan.gear)','CALifeSimulator__spawn_item2(')
# Do not turn a harmless UI change AFTER actual custody changed into a recovery fault.
for begin,end in (('bool host_ruck_after_server(', 'std::optional<pickup::HostTransferItem> host_ruck_transfer_source('),
                  ('HostCreditStatus poll_host_supply_credit(', 'bool finish_host_supply_credit('),
                  ('CSE_ALifeCreatureActor* host_ruck_anchor()', 'std::optional<pickup::HostRuck> host_ruck_roster(')):
    assert 'host_ruck_write_available()' not in part(source,begin,end)
print('HOST_STOCK_GIFT_TRANSACTION_EXCLUSION_SOURCE_OK stock trade, upgrade and search keep their host bag; committed operations may still settle')

# A pending gift can survive until a different engine frame. The engine's
# unchecked/asserting registry accessors are not a test for a mounted ALife.
context=part(source,'bool host_take_context(', 'void stock_host_credit_take_before(')
ordered(context,'g_ai_space','get_alife()','alife().initialized()','&ai().alife().objects()==w.plan.registry')
poll=part(source,'HostCreditStatus poll_host_supply_credit(', 'bool finish_host_supply_credit(')
ordered(poll,'!same_host_credit_plan(witness->plan,k.plan)','!host_take_context(*witness)','host_ruck_anchor()','ai().alife().objects()')
assert '&ai().alife().objects()!=k.plan.registry' not in poll
ai=(stock/'ai_space_inline.h').read_text(encoding='utf-8-sig')
ordered(ai,'CAI_Space::alife() const','VERIFY(m_alife_simulator);','return (*m_alife_simulator);')
print('HOST_STOCK_GIFT_RECOVERY_SOURCE_OK pending receipt verifies mounted simulation before registry access')

# Stock CurrentGameUI() dereferences the level HUD, and its GetActorMenu()
# returns a reference even between creation of the UI and Load of the menu.
window=part(source,'CUIActorMenu* current_stock_ruck_menu()', 'bool host_ruck_write_available()')
ordered(window,'!g_pGameLevel||!Level().pHUD','CurrentGameUI()','ui?ui->OXRMP_StockActorMenuIfLoaded():nullptr')
stock_ui=(stock/'UIGameCustom.cpp').read_text(encoding='utf-8-sig')
ordered(stock_ui,'ActorMenu = nullptr','void CUIGameCustom::UnLoad()', 'xr_delete(ActorMenu)', 'void CUIGameCustom::Load()', 'ActorMenu = xr_new<CUIActorMenu>()')
stock_hud=(stock/'HUDManager.h').read_text(encoding='utf-8-sig')
assert 'return *static_cast<CHUDManager*>(Level().pHUD)' in stock_hud
stock_patch=read('tools/patch_ground_loot.py')
assert 'IC CUIActorMenu* OXRMP_StockActorMenuIfLoaded() const { return ActorMenu; }' in stock_patch
