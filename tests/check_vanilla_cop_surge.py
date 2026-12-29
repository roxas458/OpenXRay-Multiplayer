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
    'e.manager~=manager','manager~=surge_manager','not restored and (not manager.started or manager.finished)','e.spent','if final then e.spent=true','manager.ui_disabled','phase<141','phase>=190','level.oxrmp_cop_surge_event(roster')
assert 'db.actor' not in adapter and ':hit(' not in adapter and ':kill(' not in adapter
assert 'exact_original_surge_callsite(original_surge_task::cop::native_line' in native
p=native[native.index('inline int observe_cop_surge_party('):native.index('// Exact original first-wave birth:')]
ordered(p,'sr::parse(std::string_view(manifest,bytes),true)','std::string_view(env.CurrentWeatherName.c_str())!="fx_surge_day_3"',
    'const double ramp=1.-(185.-phase)/45.','ramp*ramp*ramp*0.3','se::Kind::cop_final:se::Kind::cop_repeat',
    'guest.ID()!=pose.id','guest.spatial.node_ptr','shelter_position',
    'owned(*exact)','exact->inside(target.point)','target.cover[i]','sr::Guest::outside','sr::Guest::unconditional',
    'targets.push_back','malformed||targets.empty()','std::sort(targets.begin(),targets.end()',
    'roster_current','exact->spawn_time()!=witness.spawned','exact->inside(target.point)!=witness.inside',
    'remote_pending::native_owner().apply_cop_party','visit_managed_cop_final_party(pulse,inspect)','visit_managed_sensory_party(inspect)',
    '!current||!prepare()||!roster_current()','native_guest_host_runtime::apply_cop_party','exact_original_surge_callsite','observe_cop_surge_party(manifest,initial',
    'if(!final||observation!=unavailable','cop_repeat_party().precedes_final','visit_managed_attention','unresolved_final_survival(initial.load)')
ordered(reg,'const bool final=pulse.kind==se::Kind::cop_final','final?se::cop_final_party():se::cop_repeat_party()','book.owns(pulse,cop_receipt,owner)','if(!cop)','visit_single_managed_party','if(sheltered)','ledger.sheltered(pulse)',
    'const auto before=managed_medkit_inventory','if(!before->survival)','before->survival','if(survival.anabiotic)return',
    'marked_final=survival.marked.has_value()','cop_marked_ready(step)','cop_terminal_ready(step)','se::cop_repeat_power(hp,raw,bool(survival.marked||survival.anabiotic))','raw=*actual','!source_current()||!ledger.begin(pulse)','apply_cop_marked(step,hp)','apply_cop_terminal(step,hp)','hp.cop_marked!=marked_final',
    'r->participant->actor_->GetfHealth()!=hp.after','sample_managed_life(r,lease,member,step)||r->actor->get_health()!=0.f',
    'party_rollback::recovery_required()','ledger.applied(pulse,hp)')
assert 'OXRMP_StockKillerAndTime(ID());' in patch and 'OXRMP_StockTerminalHealth();' in patch
ordered(provider,'HostParticipant::cop_terminal_ready','#ifdef ACTOR_BEFORE_DEATH_CALLBACK','body_native_exact(actual)',
    'OXRMP_CoPSurgeTerminalReady','HostParticipant::apply_cop_terminal','OXRMP_CoPSurgeSelfDeath','killer_id()==actor_->ID()')
assert 'SetfHealth(' not in provider and 'SetHealth(' not in provider
# The older optional AtmosFear lineage is still distinguishable.
assert 'source_bytes=52108' in old and 'manager{23223,' in adapter
assert len(re.findall(r'inline constexpr Pin \w+\{',adapter))==5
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
# Only the actual exact group path can enter per-owner original effects.
group=reg.split('Result apply_cop_party(',1)[1].split('Actual stock PM origin readiness',1)[0]
ordered(group,'se::cop_party_limit==bootstrap::max_managed_guests','endpoint_.native_guest_party_members()',
    'se::cop_plan_valid','book.replay','party_current','a.acknowledged.sequence!=b.acknowledged.sequence',
    'native_guest_role::same_owner','visit_managed_sensory_party','native_guest_actor::same_identity(t.pose,pose)',
    't.step!=solved.step','!complete||malformed||!party_current()','book.begin(event,plan,targets.size())',
    'book.receipt(event,i)','se::cop_personal_pulse(event,plan[i])','apply_scripted_emission(pulse,target.lease,target.pose,target.step,target.sheltered,party_current,receipt)',
    'book.omit_repeat(event)','party_rollback::recovery_required()','hp&&hp->after<=0.f?book.terminal(event,i):fail()',
    'book.finish(event)')
