"""Exact stock A-Life switch traversal, same-world verified native cohort, source-only."""
from pathlib import Path
import math
import re
import zipfile
import sys
r=Path(__file__).resolve().parents[1]
pin=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
sys.path.insert(0,str(r/'tools'))
from patch_checkpoints import checkpoint_edits
from patch_transfer_preview import transfer_preview_edits
from patch_registry_origin import registry_origin_edits
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
def read(p):return (r/p).read_text(encoding='utf-8-sig')
stock=pin/'src/xrGame'
shared=stock/'alife_update_manager.cpp'
checkpoint=checkpoint_edits(pin)
checkpoint[shared]=transfer_preview_edits(pin,checkpoint)[shared]
before=checkpoint[shared]
overlay=registry_origin_edits(pin,checkpoint)
update=checkpoint[shared].decode('utf-8-sig')
# Previously composed actual travel/arrival/save hooks are untouched.
for hook in ('begin_native_route(net_packet)','confirmed_route(net_packet)','checkpoints::travel_slot()',
             'oxrmp_checkpoint(autoave_name,false)','begin_arrival_witness(autoave_name)',
             'finish_arrival_witness(coop_saved)','handoff_receipts::replace({}, false)'):
    assert hook.encode() in before and update.count(hook)==1
ordered(update,'void CALifeUpdateManager::update_switch()','init_ef_storage();',
        'managed_alife_proximity::Pass oxrmp_party_switch','scope(ai().alife())',
        'graph().level().update(CSwitchPredicate(this), Device.dwPrecacheFrame > 0)',
        'void CALifeUpdateManager::update_scheduled','void CALifeUpdateManager::update()',
        'update_switch();','update_scheduled(false);','void CALifeUpdateManager::shedule_Update',
        'g_mt_config.test(mtALife)','Device.seqParallel.push_back')
dynamic=overlay[stock/'alife_dynamic_object.cpp'].decode('utf-8-sig')
group=overlay[stock/'alife_online_offline_group.cpp'].decode('utf-8-sig')
legacy=overlay[stock/'alife_group_abstract.cpp'].decode('utf-8-sig')
ordered(dynamic,'void CSE_ALifeDynamicObject::try_switch_online','if (!can_switch_online())',
        'if (!can_switch_offline())','alife().graph().actor()->o_Position.distance_to(o_Position) > alife().online_distance() &&',
        '!oxrmp::managed_alife_proximity::nearby(*this, alife().online_distance())','on_failed_switch_online();','alife().switch_online(this);',
        'void CSE_ALifeDynamicObject::try_switch_offline','if (!can_switch_offline())','if (!can_switch_online())',
        'alife().graph().actor()->o_Position.distance_to(o_Position) <= alife().offline_distance() ||',
        'oxrmp::managed_alife_proximity::nearby(*this, alife().offline_distance(),true)','return;','alife().switch_offline(this);')
ordered(group,'void CSE_ALifeOnlineOfflineGroup::try_switch_online','m_members.empty()','if (!can_switch_online())',
        'if (!can_switch_offline())','(*I).second->can_switch_online()','(*I).second->can_switch_offline()',
        'distance_to((*I).second->o_Position) > alife().online_distance() &&',
        '!oxrmp::managed_alife_proximity::nearby(*(*I).second, alife().online_distance())','continue;','inherited1::try_switch_online();',
        'void CSE_ALifeOnlineOfflineGroup::try_switch_offline','if (!can_switch_offline())','if (!can_switch_online())',
        '(*I).second->can_switch_offline()','(*I).second->can_switch_online()',
        'distance_to((*I).second->o_Position) <= alife().offline_distance() ||',
        'oxrmp::managed_alife_proximity::nearby(*(*I).second, alife().offline_distance())','return;','alife().switch_offline(this);')
ordered(legacy,'void CSE_ALifeGroupAbstract::try_switch_offline()','tpGroupMember->g_Alive()','tpGroupMember->can_switch_offline()',
        'tpGroupMember->can_switch_online()','distance_to(tpGroupMember->o_Position) <=','managed_alife_proximity::nearby(*tpGroupMember')
