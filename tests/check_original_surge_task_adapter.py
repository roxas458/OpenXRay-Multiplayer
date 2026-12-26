#!/usr/bin/env python3
"""Read-only source oracle; optional private source composition never executes Lua."""
from pathlib import Path
import hashlib,re,subprocess,sys
r=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else r/'engines/openxray16'
assert subprocess.check_output(['git','-C',str(engine),'rev-parse','HEAD'],text=True).strip()=='e973013044fd9afcfa4eb214a811988d14b71a0d'
def read(path):return (r/path).read_text()
def stock(path):return (engine/'src'/path).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    i=0
    for token in tokens:i=s.index(token,i)+len(token)
def fnv(data):
    h=0xcbf29ce484222325
    for byte in data:h=((h^byte)*1099511628211)&((1<<64)-1)
    return h
loader=stock('xrScriptEngine/script_engine.cpp')
ordered(loader,'bool CScriptEngine::do_file(', 'FS.r_open(caScriptName)', 'l_tpFileReader->pointer()', 'l_tpFileReader->length()',
        'l_caLuaFileName, caNameSpaceName','FS.r_close(l_tpFileReader)','lua_pcall(lua(), 0, 0')
assert 'FS.update_path(S, "$game_scripts$", strconcat(sizeof(S1), S1, file_name, ".script"))' in loader
crypto=stock('xrCore/Crypto/xr_sha.h')
assert 'class XRCORE_API xr_sha1' in crypto and 'using hash_t = std::array<u8, DigestSize>;' in crypto
assert 'USE_OPENSSL;' in stock('xray_build.props')
ordered(stock('xrEngine/Environment.cpp'),'bool CEnvironment::SetWeatherFX(shared_str name)','WeatherFXs.find(name)','CurrentWeatherName = it->first')
patch=read('tools/patch_openxray.py')
ordered(patch,'def("oxrmp_surge_party_active"','def("oxrmp_surge_roster_status"','coop_files[level_script]=lua_source',
        'script_engine=ENGINE/"src/xrScriptEngine/script_engine.cpp"','script_data.count(stock_read)!=1',
        'original_surge_task_adapter_native.hpp','original_surge_task::installed_source(caScriptName, caNameSpaceName,',
        'oxrmp_original_surge ? oxrmp_original_surge->data() : static_cast<LPCSTR>(l_tpFileReader->pointer())',
        'oxrmp_original_surge ? oxrmp_original_surge->size() : l_tpFileReader->length(), l_caLuaFileName, caNameSpaceName)',
        'coop_files[script_engine]=script_data')
installed=read('adapters/openxray16/original_surge_task_adapter_native.hpp')
ordered(installed,'std::getenv("OXRMP_MODE")','std::getenv("OXRMP_SHARED_CAMPAIGN")','std::getenv("OXRMP_HOST_NATIVE_MANAGED_ROLE_FIXTURE")',
        'std::strcmp(mode,"host")','std::strcmp(name,"surge_manager")','size!=source_bytes','FS.path_exist("$game_scripts$")',
        'FS.update_path(effective,"$game_scripts$","surge_manager.script",false)','std::strcmp(path,effective)',
        'fingerprint(source)!=source_fingerprint','crypto::xr_sha1::calculate','return adapt(source,digest)')
assert 'FS.w_open' not in installed and 'FS.r_open' not in installed
adapter=read('adapters/openxray16/original_surge_task_adapter.hpp')
ordered(adapter,'source_bytes=52108','source_sha1','source_fingerprint=UINT64_C(0xfe1c51a020eb38c5)',
        'local function oxrmp_observe_surge_roster','pcall(function()','candidate:id()', 'candidate.condlist == nil and 1 or 0',
        'count ~= manager.count','oxrmp_observe_surge_roster(self, hides)','oxrmp_surge_watch.host_covered=true',
        'oxrmp_surge_watch.host_covered=false','local original_descr = get_task_descr','local original_target = get_task_target',
        'level.oxrmp_surge_party_active() ~= 1','local ok, value = pcall(original)','oxrmp_surge_watch = nil',
        'w.host_covered ~= true','level.oxrmp_surge_roster_status(w.roster,w.nearest) == 0',
        'get_task_descr = function()','get_task_target = function()', 'if value == nil and exposed then return exposed end',
        'source.size()!=source_bytes||digest!=source_sha1||fingerprint(source)!=source_fingerprint',
        'fingerprint(source.substr(item.offset-16,32))!=item.context','out.append(source.data()+last,item.offset-last)',
        'out.append(source.data()+last,source.size()-last)')