assert '(!cop&&!endpoint_.native_guest_only_party_member(lease))' in reg
runtime=read(a+'native_guest_host_runtime.hpp')
route=runtime.split('Result apply_cop_party(',1)[1].split('#endif',1)[0]
ordered(route,'peers_.size()!=targets.size()','p.participant.lease.same_lifetime(target.lease)',
    'p.participant.member.player()==target.pose.member','exact_live','owner_.frame','registry.apply_cop_party')
ordered(receipt,'cop_plan_valid','plan[i-1].member<plan[i].member','class CopPartyLedger',
    'event.same_event(*last_)&&count==count_&&plan==plan_','busy_.store(true','bool owns',
    'personal.guest==plan_[n].member&&owner==plan_[n]','precedes_final','last_->stock_game==stock_game','last_->serial+1==serial',
    'final_followup','member.birth==owner.birth','member.step==owner.step','member.client==owner.client','member.actor==owner.actor','receipts_[i].readback','Result finish',
    'r!=(plan_[i].sheltered?Result::sheltered:Result::applied)','Result omit_repeat','Result terminal','hp->after>0.f',
    'Result fault','fault_load_.store(event.world.load','r.fault_active(event.world.load)')
follow=reg.split('bool visit_managed_sensory_party(',1)[1].split('bool visit_single_managed_party(',1)[0]
ordered(follow,'cop_final_event=nullptr','cop_final_event->kind!=se::Kind::cop_final','actual_body=initial->sample.body',
    'if(!(pose->body==actual_body))','if(!cop_final_event)return false','cop_repeat_party().final_followup(*cop_final_event,owner)',
    'actor_->GetfHealth()!=hp->after','actual_body.health!=*before','pose->body.health!=*after','actual_body.health=*after',
    'if(!(pose->body==actual_body))return false','same_step_hp=hp->after','w.same_step_hp&&r->participant->actor_->GetfHealth()!=*w.same_step_hp',
    'if(cop_final_event)solved.body.health=w.pose.body.health')
assert '},final?&event:nullptr);' in group
assert 'cop_repeat_party().faulted_history(load)||cop_final_party().faulted_history(load)' in receipt
assert 'if(managed_scripted_emission::cop_party_busy())return true;' in read(a+'party_rollback_runtime.inc')
# Original conditional cover outcome is captured only when the exact original
# existing lookup just evaluated it. No arbitrary second condition call.
assert 'local oxrmp_cover_pinned = 0' in adapter and 'installed_cop_cover_sources()' in installed
assert 'if(cover_sources&&i.text==cop_observer)' in adapter and '"local oxrmp_cover_pinned = "' in adapter
ordered(adapter,'local function oxrmp_shared_cover','oxrmp_cover_pinned==0','candidate:name()','candidate.condlist',
    'oxrmp_literal_covers[name]','oxrmp_empty(list[1].infop_check)','oxrmp_alarm_covers[name]',"name=='zat_surge_hide_b40'",
    'oxrmp_cover_row(list[1]','oxrmp_cover_row(list[2]','check.expected~=true',"check.func~='squad_exist'","check.func~='check_smart_alarm_status'",
    "return value=='true' and 3 or 2",'local function oxrmp_cop_cover_result','rawequal(w.candidates[id],candidate)',
    'pcall(oxrmp_shared_cover,candidate,value)','bit=ok and bit or 0','prior~=nil and prior~=bit','w.roster=oxrmp_cover_text(w)')