assert dynamic.count('managed_alife_proximity::nearby(')==2 and group.count('managed_alife_proximity::nearby(')==2 and legacy.count('managed_alife_proximity::nearby(')==1
worker=read('adapters/openxray16/managed_alife_switch_native.hpp')
ordered(worker,'Scope scope(const CALifeSimulator&','sim.initialized()','sim.graph().actor()','native_load_serial()','sim.graph().level().level_id()',
        'bool canonical','row.ID!=UINT16_MAX','row.ID_Parent==UINT16_MAX','row.m_bALifeControl','M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM',
        'sim.objects().object(row.ID,true)==&row','game->valid_vertex_id(row.m_tGraphID)','level_id()==s.level',
        'sim.story_objects().object(row.m_story_id,true)==&row','bool creature','CSE_ALifeHumanStalker','CSE_ALifeMonsterBase',
        '!dynamic_cast<const CSE_ALifePsyDogPhantom*>','SM_DOG_F','bool nearby','if(!availability_active)return false','!npc&&!squad','world_kind(row,availability_active->world_classes)',
        '!availability_current(s)||!canonical(row,sim,s)','if(npc)return availability_distance(s,row.o_Position,limit)',
        'if(world!=WorldKind::none)','world_ready(row,sim,world)&&availability_current(s)','squad->squad_members().size()>256','member->ID!=id','member->m_group_id!=squad->ID',
        'member->g_Alive()','!canonical(*member,sim,s)','availability_distance(s,member->o_Position,limit)','return member_in_range&&availability_current(s);')
for forbidden in ('native::is_host','visit_managed_sensory_party','g_actor','Endpoint','CActor*','switch_online(', 'switch_offline(', 'Perform_spawn','Send('):
    assert forbidden not in worker,forbidden
book=read('adapters/openxray16/managed_alife_proximity.hpp')
ordered(book,'struct Scope','simulator==b.simulator','actor==b.actor','load==b.load','level==b.level','bool fresh','scope==s',
        'now>=at','now-at<std::chrono::milliseconds(250)','generation.compare_exchange_weak','clear_complete()','revoke(era())','clear_availability()','revoke(availability_era())',
        'clear_complete();clear_availability();','OwnerFrame','if(!owner_published)clear_complete()','if(!availability_published)clear_availability()',
        'void publish_availability(','frame.era=0','frame.availability_generation=availability_era().load','std::make_shared<const Frame>',
        'availability_publication().store(image)','void publish(Frame','publication().store(image);owner_view=image',
        'availability_publication().store(image);availability_owner_view=std::move(image)',
        'inline thread_local const Frame* active','inline thread_local const Frame* availability_active','class Pass','publication().load()','current->fresh(scope,Clock::now())',
        'availability_publication().load()','presence->fresh(scope,Clock::now())',
        'active->era==era().load(std::memory_order_acquire)','availability_active->availability_generation==availability_era().load','nearest_distance2','!current(scope)',
        'bool distance','!current(scope)','distance_to(object)<=limit','availability_distance','!availability_current(scope)','distance_to(object)<=limit','return availability_current(scope)')
owner=read('adapters/openxray16/managed_ai_attention_native.hpp')
frame=owner.split('void refresh_owner_frame()',1)[1].split('bool sensory_current',1)[0]
ordered(frame,'if(!allowed_world()){managed_alife_proximity::clear();return;}','HostAgentSource::bind(*g_actor)','source->sim.graph().actor()',
        'story->owner==&source->local','source->sim.objects().object(story->ID,true)==story','proximity.scope=',
        'visit_managed_sensory_party_ai','exact_frame_body(guest,entity,pose,solved,frame)','guest.Position()',
        'Level().ObjectSpace.GetBoundingVolume().contains(foot)','pose.body.position==std::array','proximity.positions[proximity.count++]=foot',
        'complete&&!malformed&&proximity.count==collected.size()','proximity.scope==managed_alife_proximity::scope(ai().alife())','proximity.world_classes=managed_alife_proximity::capture_world_types()',
        'managed_alife_proximity::publish(proximity)')
