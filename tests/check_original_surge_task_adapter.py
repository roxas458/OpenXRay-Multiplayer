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
        'fingerprint(source)!=source_fingerprint','crypto::xr_sha1::calculate','return adapt(source,digest,installed_config_exact())')
assert 'FS.w_open' not in installed and installed.count('FS.r_open(')==1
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
q=native[native.index('inline int original_surge_party_active()'):native.index('inline int original_surge_telepatic_pulse(')]
ordered(q,'native::is_host()', 'native::shared_campaign()', 'Level().IsServer()', 'g_actor->ID()!=0', 'env.bWFX',
        'effect=="fx_blowout_day"||effect=="fx_blowout_night"','sr::parse(std::string_view(manifest,bytes))',
        'roster->contains(host_cover)','private_route_native::scene_serial(scene)','managed_scripted_emission::native_load_serial()',
        'host_target->inside(story_point)','visit_single_managed_party','*point!=pose.body.position',
        'for(std::size_t i=0;i<roster->count;++i)','owned(*exact)','exact->inside(guest_point)',
        'sr::classify(inside_unconditional,inside_conditional)', 'if(!current||result<0||!observed_guest',
        'reinterpret_cast<std::uintptr_t>(exact)!=observed.body','exact->spawn_time()!=observed.spawned',
        'exact->inside(*observed_guest)!=observed.inside','return roster_current()?complete(result,*observed_lease,*observed_pose,observed_step,observed_guest->P.z,roster_current):unavailable;')
assert not any(x in q for x in ('ChangeHealth(','SetTaskState(','managed_emission_fault(','apply_scripted_emission(','GE_HIT','->Die(','->Hit('))
assert 'return managed_shelter_native::original_surge_roster_status(manifest,nearest)' in read('adapters/openxray16/runtime_impl.hpp')
fixture=read('tests/managed_scripted_emission.cpp');assert 'sr::Guest::conditional_unknown' in fixture and '!adapter::adapt(unknown,adapter::source_sha1)' in fixture
if len(sys.argv)>2:
    # The exact private source may be supplied by the owner for a local
    # composition check. Never print or publish its bytes, never execute it.
    b=Path(sys.argv[2]).read_bytes()
    assert len(b)==52108 and hashlib.sha1(b).hexdigest()=='240686a7a7056b5284f03ba89011addbe38f6bf7'
    assert hashlib.sha256(b).hexdigest()=='9b3aa18f0c7b6458cc48e70888d382c355aae92f883421c04fded4b674b220a2' and fnv(b)==0xfe1c51a020eb38c5
    chunks=dict(re.findall(r'std::string_view (\w+)=R"LUA\((.*?)\)LUA";',adapter,re.S));chunks.update(dict(re.findall(r'std::string_view (\w+)="([^"]*)";',adapter)));assert len(chunks)==16
    inserts=[(int(off),int(ctx,16),name,bool(pulse)) for off,ctx,name,pulse in re.findall(r'\{(\d+),UINT64_C\((0x[0-9a-f]+)\),(\w+)(,true)?\}',adapter)]
    assert len(inserts)==14
    for off,ctx,name,_ in inserts:assert fnv(b[off-16:off+16])==ctx and name in chunks
    for pulses in (False,True):
        selected=[i for i in inserts if pulses or not i[3]]
        transformed=bytearray(b)
        for off,_,name,_ in reversed(selected):transformed[off:off]=chunks[name].encode()
        transformed.extend(chunks['wrappers'].encode())
        if pulses:
            assert b'local cover, oxrmp_pulse_roster = oxrmp_observe_update_cover(self, function() return self:get_nearest_cover() end)' in transformed
            call=b'level.oxrmp_original_surge_telepatic(roster, oxrmp_surge_serial, power)'
            outer=b'oxrmp_observe_repeat_pulse(self, oxrmp_pulse_roster, self.hitFactor, h.type)'
            assert transformed[:transformed.index(call)].count(b'\n')+1==354
            assert transformed[:transformed.index(outer)].count(b'\n')+1==846
            actual_sites={
                b'level.oxrmp_original_first_wave_birth(oxrmp_wave_birth_serial':382,
                b'oxrmp_note_wave_birth(self, oxrmp_prior_wave_phase':676,
                b'level.oxrmp_original_first_wave_observation(roster or':395,
                b'oxrmp_observe_first_wave(self, wave, oxrmp_pulse_roster':860,
                b'level.oxrmp_original_first_wave_end(w.serial)':403,
                b'oxrmp_note_wave_end(self) end':277,
                b'level.oxrmp_original_final_wave_birth(oxrmp_final_serial':421,
                b'oxrmp_note_final_birth(self, oxrmp_prior_wave_phase':700,
                b'level.oxrmp_original_final_wave_observation(roster or':432,
                b'oxrmp_observe_final_wave(self, wave, oxrmp_pulse_roster':861,
                b'level.oxrmp_original_final_wave_end(w.serial)':440,
                b'oxrmp_note_final_wave_end(self) end':278
            }
            for term,line in actual_sites.items():
                assert transformed.count(term)==1 and transformed[:transformed.index(term)].count(b'\n')+1==line
        else: assert b'oxrmp_observe_repeat_pulse(self, oxrmp_pulse_roster, self.hitFactor, h.type)' not in transformed
        # Both insertion-only inverses preserve EVERY private original byte.
        del transformed[-len(chunks['wrappers'].encode()):]
        for off,_,name,_ in selected:
            count=len(chunks[name].encode());assert transformed[off:off+count]==chunks[name].encode();del transformed[off:off+count]
        assert transformed==b
    if len(sys.argv)>4:
        atmosphere=Path(sys.argv[3]).read_bytes();config=Path(sys.argv[4]).read_bytes()
        assert len(atmosphere)==13927 and hashlib.sha1(atmosphere).hexdigest()=='869682cbf3ee54bf08672ec8c8511027ffb0e79c'
        assert hashlib.sha256(atmosphere).hexdigest()=='09a72f4cad817ff1721836511bbe5d4f31e7f5becc0dcbb4ea61d619e46504bf' and fnv(atmosphere)==0x9afb2f6d579a1d97
        assert len(config)==3495 and hashlib.sha1(config).hexdigest()=='618ef9fb753ba7a962dc5db363deb7c999f7a1a1'
        assert hashlib.sha256(config).hexdigest()=='ba594135bf84feb77584f3bb5ad2bf48440b6f40124e7dd4c16c238f44f5089d' and fnv(config)==0xb35bbc3355977f10
        appended=atmosphere+chunks['atmosfear_observer'].encode()
        assert appended[:-len(chunks['atmosfear_observer'].encode())]==atmosphere
        print('PRIVATE_EXACT_ATMOSFEAR_CONFIG_COMPOSITION_OK original dependencies verified; no script executed')
    print('PRIVATE_EXACT_SURGE_SOURCE_COMPOSITION_OK original bytes preserved; injected code not executed')