assert 'xr_logic.pick_section_from_condlist(' not in adapter # stock call observed, not repeated
assert 'by[id]=bit;objects[id]=zone' in adapter and 'w.by=by;w.candidates=objects;w.proven={}' in adapter
assert 'if(!exact(0))return 0' in installed and 'if(exact(2)&&exact(3)&&exact(4))lanes|=2' in installed and 'if(exact(5)&&exact(6))lanes|=4' in installed
ordered(native,'bool cop_cover_callback(', 'FS.m_Flags.test(CLocatorAPI::flNeedRescan)','lua_gethook(vm)','lua_rawget(vm,globals)',
    'lua_rawget(vm,env)','lua_getfenv(vm,fn)','lua_rawequal(vm,-1,env)','lua_getinfo(vm,">S",&info)','source!=info.source',
    'info.linedefined!=first','lua_getupvalue(vm,fn,1)','alarm_statuses','lua_rawget(vm,values)','lua_tonumber(vm,-1)!=n',
    'bool cop_cover_runtime(', 'pick_section_from_condlist','check_smart_alarm_status','get_sim_board','squad_exist','get_story_squad','get_story_object_id','get_story_objects_registry',
    'bool cop_cover_name_current','shared_cover_kind(name)','void cop_shared_cover_roster','row.shared=false;row.allowed=false','bool cop_shared_cover_current')
assert 'cop_shared_cover_roster(*roster)' in p and 'cop_shared_cover_current(*roster)' in p
assert 'row.sheltered(target.plateau_inside)' in p and 'row.unknown(target.plateau_inside)' in p and 'cop_cover_name_current(row,*exact)' in p
# Eight pure world story shelters: exact ordered conditions, actual native
# actor-zero info registry, and reborrowed stock result (not new Lua call).
assert 'SharedCoverKind {none,literal,alarm,squad,world_info}' in adapter
assert 'std::array<WorldInfoCover,8> world_info_covers' in adapter
assert 'local oxrmp_world_info_covers' in adapter
ordered(adapter,'local function oxrmp_world_info_cover','oxrmp_cover_row','infop_check','check.name','check.required',
    'local function oxrmp_shared_cover','oxrmp_world_info_covers[name]','math.floor(oxrmp_cover_pinned/8)%2')
assert 'if(exact(5))lanes|=8' in installed
ordered(native,'bool cop_cover_info_binding(','has_alife_info','lua_getupvalue(vm,helper,1)','"aa"',
    'stock_alife_condition::binding::exact_binding','bool cop_cover_runtime','if(kind==K::world_info)return cop_cover_info_binding()')
ordered(native,'std::optional<bool> cop_cover_info_result(','source=campaign_native::HostAgentSource::bind(*g_actor)',
    'source->sim.graph().actor()','source->sim.registry(static_cast<CInfoPortionRegistry*>(nullptr))',
    'registry.objects()','owners.find(0)','current==owners.end()?nullptr:&current->second','m_known_info_registry->registry().objects_ptr()','canonical!=installed',
    'g_actor->HasInfo','cop::evaluate_world_info')
assert 'row.allowed==*actual' in native
registry_header=(args.engine/'src/xrGame/alife_abstract_registry.h').read_text(encoding="utf-8-sig")
assert 'IC const OBJECT_REGISTRY& objects() const;' in registry_header
assert 'IC _data_type* object(const _index_type& index, bool no_assert = false);' in registry_header
assert 'registry.object(0,true)' not in native

assert 'std::array<std::optional<bool>,5> ready' in native
# Stock pairs(hides) can skip a candidate after table.remove. The captured
# untouched full list includes the exact shape-only proof, not a purported
# outcome. Native resolves it only for the reviewed shared-info recipe.
ordered(adapter,"local bit=zone.condlist==nil and 1 or 0","if bit==0 and math.floor(oxrmp_cover_pinned/8)%2==1 then",
    "oxrmp_world_info_covers[zone:name()]","oxrmp_world_info_cover(zone.condlist,recipe) then bit=4 end")
ordered(native,"if(!row.shared&&!row.world_info_candidate)continue;","const bool pending=row.world_info_candidate;",
    "if(pending&&kind==K::world_info&&*current)", "const auto actual=cop_cover_info_result(name);",
    "row.shared=true;row.allowed=*actual;", "row.world_info_candidate=false;",
    "if(!exact||!cop_cover_name_current(row,*exact)||!*current)")
assert "mode=='4'" in read(a+'original_surge_shelter_roster.hpp')

