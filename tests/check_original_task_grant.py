#!/usr/bin/env python3
"""Source guard for actual original CoP task_manager grant receipt."""
import re
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
a=r/'adapters/openxray16'; t=r/'tools'
def order(s,*xs):
    n=0
    for x in xs:n=s.index(x,n)+len(x)
patch=(t/'patch_task_observation.py').read_text()
order(patch,'stock_task_grant.hpp','stock_task_grant::begin(this,t,timeToComplete,bCheckExisting,timer_ttl)',
      't->CommitScriptHelperContents();','t->ChangeStateCallback();','stock_task_grant::finish(', 'events::owner().mark(this)')
h=(a/'stock_task_grant.hpp').read_text()
order(h,'struct Scope','struct Root','struct Snapshot','class Pass','before_.roots','root.phase==QuestPhase::active',
      'after.roots.size()!=before_.roots.size()+1','candidate.native==target_', 'class Ledger','std::chrono::seconds(30)','consume(')
n=(a/'stock_task_grant_native.inc').read_text()
order(n,'effect_pin','task_objects.script','stock_task_party::dependencies','xr_effects.script',
      'lua_getstack','frame.linedefined==120','frame.currentline==155',
      'frame.linedefined==43','frame.currentline==51','local_string(vm,frame,"task_id"',
      'frame.linedefined==1608','frame.currentline==1612','effect_local(vm,frame',
      'canonical_context()','native_reader_world()','owner_rows(registry)','OXRMP_TaskRows()',
      'std::optional<Pass> begin','sources_current()','callsite(', 'snapshot(', 'void finish','pass->finish(', 'ledger().publish')
assert 'GiveGameTaskToActor(' not in n and 'lua_pcall' not in n and 'give_info_portion' not in n
assert 'stock_task_grant_native.inc' in (a/'runtime_impl.hpp').read_text()
assert 'stock_task_grant.hpp' in (t/'patch_openxray.py').read_text()
print('ORIGINAL_TASK_GRANT_SOURCE_OK actual original LTX effect -> native task manager -> exactly one canonical new root, no guest task creation')

order(n,'inspect_bound(','"get_task_manager"','lua_getupvalue(vm,getter,1)','"random_task"','"task_info"','"t"','get_instance(luabind::detail::registered_class<CGameTask>::id).first==wanted.native','manager_bound','lua_cpcall','ledger().consume(cursor,*actual,expected,Clock::now(),manager_bound)')

# PRIVATE optional validation: do not copy any original files to repository.
# This generic path is shared by the authored LTX task effects; no selected
# quest IDs or retail source definitions are embedded in the implementation.
if len(sys.argv)>1:
    import zipfile, hashlib, re
    from collections import Counter
    private=Path(sys.argv[1])
    with zipfile.ZipFile(private/'scripts.zip') as archive:
        effects=archive.read('scripts/xr_effects.script')
        assert len(effects)==92841 and hashlib.sha1(effects).hexdigest()=='ac7e43d9d290e4cd3c7af131eb66b0f8f9a9aa63'
        stamp=0xcbf29ce484222325
        for c in effects: stamp=((stamp^c)*1099511628211)&0xffffffffffffffff
        assert stamp==0x67fd981c414a29b0
        lines=effects.decode('cp1251').splitlines()
        assert 'give_task(p[1])' in lines[1611]
        objects=archive.read('scripts/task_objects.script').decode('cp1251').splitlines()
        manager=archive.read('scripts/task_manager.script').decode('cp1251').splitlines()
        assert 'give_task(t,' in objects[154] and 'self.task_info[task_id]:give_task()' in manager[50]
        assert 'self.t = t' in objects[155]
    with zipfile.ZipFile(private/'configs.zip') as archive:
        targets=Counter();sections=set()
        for path in archive.namelist():
            if path.startswith('configs/misc/tm_') and path.endswith('.ltx'):
                for line in archive.read(path).splitlines():
                    m=re.match(rb'\s*\[([^\]]+)\]', line)
                    if m:sections.add(m[1])
            if not path.endswith(('.xml','.ltx')):continue
            for line in archive.read(path).splitlines():
                line=line.split(b';',1)[0]
                for match in re.finditer(rb'\bgive_task\(([A-Za-z0-9_]+)\)',line):targets[match[1]]+=1
        assert targets and set(targets)<=sections
        print('PRIVATE_COP_TASK_EFFECTS_OK',sum(targets.values()),'stock calls;',len(targets),'distinct original task sections')