# Independently active members may supply *positive* stock streaming
# distance during an incomplete authenticated cohort, never a partial
# nearest/negative condition, attack/zone/quest, or projectile proof.
ordered(frame,'managed_alife_proximity::publish(proximity)','else{','clear_complete()','visit_remote_alife_presence(',
    'lease.alive()','managed_relation::source(entity)','exact_frame_body(guest,entity,pose,solved,frame)','guest.Position()',
    'present.positions[present.count++]=foot','read&&!duplicate&&present.count','present.scope==managed_alife_proximity::scope(ai().alife())',
    'publish_availability(present)','clear_availability()','if(complete&&!malformed&&!collected.empty())sensory_hints')
partial=frame.split('clear_complete()',1)[1].split('if(complete&&!malformed&&!collected.empty())',1)[0]
assert 'OXRMP_RefreshManagedProjectile' not in partial and 'sensory_hints=' not in partial
registry=read('adapters/openxray16/native_guest_registry.hpp')
ordered(registry,'visit_remote_alife_presence(','visit_remote_visuals(','same_lifetime(lease)','observer_action::same(exact->member,member)',
    'exact->managed->remote_active','role_life.mark().same(role)','role.alive()','exact->participant->actor_!=&actor','exact->actor->ID!=pose.id',
    'inspect(actor,static_cast<const CSE_ALifeCreatureActor&>(*exact->actor),lease,member,role,pose,solved)','return current&&!malformed;',
    'visit_remote_sensory_party(','checkpoint_native_sensory_party()','if(!same_party())return false','for(std::size_t n=0;n<party->size();++n)if(!seen[n])return false')
owner_presence=read('adapters/openxray16/remote_native_registry_owner.hpp')
ordered(owner_presence,'visit_alife_presence(','owner_.owner_thread()','frame_!=Device.dwFrame','anchor()','listener_.alive()','writer_.alive()',
    'owner_.frame','visit_remote_alife_presence','current_active(lease)','active->role.same(role)','observer_action::same(active->member,member)',
    'active->sampled_ms','now-active->sampled_ms>=bootstrap::observed_grace_ms','active->solved->step!=solved.step',
    'active->solved->seed.body==pose.body','active->solved->seed.pitch!=pose.pitch','inspect(actor,entity,lease,pose,solved)',
    'return complete&&frame_==Device.dwFrame&&anchor()')
# Keep both publications separately scoped; only complete owner_view is
# used by existing artifact reveal, stock proximity script and zone paths.
assert 'availability_owner_view' not in read('adapters/openxray16/managed_artifact_native.hpp')
assert 'availability_owner_view' not in read('adapters/openxray16/managed_zone_native.hpp')
assert 'availability_distance' not in read('adapters/openxray16/stock_squad_spawn_native.inc')
assert 'availability_distance' not in read('adapters/openxray16/stock_smart_proximity_native.inc')
# Authorized party distances also reach actual unparented world carriers,
# not a second local loot simulation. Factory Lua-name lookup is performed
# only on the owner thread; the ALife worker sees immutable class bits.
assert 'std::uint64_t world_classes{}' in book
ordered(worker,'enum class WorldKind','struct WorldAlias','world_aliases[]','capture_world_types()',
    'g_object_factory->OXRMP_MatchesScriptPair','mask|=','world_kind(const CSE_ALifeDynamicObject&',
    'mask&','world_shape(row,alias.kind,false)','bool world_ready','row.ID_Phantom!=UINT16_MAX',
    'row.children.empty()','row.children.size()>256','sim.objects().object(id,true)',
    'child->ID_Parent!=row.ID','child->m_bOnline!=row.m_bOnline','dynamic_cast<const CSE_ALifeInventoryItem*>',
    'item->base()!=child','std::sort','std::adjacent_find')
worker_only=worker[worker.index('inline WorldKind world_kind('):]
for forbidden in ('g_object_factory','pSettings','OXRMP_MatchesScriptPair','script_engine','Process_spawn','Perform_destroy','can_switch_online()','can_switch_offline()'):
    assert forbidden not in worker_only,forbidden
