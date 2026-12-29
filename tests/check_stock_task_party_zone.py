#!/usr/bin/env python3
"""Source-only native dynamic task integration and optional private pin audit."""
import argparse
import hashlib
from pathlib import Path
import sys
import zipfile

ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('engine',type=Path);p.add_argument('--private-input',type=Path);a=p.parse_args()
sys.path.insert(0,str(ROOT/'tools'))
from patch_task_observation import task_observation_edits
from patch_prepared_guest_tasks import manager_edits
r=lambda n:(ROOT/n).read_text()
script=r('adapters/openxray16/stock_task_party_script.hpp')
loader=r('adapters/openxray16/stock_task_party_script_native.hpp')
native=r('adapters/openxray16/stock_task_party_native.hpp')
patch=r('tools/patch_openxray.py')
owner=r('adapters/openxray16/runtime_impl.hpp')
scope=r('adapters/openxray16/stock_task_party_scope.hpp')
manager=a.engine/'src/xrGame/GametaskManager.cpp'
stock=task_observation_edits(a.engine);guest=manager_edits(a.engine,stock)[manager].decode()
assert guest.count('const oxrmp::stock_task_party::Scope oxrmp_stock_task(this,t,i);')==1
assert guest.index('const oxrmp::stock_task_party::Scope')<guest.index('return obj.UpdateState();')<guest.index('SetTaskState(t, state, i);')
assert guest.index('if (m_oxrmp_guest_frontend) return;',guest.index('void CGameTaskManager::UpdateTasks'))<guest.index('const oxrmp::stock_task_party::Scope')
assert 'previous_&&current_->objective==0' in scope and 'current_=previous_' in scope
assert 'stock_task_party::installed_source(caScriptName, caNameSpaceName,' in patch and 'def("oxrmp_task_party_zone"' in patch
assert 'stock_task_party::party_zone(root,id,zone)' in owner
for text in ['matches(objects_pin,source,digest)','insertion=8276','t == nil and k == 0','plain(self.reward_money,0)','plain(self.reward_item,0)',
             "rawget(c,'func')=='actor_in_zone'", "rawget(c,'expected')==true", "rawget(row,'section')=='complete'",'rawget(db.zone_by_name,name)']:
    assert text in script,text
assert 'for(const auto& dependency:dependencies)' in loader and 'FS.update_path(effective,"$game_scripts$","task_objects.script",false)' in loader
# Actual stock root, both original task callbacks, correct Lua call site,
# exact native shape/source, genuine complete remote visitor and any guest.
for text in ['Scope::current()', 'current->task!=task', 'root->GetTaskState()!=eTaskStateInProgress',
             'root->GetObjectivesCount()!=1','root->m_ReceiveTime!=root->m_TimeToComplete', 'root->OXRMP_PassiveFunctorCount(n)!=1',
             'task_manager.task_complete','task_manager.task_fail','rows!=scope.manager->OXRMP_TaskRows()',
             'lua_getstack(vm,depth,&frame)','party_query_line','target->OXRMP_ExistingLuaGameObject()!=script_zone',
             'rule.zone!=cse->name_replace()', 'managed_shelter_native::owned(zone)','guest.ID()!=pose.id','guest.spatial.node_ptr',
             'solved.step!=step','managed_sleep_zone::detail::same_solved_position','visit_zone_party(',
             'visit_managed_sensory_party(inspect)','any=managed_sleep_zone::detail::inside(*target,guest.Position())||any',
             'complete&&!malformed&&visited&&any&&still()']:
    assert text in native,text
for text in ['SetTaskState(', 'GiveGameTaskToActor(', 'OnReceiveInfo(', 'GiveMoney(', 'SetMoney(', 'lua_pcall(', 'luaL_loadbuffer(']:
    assert text not in native,text
# MSVC const-correct native ini witnesses: CScriptIniFile hides the
# const base r_string with a nonconst Lua binding that delegates to the
# exact same CInifile read. All callers precheck section/line existence.
script_ini_h=(a.engine/'src/xrServerEntities/script_ini_file.h').read_text()
script_ini_cpp=(a.engine/'src/xrServerEntities/script_ini_file.cpp').read_text()
core_ini_h=(a.engine/'src/xrCore/xr_ini.h').read_text()
assert 'class CScriptIniFile : public CInifile' in script_ini_h
assert 'LPCSTR r_string(LPCSTR S, LPCSTR L);' in script_ini_h
assert 'pcstr r_string(pcstr S, pcstr L) const;' in core_ini_h
assert 'return inherited::r_string(S, L);' in script_ini_cpp
for path in ('stock_task_completion_shape.inc','stock_task_grant_guest.inc','stock_dynamic_reward_native.hpp'):
    evidence=r('adapters/openxray16/'+path)
    assert 'const CInifile* ini=static_cast<const CScriptIniFile*>' in evidence
    assert 'ini->section_exist' in evidence and 'ini->line_exist' in evidence and 'ini->r_string' in evidence
# Real original source oracle is optional. Only compare hashes/ranges; never
# print, copy or publish the retail files.
if a.private_input:
    with zipfile.ZipFile(a.private_input/'scripts.zip') as archive:
        src=archive.read('scripts/task_objects.script')
        assert len(src)==12607 and hashlib.sha1(src).hexdigest()=='a58d9b40de8c0d6dbcd71a359557671df1554b3b'
        assert src[:8276].count(b'\n')==224 and src[8274:8276]==b'\r\n'
        fallback=script.split('fallback=R"LUA(',1)[1].split(')LUA";',1)[0].encode()
        inserted=src[:8276]+fallback+src[8276:]
        assert b'level.oxrmp_task_party_zone(self.t,self.id,zone)' in inserted.splitlines()[237]
        task=archive.read('scripts/task_manager.script').splitlines()
        assert b'check_task' in task[58] and b'check_task' in task[73]
    with zipfile.ZipFile(a.private_input/'configs.zip') as archive:
        for path,task,zone in [('tm_zaton.ltx','zat_a2_reach_base','zat_a2_sr_noweap'),('tm_jupiter.ltx','zat_b207_depot_reward_task','jup_surge_hide_b207')]:
            raw=archive.read('configs/misc/'+path).decode('cp1251');part=raw.split('['+task+']',1)[1].split('[',1)[0]
            assert '{=actor_in_zone('+zone+')} complete' in part and 'reward_money' not in part and 'reward_item' not in part
print('PASS: exact stock dynamic reach-task original predicate/owner/shape/source guards; no build or runtime execution')