assert 'cop_cover_info_result(name)' in native
print('PINNED_COP_SHARED_SHELTER_SOURCE_OK exact original globally independent alarm/squad/literal callback result, optional mounted pins and live closure origin/upvalue, actual per-owner cover geometry')
# Original task UI stays stock; only a complete actual native cohort
# may keep its cover marker when someone is provably exposed.
task=native.split('inline int observe_cop_task_party(',1)[1].split('inline int original_surge_telepatic_pulse(',1)[0]
ordered(task,'sr::party_limit==bootstrap::max_managed_guests','sr::parse(std::string_view(manifest,bytes),true)','roster->contains(host_cover)',
    'same_vec(story->Position(),story_point.P)','Level().Objects.net_Find(host_cover)==host_target','host_target->inside(story_point)',
    'owned(*exact)','cover[i]','auto cover_at','exact->spawn_time()==witness.spawned','(!verify_shape||owned(*exact))',
    'const auto inspect=','guest.ID()!=pose.id','guest.spatial.node_ptr','shelter_position',
    'exact->inside(proof.point)','proof.inside[i]','sr::classify(inside_unconditional,inside_conditional)',
    'proofs.push_back','remote_pending::native_owner().visit_zone_party','visit_managed_sensory_party(inspect)','!current||malformed||proofs.empty()','cover_at(i,true)',
    'exact->inside(proof.point)!=proof.inside[i]','sr::party_status(states,proofs.size())',
    'task::enabled()','exact_original_surge_callsite(task::cop::task_native_line,task::cop::task_descr_line)',
    'exact_original_surge_callsite(task::cop::task_native_line,task::cop::task_target_line)',
    'observe_cop_task_party(manifest,nearest)','observe_original_surge_roster(manifest,nearest,true')
assert 'cop_shared_cover_roster(*roster)' in task and 'cop_shared_cover_current(*roster)' in task and 'row.sheltered(proof.plateau_inside)' in task and 'row.unknown(proof.plateau_inside)' in task
assert not any(x in task for x in ('apply_scripted_emission','apply_cop_party','SetTaskState','TransferInfo','GE_HIT','SetHealth','change_game_time'))
shelter=read(a+'original_surge_shelter_roster.hpp')
ordered(shelter,'party_status(const PartyCoverage&','if(!count||count>rows.size())','case Guest::outside','case Guest::unconditional',
    'case Guest::conditional_unknown','default:return Guest::unavailable',
    'return outside?Guest::outside:(conditional?Guest::conditional_unknown:Guest::unconditional)')
# Restored stock end_surge final does not borrow active WFX, does not
# re-run the original stock callbacks, and cannot use t185 same-solve proof.
ordered(adapter,'local function oxrmp_loaded_final','e.from_load and e.end_loaded and not e.spent',
    'manager.loaded and not manager.started and manager.finished','local function oxrmp_cop_end_begin',
    'e.from_load and not e.spent and manager.loaded and manager.started and not manager.finished and not manager.ui_disabled',
    'local function oxrmp_cop_lookup','if oxrmp_loaded_final(manager) then','level.oxrmp_cop_loaded_final_ready()~=1',
    'elseif level.oxrmp_surge_party_active()~=1','local function oxrmp_cop_event','local restored=final and oxrmp_loaded_final(manager)',
    'not restored and (not manager.started or manager.finished)','if final then e.spent=true; e.end_loaded=false',
    'level.oxrmp_cop_surge_event(roster')
assert 'if self.started and not self.finished and not self.ui_disabled and self.inited_time then oxrmp_episode={manager=self,spent=false,from_load=true}' in adapter
ordered(native,'int loaded_end_call_line=0','bool native_line=false,update_line=false','frame.currentline!=native_call_line',
    'frame.currentline==update_call_line','if(!loaded_end_call_line)return true','update_line=true','frame.currentline==loaded_end_call_line')
ordered(native,'inline bool original_surge_host_ready()','native::is_host()','native::shared_campaign()','native::session_ready()',
    'inline bool cop_loaded_weather_current','!env.bWFX||','fx_surge_day_3','std::isfinite(env.wfx_time)',
    'inline int original_surge_party_active()','!original_surge_host_ready()','!env.bWFX','inline int cop_loaded_final_ready()',
    'original_surge_task::enabled()','exact_original_surge_callsite(loaded_ready_line,loaded_lookup_line,loaded_end_line)',
    'original_surge_host_ready()&&cop_loaded_weather_current')
