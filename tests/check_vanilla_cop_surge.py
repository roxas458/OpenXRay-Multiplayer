"""Static admission/stock composition oracle. Optional *private* user archives,
not shipped, opened read-only by exact member name; never execute Lua/builds."""
import argparse,hashlib,re,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
arg=argparse.ArgumentParser()
arg.add_argument('engine',type=Path);arg.add_argument('--scripts',type=Path);arg.add_argument('--configs',type=Path)
args=arg.parse_args()
def read(p):return (root/p).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for token in tokens:i=s.index(token,i)+len(token)
def fnv(b):
    h=0xcbf29ce484222325
    for c in b:h=((h^c)*1099511628211)&((1<<64)-1)
    return h
a='adapters/openxray16/'
adapter=read(a+'original_cop_surge.hpp');old=read(a+'original_surge_task_adapter.hpp')
installed=read(a+'original_surge_task_adapter_native.hpp')
native=read(a+'managed_shelter_native.hpp')
reg=read(a+'native_guest_registry.hpp')
provider=read(a+'managed_scripted_emission_native.inc')
patch=read('tools/patch_managed_mutant_condition.py')
stock=(args.engine/'src/xrGame/script_game_object_use.cpp').read_text(encoding='utf-8-sig')
ordered(stock,'CScriptGameObject::Kill(','psActorFlags.test(AF_GODMODE)','!l_tpEntity->AlreadyDie()','l_tpEntity->KillEntity(')
ordered(installed,'bool cop_resource(','FS.GetFileDesc(file)','desc->size_real!=pin.size','FS.r_open(file)','cop::matches(',
    'bool installed_cop_sources()','cop::config','cop::binder','cop::statistic','size==cop::manager.size',
    'std::strcmp(path,path2)','!installed_cop_sources()','cop::adapt({bytes,size}')
ordered(adapter,'local function oxrmp_cop_roster','candidate','zone:id()','zone.condlist==nil','count~=manager.count','#ids==0',
    'local function oxrmp_cop_lookup','local ok, result=pcall(original)','oxrmp_surge_watch=nil','return result,w.roster','local function oxrmp_cop_event',
    'e.manager~=manager','manager~=surge_manager','manager.finished or e.spent','if final then e.spent=true','manager.ui_disabled','phase<141','phase>=190','level.oxrmp_cop_surge_event(roster')
assert 'db.actor' not in adapter and ':hit(' not in adapter and ':kill(' not in adapter
assert 'exact_original_surge_callsite(original_surge_task::cop::native_line' in native
p=native[native.index('inline int cop_surge_event('):native.index('// Exact original first-wave birth:')]
ordered(p,'observe_original_surge_roster(manifest,0.,false','std::string_view(env.CurrentWeatherName.c_str())!="fx_surge_day_3"',
    'sr::Guest::outside','const double ramp=1.-(185.-phase)/45.','ramp*ramp*ramp*0.3','se::Kind::cop_final:se::Kind::cop_repeat',
    'native_guest_host_runtime::apply_scripted_emission','sr::Guest::unconditional','result==se::Result::unavailable?unresolved()')
ordered(reg,'const bool final=pulse.kind==se::Kind::cop_final','final?se::cop_final_ledger()','if(sheltered)','ledger.sheltered(pulse)',
    'const auto before=managed_medkit_inventory','if(!before->survival)','before->survival','if(survival.anabiotic)return',
    'marked_final=survival.marked.has_value()','cop_marked_ready(step)','cop_terminal_ready(step)','hp<=raw','double(hp)-.05','!source_current()||!ledger.begin(pulse)','apply_cop_marked(step,hp)','apply_cop_terminal(step,hp)','hp.cop_marked!=marked_final',
    'r->participant->actor_->GetfHealth()!=hp.after','sample_managed_life(r,lease,member,step)||r->actor->get_health()!=0.f',
    'party_rollback::recovery_required()','ledger.applied(pulse,hp)')