# End-to-end source binding and generated metadata reproducibility. A match in
# the lookup index is never proof by itself. Exercise collisions and excluded
# secondary effects with synthetic files; this runs even without retail data.
import importlib.util
import io
import zipfile
modspec=importlib.util.spec_from_file_location('stock_grant_index',t/'index_stock_grants.py')
index=importlib.util.module_from_spec(modspec);modspec.loader.exec_module(index)
def index_rows(text):
    stream=io.BytesIO()
    with zipfile.ZipFile(stream,'w') as archive:archive.writestr('configs/scripts/probe.ltx',text)
    with zipfile.ZipFile(stream) as archive:return index.generate(archive)
demo='[sr_idle]\non_info = {+ready -once} sr_idle@next %=give_task(task_a) +once%\n'
value,counts=index_rows(demo)
assert counts==(1,1,1,1,1) and 'task_a' not in value and 'ready' not in value
assert index_rows(demo+'on_info2 = {+ready} sr_idle@other %=give_task(task_b)%\n')[1][3:]==(1,2)
assert index_rows('[sr_idle]\non_info={+ready +other -once} sr_idle@next %+once =give_task(task_a) =set_counter(c:0) =give_task(task_b)%\n')[1][3:]==(2,2)
assert index_rows('[sr_idle]\non_info={+ready} sr_idle@next %-ready =give_task(task_a)%\n')[1][3]==0
assert index_rows('[sr_idle]\non_info={+ready} sr_idle@next %=give_task(task_a) =give_task(task_a)%\n')[1][3]==0
assert index_rows(demo+'on_info2 = {+ready =a_pred} %=give_task(task_a)%\n')[1][3]==0
assert index_rows('[sr_idle]\non_info = {+ready} %=give_task(task_a)%')[1][3]==0
guest=(a/'stock_task_grant_guest.inc').read_text()
order(guest,'lua_getstack','f.currentline!=653','f.currentline!=767','f.currentline==26','zone::local_at(vm,change,"st")','zone::same_field(vm,c,"condlist",condlist)','CSpaceRestrictor','zone_current','"active_section"','"ini_filename"','registered_class<CScriptIniFile>','cop_resource("$game_config$"','authored_row(','"infop_check"','"infop_set"','lua_rawequal(vm,-1,set)','"params"','observe(const Proof&','actual_row(vm','same_claimant(witness->guest,q.guest)','witness->observed.push_back(proof.root)')
order(n,'auto actual=pass->finish','ledger().publish(*actual','observe(*actual)','void arm_guest_flag','current_cursor()','q.flag==flag','rows.size()>=32','void guest_receipts_tick','ledger().consume_exact(it->cursor','stock_quest::events::owner().mark(scope->manager)')
order((a/'typed_stock_native.inc').read_text(),'!gate().finish(receipt,fresh','matched&&expected==*actual','stock_task_grant::arm_guest_flag')
for new in ['stock_task_grant_row.hpp','stock_task_grant_index.hpp','stock_task_grant_guest.inc']:
    assert new in (t/'patch_openxray.py').read_text()
