"""Read-only proof of the closed original CoP anomaly-owned Jellyfish take."""
from pathlib import Path
import argparse,hashlib,zipfile
r=Path(__file__).resolve().parents[1]
ap=argparse.ArgumentParser();ap.add_argument('--scripts',type=Path);args=ap.parse_args()
def read(p):return (r/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    n=0
    for token in tokens:
        idx=s.find(token,n); assert idx>=0,token;n=idx+len(token)
a='adapters/openxray16/'
proof=read(a+'cop_medusa_script.hpp')
ordered(proof,'struct AnomalyOriginal','pda_input{"pda.script",12588','anomaly_slice','crypto::xr_sha1::calculate','anomaly_installed()',
        'anomaly_slice(inputs[2],13160,13478)','anomaly_slice(pda_input,11444,12586)','anomaly_slice(cop_supply::inputs[3],4703,4783)',
        'anomaly_slice(pda_input,8885,9595)','luaL_loadbuffer(scratch.vm','read_pda_table(scratch.vm,1)','out.pda_rows=table->values','exact_anomaly_code','read_pda_table(lua_State* vm,int table)','seen!=31','count!=5','scanner_story(const PdaRows& rows)','g_actor->ID()!=0','owner_rows(registry)',
        'canonical!=installed','jup_b32_scanner_reward','rows[n][3]==flag','"zaton"','"jupiter"','"pripyat"','pda_projection','change_anomalies_names',
        'exact_anomaly_code(vm,pda,original,1)','has_alife_info','exact_anomaly_code(vm,helper,original,2)','binding::exact_binding',
        'change_objects_tbl','actual->values!=original.pda_rows','names::rooted(vm,level,1)','names::rooted(vm,name,2)')
ordered(proof,'inspect_anomaly','native_cleanup(vm,lua_gettop(vm),out->original->ordinary)','storage(vm,out->id','story_absent','treasure_absent',
        'exact_table(vm,mod,"artefact_ways_by_id")','exact_table(vm,mod,"parent_zones_by_artefact_id")','anomaly_zone_binder',
        'registered_class<CScriptBinderObject>::id','candidate->GetScriptBinderObject()==native','if(zone_owner)return 0',
        '&native->m_object->object()!=zone_owner','luabind::get_back_reference(vm,native)','Level().Objects.net_Find(zone_id)!=&zone',
        'sim.objects().object(zone_id,true)!=entity','storage(vm,zone_id,native->m_object)','anomaly_by_name','lua_rawequal(vm,parent,-1)',
        'local_ways=exact_table(vm,fields','spawned_count','turned_off','member(vm,parent,"on_artefact_take")','exact_anomaly_code(vm,take',
        'lua_next(vm,local_ways)','global_way','global_point','dynamic_cast<CSE_ALifeItemArtefact*>(sim.objects().object(art_id,true))','lua_rawequal(vm,parent,-1)','art->ID_Parent!=UINT16_MAX',
        'source.roster.size()!=*count','lua_next(vm,local_points)','lua_next(vm,parents)','w!=p','source.same_owner(*out->prior)','pda=pda_projection(vm,fn,*out->original)','source.pda->enabled!=out->prior->pda->desired',
        'source.roster!=out->prior->roster','source.pda==out->prior->pda','erase(vm,ways,out->id)','erase(vm,points,out->id)','erase(vm,local_ways,out->id)','erase(vm,local_points,out->id)',
        'lua_pushliteral(vm,"spawned_count")','lua_pushinteger(vm,int(*count)-1)','lua_rawset(vm,fields)','pda->state.desired','lua_pushliteral(vm,"enabled")','lua_rawset(vm,pda->rows[n])','AnomalyPhase::finish',
        'Level().Objects.net_Find(out->id)','Level().Server->ID_to_entity(out->id)','sim.objects().object(out->id,true)',
        'erase(vm,parents,out->id)','anomaly_take','AnomalyPhase::after_take','after->roster==expected','anomaly_finish','AnomalyPhase::finish','ordinary(id,nullptr)')
assert 'lua_call(' not in proof and 'lua_gettable(' not in proof and 'lua_rawset(vm,fields)' in proof
journal=read(a+'managed_world_drop.hpp')
ordered(journal,'struct AnomalyPda','p.desired!=(p.enabled|(p.scanner_reward?p.placed:0u))','p.level==PdaLevel::jupiter&&(p.desired&(p.desired-1u))','struct AnomalySource','same_owner','valid(const AnomalySource& source','std::shared_ptr<const AnomalySource> anomaly','a.anomaly==b.anomaly',
        'anomaly_taken_','k.anomaly&&(k.kind!=personal::Kind::medusa||k.box||k.host_ruck||!k.anomaly->pda||!valid(*k.anomaly,k.id))',
        'anomaly_taken(const Key&','phase_!=Phase::requesting','registry_removed_||anomaly_taken_', 'anomaly_removal_ready',
        'registry_removed_&&local_destroyed_','anomaly_retired(const Key&','key_.anomaly->zone==id','key_.anomaly&&!anomaly_taken_',
        'server_returned','key_.anomaly&&!anomaly_taken_','complete_removal','key_.anomaly&&(!anomaly_taken_||!anomaly_retired_)')
native=read(a+'ground_loot_native.inc')
ordered(native,'ordinary_medusa_source','cop_medusa::ordinary(obj.ID(),&obj)','cop_medusa::anomaly_source(obj.ID(),obj)','ordinary_medusa_source(*selected,*item,checked,&anomaly)',
        'source.anomaly=std::move(anomaly)','pickup::journal().begin','cop_medusa::anomaly_take(key->id,*selected,*key->anomaly)',
        'pickup::journal().anomaly_taken','selected->DestroyObject()','server_returned','poll_pickup','if(current)return S::pending',
        'cop_medusa::ordinary(k.id,nullptr)','pickup::journal().anomaly_removal_ready','cop_medusa::anomaly_finish(k.id,*k.anomaly)',
        'pickup::journal().anomaly_retired','complete_removal(k,true')
assert 'j.anomaly_taken(*anomaly_key,true,now)' in read('tests/managed_world_pickup.cpp') and 'j.anomaly_retired(*anomaly_key,true,now)' in read('tests/managed_world_pickup.cpp')
# Optional original user files are a local oracle only, not a repository input.
if args.scripts:
    with zipfile.ZipFile(args.scripts) as archive:
        zone=archive.read('scripts/bind_anomaly_zone.script');pda=archive.read('scripts/pda.script');helper=archive.read('scripts/_g.script')
    assert hashlib.sha1(zone).hexdigest()=='c8aaced626fee45902d32f8d21a1ffe70ac780b3'
    assert hashlib.sha1(pda).hexdigest()=='e8dbe684e2d50fd83e2c5a64f26c70ca3d3d0415'
    take=zone[13160:13478];pdafn=pda[11444:12586];info=helper[4703:4783]
    for key in (b'artefact_ways_by_id[id] = nil',b'artefact_points_by_id[id] = nil',b'self.artefact_ways_by_id[id] = nil',b'self.artefact_points_by_id[id] = nil',b'self.spawned_count = self.spawned_count - 1',b'pda.change_anomalies_names()'):assert key in take
    assert b'parent_zones_by_artefact_id' not in take
    literal=pda[8885:9595];assert literal.count(b'enabled = false')==5 and literal.count(b'target =')==5
    assert b'has_alife_info("jup_b32_scanner_reward")' in pdafn and b'level.name() ~= "jupiter"' in pdafn and b'aa:has_info(0, info_id)' in info
print('NATIVE_ANOMALY_MEDUSA_TAKE_SOURCE_OK exact original controller population debit, finite original scanner PDA flag branch, live binder/native census and two independent removal settlements; no general anomaly/achievement/runtime claim')
