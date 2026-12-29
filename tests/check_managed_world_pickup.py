"""Pinned native stock destruction and exact private credit source contract."""
import argparse
from pathlib import Path
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);args=p.parse_args()
stock=args.engine/'src'/'xrGame'
def source(name): return (root/'adapters'/'openxray16'/name).read_text()
def ordered(text,*needles):
    pos=0
    for needle in needles: pos=text.index(needle,pos)+len(needle)
obj=(stock/'GameObject.cpp').read_text(encoding='utf-8-sig')
method=obj[obj.index('void CGameObject::DestroyObject()'):obj.index('void CGameObject::shedule_Update',obj.index('void CGameObject::DestroyObject()'))]
ordered(method,'m_bObjectRemoved','if (Local())','u_EventGen(P, GE_DESTROY, ID())','u_EventSend(P)')
net=(stock/'Level_network.cpp').read_text(encoding='utf-8-sig')
ordered(net[net.index('void CLevel::Send('):],'if (psNET_direct_connect)','_clid.set(1)','Server->OnMessage(P, _clid)')
destroy=(stock/'xrServer_process_event_destroy.cpp').read_text(encoding='utf-8-sig')
ordered(destroy,'R_ASSERT(c_dest == c_from)','_game->alife().release(e_dest, false)','entity_Destroy(e_dest)')
release=(stock/'alife_simulator_base.cpp').read_text(encoding='utf-8-sig')
ordered(release[release.index('void CALifeSimulatorBase::release('):],'unregister_object(object, alife_query)','m_bALifeControl = false')
unregister=(stock/'alife_simulator_base2.cpp').read_text(encoding='utf-8-sig')
ordered(unregister[unregister.index('void CALifeSimulatorBase::unregister_object('):],'object->on_unregister()','objects().remove(object->ID)','graph().level().remove(object')
level=(args.engine/'src'/'xrEngine'/'xr_object_list.cpp').read_text(encoding='utf-8-sig')
ordered(level,'O->net_Destroy()','Destroy(O)')
ground=source('ground_loot_native.inc')
ordered(ground,'pickup_server_absent(','ID_to_entity(k.id)','objects().object(k.id,true)','graph().level().object(k.id,true)',
        'begin_pickup(CActor&','psNET_direct_connect','local->ID.value()!=1','public_server(*obj)','geom::visible','if(selected||list.net_Find(obj->ID())!=obj)return {};','if(!selected||!entity)return {};',
        'stock_admit(selected->ID())','actual_visual','pickup::journal().begin','selected->DestroyObject()','server_returned(*key,pickup_server_absent(*key)',
        'Status poll_pickup(','pickup_server_absent(k)','list.net_Find(k.id)','list.o_get_by_iterator(n)','complete_removal(k,true')
assert 'world_drop::supported(kind)' in ground and 'obj->GetClassId()!=recipe->cls' in ground and 'section!=section_id(recipe->section)' in ground
assert 'entity->m_tGraphID,bag,0,kind' in ground and 'actual_visual(selected->ID(),section_id(recipe->section)' in ground
assert 'pickup::journal().parent_changing(g_pGameLevel,obj.ID(),obj.H_Parent()?' in ground and 'pickup::journal().destroying(g_pGameLevel,obj.ID(),&obj)' in ground
origin=source('registry_origin_runtime.inc');assert 'world_pickup::journal().registry_gone(registry)' in origin and 'world_pickup::journal().removing(registry,local_id)' in origin
ruck=source('managed_stock_ruck.hpp');grant=ruck[ruck.index('bool grant_removed_supply('):ruck.index('// Actual world handoff:')]
ordered(grant,'can_pickup(expected,exact,key.kind,key.weapon,key.outfit,key.ammo)','journal().claim','NativeSupply::private_recipe(key.kind)','create_local(*recipe)','xr_new<CSE_ALifeItem>','assign(*u.entity','u.entity->ID==key.id','entity.owner=&client_','se_.children.insert','capture(exact)')
for forbidden in ('net_Spawn(', 'Process_spawn(', 'H_SetParent(', 'u_EventGen('): assert forbidden not in grant
provider=source('managed_ruck_registry.inc');ordered(provider,'bind_managed_world_pickup(owner','managed_pickup_origin(*row)','bag.can_pickup(state','ground_native::begin_pickup','ground_native::poll_pickup','result!=S::applied','bag.grant_removed_supply','complete_supply_scene(*row)')
runtime=source('pending_inventory_native.inc');ordered(runtime,'world_busy()noexcept{return wd::journal().blocked()||wp::journal().blocked()||nh::journal().blocked()','wd::Outcome begin_pickup(','world_busy()','begin(exact,*before,kind,box)','wd::Outcome poll_pickup(','current->items!=before.items','poll(exact,key,*current)','after=view(exact)','movement_receipt(*after,key.kind,wd::count_kind(before,key.kind),false,bool(key.box))','receipt.status!=wd::Status::applied','journal().credited','return receipt')
assert 'if(world_busy())return {CaptureState::blocked' in runtime
handler=source('managed_medkit_registry.inc');ordered(handler,'managed_world_bandage_available','na::supply_caps','managed_world_pickup_available','na::full_caps','Verb::pickup_medkit||verb==na::Verb::pickup_bandage','begin_managed_world_pickup(*admitted,kind)','drop_pending','count_kind(*before,kind)','Verb::drop_medkit||verb==na::Verb::drop_bandage','begin_managed_world_drop(*admitted,kind)')
assert 'bandage?personal::Kind::bandage:personal::Kind::medkit' in handler and 'result.bandages,result.bandages_known' in handler
print('MANAGED_WORLD_PICKUP_SOURCE_OK actual synchronous stock removal plus client destruction then exact private credit; no raw events or duplicate world spawn')
