"""Original CoP S_FOOD public factory spawn, exact physical escrow and signed pickup/drop."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);a=p.parse_args()
r=Path(__file__).resolve().parents[1]; A='adapters/openxray16/'
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    n=0
    for token in tokens:
        i=s.find(token,n); assert i>=0,token
        n=i+len(token)
b=read(A+'ground_loot_native.inc').split('CopDropBegin begin_cop_drop',1)[1]
ordered(b,'NativeSupply::cop_food','wd::journal().blocked()','OXRMP_OriginalMedkitTakeCallback(recipe->cls)','map.vertex_id(point)!=node','cross.vertex(node).game_vertex_id()!=graph','invoked=true','CALifeSimulator__spawn_item2(spawn_owner,recipe->section,point,node,GameGraph::_GRAPH_ID(graph),UINT16_MAX)','item->ID_Parent!=UINT16_MAX','registry.object(item->ID,true)!=item','cop_supply::ordinary(*item)','cop_box::no_treasure(item->ID)','ready_promoted(id,kind)','wd::Key key','wd::journal().begin','wd::journal().adopted','poll_cop_drop','journal.pending','registry.object(key.id,true)','item->ID_Parent!=UINT16_MAX','if(!item->m_bOnline)','public_server(*obj)!=item','exact_cop_food','actual(key.id,section,at)','stock_admit(key.id)','actual_visual','remember_promoted(key.id)','return S::applied')
# Pinned stock exposes only a const AI-space view, but the verified
# actor CSE stores the mutable owning simulator. Neither supply path may
# bypass registration while the original simulator is loading or unwinding.
owner=read(A+'host_ruck_transfer_source.inc')
ordered(owner,'CALifeSimulator* stock_spawn_owner(', 'actor.m_alife_simulator', 'owner!=g_ai_space->get_alife()', '!owner->initialized()', '!owner->OXRMP_StockRegistrationOpen()', 'owner->graph().actor()!=&actor','return owner;')
ordered(owner,'auto* actor=host_ruck_anchor()', 'auto* spawn_owner=stock_spawn_owner(*actor);if(!spawn_owner)return {};','witness.emplace', 'invoked=true;', 'CALifeSimulator__spawn_item2(spawn_owner,')
ordered(b,'const auto& sim=ai().alife()', 'canonical=sim.graph().actor()', 'stock_spawn_owner(*canonical)', 'if(!spawn_owner', 'CALifeSimulator__spawn_item2(spawn_owner,')
assert 'const CALifeSimulator* get_alife() const;' in (a.engine/'src/xrGame/ai_space.h').read_text()
assert 'CALifeSimulator* m_alife_simulator;' in (a.engine/'src/xrServerEntities/xrServer_Objects_ALife.h').read_text()
gate_patch=read('tools/patch_ground_loot.py')
assert 'bool OXRMP_StockRegistrationOpen() const { return can_register_objects(); }' in gate_patch
proof=read(A+'cop_host_credit_script.hpp');ordered(proof,'__init','on_register','on_spawn','on_before_register','spawn_supplies','can_save','can_switch_online','used_ai_locations','redundant','no_stale_story','no_stale_treasure')
g=read(A+'remote_inventory_registry.inc');ordered(g,'remote_inventory_drop_begin','drop_supply(verb)','managed_drop_site(r)','private_bag_edition(before,exact,owned)','gear::journal().begin(role)','bag.begin_withdrawal','host_supply_escrow_matches','begin_cop_drop','restore_withdrawal','source->same(*proof)','active.inventory_drop.emplace','remote_inventory_drop_step','distinct_public_supply','poll_cop_drop','wd::journal().begin_escrow_retirement','commit_host_supply_escrow','private_bag_edition(*after,exact,owned)','pending.born.alive()','same_retirement_origin','old.role.same(now.role)','wd::journal().finish_escrow_retirement','gear::journal().finish','value.native_extended_code','active.inventory_receipt=value','remote_inventory_step','remote_inventory_drop_step','remote_inventory_frame','drop_supply(verb)','remote_inventory_drop_begin','pickup_supply(verb)','remote_inventory_pickup_begin')
assert 'active.inventory_drop||' in read(A+'remote_active_role_registry.inc') and 'if(active.inventory_drop)' in read(A+'remote_active_role_registry.inc')
wire=read('core/include/oxrmp/remote_native_inventory.hpp');ordered(wire,'na::drop_medkit_cap','na::drop_bandage_cap','na::pickup_bandage_cap','na::drop_extended_cap','na::pickup_extended_cap','drop_supply','pickup_supply','supported(na::Verb op)','drop_supply(op)','deferred(na::Verb op)','drop_supply(op)','follows(const na::Request&','--projected.medkits','--projected.bandages','++projected.bandages','extended_receipt_follows','--projected.extended.counts','++projected.extended.counts','same_bag(projected,reply.value)')
net=read('net/src/checkpoint_native_inventory_impl.inc');ordered(net,'value.capabilities=0','value.extended_mask=0','ri::same_bag(value,inv.stamp->value)','value.extended_mask=inv.stamp->value.extended_mask')
guestnet=read('net/src/checkpoint_native_inventory_endpoint.inc');assert 'value.extended_mask=value.native_extended_code=value.native_extended_before=0;' in guestnet
ui=read(A+'remote_checkpoint_scene_owner.inc');assert 'SDL_SCANCODE_Z||key==SDL_SCANCODE_L' in ui and 'SDL_SCANCODE_DELETE?na::Verb::drop_medkit' in ui and 'SDL_SCANCODE_INSERT?na::Verb::drop_bandage' in ui and 'SDL_SCANCODE_N?na::Verb::pickup_bandage' in ui
stock=a.engine/'src/xrGame';ss=(stock/'alife_simulator_script.cpp').read_text();base=(stock/'alife_simulator_base.cpp').read_text();reg=(stock/'alife_simulator_base2.cpp').read_text()
ordered(ss,'CALifeSimulator__spawn_item2','id_parent == ALife::_OBJECT_ID(-1)','return (self->spawn_item(section, position, level_vertex_id, game_vertex_id, id_parent))')
ordered(base,'CALifeSimulatorBase::spawn_item','F_entity_Create(section)','abstract->ID_Parent = parent_id','dynamic_object->m_tNodeID = level_vertex_id','register_object(dynamic_object, true)','dynamic_object->spawn_supplies()','dynamic_object->on_spawn()')
ordered(reg,'CALifeSimulatorBase::register_object','on_before_register()','objects().add(object)','graph().update(object)','setup_simulator(object)','object->on_register()')
print('REMOTE_COP_PUBLIC_DROP_SOURCE_OK actual original unparented stock spawn, private source escrow, exact live world receipt and signed six-supply custody')

# The exact new public CSE remains untakeable through actual protected
# source retirement, not merely until its local visual exists. No stock
# ownership other than the pending CSE/ID may be rejected here.
ledger=read(A+'managed_world_drop.hpp')
ordered(ledger,'project_ruck_drop(const personal::State& before','supported(kind)','managed_checkpoint_state(before)',
    'before.outfit','before.native_worn','at->condition!=1000','at->id==before.hand','at->id==before.outfit','at->id==before.belt','!--at->count')
ordered(ledger,'begin_escrow_retirement','Phase::settling','finish_escrow_retirement','key_->birth.alive()','key.birth.alive()',
    'same_retirement_origin','key_->bag.same','key_.reset();phase_=Phase::idle','locked_public_take','key_->id==id&&key_->entity==entity')
ruck=read(A+'managed_stock_ruck.hpp');ordered(ruck,'distinct_public_supply','world_drop::valid(key)','host_supply_escrow_matches','u.entity->ID!=key.id','static_cast<const CSE_Abstract*>(u.entity.get())!=key.entity')
ordered(g,'remote_inventory_drop_begin','remote_ruck_pickup_ready(r,before,step)','wd::project_ruck_drop(before,kind)','p.committed_jacket()',
    'bag.private_bag_edition','bag.begin_withdrawal','begin_cop_drop','distinct_public_supply','before.native_worn,armor,verb','remote_inventory_drop_step',
    'p.committed_jacket()!=pending.armor','distinct_public_supply','begin_escrow_retirement','commit_host_supply_escrow','pending.born.alive()',
    'after->native_worn==pending.worn','bag.exact_worn_jacket','bag.exact_active_medusa_belt','finish_escrow_retirement')
import sys
sys.path.insert(0,str(r/'tools'));from patch_ground_loot import box_ui
owner=stock/'xrServer_process_event_ownership.cpp';patched=box_ui(a.engine,{})[owner].decode()
ordered(patched,'game->get_entity_from_eid(id_entity)','if (!e_entity)','if (0xffff != e_entity->ID_Parent)','locked_public_take(id_entity, e_entity)',
        'game->OnTouch(id_parent, id_entity, bForced)','e_entity->ID_Parent = id_parent','SendBroadcast')
assert patched.count('locked_public_take')==1
print('REMOTE_EQUIPPED_PUBLIC_DROP_ESCROW_OK exact physically distinct public CSE remains locked through native debit and all-party readback; six ordinary worn drops only')