assert 'OXRMP_StockKillerAndTime(ID());' in patch and 'OXRMP_StockTerminalHealth();' in patch
ordered(provider,'HostParticipant::cop_terminal_ready','#ifdef ACTOR_BEFORE_DEATH_CALLBACK','body_native_exact(actual)',
    'OXRMP_CoPSurgeTerminalReady','HostParticipant::apply_cop_terminal','OXRMP_CoPSurgeSelfDeath','killer_id()==actor_->ID()')
assert 'SetfHealth(' not in provider and 'SetHealth(' not in provider
# The older optional AtmosFear lineage is still distinguishable.
assert 'source_bytes=52108' in old and 'manager{23223,' in adapter
assert len(re.findall(r'inline constexpr Pin \w+\{',adapter))==4
# Exact stock setter semantics: this property does not assign HP.
stock_health=(args.engine/'src/xrGame/script_game_object.cpp').read_text(encoding='utf-8-sig')
assert 'CScriptGameObject::SetHealth, CEntityAlive, conditions().ChangeHealth' in stock_health
stock_condition=(args.engine/'src/xrGame/EntityCondition.cpp').read_text(encoding='utf-8-sig')
ordered(stock_condition,'void CEntityCondition::ChangeHealth','m_fDeltaHealth +=','void CEntityCondition::UpdateCondition',
    'Device.fTimeGlobal > m_fInvulnerableTime','SetHealth(curr_health + m_fDeltaHealth)','m_fDeltaHealth = 0','clamp(l_health, MIN_HEALTH, max_health())')
marked=provider[provider.index('bool HostParticipant::cop_marked_ready'):provider.index('bool HostParticipant::scripted_telepatic_ready')]
ordered(marked,'body_native_exact(actual)','capture_survival_info(step)','(**info).marked','(**info).anabiotic',
    'cop_marked_delta','cop_marked_ready(step)','before_info=capture_survival_info(step)','cop_marked_expected',
    'c.ChangeHealth(*delta)','c.OXRMP_CommitHealthPowerDeltas()','c.OXRMP_ClampHealthPower()','out={hp,c.GetHealth()',
    'after_info=capture_survival_info(step)','out.after==expected->after','c.GetPower()==power','after_info==before_info')
assert all(x not in marked for x in ('change_game_time','forced_weather_change','TransferInfo','give_info','db.actor','SetHealth('))
receipt=read(a+'managed_scripted_emission.hpp')
ordered(receipt,'bool cop_marked{}','cop_marked_delta(float hp)','static_cast<float>(double(hp)-.05)','cop_marked_expected',
    'hp+*delta','if(hp.cop_marked)','if(p.kind!=Kind::cop_final)return false','hp.after!=hp.before&&hp.after!=enabled')