if len(sys.argv)>1:
    with zipfile.ZipFile(private/'configs.zip') as archive: rendered, stats = index.generate(archive)
    assert rendered==(a/'stock_task_grant_index.hpp').read_text()
    assert stats[:3]==(118,94,60)
    assert stats[3]>=60 and stats[4]>=70
    with zipfile.ZipFile(private/'configs.zip') as archive:
        def line_for(path,needle):
            return next(line.decode('cp1251').split(';',1)[0].strip() for line in archive.read(path).splitlines() if needle.encode() in line)
        # Real original grouped scanner grant and finale's native counters
        # are both parsed as ordered action lists without reproducing the
        # proprietary effect rows in our repository.
        grouped=line_for('configs/scripts/jupiter/jup_b32_sr_control.ltx','give_task(jup_b32_task_1)')
        finale=line_for('configs/scripts/evac/pri_a28_sr_control.ltx','give_task(pri_a28_evacuation)')
        group_shape=index.action_list(index.ROW.fullmatch(grouped)[4])
        finale_shape=index.action_list(index.ROW.fullmatch(finale)[4])
        assert len([a for a in group_shape if a[1]=='give_task'])==3
        assert len([a for a in finale_shape if a[1]=='set_counter'])>=2
    with zipfile.ZipFile(private/'scripts.zip') as archive:
        logic=archive.read('scripts/xr_logic.script').decode('cp1251').splitlines()
        assert 'xr_effects[infop.func](actor, npc, infop.params)' in logic[652]
        assert 'pick_section_from_condlist(actor, npc, c.condlist)' in logic[766]
        assert 'function give_task(actor, obj, p)' in lines[1607]
    print('PRIVATE_COP_GUEST_GRANT_INDEX_OK',stats[3],'candidate trigger families;',stats[4],'pinned original rows, not end-to-end quest coverage')
print('GUEST_TASK_ACCEPTANCE_SOURCE_OK authentic flag -> executing native restrictor and authored row -> native active root and Lua owner')


# The additional completion observer is bracketed around the untouched
# stock task update and SetTaskState. It cannot grant tasks or rewards.
order(patch,'completion_begin(this,t,i)','stock_task_party::Scope oxrmp_stock_task','return obj.UpdateState();',
      'SetTaskState(t, state, i);','completion_finish(oxrmp_completion,this,state==eTaskStateCompleted)')
completion_src=(a/'stock_task_completion_source.hpp').read_text()
shape=(a/'stock_task_completion_shape.inc').read_text()
complete=(a/'stock_task_completion_native.inc').read_text()
for evidence in ['values.count("reward_item")','values.count("reward_money")','src::effects(tail)','Condition::squad_exist','unique_satisfied','effect.name==f.name)return {}']:
    assert evidence in completion_src
for evidence in ['"reward_money"','"reward_item"','"condlist"','terminal!=r.terminals.size()','stock_task_completion_predicates::exact_checks','stock_task_shared_effect::exact_shape','"on_complete"',
                 'registered_class<CScriptIniFile>','task_manager.ltx']:
    assert evidence in shape,evidence
order(complete,'completion_owner_live(const PendingCompletion&','completion_live(const PendingCompletion&','d.receive_time==p.received','conditions_live','mounted_task_table',
      'crypto::xr_sha1::calculate','comp::recipe','comp::trigger','exact_script_root','manager_bound_with_completion','pending.push_back')
order(n,'void arm_guest_flag','arm_completion(guest,flag,received)','std::uint64_t completion_begin','p.active.native==task',
      'manager_bound_with_completion','return matched->serial','void completion_finish','pending.erase(one)','finished.phase=QuestPhase::completed',
      'std::count(actual->roots.begin(),actual->roots.end(),finished)!=1','stock_quest::events::owner().mark(manager)')