assert all(x not in adapter for x in ('pick_section_from_condlist(', 'db.actor:hit(', 'db.actor:kill(', 'db.actor.health', 'oxrmp_emission_health_pulse(', 'function actor_in_cover('))
roster=read('adapters/openxray16/original_surge_shelter_roster.hpp')
assert 'max_rows=64,max_text=max_rows*8' in roster and 'id<=prior||id>=65535' in roster
assert 'inside_unconditional?Guest::unconditional:(inside_conditional?Guest::conditional_unknown:Guest::outside)' in roster
native=read('adapters/openxray16/managed_shelter_native.hpp')
q=native[native.index('inline int original_surge_party_active()'):native.index('inline int scripted_emission_health_pulse(')]
ordered(q,'native::is_host()', 'native::shared_campaign()', 'Level().IsServer()', 'g_actor->ID()!=0', 'env.bWFX',
        'effect=="fx_blowout_day"||effect=="fx_blowout_night"','sr::parse(std::string_view(manifest,bytes))',
        'roster->contains(host_cover)','private_route_native::scene_serial(scene)','managed_scripted_emission::native_load_serial()',
        'host_target->inside(story_point)','visit_single_managed_party','*point!=pose.body.position',
        'for(std::size_t i=0;i<roster->count;++i)','owned(*exact)','exact->inside(guest_point)',
        'sr::classify(inside_unconditional,inside_conditional)', 'if(!current||result<0||!observed_guest',
        'reinterpret_cast<std::uintptr_t>(exact)!=observed.body','exact->spawn_time()!=observed.spawned',
        'exact->inside(*observed_guest)!=observed.inside','return source_current()?result:unavailable;')
assert not any(x in q for x in ('ChangeHealth(','SetTaskState(','managed_emission_fault(','apply_scripted_emission(','GE_HIT','->Die(','->Hit('))
assert 'return managed_shelter_native::original_surge_roster_status(manifest,nearest)' in read('adapters/openxray16/runtime_impl.hpp')
fixture=read('tests/managed_scripted_emission.cpp');assert 'sr::Guest::conditional_unknown' in fixture and '!adapter::adapt(unknown,adapter::source_sha1)' in fixture
if len(sys.argv)>2:
    # The exact private source may be supplied by the owner for a local
    # composition check. Never print or publish its bytes, never execute it.
    b=Path(sys.argv[2]).read_bytes()
    assert len(b)==52108 and hashlib.sha1(b).hexdigest()=='240686a7a7056b5284f03ba89011addbe38f6bf7'
    assert hashlib.sha256(b).hexdigest()=='9b3aa18f0c7b6458cc48e70888d382c355aae92f883421c04fded4b674b220a2' and fnv(b)==0xfe1c51a020eb38c5
    chunks=dict(re.findall(r'std::string_view (\w+)=R"LUA\((.*?)\)LUA";',adapter,re.S));assert len(chunks)==5
    inserts=[(int(off),int(ctx,16),name) for off,ctx,name in re.findall(r'\{(\d+),UINT64_C\((0x[0-9a-f]+)\),(\w+)\}',adapter)]
    assert len(inserts)==4
    for off,ctx,name in inserts:assert fnv(b[off-16:off+16])==ctx and name in chunks
    transformed=bytearray(b)
    for off,_,name in reversed(inserts):transformed[off:off]=chunks[name].encode()
    transformed.extend(chunks['wrappers'].encode())
    # Our insertion-only inverse preserves EVERY private original byte.
    del transformed[-len(chunks['wrappers'].encode()):]
    for off,_,name in inserts:
        count=len(chunks[name].encode());assert transformed[off:off+count]==chunks[name].encode();del transformed[off:off+count]
    assert transformed==b
    print('PRIVATE_EXACT_SURGE_SOURCE_COMPOSITION_OK original bytes preserved; injected code not executed')
print('ORIGINAL_SURGE_TASK_ADAPTER_SOURCE_OK exact mounted AtmosFear pin, original roster and host shelter decision, one real guest/whole-roster geometry and fail-closed conditional cover; no damage or sleep claim')
