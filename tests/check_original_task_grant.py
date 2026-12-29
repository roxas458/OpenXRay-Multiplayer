#!/usr/bin/env python3
"""Source guard for actual original CoP task_manager grant receipt."""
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
assert index_rows(demo+'on_info2 = {+ready} sr_idle@other %=give_task(task_b)%\n')[1][3]==0
assert index_rows(demo+'on_info2 = {+ready =a_pred} %=give_task(task_a)%\n')[1][3]==0
assert index_rows('[sr_idle]\non_info = {+ready} %=give_task(task_a)%')[1][3]==0
guest=(a/'stock_task_grant_guest.inc').read_text()
order(guest,'lua_getstack','f.currentline!=653','f.currentline!=767','f.currentline==26','zone::local_at(vm,change,"st")','zone::same_field(vm,c,"condlist",condlist)','CSpaceRestrictor','zone_current','"active_section"','"ini_filename"','registered_class<CScriptIniFile>','cop_resource("$game_config$"','authored_row(','"infop_check"','"infop_set"','lua_rawequal(vm,-1,set)','"params"','observe(const Proof&','actual_row(vm','witness->observed=proof.root')
order(n,'auto actual=pass->finish','ledger().publish(*actual','observe(*actual)','void arm_guest_flag','current_cursor()','q.flag==flag','rows.size()>=16','void guest_receipts_tick','consume(it->cursor','proof->root==*it->observed','stock_quest::events::owner().mark(scope->manager)')
order((a/'typed_stock_native.inc').read_text(),'!gate().finish(receipt,fresh','registry_pure_effect(d)','stock_task_grant::arm_guest_flag')
for new in ['stock_task_grant_row.hpp','stock_task_grant_index.hpp','stock_task_grant_guest.inc']:
    assert new in (t/'patch_openxray.py').read_text()
if len(sys.argv)>1:
    with zipfile.ZipFile(private/'configs.zip') as archive: rendered, stats = index.generate(archive)
    assert rendered==(a/'stock_task_grant_index.hpp').read_text()
    assert stats[:3]==(118,94,60)
    with zipfile.ZipFile(private/'scripts.zip') as archive:
        logic=archive.read('scripts/xr_logic.script').decode('cp1251').splitlines()
        assert 'xr_effects[infop.func](actor, npc, infop.params)' in logic[652]
        assert 'pick_section_from_condlist(actor, npc, c.condlist)' in logic[766]
        assert 'function give_task(actor, obj, p)' in lines[1607]
    print('PRIVATE_COP_GUEST_GRANT_INDEX_OK',stats[3],'candidate trigger families;',stats[4],'pinned original rows, not end-to-end quest coverage')
print('GUEST_TASK_ACCEPTANCE_SOURCE_OK authentic flag -> executing native restrictor and authored row -> native active root and Lua owner')
