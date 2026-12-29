"""Original CoP squad spawn vertex handoff; source only, no game/compile."""
import argparse
import hashlib
from pathlib import Path
import re
import zipfile

root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser();parser.add_argument('engine',type=Path);parser.add_argument('--scripts',type=Path)
args=parser.parse_args()
a=root/'adapters/openxray16'
header=(a/'stock_squad_spawn_script.hpp').read_text();native=(a/'stock_squad_spawn_native.inc').read_text()
loader=(a/'stock_task_party_script_native.hpp').read_text();patch=(root/'tools/patch_openxray.py').read_text()
api=(a/'runtime_api.hpp').read_text();impl=(a/'runtime_impl.hpp').read_text()

def ordered(text,*parts):
    n=0
    for p in parts:n=text.index(p,n)+len(p)

assert 'stock_squad_spawn_script.hpp' in loader and 'stock_squad_spawn_native.inc' in (a/'stock_story_zone_native.hpp').read_text()
ordered(loader,'!std::strcmp(name,"sim_squad_scripted")','stock_story_zone::relocate_squad_script.size','FS.update_path(effective,"$game_scripts$","sim_squad_scripted.script",false)','std::strcmp(path,effective)','stock_squad_spawn::adapt','stock_squad_spawn::dependencies')
assert 'bool stock_squad_spawn_near(double,double,double,double) noexcept;' in api and 'stock_story_zone::detail::squad_spawn_near(id,group,node,graph)' in impl
assert 'def("oxrmp_squad_spawn_near"' in patch
ordered(header,'offset=19311','context=UINT64_C(0xf882daa2e6ef37c)',' or (level and type(level.oxrmp_squad_spawn_near)','obj.id,self.id,lv_id,gv_id','dependencies(Verify','db.script','se_monster.script','se_stalker.script','bind_monster.script','xr_motivator.script','cop::matches(stock_story_zone::relocate_squad_script','source.substr(offset-16,32)','result.insert(offset,suffix)')
ordered(native,'squad_spawn_callsite','lua_getstack','frame.currentline==526','frame.linedefined==509','frame.lastlinedefined==531','squad_spawn_near(double object','mp::Pass pass(scope)','mp::current(scope)','sim.objects().object(id,true)','CSE_ALifeOnlineOfflineGroup','CSE_ALifeMonsterAbstract','member->m_group_id!=sid','row->m_bOnline||squad->m_bOnline','row->m_tSpawnID!=UINT16_MAX','m_tNodeID!=lv','m_tGraphID!=gv','mp::canonical','level_graph().valid_vertex_id(lv)','game_graph().vertex(gv)->level_id()!=scope.level','squad_members().find(id)','sim.switch_distance()','mp::nearest_distance2','squad_spawn_callsite(vm,frame)','local_at(vm,frame,"obj")','local_at(vm,frame,"position")','lua_tonumber(vm,local_lv)!=node','stock_instance(vm,self','registered_class<CSE_ALifeOnlineOfflineGroup>::id','stock_instance(vm,obj','registered_class<CSE_ALifeHumanStalker>::id','registered_class<CSE_ALifeMonsterBase>::id','registered_class<Fvector>::id','supplied->x!=position.x','spawned_vertex_by_id','lua_isnil(vm,-1)','cop_resource','!mp::current(scope)','sim.objects().object(id,true)!=row','sim.switch_distance()!=radius','squad_members().find(id)','*checked==*distance2&&mp::current(scope)')
assert all(x not in native for x in ('lua_pcall','set_npc_position','lua_rawset','create_squad','spawn_item','switch_online()','register_member(','Level()'))
# C++ API/const audit against actual pinned engine headers and stock writer.
engine=args.engine/'src'
assert 'const CLevelGraph* get_level_graph() const;' in (engine/'xrAICore/AISpaceBase.hpp').read_text()
assert 'ICF bool valid_vertex_id(u32 vertex_id) const;' in (engine/'xrAICore/Navigation/level_graph.h').read_text()
assert 'typedef u16 _GRAPH_ID;' in (engine/'xrAICore/Navigation/game_graph_space.h').read_text()
assert 'IC float switch_distance() const noexcept;' in (engine/'xrGame/alife_switch_manager.h').read_text()
assert 'CALifeObjectRegistry::object(const ALife::_OBJECT_ID& id, bool no_assert) const' in (engine/'xrGame/alife_object_registry_inline.h').read_text()
assert 'CSE_ALifeOnlineOfflineGroup::MEMBERS const& CSE_ALifeOnlineOfflineGroup::squad_members() const' in (engine/'xrGame/alife_online_offline_group.cpp').read_text()
assert 'class_<Fvector>("vector")' in (engine/'xrServerEntities/script_fvector_script.cpp').read_text()
spawn=(engine/'xrGame/alife_simulator_base.cpp').read_text()
ordered(spawn,'CSE_Abstract* CALifeSimulatorBase::spawn_item','abstract->o_Position = position;','dynamic_object->m_tNodeID = level_vertex_id;','dynamic_object->m_tGraphID = game_vertex_id;','dynamic_object->m_tSpawnID = u16(-1);','register_object(dynamic_object, true)')
register=(engine/'xrGame/alife_online_offline_group.cpp').read_text()
ordered(register,'void CSE_ALifeOnlineOfflineGroup::register_member','monster->g_Alive()','if (m_bOnline)','object->switch_online()','monster->m_group_id = ID;','m_members.emplace(member_id, monster)')
print('STOCK_PARTY_SQUAD_SPAWN_SOURCE_OK exact offline member, native scope/graph/stock radius and canonical Lua source; no extra spawn or relocation')