print('ORIGINAL_SURGE_TASK_ADAPTER_SOURCE_OK exact mounted AtmosFear pin, original roster and host shelter decision, one real guest/whole-roster geometry and fail-closed conditional cover; no damage or sleep claim')

ordered(installed,'installed_config_exact()','FS.update_path(effective,"$game_config$"','FS.r_open(effective)','input.ptr->length()!=config_bytes',
    'fingerprint(source)!=config_fingerprint','exact_config(source,crypto::xr_sha1::calculate')
assert 'std::strcmp(name,"atmosfear")' in installed and 'size!=atmosfear_bytes' in installed and 'adapt_atmosfear(source,crypto::xr_sha1::calculate' in installed
assert 'pulses||!item.pulse' in adapter and 'if(!use(item))continue' in adapter
assert "type(original_power) ~= 'function'" in adapter and 'manager ~= atmosfear' in adapter and 'manager.hit_power ~= original_power' in adapter
assert 'manager.atmosfear, factor/50, pulse_type' in adapter and 'level.oxrmp_original_surge_telepatic(roster, oxrmp_surge_serial, power)' in adapter
assert 'oxrmp_observe_repeat_pulse(self, oxrmp_pulse_roster, self.hitFactor, h.type)' in adapter
assert 'repeat_native_line=354,repeat_update_line=846' in adapter
assert 'lua_getstack(vm,depth,&frame)' in native and 'lua_getinfo(vm,"Sl",&frame)' in native and 'frame.currentline!=native_call_line' in native
assert 'frame.currentline==update_call_line' in native and 'exact_original_surge_callsite(original_surge_task::repeat_native_line,original_surge_task::repeat_update_line)' in native
assert 'observe_original_surge_roster(manifest,0.,false' in native and 'observe_original_surge_roster(manifest,nearest,true' in native
assert 'return roster_current()?complete(' in native and 'def("oxrmp_original_surge_telepatic"' in patch
assert 'inherited(update("$game_config$", szFileName)' in stock('xrServerEntities/script_ini_file.cpp')
print('ORIGINAL_REPEAT_SURGE_SOURCE_OK exact three mounted dependencies; original update cadence and independent whole-roster guest exposure; no final survival or original source publication')