assert 'SetTaskState(' not in shape+complete+n and 'give_info_portion' not in complete
if len(sys.argv)>1:
    import collections
    candidate_count=collections.Counter();scripted=0;negative=0;alternate=0;conditional_world=0;world_predicates=0;endstage=set()
    def allowed_effect(value):
        if not value:return True
        if not value.startswith('%') or not value.endswith('%'):return False
        rest=value[1:-1];count=0
        while rest:
            if count>=4:return False
            m=re.match(r'([+-][A-Za-z_][A-Za-z0-9_]*|=(?:inc_faction_goodwill_to_actor|dec_faction_goodwill_to_actor|give_treasure|inc_counter|set_squad_goodwill|set_active_task)\([A-Za-z0-9_:]+\)|=jup_b32_pda_check(?=[+-=]|$))',rest)
            if not m:return False
            token=m[0]
            if token.startswith('=') and '(' in token:
                fun,args=token[1:-1].split('(');args=args.split(':')
                if fun.endswith('faction_goodwill_to_actor') and (len(args)!=2 or not args[1].isdigit() or not 0<int(args[1])<=1000):return False
                if fun in ('inc_counter','set_active_task') and len(args)!=1:return False
                if fun=='give_treasure' and not 1<=len(args)<=3:return False
                if fun=='set_squad_goodwill' and (len(args)!=2 or args[1]!='friend'):return False
            rest=rest[len(token):];count+=1
        return True
    def valid_flags(text):
        tokens=re.findall(r'[+-]\w+|[=!]\w+\(\w+\)',text)
        if not tokens or ''.join(tokens)!=text or len(tokens)>8:return False
        for token in tokens:
            if token[0] in '=!' and not re.fullmatch(r'[=!](?:actor_on_level|squad_exist)\([A-Za-z_]\w*\)',token):return False
        names=[token[1:] for token in tokens]
        return len(set(names))==len(names)
    with zipfile.ZipFile(private/'configs.zip') as archive:
        for location in ('zaton','jupiter','pripyat'):
            rows=collections.defaultdict(dict); section=''
            for line in archive.read('configs/misc/tm_'+location+'.ltx').decode('cp1251').splitlines():
                line=line.partition(';')[0].strip()
                if line.startswith('['):section=line.partition(']')[0][1:];continue
                if '=' in line:
                    k,v=line.split('=',1);rows[section][k.strip()]=re.sub(r'\s+','',v)
            for quest,values in rows.items():
                if 'reward_money' in values or 'reward_item' in values:continue
                endings=[v for k,v in values.items() if k.startswith('condlist_') and '}complete' in v]
                if not endings:continue
                checks=[];completion_effects=[];world_effects=[];eligible=True
                for condition_list in endings:
                    branches=condition_list.split(',')
                    if len(branches)>8:eligible=False;break
                    for branch in branches:
                        m=re.fullmatch(r'\{([^{}]+)\}complete(%[^%]*%)?',branch)
                        if not m or not valid_flags(m[1]) or not allowed_effect(m[2] or ''):eligible=False;break
                        checks.append(m[1]);completion_effects.append(m[2] or '')
                    if not eligible:break
                if not eligible or len(checks)>16:continue
                # Check that a completion's own authored effects cannot
                # flip the selected branch during stock's double evaluation.
                names=set(re.findall(r'[+-](\w+)',''.join(checks)))
                if any(names & set(re.findall(r'[+-](\w+)',effect)) for effect in completion_effects):continue
                world=values.get('on_complete','')
                if world:
                    parts=world.split(',')
                    if len(parts)>8:continue
                    for i,branch in enumerate(parts):
                        m=re.fullmatch(r'(?:\{([^{}]+)\})?(%[^%]+%)',branch)
                        if not m or ((not m[1]) and i+1!=len(parts)) or (m[1] and not valid_flags(m[1])) or not allowed_effect(m[2]):
                            eligible=False;break
                        world_effects.append(m[2])
                if not eligible:continue
                candidate_count[location]+=1
                scripted+=int('=' in ''.join(completion_effects+world_effects))
                negative+=int('-' in ''.join(checks))
                alternate+=int(len(checks)>1);conditional_world+=int(len(world_effects)>1 or world.startswith('{'))
                if any('squad_exist(' in entry or 'actor_on_level(' in entry for entry in checks):
                    world_predicates+=1;endstage.add(quest)
    assert sum(candidate_count.values())>=78 and scripted>=20 and negative>=1 and alternate>=7 and conditional_world>=5
    assert {'pri_a18_inspect_monolith','pri_a19_lab_x8_investigation','pas_b400_pripyat'}<=endstage
    with zipfile.ZipFile(private/'scripts.zip') as archive:
        pda=archive.read('scripts/pda.script')
        assert hashlib.sha1(pda).hexdigest()=='e8dbe684e2d50fd83e2c5a64f26c70ca3d3d0415'
        assert b'change_anomalies_names()' in pda.splitlines()[330]
        effects=archive.read('scripts/xr_effects.script').splitlines()
        assert b'jup_b32_pda_check' in effects[209] and b'pda.change_anomalies_names()' in effects[210]
        assert b'set_active_task' in effects[1614] and b'db.actor:get_task' in effects[1616] and b'db.actor:set_active_task' in effects[1618]
    print('PRIVATE_COP_COMPLETION_SOURCE_OK',sum(candidate_count.values()),'no-personal-payout source candidates',dict(candidate_count),
          scripted,'reviewed stock world-action roots;',negative,'roots with a negative flag requirement;',
          alternate,'alternative completion roots;',conditional_world,'conditional world rows;',world_predicates,'shared native predicate roots')