# Direct stock portable inventory classes may now be kept online near
# guests, but not stationary weapons, temporary projectiles, or actor0.
direct=worker[worker.index('switch(row.m_tClassID)'):worker.index('inline bool loose_equipment(')]
direct_rows=re.findall(r'case (CLSID_[A-Z0-9_]+):',direct)
assert len(direct_rows)==63 and len(set(direct_rows))==63
for excluded in ('CLSID_OBJECT_W_STATMGUN','CLSID_OBJECT_G_RPG7','CLSID_OBJECT_G_FAKE',
                 'CLSID_OBJECT_W_ASHOTGUN','CLSID_IITEM_EXPLOSIVE','CLSID_OBJECT_ACTOR'):
    assert excluded not in direct_rows
equipment_shapes={
    'weapon':'CSE_ALifeItemWeapon','magazined':'CSE_ALifeItemWeaponMagazined',
    'weapon_wgl':'CSE_ALifeItemWeaponMagazinedWGL','shotgun':'CSE_ALifeItemWeaponShotGun',
    'auto_shotgun':'CSE_ALifeItemWeaponAutoShotGun','ammo':'CSE_ALifeItemAmmo',
    'grenade':'CSE_ALifeItemGrenade','weapon_addon':'CSE_ALifeItem'}
for kind,cse in equipment_shapes.items():
    assert f'case WorldKind::{kind}:return world_type<{cse}>(row,direct);' in worker
    assert f'case WorldKind::{kind}:' in worker.split('inline bool loose_equipment(',1)[1].split('inline bool world_ready(',1)[0]
ordered(worker,'bool world_ready','row.ID_Phantom!=UINT16_MAX','loose_equipment(kind)',
        'dynamic_cast<const CSE_ALifeInventoryItem*>(&row)','row.m_flags.test(CSE_ALifeObject::flCanSave)',
        'item->base()!=&row','if(kind!=WorldKind::box)return row.children.empty();')
# Verify actual registered stock CSE classes and that the original
# inventory-box child lifecycle remains the sole owner.
server=pin/'src/xrServerEntities'
items=(server/'xrServer_Objects_ALife_Items.h').read_text(encoding='utf-8-sig')
entities=(server/'xrServer_Objects_ALife.h').read_text(encoding='utf-8-sig')
register=(server/'object_factory_register.cpp').read_text(encoding='utf-8-sig')
stock_classes=(server/'clsid_game.h').read_text(encoding='utf-8-sig')
for cls in direct_rows:
    assert re.search(r'constexpr CLASS_ID '+cls+r'\s*=',stock_classes),cls
    assert re.search(r'ADD\([^\n]*,\s*'+cls+r'\s*,',register),cls
# Every new direct class maps to its *exact* registered CSE subtype,
# not a base weapon or a similarly named unregistered class.
group_mapping={}
for clause,kind in re.findall(r'((?:case CLSID_[A-Z0-9_]+:\s*)+)kind=WorldKind::(\w+);break;',direct):
    for cls in re.findall(r'case (CLSID_[A-Z0-9_]+):',clause):
        group_mapping[cls]=kind
equipment_direct={cls:equipment_shapes[kind] for cls,kind in group_mapping.items() if kind in equipment_shapes}
registered_equipment=dict((cls,cse) for cse,cls in re.findall(
    r'ADD\(\w+,\s*(CSE_ALife\w+),\s*(CLSID_(?:OBJECT_W_\w+|OBJECT_A_\w+|OBJECT_AMMO|GRENADE_\w+)),',
    register.split('// hack, for dedicated server only')[0]) if cse in equipment_shapes.values())
assert equipment_direct==registered_equipment and len(equipment_direct)==30
# Throwables' fake active CSE uses the same class as a loose grenade but
# has the original raw flCanSave cleared before network spawn. Keep this
# distinction, including stock useful() and ammo empty-box condition.
missile=(stock/'Missile.cpp').read_text(encoding='utf-8-sig')
ordered(missile,'void CMissile::spawn_fake_missile()', 'Level().spawn_item(','alife_object->m_flags.set(CSE_ALifeObject::flCanSave, FALSE);',
        'object->Spawn_Write(P, TRUE);','Level().Send(P, net_flags(TRUE));')
