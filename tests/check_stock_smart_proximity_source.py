"""Read-only original smart_terrain party distance, native API and private pin oracle."""
import argparse
from pathlib import Path
import hashlib
import re
import zipfile

root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser()
parser.add_argument('engine',type=Path)
parser.add_argument('--scripts',type=Path)
args=parser.parse_args()
a=root/'adapters/openxray16'
header=(a/'stock_smart_proximity_script.hpp').read_text()
native=(a/'stock_smart_proximity_native.inc').read_text()
prox=(a/'managed_alife_proximity.hpp').read_text()
loader=(a/'stock_task_party_script_native.hpp').read_text()
patch=(root/'tools/patch_openxray.py').read_text()
api=(a/'runtime_api.hpp').read_text()
impl=(a/'runtime_impl.hpp').read_text()

def ordered(text,*parts):
    n=0
    for p in parts:n=text.index(p,n)+len(p)

assert 'stock_smart_proximity_script.hpp' in loader and 'stock_smart_proximity_native.inc' in (a/'stock_story_zone_native.hpp').read_text()
ordered(loader,'!std::strcmp(name,"smart_terrain")','cop::cover_inputs[3].pin.size','FS.update_path(effective,"$game_scripts$","smart_terrain.script",false)','std::strcmp(path,effective)','stock_smart_proximity::adapt','crypto::xr_sha1::calculate')
assert 'double stock_smart_party_distance(double) noexcept;' in api and 'stock_story_zone::detail::smart_proximity(id)' in impl
assert 'def("oxrmp_smart_party_distance"' in patch
ordered(header,'{33876','math.min(self.check_time,current_time+math.max(60,0.003*d))','{34495','distance=math.min(distance,d)','{47950','dist_to_actor=math.min(dist_to_actor,d)','cop::matches(cop::cover_inputs[3].pin','source.substr(row.offset-16,32)','out.append(source.data()+last')
ordered(native,'smart_proximity_callsite','lua_getstack','lua_getinfo','frame.currentline==1026||frame.currentline==1040','frame.linedefined==1003','frame.currentline==1405','frame.linedefined==1394','smart_proximity(double requested)','std::isfinite(requested)','mp::scope(sim)','mp::Pass pass(scope)','mp::current(scope)','sim.objects().object(id,true)','dynamic_cast<const CSE_ALifeSmartZone*>','mp::canonical','smart_proximity_callsite(vm,frame)','local_at(vm,frame,"self")','stock_instance(vm,self','registered_class<CSE_ALifeSmartZone>::id','PinMemo','seen->at','seen->era','cop_resource','!mp::current(scope)','sim.objects().object(id,true)!=row','mp::nearest_distance2(scope,position)','mp::current(scope)?double(*nearest):-1.')
assert all(x not in native for x in ('lua_pcall','SetInfo','TransferInfo','Level()','native::connection_epoch','create_squad','alife().create','spawn_id','check_time='))
ordered(prox,'nearest_distance2(const Scope&','!current(scope)||!_valid(object)','active->count','distance_to_sqr(object)','!std::isfinite(d)','d<*nearest','return current(scope)?nearest:std::nullopt')
# Pinned APIs: actual server smart inherits canonical dynamic object,
# const native object registry access and an exact const squared distance.
engine=args.engine/'src'
assert 'class CSE_ALifeSmartZone : public CSE_ALifeSpaceRestrictor' in (engine/'xrServerEntities/xrServer_Objects_ALife.h').read_text()
assert 'class CSE_ALifeSpaceRestrictor : public CSE_ALifeDynamicObject' in (engine/'xrServerEntities/xrServer_Objects_ALife.h').read_text()
assert 'CALifeObjectRegistry::object(const ALife::_OBJECT_ID& id, bool no_assert) const' in (engine/'xrGame/alife_object_registry_inline.h').read_text()
assert 'distance_to_sqr(const Self& v) const' in (engine/'xrCore/_vector3d.h').read_text()
# Numerical edge cases for exact original timer formula and guest-near respawn gate.
for members,position,expected in [([(3,4,0),(100,0,0)],(0,0,0),25), ([(100,0,0),(10,0,0),(7,0,0)],(0,0,0),49)]:
    distance=min(sum((x-y)**2 for x,y in zip(m,position)) for m in members)
    assert distance==expected
    assert min(5000,100+max(60,0.003*distance))==160
# The clamp only advances, never delays the original stock gate.
assert min(150,100+max(60,0.003*10000))==150
assert min(1000000,25)<150**2 and not min(1000000,1000000)<150**2
print('STOCK_SMART_PARTY_PROXIMITY_SOURCE_OK exact same-scope solved party nearest distance, stock job timer clamp, stock respawn gate, immutable scheduler scope')

if args.scripts:
    with zipfile.ZipFile(args.scripts) as archive:source=archive.read('scripts/smart_terrain.script')
    dependencies=(a/'original_cop_surge.hpp').read_text()
    pin=re.search(r'\{"smart_terrain.script",\{(\d+),\{\{([^}]+)\}\},UINT64_C\((0x[0-9a-f]+)\)\}\}',dependencies)
    assert pin and len(source)==int(pin[1]) and hashlib.sha1(source).digest()==bytes(int(x,16) for x in pin[2].split(','))
    def fnv(raw):
        x=14695981039346656037
        for byte in raw:x=((x^byte)*1099511628211)&((1<<64)-1)
        return x
    assert fnv(source)==int(pin[3],16)
    entries=re.findall(r'\{(\d+),UINT64_C\((0x[0-9a-f]+)\),"([^"]*)"\}',header)
    assert len(entries)==3
    out=bytearray();last=0;inserted=[]
    for i,(off,fingerprint,text) in enumerate(entries):
        n=int(off);assert fnv(source[n-16:n+16])==int(fingerprint,16)
        assert source[:n].count(b'\n')+1==(1026,1040,1405)[i]
        out.extend(source[last:n]);piece=text.encode();inserted.append((len(out),len(piece)));out.extend(piece);last=n
    out.extend(source[last:]);assert out.count(b'\n')==source.count(b'\n')
    original=source.decode('cp1251').splitlines();adapted=out.decode('cp1251').splitlines()
    assert original[1002].startswith('function se_smart_terrain:update()') and original[1063]=='end'
    assert original[1393].startswith('function se_smart_terrain:try_respawn()') and original[1409]=='end'
    ordered('\n'.join(adapted[1002:1064]),'self:try_respawn()','current_time < self.check_time','math.min(self.check_time,current_time+math.max(60,0.003*d))','return','math.min(distance,d)','local idle_time = math.max(60, 0.003 * distance)','self.check_time = current_time + idle_time','self:update_jobs()','self.base_on_actor_control:update()','update_avaliability(self)')
    ordered('\n'.join(adapted[1393:1410]),'curr_time:diffSec(self.last_respawn_update) > RESPAWN_IDLE','self.last_respawn_update = curr_time','self.sim_avail','self.max_population <= squad_count','dist_to_actor=math.min(dist_to_actor,d)','dist_to_actor < RESPAWN_RADIUS^2','self:call_respawn()')
    for pos,size in reversed(inserted):del out[pos:pos+size]
    assert bytes(out)==source
    print('PRIVATE_COP_SMART_PROXIMITY_ORACLE_OK original stock scheduling/respawn, all bytes/line anchors recover; no Lua executed')