if args.scripts:
    with zipfile.ZipFile(args.scripts) as archive:
        private={name:archive.read('scripts/'+name+'.script') for name in ('sim_squad_scripted','db','se_monster','se_stalker','bind_monster','xr_motivator')}
    def fnv(raw):
        x=14695981039346656037
        for byte in raw:x=((x^byte)*1099511628211)&((1<<64)-1)
        return x
    sources={'sim_squad_scripted':'relocate_squad_script','db':'db','se_monster':'monster','se_stalker':'stalker_se_stalker','bind_monster':'monster_bind_monster','xr_motivator':'stalker_xr_motivator'}
    pins=header+(a/'stock_story_zone_script.hpp').read_text()+(a/'stock_story_stalker_data.inc').read_text()
    for name,pin_name in sources.items():
        p=re.search(r'\b'+pin_name+r'\{(\d+),\{\{([^}]+)\}\},UINT64_C\((0x[0-9a-f]+)\)\}',pins)
        data=private[name]
        assert p and len(data)==int(p[1]) and hashlib.sha1(data).digest()==bytes(int(x,16) for x in p[2].split(',')) and fnv(data)==int(p[3],16),name
    source=private['sim_squad_scripted'];offset=19311;assert fnv(source[offset-16:offset+16])==0xf882daa2e6ef37c
    suffix=re.search(r'suffix="([^"]+)";',header)[1].encode();patched=source[:offset]+suffix+source[offset:]
    assert patched.count(b'\n')==source.count(b'\n') and patched[:offset]+patched[offset+len(suffix):]==source
    lines=patched.decode('cp1251').splitlines();assert lines[508].startswith('function sim_squad_scripted:add_squad_member(') and lines[530]=='end'
    ordered('\n'.join(lines[508:531]),'alife():create(spawn_section','self:register_member(obj.id)','self.sound_manager:register_npc(obj.id)','simulation_objects.is_on_the_same_level(obj, alife():actor())','position:distance_to_sqr(alife():actor().position) <= alife():switch_distance()^2','oxrmp_squad_spawn_near(obj.id,self.id,lv_id,gv_id)','db.spawned_vertex_by_id[obj.id] = lv_id','return obj.id')
    assert 'spawned_vertex_by_id= {}' in private['db'].decode('cp1251')
    for name in ('bind_monster','xr_motivator'):
        content=private[name].decode('cp1251')
        ordered(content,'if db.spawned_vertex_by_id[se_obj.id] ~= nil then','self.object:set_npc_position(level.vertex_position(db.spawned_vertex_by_id[se_obj.id]))','db.spawned_vertex_by_id[se_obj.id] = nil')
    print('PRIVATE_COP_SQUAD_SPAWN_ORACLE_OK original stock spawn and both one-time binder consumers, exact source and callsites; no Lua executed')
