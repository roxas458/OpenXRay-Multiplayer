"""Original corpse overflow selection, live cohort geometry and native API source audit."""
import argparse
import hashlib
from pathlib import Path
import re
import zipfile

root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser();parser.add_argument('engine',type=Path);parser.add_argument('--scripts',type=Path)
args=parser.parse_args()
a=root/'adapters/openxray16'
header=(a/'stock_corpse_cleanup_script.hpp').read_text();native=(a/'stock_corpse_cleanup_native.inc').read_text()
loader=(a/'stock_task_party_script_native.hpp').read_text();patch=(root/'tools/patch_openxray.py').read_text()
api=(a/'runtime_api.hpp').read_text();impl=(a/'runtime_impl.hpp').read_text()

def ordered(text,*parts):
    n=0
    for p in parts:n=text.index(p,n)+len(p)

assert 'stock_corpse_cleanup_script.hpp' in loader and 'stock_corpse_cleanup_native.inc' in (a/'stock_story_zone_native.hpp').read_text()
ordered(loader,'!std::strcmp(name,"release_body_manager")','stock_corpse_cleanup::manager.size','FS.update_path(effective,"$game_scripts$","release_body_manager.script",false)','std::strcmp(path,effective)','stock_corpse_cleanup::adapt','stock_corpse_cleanup::dependencies')
assert 'double stock_corpse_party_distance(double) noexcept;' in api and 'stock_story_zone::detail::corpse_cleanup_distance(id)' in impl
assert 'def("oxrmp_corpse_party_distance"' in patch
ordered(header,'manager{6109','offset=1240','context=UINT64_C(0x99beb63ce3c4158d)','level.oxrmp_corpse_party_distance(object.id)','if d>=0 then distance_to_body=math.min(distance_to_body,d)','cop::matches(manager,source,digest)','source.substr(offset-16,32)','result.insert(offset,suffix)')
ordered(native,'corpse_cleanup_frames','frame.currentline!=27','frame.currentline!=84','frame.currentline!=73','frame.currentline==117','frame.currentline==339','corpse_cleanup_party_present','native::is_host()&&native::shared_campaign()','remote_manual_load_required()','native::sync_members().empty()','corpse_cleanup_distance(double requested)','bool protecting=false','!corpse_cleanup_party_present()','corpse_cleanup_frames(vm)','cop_resource','sim.objects().object(id,true)','CSE_ALifeMonsterAbstract','corpse->g_Alive()','local_at(vm,frames->selector,"object")','release_tbl','wrapper(vm,actor_at','lua_rawgeti(vm,table,int(key))','stock_instance(vm,manager','same_field(vm,fields,"release_objects_table",table)','get_release_body_manager','RB_manager','registered_class<CSE_ALifeHumanStalker>::id','registered_class<CSE_ALifeMonsterBase>::id','level_id()!=scope.level)return -1.','protecting=true','mp::canonical','source=campaign_native::HostAgentSource::bind','server_row=source->host.ID_to_entity(id)','row->m_bOnline?server_row!=row','birth=source->birth(*live','physical=live->Position()','Level().Server!=&source->host','source->host.ID_to_entity(id)!=server_row','source->birth(*live,human!=nullptr)==birth','!admitted||!still()','lease.session()!=epoch','solved.step!=step','same_solved_position','distance_to_sqr(original)','distance_to_sqr(physical)','std::min(a,b)','remote_pending::native_owner().visit_zone_party','visit_managed_sensory_party(inspect)','complete&&!malformed&&count&&distance2&&still()?double(*distance2):0.','return protecting?0.:-1.')
assert all(x not in native for x in ('lua_pcall','lua_rawset','release_object(','alife().release(','set_npc_position','SetHealth(','GE_DESTROY','SetPosition('))
engine=args.engine/'src'
assert 'IC bool g_Alive() const' in (engine/'xrServerEntities/xrServer_Objects_ALife_Monsters.h').read_text()
assert 'CALifeObjectRegistry::object(const ALife::_OBJECT_ID& id, bool no_assert) const' in (engine/'xrGame/alife_object_registry_inline.h').read_text()
assert 'distance_to_sqr(const Self& v) const' in (engine/'xrCore/_vector3d.h').read_text()
ordered((engine/'xrGame/alife_switch_manager.cpp').read_text(),'void CALifeSwitchManager::remove_online','object->m_bOnline = false','server().Perform_destroy(object','object->add_offline')
ordered((engine/'xrGame/alife_simulator_script.cpp').read_text(),'void CALifeSimulator__release','if (!alife_object->m_bOnline)','self->release(object, true)')
assert 'struct NativeBirth' in (a/'campaign_view.hpp').read_text() and 'birth(CGameObject& obj,bool stalker)const' in (a/'host_agent_source.hpp').read_text()
# Original 30m radius is retained, no cleanup with a guest by either pose.
# Use farthest from the party minimum, not farthest from the host alone.
proto=[(5000,3500,100),(5000,3600,4000),(5000,0,5000)]
assert [min(v)>900 for v in proto]==[False,True,False]
assert min(10000,0)<=900 and min(10000,900)<=900
print('STOCK_PARTY_CORPSE_CLEANUP_SOURCE_OK exact original overflow callback, same-world current confirmed guest geometry and fail-closed missing party; stock release retained')

