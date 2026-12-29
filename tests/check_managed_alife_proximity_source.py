"""Exact stock A-Life switch traversal, same-world verified native cohort, source-only."""
from pathlib import Path
import math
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
        'oxrmp::managed_alife_proximity::nearby(*this, alife().offline_distance())','return;','alife().switch_offline(this);')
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
        '!dynamic_cast<const CSE_ALifePsyDogPhantom*>','SM_DOG_F','bool nearby','if(!active)return false','!npc&&!squad','!current(s)||!canonical(row,sim,s)',
        'if(npc)return distance(s,row.o_Position,limit)','squad->squad_members().size()>256','member->ID!=id','member->m_group_id!=squad->ID',
        'member->g_Alive()','!canonical(*member,sim,s)','distance(s,member->o_Position,limit)','return member_in_range;')
for forbidden in ('native::is_host','visit_managed_sensory_party','g_actor','Endpoint','CActor*','switch_online(', 'switch_offline(', 'Perform_spawn','Send('):
    assert forbidden not in worker,forbidden
book=read('adapters/openxray16/managed_alife_proximity.hpp')
ordered(book,'struct Scope','simulator==b.simulator','actor==b.actor','load==b.load','level==b.level','bool fresh','scope==s',
        'now>=at','now-at<std::chrono::milliseconds(250)','era().compare_exchange_weak','OwnerFrame','if(!owner_published)clear()','std::make_shared<const Frame>',
        'inline thread_local const Frame* active','class Pass','publication().load()','current->fresh(scope,Clock::now())',
        'active->era==era().load(std::memory_order_acquire)','bool distance','!current(scope)','distance_to(object)<=limit')
owner=read('adapters/openxray16/managed_ai_attention_native.hpp')
frame=owner.split('void refresh_owner_frame()',1)[1].split('bool sensory_current',1)[0]
ordered(frame,'if(!allowed_world())return;','HostAgentSource::bind(*g_actor)','source->sim.graph().actor()',
        'story->owner==&source->local','source->sim.objects().object(story->ID,true)==story','proximity.scope=',
        'visit_managed_sensory_party_ai','exact_frame_body(guest,entity,pose,solved,frame)','guest.Position()',
        'Level().ObjectSpace.GetBoundingVolume().contains(foot)','pose.body.position==std::array','proximity.positions[proximity.count++]=foot',
        'complete&&!malformed&&proximity.count==collected.size()','proximity.scope==managed_alife_proximity::scope(ai().alife())','managed_alife_proximity::publish(proximity)')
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
print('MANAGED_NATIVE_ALIFE_PROXIMITY_SOURCE_OK five exact stock distance gates, complete current acknowledged cohort, original scheduler and canonical same-level source')
