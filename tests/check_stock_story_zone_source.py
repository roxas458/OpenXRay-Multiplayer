#!/usr/bin/env python3
"""Read-only source/provenance checks for the original Zaton story restrictors."""
from pathlib import Path
import argparse,hashlib,zipfile
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--private-input',type=Path);args=p.parse_args()
r=lambda n:(ROOT/n).read_text()
s=r('adapters/openxray16/stock_story_zone_script.hpp');l=r('adapters/openxray16/stock_task_party_script_native.hpp');n=r('adapters/openxray16/stock_story_zone_native.hpp');patch=r('tools/patch_openxray.py');runtime=r('adapters/openxray16/runtime_impl.hpp')
for want in ['insertion=31200','logic_line=798,logic_begin=720,logic_end=817','matches(logic,source,digest)','source.substr(insertion,5)!=" then"','out.insert(insertion,fallback)',
             " or (level and type(level.oxrmp_story_party_inside)=='function' and level.oxrmp_story_party_inside(npc,actor))",'zat_b22_stalker_cop_place','zat_b38_actor_jump_down']:
 assert want in s,want
for want in ['!std::strcmp(name,"xr_logic")','FS.update_path(effective,"$game_scripts$","xr_logic.script",false)','original_surge_task::cop_resource("$game_scripts$","sr_idle.script",stock_story_zone::idle)',
             'stock_story_zone::adapt(source','std::strcmp(name,"task_objects")']:
 assert want in l,want
for want in ['stock_task_party::detail::owner_ready()&&!party_rollback::native_travel_preflight_blocked()', 'lua_getlocal(vm,&frame,n)', 'frame.currentline!=logic_line',
             'frame.currentline==26&&frame.linedefined==17&&frame.lastlinedefined==29','same_field(vm,st,"logic",list)','plain(vm,condition,2)', 'field(vm,condition,"name","on_actor_inside")',
             'plain(vm,row,3)','flag(vm,row,"infop_check",rule.required)','flag(vm,row,"infop_set",rule.give)','same_field(vm,storage,"sr_idle",st)', 'field(vm,storage,"ini_filename",rule.config)',
             'same_field(vm,storage,"ini",lua_gettop(vm))','path_key(ini->fname())!=path_key(effective)','ini->line_count(rule.start)!=1||ini->line_count(rule.next)!=0',
             'compact(actual)==expected','script_actor!=g_actor->OXRMP_ExistingLuaGameObject()', 'stock_task_party::detail::zone_current(zone,','g_actor->HasInfo(selected->required)', 'story->HasInfo(selected->give)',
             'guest.ID()!=pose.id','guest.spatial.node_ptr','solved.step!=step','managed_sleep_zone::detail::same_solved_position(guest.Position(),pose)',
             'managed_sleep_zone::detail::inside(*target,guest.Position())','visit_zone_party(','visit_managed_sensory_party(inspect)','!complete||malformed||!visited||!any||!still()',
             'cop_cover_callback("xr_logic","pick_section_from_condlist"','cop_cover_callback("xr_logic","switch_to_section"','logic_current(vm,*selected,script_zone,script_actor,id)']:
 assert want in n,want
for forbidden in ['OnReceiveInfo(', 'SetTaskState(', 'GiveGameTaskToActor(', 'lua_pcall(', 'luaL_loadbuffer(', 'SetMoney(']:assert forbidden not in n,forbidden
assert 'def("oxrmp_story_party_inside"' in patch and 'stock_story_zone::party_inside(zone,actor)' in runtime
if args.private_input:
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  source=archive.read('scripts/xr_logic.script');assert hashlib.sha1(source).hexdigest()=='f527796a762a0b8ad857609e2a143c5aa139881b'
  assert source[:31200].count(b'\n')==797 and source[31200:31205]==b' then'
  fallback=s.split('fallback="',1)[1].split('";',1)[0].encode()
  adapted=source[:31200]+fallback+source[31200:];assert adapted.count(b'\n')==source.count(b'\n')
  old=source.splitlines();new=adapted.splitlines();assert old[:797]==new[:797] and old[798:]==new[798:]
  assert b'utils.npc_in_zone(actor, npc)' in new[797] and b'oxrmp_story_party_inside(npc,actor)' in new[797]
  assert hashlib.sha1(archive.read('scripts/sr_idle.script')).hexdigest()=='85399254d3dae2e75139af3ec87f0073f853d2e5'
  assert hashlib.sha1(archive.read('scripts/utils.script')).hexdigest()=='08a13b4160ced7150c29397e33be42dd3a5c03e2'
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  for name,sha,required,give in [('zat_b22_stalker_cop_place','8fa2ead5bfc93a44dea1746bcdaa2a5d70610447','zat_b38_disappearance_stalkers_meet_cop_24h_past_give','zat_b22_stalker_cop_place'),('zat_b38_actor_jump_down','e49bfd37af4de95d7e1de7a33f514ee1c2b9352b','zat_b38_disappearance_stalkers_get_out_from_den_of_the_bloodsucker_give','zat_b38_actor_jump_down')]:
   source=archive.read('configs/scripts/zaton/'+name+'.ltx');assert hashlib.sha1(source).hexdigest()==sha
   data=''.join(source.decode('cp1251').split())
   assert data=='[logic]active=sr_idle@1[sr_idle@1]on_actor_inside={+'+required+'}sr_idle@2%+'+give+'%[sr_idle@2]'
print('PASS: original exact Zaton restrictor state, actual native guest inside, unchanged actor0 stock condlist/transition (source only)')