ordered(p,'bool final,bool restored','restored?!final||!original_surge_host_ready()', 'restored?!cop_loaded_weather_current(env)',
    'remaining=active?env.wfx_time:0.f','env.bWFX==active&&(!active||env.wfx_time==remaining)',
    'restored?"fx_surge_day_3":effect','stock_game,0,{},restored','native_guest_host_runtime::apply_cop_party',
    'const bool restored=final&&exact_original_surge_callsite','original_surge_task::cop::loaded_end_line',
    'auto scope=[restored]','if(restored)','!original_surge_host_ready()||!cop_loaded_weather_current',
    'observe_cop_surge_party(manifest,initial,static_cast<u32>(serial),phase,final,restored)',
    'const bool prior=!restored&&se::cop_repeat_party().precedes_final','unresolved_final_survival(initial.load)')
ordered(receipt,'bool restored_final{}','restored_final==b.restored_final','restored_final==b.restored_final',
    'if(p.restored_final&&p.kind!=Kind::cop_final)return false','personal.restored_final==base.restored_final',
    'event.kind!=Kind::cop_final||event.restored_final')
assert 'def("oxrmp_cop_loaded_final_ready", +[]() -> int' in read('tools/patch_openxray.py')
print('VANILLA_COP_LOADED_FINAL_SOURCE_OK exact saved unspent original end branch, actual per-owner final independent of ended WFX, no replay or new timer')
print('VANILLA_COP_PARTY_TASK_SOURCE_OK original task description/marker uses complete native cover status, no task mutation or generic Lua widening')
print('VANILLA_COP_GROUP_SURGE_SOURCE_OK complete 1..3 actual owner cover roster, independent effect receipts and real terminal common recovery')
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
        ('statistic',args.scripts,'scripts/xr_statistic.script'),('config',args.configs,'configs/misc/surge_manager.ltx'),('cover_utils',args.scripts,'scripts/utils.script')]}
    pins=re.findall(r'inline constexpr Pin (\w+)\{(\d+),\{\{([^}]+)\}\},UINT64_C\((0x[0-9a-f]+)\)\};',adapter)
    assert len(pins)==len(private)
    for name,length,digest,h in pins:
        src=private[name]
        assert len(src)==int(length) and bytes(int(c,16) for c in digest.split(','))==hashlib.sha1(src).digest() and fnv(src)==int(h,16)
    # Optional world-only recipe compatibility: every relevant mounted
    # original module is independently pinned before enabling new bits.
    extra=re.findall(r'\{"([^"\n]+\.script)",\{(\d+),\{\{([^}]+)\}\},UINT64_C\((0x[0-9a-f]+)\)\}\}',adapter)
    assert len(extra)==7
    original_extra={}
    with zipfile.ZipFile(args.scripts) as archive:
        for name,length,digest,h in extra:
            data=archive.read('scripts/'+name);original_extra[name]=data.decode('cp1251')
            assert len(data)==int(length) and bytes(int(c,16) for c in digest.split(','))==hashlib.sha1(data).digest() and fnv(data)==int(h,16)
    conditions=original_extra['xr_conditions.script']
    assert conditions.splitlines()[189].startswith('function actor_in_zone(')
    plateau_pred='\n'.join(conditions.splitlines()[189:193]);ordered(plateau_pred,'db.zone_by_name[p[1]]','utils.npc_in_zone(db.actor, zone)')
    utils=private['cover_utils'].decode('cp1251').splitlines()
    assert utils[565].startswith('function npc_in_zone(') and 'zone:inside(npc:position())' in utils[566]
    block=private['config'].decode('cp1251').split('[zat_surge_hide_b28]',1)[1].split('[',1)[0]
    cond=re.search(r'^condlist\s*=([^\r\n]*)',block,re.M)
    assert cond and re.sub(r'\s+','',cond.group(1))=='{=actor_in_zone(zat_sr_plateu)}true,false'
    print('PRIVATE_COP_PLATEAU_ORACLE_OK exact original actor-point predicate, native utils and authored shelter config')
    alarm=conditions.split('function check_smart_alarm_status(actor, npc, p)',1)[1].split('\nend',1)[0]
    ordered(alarm,'local smart_name = p[1]','alarm_statuses[p[2]]','sim_board.get_sim_board():get_smart_by_name(smart_name)',
        'smart.base_on_actor_control','return smart_control:get_status() == status')
    assert 'actor:' not in alarm and 'npc:' not in alarm and 'db.actor' not in alarm
    squad=conditions.split('function squad_exist(actor, npc, p)',1)[1].split('\nend',1)[0]
    ordered(squad,'local story_id = p[1]','get_story_squad(story_id)','return squad ~= nil')
    assert 'db.actor' not in squad and 'actor:' not in squad
    assert 'return self.status' in original_extra['smart_terrain_control.script'] and 'return self.smarts_by_names[name]' in original_extra['sim_board.script']
    assert 'return squad_id and alife():object(squad_id)' in original_extra['_g.script']
    original_logic=original_extra['xr_logic.script'].split('function pick_section_from_condlist(actor, npc, condlist)',2)[-1]
    assert 'xr_conditions[infop.func](actor, npc, infop.params)' in original_logic
    config=private['config'].decode('cp1251')
    shared_names={'zat_surge_hide_a2':'zat_stalker_base_smart','jup_surge_hide_a6':'jup_a6','jup_surge_hide_b41':'jup_b41','pri_surge_hide_a16':'pri_a16'}
    for section,smart in shared_names.items():
        block=config.split('['+section+']',1)[1].split('[',1)[0]
        cond=re.search(r'^condlist\s*=([^\r\n]*)',block,re.M)
        assert cond and re.sub(r'\s+','',cond.group(1))=='{=check_smart_alarm_status('+smart+':normal)}true,false'
    for section,truth in (('zat_surge_hide_b100','true'),('zat_b103_surge_hide_2','false')):
        block=config.split('['+section+']',1)[1].split('[',1)[0]
        cond=re.search(r'^condlist\s*=([^\r\n]*)',block,re.M);assert cond and cond.group(1).split(';',1)[0].strip()==truth
    block=config.split('[zat_surge_hide_b40]',1)[1].split('[',1)[0]
    cond=re.search(r'^condlist\s*=([^\r\n]*)',block,re.M);assert cond and re.sub(r'\s+','',cond.group(1).split(';',1)[0])=='{=squad_exist(zat_b40_merc_squad)}false,true'
    # Match the complete signed conditions, branch order and outcomes in
    # native and Lua policy metadata independently against mounted retail bytes.
    expected_info={}
    safe={'zat_surge_hide_b103','zat_surge_hide_a23','zat_b22_stalker_medic_identified','zat_surge_hide_b38_down',
          'jup_surge_hide_b207','jup_surge_hide_a10','jup_surge_hide_b205','pri_surge_hide_b303'}
    for shelter in safe:
        block=config.split('['+shelter+']',1)[1].split('[',1)[0]
        cond=re.search(r'^condlist\s*=([^\r\n]*)',block,re.M)
        assert cond
        expected_info[shelter]=[]
        for branch in cond.group(1).split(','):
            m=re.fullmatch(r'\s*(?:\{([^}]*)\}\s*)?(true|false)\s*',branch);assert m,branch
            expected_info[shelter].append((' '.join((m[1] or '').split()),m[2]=='true'))
    static=adapter.split('world_info_covers{{',1)[1].split('}};',1)[0]
    lua=adapter.split('local oxrmp_world_info_covers = {',1)[1].split('\n}',1)[0]
    assert set(re.findall(r'\{"(\w+)",\{\{',static))==safe
    assert set(re.findall(r'^\s*(\w+)=',lua,re.M))==safe
    for name,rows in expected_info.items():
        cpp_line=next(x for x in static.splitlines() if '"'+name+'"' in x)
        lua_line=next(x for x in lua.splitlines() if name+'=' in x)
        assert re.findall(r'\{"([^"]*)",(true|false)\}',cpp_line)==[(flags,str(result).lower()) for flags,result in rows],name
        assert re.findall(r"\{'([^']*)','(true|false)'\}",lua_line)==[(flags,str(result).lower()) for flags,result in rows],name
    # Every safe flag is actually referenced by authored world logic,
    # including real physical door/lift predicates, and no player-personal
    # inventory/pass or enemy disposition condlist is added.
    assert not {'jup_surge_hide_a12','jup_surge_hide_b202','zat_surge_hide_b100'} & expected_info.keys()
    with zipfile.ZipFile(args.configs) as z:
        all_logic=[z.read(f).decode('cp1251') for f in z.namelist() if f.startswith('configs/scripts/') and f.endswith('.ltx')]
        for rows in expected_info.values():
            for flags,_ in rows:
                for flag in flags.split():assert any(re.search(r'(?<![A-Za-z0-9_])'+flag[1:]+r'(?![A-Za-z0-9_])',text) for text in all_logic),flag
    for name,rows in expected_info.items():
        flags=sorted({flag[1:] for cond,_ in rows for flag in cond.split()})
        for mask in range(1<<len(flags)):
            current={flag for i,flag in enumerate(flags) if mask&(1<<i)}
            observed=next((result for cond,result in rows if all((part[1:] in current)==(part[0]=='+') for part in cond.split())),None)
            assert observed is not None
    print('PRIVATE_COP_WORLD_INFO_COVER_OK eight shared story zones, exact complete stock conditions and independent live source')
    print('PRIVATE_COP_SHARED_COVER_ORACLE_OK exact original config and globally actor-independent stock condition scripts; no body copied')
    src=private['manager']
    chunks=dict(re.findall(r'inline constexpr std::string_view (\w+)=R"LUA\((.*?)\)LUA";',adapter,re.S))
    wrapper=re.search(r'inline constexpr std::string_view wrappers=R"LUA\((.*?)\)LUA";',old,re.S).group(1).encode()
    inserts=[(int(o),int(h,16),k) for o,h,k in re.findall(r'\{(\d+),UINT64_C\((0x[0-9a-f]+)\),(\w+)\}',adapter)]
    assert len(inserts)==20 and sorted(inserts)==inserts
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
    phase_native=int(re.search(r'phase_native_line=(\d+)',adapter)[1])
    assert 'level.oxrmp_cop_phase_observed(diff_sec,self.started and not self.finished' in lines[phase_native-1]
    prior=next(i for i,line in enumerate(lines) if 'local oxrmp_rumble_was_active=self.blowout_sound' in line)
    assert 'if(prev_sec~=diff_sec) then' in lines[prior-1] and 'prev_sec = diff_sec' in lines[prior+1]
    assert 'oxrmp_rumble_was_active)' in lines[phase_native-1]
    ordered('\n'.join(lines[prior:phase_native]),'xr_sound.set_volume_sound_looped(db.actor:id(), "blowout_rumble", diff_sec/180)',
        'xr_sound.play_sound_looped(db.actor:id(), "blowout_rumble")','xr_sound.set_volume_sound_looped(db.actor:id(), "blowout_rumble", 0.25)','self.blowout_sound = true')

    assert 'self.task_given = true' in '\n'.join(lines[phase_native-8:phase_native-1])

    loaded_ready,loaded_lookup,loaded_end=map(int,re.search(r'loaded_ready_line=(\d+),loaded_lookup_line=(\d+),loaded_end_line=(\d+)',adapter).groups())
    assert 'level.oxrmp_cop_loaded_final_ready()~=1' in lines[loaded_ready-1]
    assert 'oxrmp_cop_lookup(self, function() return self:get_nearest_cover() end)' in lines[loaded_lookup-1]
    assert 'self:kill_all_unhided()' in lines[loaded_end-1] and 'if self.loaded then' in lines[loaded_end-2]
    end_start=next(i for i,line in enumerate(lines) if 'function CSurgeManager:end_surge(' in line)
    stock_end='\n'.join(lines[end_start:loaded_end])
    ordered(stock_end,'oxrmp_cop_end_begin(self)','self.started','self.finished','level.stop_weather_fx()',
        'self.ui_disabled','if self.loaded then','self:kill_all_unhided()')
    assert 'function CSurgeManager:end_surge' in lines[end_start] and 'oxrmp_cop_end_begin(self)' in lines[end_start+1]
    task_native,task_descr,task_target=map(int,re.search(r'task_native_line=(\d+),task_descr_line=(\d+),task_target_line=(\d+)',adapter).groups())
    assert 'level.oxrmp_surge_roster_status(w.roster,w.nearest)' in lines[task_native-1]
    assert 'task_observation(original_descr)' in lines[task_descr-1]
    assert 'task_observation(original_target)' in lines[task_target-1]
    with zipfile.ZipFile(args.configs) as z:
        task_ltx=z.read('configs/misc/task_manager.ltx').decode('cp1251')
    task_section=task_ltx.split('[hide_from_surge]',1)[1].split('[',1)[0]
    assert re.search(r'descr_functor\s*=\s*surge_task_descr',task_section)
    assert re.search(r'target_functor\s*=\s*surge_task_target',task_section)
    assert re.search(r'condlist_0\s*=\s*\{=surge_complete\(\)\}\s*complete',task_section)

    # Check relative placement against the actual installed Lua, not fake fixtures.
    assert 'if(diff_sec>=140 and not(self.ui_disabled)' in lines[update_line]
    assert 'if(db.actor and db.actor:alive())' in lines[final_line]
    shared_observed=[i for i,line in enumerate(lines) if 'oxrmp_cop_cover_result(self,' in line]
    assert len(shared_observed)==3 and all('local sect = xr_logic.pick_section_from_condlist' in lines[i-1] for i in shared_observed)
    assert len(lines)==len(new.replace(b'local oxrmp_cover_pinned = 0',b'local oxrmp_cover_pinned = 31').decode('cp1251').splitlines())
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