# Genuine first-wave phase/birth/playing source and per-member stage.
ordered(adapter,'local oxrmp_wave_phase = nil','old.manager == manager and old.stages == manager.stages','prior >= 120','phase - prior > 2',
    'wave.inited_time ~= tick','level.oxrmp_original_first_wave_birth','w.stages ~= manager.stages','w.wave ~= wave',
    'oxrmp_unprotected_surge_wave(manager.atmosfear)','level.oxrmp_original_first_wave_observation','manager.started or not manager.finished',
    'level.oxrmp_original_first_wave_end')
assert 'return 2.5' in adapter and 'manager.hit_power ~= original_power' in adapter
assert 'wave_birth_native_line=382,wave_birth_update_line=676,wave_plane_native_line=395,wave_plane_update_line=860,wave_end_native_line=403,wave_end_update_line=277' in adapter
assert 'wave_ended,true' in adapter and 'wave_phase,true' in adapter and 'wave_born,true' in adapter and 'wave_observed,true' in adapter
birth=native[native.index('inline bool original_first_wave_birth('):native.index('inline int original_first_wave_observation(')]
ordered(birth,'exact_original_surge_callsite(original_surge_task::wave_birth_native_line','installed_config_exact()','original_surge_party_active()!=1',
    'WaveBirth birth','Level().GetGameTime()','first_wave_book().born(birth)')
first=native[native.index('inline int original_first_wave_observation('):native.index('inline bool original_first_wave_end(')]
ordered(first,'exact_original_surge_callsite(original_surge_task::wave_plane_native_line','installed_config_exact()','original_surge_party_active()!=1',
    'WavePlane plane','book.observe_plane(plane)','observe_original_surge_roster(manifest,0.,false','actual_z',
    'WaveOwner owner{pose.member','sr::Guest::outside','book.observe_guest(owner,actual_z,cover)','book.eligible(owner,plane)',
    'Kind::original_first_wave','native_guest_host_runtime::apply_scripted_emission','book.settle(owner,plane,result)')
assert 'first_wave_ledger().fault(pulse)' in first and 'managed_emission_fault' in first
end=native[native.index('inline bool original_first_wave_end('):native.index('inline bool original_final_wave_birth(')]
ordered(end,'exact_original_surge_callsite(original_surge_task::wave_end_native_line','Level().IsServer()','first_wave_book().end(',
    'private_route_native::scene_serial(g_pGameLevel),se::native_load_serial()')
book=read('adapters/openxray16/managed_scripted_first_wave.hpp')
ordered(book,'b.previous_phase<120','b.phase>=120&&b.phase<=122','b.phase-b.previous_phase<=2','reset_stock_world()','bool born(','if(!valid(b)||held_.load(std::memory_order_relaxed))',
    'bool observe_plane(','p.world.same_history(birth_->world)','p.z!=expected','consecutive_=plane_&&!gap_','bool observe_guest','row->spent',
    'row->owner.same_body(owner)&&owner.step>=row->owner.step&&consecutive_','row->observation+1==observation_','if(!current)row->armed=false',
    'z<=plane_->z-.02f','row->armed=true','z<=plane_->z+.02f','cover==WaveCover::unknown','row->ready=row->armed&&cover==WaveCover::outside',
    'bool settle(','row->spent=true','bool end(','scene!=birth_->world.scene||load!=birth_->world.load','held_.store(false,std::memory_order_release)')
assert 'held_.load(std::memory_order_acquire)' in book and 'held_.store(true,std::memory_order_release)' in book
assert 'waves.observe_guest(alice,8.f,WaveCover::unconditional)' in fixture and 'source gap broke arming' in fixture and 'waves.reset_stock_world()' in fixture
recovery=read('adapters/openxray16/party_rollback_runtime.inc')
assert 'first_wave_book().checkpoint_blocked()' in recovery and 'first_wave_book().reset_stock_world()' in recovery
assert 'def("oxrmp_original_first_wave_birth"' in patch and 'def("oxrmp_original_first_wave_observation"' in patch and 'def("oxrmp_original_first_wave_end"' in patch
print('ORIGINAL_FIRST_WAVE_SOURCE_OK actual original phase/Play/plane, independently armed per-member stage, exact 2.5 unprotected V6 effect, durable checkpoint fence; no final survival claim')

# Original final stage: actual birth and playing plane, current exact source,
# independent personal shelter. An unresolved real crossing is a durable
# history fence, not a native damage/kill callback or fabricated rollback.
ordered(adapter,'local oxrmp_final_state = nil','prior >= 168','phase - prior > 2',
        'manager.blowout_waves[2]','wave.inited_time ~= tick','oxrmp_final_wave_enabled(manager.atmosfear)',
        'level.oxrmp_original_final_wave_birth','w.stages ~= manager.stages','w.wave ~= wave',
        'level.oxrmp_original_final_wave_observation','level.oxrmp_original_final_wave_end')