if args.scripts:
    with zipfile.ZipFile(args.scripts) as archive:
        private={x:archive.read('scripts/'+x+'.script') for x in ('release_body_manager','xr_motivator')}
    def fnv(raw):
        x=14695981039346656037
        for byte in raw:x=((x^byte)*1099511628211)&((1<<64)-1)
        return x
    pins=header+(a/'stock_story_stalker_data.inc').read_text()
    for name,pin_name in [('release_body_manager','manager'),('xr_motivator','stalker_xr_motivator')]:
        p=re.search(r'\b'+pin_name+r'\{(\d+),\{\{([^}]+)\}\},UINT64_C\((0x[0-9a-f]+)\)\}',pins);data=private[name]
        assert p and len(data)==int(p[1]) and hashlib.sha1(data).digest()==bytes(int(x,16) for x in p[2].split(',')) and fnv(data)==int(p[3],16),name
    source=private['release_body_manager'];offset=1240;assert fnv(source[offset-16:offset+16])==0x99beb63ce3c4158d
    suffix=re.search(r'suffix="([^"]+)";',header)[1].encode();patched=source[:offset]+suffix+source[offset:]
    assert patched.count(b'\n')==source.count(b'\n') and patched[:offset]+patched[offset+len(suffix):]==source
    lines=patched.decode('cp1251').splitlines();assert lines[15].startswith('local function find_nearest_obj_to_release(') and lines[35]=='end'
    assert lines[78].startswith('function Crelease_body:try_to_release()') and lines[100]=='end'
    ordered('\n'.join(lines[15:36]),'local max_distanse = 900','local object = alife():object(v.id)','actor_pos:distance_to_sqr(object.position)','oxrmp_corpse_party_distance(object.id)','distance_to_body=math.min(distance_to_body,d)','distance_to_body > max_distanse','v.death_time + IDLE_AFTER_DEATH','max_distanse = distance_to_body','pos_in_table = k')
    ordered('\n'.join(lines[59:101]),'self:inspection_result(obj)','self.body_max_count','self:try_to_release()','add_to_release_table','overflow_count = #self.release_objects_table - self.body_max_count','find_nearest_obj_to_release(self.release_objects_table)','IsStalker(release_object) or IsMonster(release_object)','not release_object:alive()','alife():release(release_object, true)','table.remove(self.release_objects_table, pos_in_table)')
    stock=source.decode('cp1251');assert 'local IDLE_AFTER_DEATH = 40000' in stock and 'self.body_max_count = 15' in stock
    ordered(stock,'function Crelease_body:inspection_result','self.keep_items_table','get_object_story_id','self:check_for_known_info(obj)')
    motivator=private['xr_motivator'].decode('cp1251').splitlines()
    for idx in (117,339):assert 'release_body_manager.get_release_body_manager():moving_dead_body(self.object)' in motivator[idx-1]
    assert motivator[63].startswith('function motivator_binder:net_spawn(') and motivator[178]=='end'
    assert motivator[286].startswith('function motivator_binder:death_callback(') and motivator[339]=='end'
    print('PRIVATE_COP_CORPSE_CLEANUP_ORACLE_OK original 15 body cap, age, 30m selection, quest items/story/known info and stock release; all original bytes recover')