# Independent plateau geometry must not borrow a host's positive or negative
# result. Shape-only 5 and observed actor0 6/7 enter the same guest geometry
# lane; 6/7 are validated against actor0 only. Unresolved proof stays unknown.
ordered(adapter,'local function oxrmp_plateau_cover','zat_surge_hide_b28','oxrmp_cover_pinned/16',"check.func=='actor_in_zone'", "check.params[1]=='zat_sr_plateu'",'local function oxrmp_shared_cover',"return value=='true' and 7 or 6")
assert 'if bit==0 and oxrmp_plateau_cover(zone:name(),zone.condlist) then bit=5 end' in adapter
assert 'lanes|=16' in installed and 'cover_sources>31' in adapter
ordered(native,'std::optional<PlateauProof> cop_plateau_proof','roster.rows[n].plateau','cop_resource', 'cop_cover_callback("xr_conditions","actor_in_zone"','cop_cover_callback("utils","npc_in_zone"','Level().Objects.net_Find(candidate->id)','cop::plateau_cover','cop::plateau_zone','owned(*zone)','plateau_wrapper','zone_by_name','candidate->plateau==6&&host_inside','candidate->plateau==7&&!host_inside','PlateauProof{candidate->id','cop_plateau_point','zone->spawn_time()!=proof->spawned','zone->inside(point)','cop_plateau_current')
for path,label in ((task,'proof'),(p,'target')):
    ordered(path,'cop_plateau_proof(*roster)',f'{label}.plateau_inside=cop_plateau_point(plateau,{label}.point)',f'row.sheltered({label}.plateau_inside)',f'row.unknown({label}.plateau_inside)','cop_plateau_current(*roster,plateau)',f'cop_plateau_point(plateau,{label}.point)!={label}.plateau_inside')
assert 'cop_plateau_proof' not in native.split('inline int observe_original_surge_roster(',1)[1].split('inline int observe_cop_task_party(',1)[0]
# Verify native Lua inside() actually uses EPS_L same sphere as these paths.
native_inside=(args.engine/'src/xrGame/script_game_object.cpp').read_text(encoding='utf-8-sig')
ordered(native_inside,'bool CScriptGameObject::inside(const Fvector& position, float epsilon) const','sphere.P = position','sphere.R = epsilon','space_restrictor->inside(sphere)','return (inside(position, EPS_L))')
print('PINNED_COP_PLATEAU_NATIVE_SOURCE_OK per-solved-guest plateau geometry and all admitted remote task guests; no host result reuse')
