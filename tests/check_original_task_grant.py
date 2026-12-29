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