assert 'completion_finish(std::uint64_t serial,CGameTaskManager* manager,bool completed)' in n
assert 'completion_finish(oxrmp_completion,this,t,' not in patch
shared=(a/'stock_task_shared_effect_native.hpp').read_text()
assert 'dec_faction_goodwill_to_actor' in shared and 'cop_cover_callback' in shared and 'cop_resource("$game_scripts$"' in shared
assert 'stock_task_shared_effect::callbacks(matched->source.completion_effects,matched->source.world_effects)' in n
assert 'completion_info()!=matched->removed_snapshot' in n
assert 'completion_owner_live(p,actual->scope,Clock::now())' in n
assert 'comp::unique_satisfied(p.source' in complete and '*selected==p.selected' in complete
predicates=(a/'stock_task_completion_predicates_native.hpp').read_text()
assert 'level_binding::rooted(vm,level,1)' in predicates and 'level_binding::rooted(vm,name,2)' in predicates
assert 'story_id_by_id' in predicates and 'id_by_story_id' in predicates and 'lookup_bound' in predicates
assert 'dynamic_cast<const CSE_ALifeOnlineOfflineGroup*>' in predicates and 'out.sim->objects().object(*id,true)' in predicates
assert 'if(!id||!*id)return {}' in predicates and 'lua_cpcall(vm,inspect,&out)' in predicates
# Included translation-unit fragments must not close their enclosing anonymous namespace.
for name in ('stock_task_grant_guest.inc','stock_task_completion_native.inc','stock_task_completion_shape.inc'):
    raw=(a/name).read_text()
    shaved=re.sub(r"""//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'""",'',raw)
    depth=0
    for char in shaved:
        depth+=int(char=='{')-int(char=='}')
        assert depth>=0,name
    assert depth==0,name

assert 'stock_task_shared_effect::exact_shape(vm,row,r.world_rows[i].effects)' in shape
assert 'jup_b32_pda_check' in shared and 'set_active_task' in shared and 'change_anomalies_names' in shared
assert 'scanner::pda_projection' in shared and 'scanner::scanner_anomaly_predicate' in shared
assert 'inline bool scanner_ready()noexcept' in shared and '!g_pGameLevel||!g_actor||g_actor->ID()!=0' in shared
assert '~Restore(){lua_settop(vm,top);lua_gc(vm,running?LUA_GCRESTART:LUA_GCSTOP,0);}' in shared
assert 'const auto rc=lua_cpcall(vm,scanner_read,&read)' in shared
assert 'stock_script_shape::detail::matches(scratch.vm,*source,"pda.change_anomalies_names()")' in shared
typed=(a/'typed_stock_native.inc').read_text()
order(typed,'source_task_info_before','!gate().finish(receipt,fresh','matched&&expected==*actual','stock_task_grant::arm_guest_flag','stock_task_grant::arm_guest_removal')
print('GUEST_TASK_COMPLETION_SOURCE_OK real canonical UpdateState -> SetTaskState receipt, exact active Lua root; no artificial completion')