assert 'final_birth_native_line=421,final_birth_update_line=700,final_plane_native_line=432,final_plane_update_line=861,final_end_native_line=440,final_end_update_line=278' in adapter
assert 'final_born,true' in adapter and 'if k == 2 then oxrmp_observe_final_wave' in adapter
final_birth=native[native.index('inline bool original_final_wave_birth('):native.index('inline int original_final_wave_observation(')]
ordered(final_birth,'exact_original_surge_callsite(original_surge_task::final_birth_native_line','installed_config_exact()',
        'original_surge_party_active()!=1','WaveBirth birth','Level().GetGameTime()','final_wave_book().born(birth)')
final=native[native.index('inline int original_final_wave_observation('):native.index('inline bool original_final_wave_end(')]
ordered(final,'exact_original_surge_callsite(original_surge_task::final_plane_native_line','installed_config_exact()',
        'original_surge_party_active()!=1','WavePlane plane','book.observe_plane(plane)',
        'observe_original_surge_roster(manifest,0.,false','source_current()','sr::Guest::conditional_unknown',
        'WaveOwner owner{pose.member','book.observe_guest(owner,actual_z,cover)','FinalWaveDecision::sheltered',
        'FinalWaveDecision::unresolved_survival','unresolved_final_survival(plane.world.load)','managed_emission_fault')
assert not any(x in final for x in ('apply_scripted_emission(', 'ChangeHealth(', '->Die(', '->Hit(', 'managed_death('))
final_end=native[native.index('inline bool original_final_wave_end('):native.index('inline int scripted_emission_health_pulse(')]
ordered(final_end,'exact_original_surge_callsite(original_surge_task::final_end_native_line','Level().IsServer()',
        'final_wave_book().end(', 'private_route_native::scene_serial(g_pGameLevel),se::native_load_serial()')
final_book=read('adapters/openxray16/managed_scripted_final_wave.hpp')
ordered(final_book,'bool born(','b.previous_phase>=168','b.phase<168||b.phase>170','b.phase-b.previous_phase>2',
        'bool observe_plane(','p.z!=expected','consecutive_=plane_&&!gap_','FinalWaveDecision observe_guest(',
        'if(z>plane_->z-.02f)return D::none','row->spent','row->owner.same_body(owner)&&owner.step>=row->owner.step&&consecutive_',
        'if(!current)row->armed=false','held_.store(true,std::memory_order_release)',
        'row->spent=true;row->armed=false','cover==WaveCover::unconditional?D::sheltered:D::unresolved_survival','bool end(')
assert 'held_.load(std::memory_order_acquire)' in final_book and 'held_.store(false,std::memory_order_release)' in final_book
ledger=read('adapters/openxray16/managed_scripted_emission.hpp')
ordered(ledger,'void unresolved_final_survival(', 'load==native_load_serial()', 'store(load,std::memory_order_release)',
        'bool final_survival_faulted_history(', 'load(std::memory_order_acquire)', 'return fault&&(!load||load<=fault)',
        'checkpoint_faulted()', 'final_survival_faulted_history(load)')
assert 'final_wave_book().checkpoint_blocked()' in recovery and 'final_wave_book().reset_stock_world()' in recovery
assert 'def("oxrmp_original_final_wave_birth"' in patch and 'def("oxrmp_original_final_wave_observation"' in patch and 'def("oxrmp_original_final_wave_end"' in patch
assert 'FinalWaveDecision::sheltered' in fixture and 'FinalWaveDecision::unresolved_survival' in fixture
print('ORIGINAL_FINAL_WAVE_SOURCE_OK actual original final crossing, unconditional shelter only, persistent unresolved-survival fence; no invented death or personal flag borrowing')

# Integrated checkpoint fixture must import the actual new book and exercise
# a genuinely observed crossing before testing the persistent write fence.
guard_fixture=(r/'tests/native_managed_checkpoint_guard.inc').read_text()
assert '#include "managed_scripted_final_wave.hpp"' in guard_fixture
ordered(guard_fixture,'final_wave_book().born(final_wave)', 'final_wave_book().observe_plane(final_plane)',
    'FinalWaveDecision::unresolved_survival','unresolved_final_survival(final_wave.world.load)',
    'final_wave_book().end(final_wave.serial','native::host=false','native_write_blocked()',
    'native_load_completed();se::final_wave_book().reset_stock_world()')