print('VANILLA_COP_SURGE_SOURCE_OK exact vanilla stage + guest-only cover, native PSI/marked HP/terminal actor edge or unresolved hold')
if args.scripts or args.configs:
    assert args.scripts and args.configs
    def load(z,p):
        with zipfile.ZipFile(z) as f:
            names=[i for i in f.infolist() if i.filename==p]
            assert len(names)==1 and 0<names[0].file_size<100000
            return f.read(names[0])
    private={k:load(z,path) for k,z,path in [
        ('manager',args.scripts,'scripts/surge_manager.script'),('binder',args.scripts,'scripts/bind_stalker.script'),
        ('statistic',args.scripts,'scripts/xr_statistic.script'),('config',args.configs,'configs/misc/surge_manager.ltx')]}
    pins=re.findall(r'inline constexpr Pin (\w+)\{(\d+),\{\{([^}]+)\}\},UINT64_C\((0x[0-9a-f]+)\)\};',adapter)
    assert len(pins)==len(private)
    for name,length,digest,h in pins:
        src=private[name]
        assert len(src)==int(length) and bytes(int(c,16) for c in digest.split(','))==hashlib.sha1(src).digest() and fnv(src)==int(h,16)
    src=private['manager']
    chunks=dict(re.findall(r'inline constexpr std::string_view (\w+)=R"LUA\((.*?)\)LUA";',adapter,re.S))
    wrapper=re.search(r'inline constexpr std::string_view wrappers=R"LUA\((.*?)\)LUA";',old,re.S).group(1).encode()
    inserts=[(int(o),int(h,16),k) for o,h,k in re.findall(r'\{(\d+),UINT64_C\((0x[0-9a-f]+)\),(\w+)\}',adapter)]
    assert len(inserts)==14 and sorted(inserts)==inserts
    new=b'';last=0;segments=[]
    for o,h,k in inserts:
        assert o>=last and fnv(src[o-16:o+16])==h
        new+=src[last:o];v=chunks[k].encode();segments.append((len(new),len(v)));new+=v;last=o
    new+=src[last:]+wrapper
    restored=new[:-len(wrapper)]
    for o,n in reversed(segments):restored=restored[:o]+restored[o+n:]
    assert restored==src
    lines=new.decode('cp1251').splitlines()
    native_line,update_line,final_line=map(int,re.search(r'native_line=(\d+),update_line=(\d+),final_line=(\d+)',adapter).groups())
    assert 'level.oxrmp_cop_surge_event(roster' in lines[native_line-1]
    assert 'oxrmp_cop_event(self,oxrmp_cop_raw,diff_sec,false)' in lines[update_line-1]
    assert 'oxrmp_cop_event(self,oxrmp_cop_raw,0,true)' in lines[final_line-1]
    # Check relative placement against the actual installed Lua, not fake fixtures.
    assert 'if(diff_sec>=140 and not(self.ui_disabled)' in lines[update_line]
    assert 'if(db.actor and db.actor:alive())' in lines[final_line]
    assert sum('local cover, oxrmp_cop_raw = oxrmp_cop_lookup(self, function() return self:get_nearest_cover() end)' in x for x in lines)==2
    # New game, late join to a running host, and a stock load differ: a
    # loaded active manager must resume, a saved-spent one must not repeat.
    resumed=next(i for i,line in enumerate(lines) if 'if self.started and not self.finished and not self.ui_disabled and self.inited_time then oxrmp_episode=' in line)
    load_begin=next(i for i,line in enumerate(lines) if 'function CSurgeManager:load(' in line)
    assert ordered('\n'.join(lines[load_begin:resumed+1]), 'self.started = packet:r_bool()', 'self.ui_disabled = packet:r_bool()', 'set_save_marker(packet, "load", true', 'oxrmp_episode=nil', 'if self.started and not self.finished') is None
    assert lines[resumed+1].strip()=='end'
    config=private['config'].decode('cp1251')
    survive=re.search(r'^survive\s*=([^\r\n]*)',config,re.M)
    assert survive and re.sub(r'\s+','',survive.group(1))=='{+actor_marked_by_zone_3_times}true,{+anabiotic_in_process}true,false'
    final_function=src.decode('cp1251').split('function CSurgeManager:kill_all_unhided()',1)[1].split('function CSurgeManager:kill_all_unhided_after_actor_death()',1)[0]
    ordered(final_function,'has_alife_info("anabiotic_in_process")','xr_logic.pstor_store','pick_section_from_condlist',
        'db.actor:kill(db.actor)','else','surge_callback','db.actor.health = db.actor.health-0.05')
    ordered(private['manager'].decode('cp1251'),'function surge_callback()','surge_callback2','function surge_callback2()','xr_effects.enable_ui')
    ordered(private['binder'].decode('cp1251'),'function actor_binder:use_inventory_item','s_obj:section_name()=="drug_anabiotic"','give_info("anabiotic_in_process")',
        'function anabiotic_callback()', 'm:kill_all_unhided()','level.change_game_time','forced_weather_change()', 'function anabiotic_callback2()', 'disable_info("anabiotic_in_process")')
    ordered(private['statistic'].decode('cp1251'),'function marked_by_zone_functor()', 'local cnt_value = xr_logic.pstor_retrieve','if cnt_value > 2 then','db.actor:give_info_portion(')
    print('PRIVATE_COP_SURGE_COMPOSITION_OK original manager, config, binder + statistic; all original bytes recovered; no Lua executed')