grenade=(stock/'Grenade.cpp').read_text(encoding='utf-8-sig')
ordered(grenade,'bool CGrenade::Useful() const','m_dwDestroyTime == 0xffffffff','TestServerFlag(CSE_ALifeObject::flCanSave)')
assert re.search(r'ADD\(CExplosiveRocket, CSE_Temporary, CLSID_OBJECT_G_RPG7',register)
assert re.search(r'ADD\(CExplosiveRocket, CSE_Temporary, CLSID_OBJECT_G_FAKE',register)
assert 'flags32 m_flags;' in entities and 'flCanSave = u32(1) << 9' in entities
native_items=(server/'xrServer_Objects_ALife_Items.cpp').read_text(encoding='utf-8-sig')
ordered(native_items,'bool CSE_ALifeItemAmmo::can_switch_offline() const','inherited::can_switch_offline() && a_elapsed != 0')
for parent in ('ItemTorch','ItemDetector','ItemArtefact','ItemPDA','ItemCustomOutfit','ItemHelmet'):
    assert 'class CSE_ALife'+parent+' : public CSE_ALifeItem' in items,parent
assert 'virtual const CSE_Abstract* base() const' in items
assert 'class CSE_ALifeInventoryBox : public CSE_ALifeDynamicObjectVisual' in entities
assert 'class CSE_ALifeObjectPhysic : public CSE_ALifeDynamicObjectVisual' in entities
assert 'ADD(CHelmet, CSE_ALifeItem, CLSID_EQUIPMENT_HELMET' in register
stock_dynamic=(stock/'alife_dynamic_object.cpp').read_text(encoding='utf-8-sig')
ordered(stock_dynamic,'void CSE_ALifeInventoryBox::add_online','objects().object(*I)',
    'smart_cast<CSE_ALifeInventoryItem*>','Process_spawn','m_bOnline = true',
    'void CSE_ALifeInventoryBox::add_offline','objects().object(saved_children[i], true)',
    'm_bOnline = false','PerformIDgen','children.push_back','child->ID_Parent = ID')
# Confirm every retail binding against original private archive when
# available. Raw originals are never copied into the checkout.
aliases=re.findall(r'\{xray::make_clsid\("([^"]+)"\),WorldKind::(\w+),"([^"]+)","([^"]+)","([^"]+)"\}',worker)
assert len(aliases)==44 and len({a[0] for a in aliases})==44
new_aliases={a[0].rstrip():a for a in aliases if a[1] in equipment_shapes}
assert len(new_aliases)==27 and all(len(a[0])==8 for a in new_aliases.values())
assert 'WP_MAGAZ' not in new_aliases and 'W_STMGUN' not in new_aliases
# Verify Lua-bound native subtype registrations for retail aliases. The
# owner frame's exact construction tuple is immutable on the A-Life worker.
bound_alias_types={
    'se_item.se_weapon':('weapon','cse_alife_item_weapon'),
    'se_item.se_weapon_magazined':('magazined','cse_alife_item_weapon_magazined'),
    'se_item.se_weapon_magazined_w_gl':('weapon_wgl','cse_alife_item_weapon_magazined_w_gl'),
    'se_item.se_weapon_shotgun':('shotgun','cse_alife_item_weapon_shotgun'),
    'se_item.se_weapon_automatic_shotgun':('auto_shotgun','cse_alife_item_weapon_auto_shotgun'),
    'se_item.se_ammo':('ammo','cse_alife_item_ammo'),
    'se_item.se_grenade':('grenade','cse_alife_item_grenade'),
    'se_item.se_item':('weapon_addon','cse_alife_item')}
script_registration='\n'.join(path.read_text(encoding='utf-8-sig') for path in server.glob('xrServer_Objects_ALife_Items_script*.cpp'))
for cls,kind,client,server_name,script_id in new_aliases.values():
    expected,base=bound_alias_types[server_name]
    assert kind==expected and re.search(r'\b'+equipment_shapes[kind]+r',\s*"'+base+r'"',script_registration),cls
if len(sys.argv)>2:
    with zipfile.ZipFile(Path(sys.argv[2])/'scripts.zip') as archive:
        source=archive.read('scripts/class_registrator.script').decode('cp1251')
        pairs={(cls,client,server_name,script_id) for client,server_name,cls,script_id in re.findall(
            r'^\s*cs_register\s*\(object_factory,\s*"([^"]+)",\s*"([^"]+)",\s*"([^"]+)",\s*"([^"]+)"\)',source,re.M)}
        for cls,kind,client,server_name,script_id in aliases:
            assert (cls.rstrip(),client,server_name,script_id) in pairs,cls
        supply=archive.read('scripts/se_item.script').decode('cp1251')
        for cls in ('se_eatable','se_invbox','se_weapon','se_weapon_magazined','se_weapon_magazined_w_gl',
                    'se_weapon_shotgun','se_weapon_automatic_shotgun','se_ammo','se_grenade','se_item'):
            fn=supply.split('function '+cls+':can_switch_online()',1)[1].split('end',1)[0]
            assert 'self.secret_item' in fn and 'return false' in fn
        for server_name,(kind,base) in bound_alias_types.items():
            assert re.search(r'class\s+"'+server_name.split('.')[1]+r'"\s*\(\s*'+base+r'\s*\)',supply),server_name
        expected_retail={cls for cls,client,server_name,script_id in pairs if server_name in bound_alias_types and
                         cls.startswith(('WP_','AMMO_','S_VOG','S_OG7','S_M209','G_'))}
        assert set(new_aliases)==expected_retail
        art=archive.read('scripts/se_artefact.script').decode('cp1251')
        assert 'function se_artefact:can_switch_online ()' in art and 'function se_artefact:can_switch_offline ()' in art
runtime=read('adapters/openxray16/runtime_impl.hpp')
assert 'void clear_components() {\n    managed_alife_proximity::clear();' in runtime
assert 'void frame(CActor* actor,const char* level) {\n    managed_alife_proximity::OwnerFrame proximity_frame;' in runtime
# Portable predicate specification, not native execution. Actual stock
# can_switch/script gates precede these five substitutions. Preserve stock
# host-only comparisons on missing/stale/foreign scopes.
def online(host,guests,limit,valid):return host<=limit or valid and any(g<=limit for g in guests)
def offline(host,guests,limit,valid):return host>limit and not(valid and any(g<=limit for g in guests))
assert online(400,[400,110,30],100,True) and not offline(400,[400,110,30],150,True)
assert not online(400,[400,110,30],100,False) and offline(400,[400,110,30],150,False)
assert online(100,[],100,False) and not offline(150,[],150,False)
assert not online(151,[151,200,300],100,True) and offline(151,[151,200,300],150,True)
# The independent portable predicate is a policy specification, not native
# gameplay. It records that malformed box state cannot arm a guest-only
# switch; normal host distance and pre-existing stock switching remain.
def world_extra(distances,limit,current=True,shape=True,canonical=True,ready=True,saveable=True,
                unparented=True,childless=True,inventory_base=True):
    return current and shape and canonical and ready and saveable and unparented and childless and inventory_base and any(d<=limit for d in distances)
assert world_extra([300,250,42],100)
assert not world_extra([300,250,142],100)
for failure in ('current','shape','canonical','ready','saveable','unparented','childless','inventory_base'):
    assert not world_extra([5,6,7],100,**{failure:False}),failure
# Policy oracle: admission of an additional pending/stale member cannot
# erase positive stock availability for independently current members;
# absent complete proof may never feed negative/all-party reads.
def books(distances,limit,complete,valid=True):
    return valid and any(d is not None and d<=limit for d in distances),valid and complete and all(d is not None for d in distances)
assert books([20,70,None],100,False)==(True,False)
assert books([None,120,190],100,False)==(False,False)
assert books([10,40,90],100,True)==(True,True)
assert books([10,None],100,False,False)==(False,False)
print('MANAGED_NATIVE_ALIFE_PROXIMITY_SOURCE_OK five exact stock distance gates, complete current acknowledged cohort, original scheduler, world carrier lifecycle, 27 retail/30 direct loose equipment classes and canonical same-level source')
