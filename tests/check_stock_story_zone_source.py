#!/usr/bin/env python3
"""Read-only source/provenance regression for the original shared story restrictors."""
from pathlib import Path
import argparse,hashlib,zipfile,re
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--private-input',type=Path);p.add_argument('--engine',type=Path,default=ROOT/'engines/openxray16');args=p.parse_args()
r=lambda n:(ROOT/n).read_text()
s=r('adapters/openxray16/stock_story_zone_script.hpp');l=r('adapters/openxray16/stock_task_party_script_native.hpp');n=r('adapters/openxray16/stock_story_zone_native.hpp');patch=r('tools/patch_openxray.py');runtime=r('adapters/openxray16/runtime_impl.hpp')
for want in ['insertion=31200','named_insertion=30281','logic_line=798,named_logic_line=782,logic_begin=720,logic_end=817',
             'matches(logic,source,digest)','source.substr(insertion,5)!=" then"','source.substr(named_insertion,5)!=" then"',
             'out.insert(named_exit_insertion,exit_guard);out.insert(named_insertion,fallback)',
             " or (level and type(level.oxrmp_story_party_inside)=='function' and level.oxrmp_story_party_inside(npc,actor))",
             'std::array<Rule,22>', 'zat_b22_stalker_cop_place','zat_b38_actor_jump_down','zat_b20_actor_cross_the_teleport',
             'jup_b202_logic','zat_b33_logic','zat_b22_stalker_medic_identified',
             'std::optional<Descriptor> describe(', 'std::string_view text(compact);Descriptor d;',
             'text.substr(0,n)!=safety.zone','text.substr(0,effect)!=(target_first?std::string_view{}:next)',
             'parse_flags(text.substr(1,n-1),d.required,false)','parse_flags(text,d.give,true)',
             "sign!='+'&&(sign!='-'||effects)",'out.size()>=8','std::string_view(f.name)==token']:
 assert want in s,want
for want in ['!std::strcmp(name,"xr_logic")','FS.update_path(effective,"$game_scripts$","xr_logic.script",false)','original_surge_task::cop_resource("$game_scripts$","sr_idle.script",stock_story_zone::idle)',
             'stock_story_zone::adapt(source','std::strcmp(name,"task_objects")']:
 assert want in l,want
for want in ['stock_task_party::detail::owner_ready()&&!party_rollback::native_travel_preflight_blocked()', 'lua_getlocal(vm,&frame,n)',
             'frame.currentline!=(exit_rule(rule)?(named(rule)?named_exit_logic_line:exit_logic_line):(named(rule)?named_logic_line:logic_line))',
             'frame.currentline==26&&frame.linedefined==17&&frame.lastlinedefined==29',
             'plain(vm,list,rule.lines)','lua_type(vm,index)!=LUA_TNUMBER','same_field(vm,st,"logic",list)',
             'plain(vm,condition,named(rule)?3:2)','field(vm,condition,"name",rule.condition)',
             'lua_rawgeti(vm,list,int(at))','lua_rawequal(vm,-1,condition)','field(vm,condition,"v1",rule.zone)',
             'plain(vm,row,3)','flags(vm,row,"infop_check",result.required)','flags(vm,row,"infop_set",result.give)',
             'plain(vm,lua_gettop(vm),unsigned(expected.size()))','bool(lua_toboolean(vm,-1))!=expected[n].required',
             'raw(vm,db,"zone_by_name")','wrapper(vm,lua_gettop(vm),target)','same_field(vm,storage,"sr_idle",st)',
             'field(vm,storage,"ini_filename",rule.config)','same_field(vm,storage,"ini",lua_gettop(vm))',
             'path_key(ini->fname())!=path_key(effective)','ini->line_count(rule.start)!=rule.lines',
             'describe(rule,actual)','script_actor!=g_actor->OXRMP_ExistingLuaGameObject()','stock_task_party::detail::zone_current(zone,',
             'bool(actor.HasInfo(f.name.c_str()))!=f.required','detail::world_flags(*g_actor,r,observed)','detail::active_source(vm,r)',
             'Level().Objects.net_Find(owner_id)==owner','Level().Objects.net_Find(id)==target',
             'guest.ID()!=pose.id','guest.spatial.node_ptr','solved.step!=step','managed_sleep_zone::detail::same_solved_position(guest.Position(),pose)',
             'managed_sleep_zone::detail::inside(*target,guest.Position())','visit_zone_party(','visit_managed_sensory_party(inspect)','!complete||malformed||!visited||!still()',
             'cop_cover_callback("xr_logic","pick_section_from_condlist"','cop_cover_callback("xr_logic","switch_to_section"',
             'logic_current(vm,*selected,script_zone,script_actor,target->OXRMP_ExistingLuaGameObject(),owner_id,confirmed)']:
 assert want in n,want
for forbidden in ['OnReceiveInfo(', 'SetTaskState(', 'GiveGameTaskToActor(', 'lua_pcall(', 'luaL_loadbuffer(', 'SetMoney(', 'SetPosition(']:
 assert forbidden not in n,forbidden
assert 'def("oxrmp_story_party_inside"' in patch and 'stock_story_zone::party_inside(zone,actor)' in runtime
finale=r('adapters/openxray16/stock_finale_zone_native.hpp')
for want in ['std::array<FinaleAnchor,12>', 'finale_begin=23040,finale_expression=23043','oxrmp_finale==1 or (oxrmp_finale==0 and (',
             'pcall(level.oxrmp_story_party_finale,npc,actor)','result==-1 then return nil end','finale_timer']:
 assert want in s,want
assert 'stock_story_zone::finale_files' in l and 'def("oxrmp_story_party_finale"' in patch and 'stock_finale_zone::party_inside(zone,actor)' in runtime
assert 'const auto epoch=native::connection_epoch();const auto world=native::ground_generation();' in finale
assert 'const auto id=dest->ID(),oid=owner->ID();const auto born=dest->spawn_time(),owner_born=owner->spawn_time();' in finale
assert 'stock_finale_zone_native.hpp' in patch and 'stock_story_party_finale(const CScriptGameObject*,const CScriptGameObject*) noexcept' in r('adapters/openxray16/runtime_api.hpp')
for want in ['original_surge_task::fingerprint(compact)!=anchor.compact_stamp','physical==1','scenario_autosave',
             'stock_task_shared_effect::exact_shape(vm,row,expected.effects)','zone::field(vm,check,"func","actor_in_zone")',
             'f.currentline!=597','f.currentline==44','f.currentline==14','f.currentline==26','f.currentline!=767',
             'zone::same_field(vm,v,"state",pc)','lua_tonumber(vm,time)!=0','zone::same_field(vm,st,"logic",list)',
             'lua_rawequal(vm,src,st)','CInifile* ini=static_cast<const CScriptIniFile*>', 'ini->r_string(selected->start,selected->key)',
             'shape(vm,pc,*rows)','lua_rawequal(vm,-1,infop)','target_binding(vm,*anchor,*dest)',
             'stock_task_party::detail::zone_current(*owner','!remote&&native_guest_host_runtime::runtime().idle()&&native::sync_members().empty()',
             'native_guest_host_runtime::remote_pending::native_owner().visit_zone_party','visit_managed_sensory_party(inspect)',
             'solved.step!=step','all=all&&inside;any=any||inside','!complete||malformed||!visited||!still()',
             'original_row(vm,file,script_owner,script_actor,oid)!=anchor','meta::finale_files[file].all?all:any)?1:2']:
 assert want in finale,want
for forbidden in ['SetTaskState(', 'OnReceiveInfo(', 'GiveGameTaskToActor(', 'lua_pcall(', 'SetMoney(', 'SetPosition(', 'luaL_loadbuffer(', 'create_cutscene_actor_with_weapon(']:
 assert forbidden not in finale,forbidden

# Original native monster binder transitions. No general actor substitution;
# all source metadata must bind real mob_walker/home condition rows.
assert 'std::array<MonsterAnchor,133> monster_anchors' in s
assert 'monster_distance_insertion=28056' in s and 'monster_zone_insertion=23094' in s
assert 'monster_named' in s and 'monster_mob_jump' in s and 'dist_to_actor_le' in s
assert "type(npc)=='userdata' and type(actor)=='userdata'" in s and 'pcall(level.oxrmp_story_party_inside,npc,actor)' in s
for want in ['matches_monster_stack','frame.currentline!=60','frame.linedefined!=40','frame.lastlinedefined!=133',
    'monster_source_current','monster_ini','monster_condlist','monster_kind_current','HostAgentSource::bind(*g_actor)',
    'scripted_monster_party','managed_sleep_zone::detail::inside(*target,guest.Position())',
    'guest.Position().distance_to(monster.Position())<=observed->distance','physics_world()->StepsNum()==step']:
 assert want in n,want
memo=n[n.index('struct MonsterPinFrame'):n.index('inline bool monster_source_pins')]
assert 'inline thread_local MonsterPinFrame' in memo and 'Device.dwFrame' in memo
assert 'native::connection_epoch()' in memo and 'native::ground_generation()' in memo and 'native_load_serial()' in memo
assert 'FS.m_Flags.test(CLocatorAPI::flNeedRescan)' in memo
assert 'cop_cover_callback(' not in memo and 'CGameObject' not in memo and 'CSE_Abstract' not in memo
assert 'monster_mounted_pins(match)&&' in n
assert 'memo.filesystem!=xr_FS.get()' in memo and 'memo.filesystem=xr_FS.get();' in memo

assert 'std::array<MonsterSection,131> monster_sections' in s
assert 'monster_section_current(*ini,rule.file,rule.start)' in n
assert 'monster_section_current(*ini,rule.file,branch.next)' in n
check=n[n.index('inline bool monster_section_current'):n.index('inline std::optional<MonsterDescriptor> monster_ini')]
assert 'ini.r_line(' in check and 'original_surge_task::fingerprint' in check
assert 'previous.compare(key)>=0' in check and "canonical.push_back('\\0')" in check

assert 'std::array<std::optional<bool>,monster_files.size()> files' in n
assert 'field(vm,storage,"ini_filename",file->config)' in n
assert 'monster_named_line' in n and 'frame.currentline==monster_named_line' in n
assert 'monster_mob_jump' in n and '"dist_to_actor_le","xr_conditions.script",102,108' in n
for actual in ('CTushkano','CBurer','CSnork','CChimera','CPseudoGigant','CController','CAI_Dog'):assert 'typeid('+actual+')' in n,actual
# Pinned APIs must be directly usable through the read-only native witness.
# Default checkout is materialized by the main static audit. A source-only
# isolated clone can pass an explicit --engine path.
engine=args.engine/'src'
if (engine/'xrCore/xr_ini.h').is_file():
 locator=(engine/'xrCore/LocatorAPI.h').read_text(encoding="utf-8-sig")
 assert 'extern XRCORE_API xr_unique_ptr<CLocatorAPI> xr_FS;' in locator
 header=(engine/'xrCore/xr_ini.h').read_text(encoding="utf-8-sig")
 assert 'bool r_line(pcstr S, int L, pcstr* N, pcstr* V) const;' in header
 ini_cpp=(engine/'xrCore/xr_ini.cpp').read_text(encoding="utf-8-sig")
 assert '*N = I->first.c_str();' in ini_cpp and '*V = I->second.c_str();' in ini_cpp
 ids=(engine/'xrServerEntities/clsid_game.h').read_text(encoding="utf-8-sig")
 for name,subdir,header,ident in (
   ('CTushkano','tushkano','tushkano.h','TUSHKANO'),('CBurer','burer','burer.h','BURER'),
   ('CSnork','snork','snork.h','SNORK'),('CChimera','chimera','chimera.h','CHIMERA'),
   ('CPseudoGigant','pseudogigant','pseudo_gigant.h','GIANT'),('CController','controller','controller.h','CONTROLLER'),
   ('CAI_Dog','dog','dog.h','DOG_RED')):
  native=(engine/'xrGame/ai/monsters'/subdir/header).read_text(encoding="utf-8-sig")
  assert re.search(r'class\s+'+name+r'\s*:\s*public CBaseMonster',native),name
  assert 'CLSID_AI_'+ident in ids
  assert '#include "ai/monsters/'+subdir+'/'+header+'"' in n
 objects=(engine/'xrGame/alife_object_registry_inline.h').read_text(encoding="utf-8-sig")
 assert 'CALifeObjectRegistry::object(const ALife::_OBJECT_ID& id, bool no_assert) const' in objects
# Every admitted rule is an explicit current-state contract, not all uses
# of the same zone or a predicate rewritten globally.
rows=[
 *[('jupiter/jup_b203_sr_zombied','sr_idle@'+src,'on_actor_in_zone','jup_b203_zombied_restr_'+str(n),1,'sr_idle@'+dst,
    '-jup_b203_damaged_room_'+str(n),'+jup_b203_damaged_room_'+str(n)) for n,src,dst in [(1,'start','one'),(2,'one','nil')]],
 ('zaton/zat_b22_stalker_cop_place','sr_idle@1','on_actor_inside','',1,'sr_idle@2',
  '+zat_b38_disappearance_stalkers_meet_cop_24h_past_give','+zat_b22_stalker_cop_place'),
 ('zaton/zat_b38_actor_jump_down','sr_idle@1','on_actor_inside','',1,'sr_idle@2',
  '+zat_b38_disappearance_stalkers_get_out_from_den_of_the_bloodsucker_give','+zat_b38_actor_jump_down'),
 ('zaton/zat_b20_actor_cross_the_teleport','sr_idle@start','on_actor_inside','',1,'sr_idle@nil','','+zat_b20_plateau_way_done'),
 ('jupiter/jup_b202_logic','sr_idle@jup_b202_wait_for_actor','on_actor_inside','',5,'',
  '-jup_b202_actor_find_snag+jup_b202_actor_items_stolen','+jup_b202_actor_find_snag'),
 ('zaton/zat_b33_logic','sr_idle@zat_b33_pic_habar','on_actor_in_zone2','zat_b33_logic',3,'','-zat_b33_actor_go_down','+zat_b33_actor_go_down'),
 *[('zaton/zat_b22_logic','sr_idle@'+str(state),'on_actor_in_zone','zat_b22_stalker_medic_identified',count,'sr_idle@6','',
    '+zat_b38_disappearance_stalkers_deal_with_medic_give+zat_b22_stalker_vampire' if state!=5 else
    '+zat_b22_stalker_vampire+zat_b38_disappearance_stalkers_deal_with_medic_give') for state,count in [(2,3),(3,2),(4,2),(5,1)]]
]
if args.private_input:
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  source=archive.read('scripts/xr_logic.script');assert hashlib.sha1(source).hexdigest()=='f527796a762a0b8ad857609e2a143c5aa139881b'
  for offset,line in [(31200,798),(30281,782),(28056,743),(23094,597)]:assert source[:offset].count(b'\n')==line-1 and source[offset:offset+5]==b' then'
  fallback=s.split('fallback="',1)[1].split('";',1)[0].encode()
  guard=s.split('exit_guard="',1)[1].split('";',1)[0].encode()
  adapted=source[:31433]+guard+source[31433:]
  adapted=adapted[:31200]+fallback+adapted[31200:]
  adapted=adapted[:30509]+guard+adapted[30509:]
  adapted=adapted[:30281]+fallback+adapted[30281:]
  adapted=adapted[:28056]+fallback+adapted[28056:]
  zone_fallback=re.search(r'monster_zone_fallback="([^"]*)"',s)[1].replace(r'\"','"').encode()
  adapted=adapted[:23094]+zone_fallback+b") )"+adapted[23094:]
  prefix=s.split('finale_prefix="',1)[1].split('";',1)[0].encode()
  exp=s.split('finale_expression_prefix="',1)[1].split('";',1)[0].encode()
  adapted=adapted[:23043]+exp+adapted[23043:]
  adapted=adapted[:23040]+prefix+adapted[23040:]
  old=source.splitlines();new=adapted.splitlines();assert len(old)==len(new)
  assert [i+1 for i,(before,after) in enumerate(zip(old,new)) if before!=after]==[597,743,782,786,798,803]
  assert b'pcall(level.oxrmp_story_party_finale,npc,actor)' in new[596] and b'result==-1 then return nil end' in new[596] and b'oxrmp_finale==1 or (oxrmp_finale==0 and (' in new[596]
  assert b'utils.npc_in_zone(actor, db.zone_by_name[c.v1])' in new[781] and b'oxrmp_story_party_inside(npc,actor)' in new[781]
  assert b'utils.npc_in_zone(actor, npc)' in new[797] and b'oxrmp_story_party_inside(npc,actor)' in new[797]
  assert hashlib.sha1(archive.read('scripts/sr_idle.script')).hexdigest()=='85399254d3dae2e75139af3ec87f0073f853d2e5'
  assert hashlib.sha1(archive.read('scripts/utils.script')).hexdigest()=='08a13b4160ced7150c29397e33be42dd3a5c03e2'
  timer=archive.read('scripts/sr_timer.script')
  assert hashlib.sha1(timer).hexdigest()=='3ad7652c8fe2f4aad0c512278c4d79ed794a562b'
  assert b'pick_section_from_condlist(db.actor, self.object, v.state)' in timer.splitlines()[43]
  assert b'try_switch_to_another_section(self.object, self.st, actor)' in timer.splitlines()[13]
  assert b'utils.npc_in_zone(db.actor, zone)' in archive.read('scripts/xr_conditions.script').splitlines()[191]

 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  # Exact original two late Pripyat owner configurations. All twelve
  # actor_in_zone checks (including stock timer deadline) are as authored;
  # no retail text is copied, only identifiers and source hashes.
  pins=[('pri_a28_sr_evac',True),('pri_a28_sr_control',False)]
  anchors=re.findall(r'\{([01]),"([^"]+)","(on_[^"]+)","(pri_a28_[^"]+)",(\d+),(\d+),UINT64_C\((0x[0-9a-f]+)\)\}',s)
  assert len(anchors)==12
  def stamp(blob):
   h=0xcbf29ce484222325
   for c in blob:h=((h^c)*1099511628211)&0xffffffffffffffff
   return h
  actual=set()
  for file,(name,all_party) in enumerate(pins):
   source=archive.read('configs/scripts/evac/'+name+'.ltx')
   assert '{{'+','.join(f'0x{x:02x}' for x in hashlib.sha1(source).digest())+'}}' in s and f'0x{stamp(source):x}' in s
   entries={};section=None
   for line in source.decode('cp1251').splitlines():
    line=line.split(';',1)[0].strip()
    if not line:continue
    if line.startswith('['):section=line[1:-1];entries[section]={};continue
    key,val=line.split('=',1);entries[section][key.strip()]=''.join(val.split())
   for section,fields in entries.items():
    for key,val in fields.items():
     match=re.search(r'[!=]actor_in_zone\(([^)]+)\)',val)
     if not match:continue
     logic_count=sum(k.startswith(('on_info','on_game_timer','on_signal')) for k in fields)
     actual.add((str(file),section,key,match[1],str(len(fields)),str(logic_count),f'0x{stamp(val.encode()):x}'))
   assert f'"{name}"' in s and ('},true}' if all_party else '},false}') in s
  assert actual==set(anchors),(actual,set(anchors))
  assert ('0','sr_timer@got_one_minute','on_value','pri_a28_scene_end_zone','5','2','0x9388238e458a131e') in actual
  total={'inside':0,'in_zone':0}
  pattern=re.compile(r'^on_actor_(inside|in_zone)\d*\s*=')
  for path in archive.namelist():
   if not path.startswith('configs/scripts/') or not path.endswith('.ltx'):continue
   for line in archive.read(path).decode('cp1251').splitlines():
    match=pattern.match(line.split(';',1)[0].strip())
    if match:total[match[1]]+=1
  assert total=={'inside':35,'in_zone':125},total
  for path,state,condition,zone,count,next_,checks,sets in rows:
   level,owner=path.split('/')
   rel='scripts\\\\'+level+'\\\\'+owner+'.ltx'
   target=zone or owner
   anchor='"'+level+'","'+owner+'","'+target+'","'+rel+'","'+condition+'","'+state+'","'+next_+'",'+str(count)+','
   assert anchor in s,anchor
   source=archive.read('configs/scripts/'+path+'.ltx')
   actual_hash=hashlib.sha1(source).digest();stamp=0xcbf29ce484222325
   for byte in source:stamp=((stamp^byte)*1099511628211)&((1<<64)-1)
   assert '{{'+','.join(f'0x{x:02x}' for x in actual_hash)+'}}' in s and f'0x{stamp:x}' in s,path
   entries={};section=None
   for line in source.decode('cp1251').splitlines():
    line=line.split(';',1)[0].strip()
    if not line:continue
    match=re.match(r'\[(.*?)\]',line)
    if match:section=match[1];entries[section]={}
    else:
     key,value=line.split('=',1);entries[section][key.strip()]=''.join(value.split())
   value=(zone+'|' if zone else '')+('{'+checks+'}' if checks else '')+next_+'%'+sets+'%'
   if path=='jupiter/jup_b203_sr_zombied': value=zone+'|'+next_+'{'+checks+'}%'+sets+'%'
   assert len(entries[state])==count and entries[state][condition]==value,(path,state)
   assert not next_ or next_ in entries
# Independently find all completely single-action original encounter rows.
# Mixed UI/timer/teleport rows are not admitted. No retail data is copied.
if args.private_input:
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  found=set()
  for path in archive.namelist():
   if not path.startswith('configs/scripts/') or not path.endswith('.ltx'):continue
   raw=archive.read(path);parts=path.split('/')
   if len(parts)!=4:continue
   sections={};group=None
   for line in raw.decode('cp1251').splitlines():
    line=line.split(';',1)[0].strip()
    if line.startswith('['):group=line[1:].split(']',1)[0];sections.setdefault(group,{})
    elif group and '=' in line:
     key,val=line.split('=',1);sections[group][key.strip()]=val.strip()
   for section,entries in sections.items():
    for key,val in entries.items():
     if not re.fullmatch(r'on_actor_(inside|in_zone)\d*',key):continue
     m=re.fullmatch(r'(?:(\w+)\s*\|\s*)?(?:\{([^}]*)\}\s*)?(sr_idle@\w+)?\s*%\+(\w+)\s+=create_squad\((\w+):(\w+)\)%',val)
     if not m:continue
     zone,checks,nxt,latch,sq,smart=m.groups();lvl=parts[2];owner=parts[3][:-4]
     fields=[lvl,owner,zone or owner,'scripts'+chr(92)*2+lvl+chr(92)*2+parts[3],key,section,nxt or '']
     anchor='{'+','.join('"'+x+'"' for x in fields)+','+str(len(entries))+',zone_'+lvl+',{"'+latch+'","'+sq+'","'+smart+'"}}'
     assert anchor in s,anchor
     assert nxt in sections if nxt else ('-'+latch) in checks.split()
     descr=archive.read('configs/misc/squad_descr_'+lvl+'.ltx')
     frame=descr.decode('cp1251').split('['+sq+']:online_offline_group',1)[1].split('[',1)[0].splitlines()
     spec=dict(tuple(v.strip() for v in x.split(';')[0].split('=',1)) for x in frame if '=' in x.split(';')[0])
     digest=0xcbf29ce484222325
     for byte in ','.join(v.strip() for v in spec['npc'].split(',')).encode('ascii'):
      digest=(digest^byte)*1099511628211&((1<<64)-1)
     assert '{"'+sq+'","'+spec['spawn_point']+'","'+spec['faction']+'",UINT64_C('+hex(digest)+')}' in s,sq
     for data in (raw,descr):
      hh='{{'+','.join(f'0x{x:02x}' for x in hashlib.sha1(data).digest())+'}}'
      assert hh in s
     found.add((lvl,section,key))
  assert len(found)==11 and {k[0] for k in found}=={'zaton','pripyat','labx8'},found
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  for name,spans in [('xr_effects',[(1422,1457,'function create_squad(')]),
      ('story_objects',[(80,85,'function get_story_objects_registry(')]),
      ('sim_board',[(427,432,'function get_sim_board('),(222,243,'function sim_board:create_squad('),
       (259,295,'function sim_board:assign_squad_to_smart('),(321,344,'function sim_board:enter_smart('),
       (347,383,'function sim_board:setup_squad_and_group(')])]:
   lines=archive.read('scripts/'+name+'.script').decode('cp1251').splitlines()
   for lo,hi,prefix in spans:assert lines[lo-1].startswith(prefix) and lines[hi-1].strip()=='end',(name,lo,hi)
for evidence in ['spawn_effects_current(vm,row,rule.spawn)','plain(vm,fn,3)','field(vm,fn,"func","create_squad")',
    'text(vm,-2,spawn.squad)&&text(vm,-1,spawn.smart)','actor.HasInfo(rule.spawn.latch)',
    'obj->get_instance(registered_class<CSE_ALifeSmartZone>::id)','object==smart','!registered||smart->ID==UINT16_MAX',
    'same_field(vm,lua_gettop(vm),"smrt",smart_obj)','raw_nil(vm,lua_gettop(vm),sq)','text(vm,-1,sq)',
    'detail::spawn_ready(vm,*selected)&&still()','path=ai().patrol_paths().path(patrol,true)','path?path->vertex(0):nullptr','!members_ready(sq,patrol)','stamp!=expected->list','!pSettings->section_exist(entry.c_str())']:
 assert evidence in n,evidence
assert 'lua_call(' not in n and 'alife().create(' not in n
if args.private_input:
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  found=set();state_rows={}
  files=[('jupiter/jup_b205_evil_tushkano',0),('pripyat/pri_b303_burer_01',1),
         ('jupiter/jup_b203_tushkano_room_1',0),('jupiter/jup_b203_tushkano_room_2',0),('jupiter/jup_b203_tushkano_room_3',0),
         ('jupiter/jup_b205_burer',1),('jupiter/jup_b212_chimera_logic',3),('labx8/lx8_snork_1_jump',2),
         ('labx8/lx8_snork_2_jump',2),('labx8/lx8_snork_down',2),('labx8/lx8_tushkano_1',0),('pripyat/pri_b301_monsters',2),
         ('underpass/pas_b400_elevator_monsters',2),('underpass/pas_b400_track_monsters',2),('underpass/pas_b400_tunnel_monsters',2),
         ('zaton/zat_a23_giant',4),('zaton/zat_b18_dog_noah',6),('zaton/zat_b33_snork_jump',2),('zaton/zat_b42_controller',5)]
  assert len(files)==19 and 'std::array<MonsterFile,19>' in s
  for file_index,(rel,kind) in enumerate(files):
   data=archive.read('configs/scripts/'+rel+'.ltx')
   section_own={};parents={};group=None
   for line in data.decode('cp1251').splitlines():
    line=line.split(';',1)[0].strip()
    if line.startswith('['):
     group,tail=line[1:].split(']',1);section_own.setdefault(group,{})
     parents[group]=tail[1:].split(',') if tail.startswith(':') else []
    elif group and '=' in line:
     key,val=line.split('=',1);section_own[group][key.strip()]=''.join(val.split())
   def merged(name,trail=()):
    assert name not in trail,name
    entries={}
    for parent in parents[name]:entries.update(merged(parent.strip(),trail+(name,)))
    entries.update(section_own[name]);return entries
   sections={name:merged(name) for name in section_own}
   level=rel.split('/')[0] if not rel.startswith('underpass/') else 'jupiter_underground'
   hash_text='{{'+','.join(f'0x{x:02x}' for x in hashlib.sha1(data).digest())+'}}'
   assert '{"'+level+'","scripts'+chr(92)*2+rel.replace('/',chr(92)*2)+'.ltx",'+str(kind)+',{'+str(len(data))+','+hash_text in s,rel
   for section,entries in sections.items():
    if not section.startswith(('mob_walker@','mob_home@')):continue
    logic_count=sum(bool(re.fullmatch(r'on_(actor_dist_(?:le|ge)(?:_nvis)?|signal|info|timer|game_timer|actor_(?:not_)?in_zone|actor_inside|actor_outside|npc_(?:not_)?in_zone)\d*',key)) for key in entries)
    for key,value in entries.items():
     if not (re.fullmatch(r'on_actor_dist_le_nvis\d*',key) and re.fullmatch(r'\d+\|mob_(?:home|walker|jump)@\w+',value) or
             re.fullmatch(r'on_actor_in_zone\d*',key) and re.fullmatch(r'\w+\|mob_(?:walker|home|jump)@\w+',value) or
             re.fullmatch(r'on_info\d*',key) and re.fullmatch(r'(?:\{(?:(?:[=!]actor_in_zone\(\w+\)|[=!]dist_to_actor_le\(\d+\))){1,2}\}mob_(?:walker|home|jump)@\w+,?){1,2}',value)):continue
     stamp=0xcbf29ce484222325
     for byte in value.encode('ascii'):stamp=(stamp^byte)*1099511628211&((1<<64)-1)
     anchor='{'+str(file_index)+',"'+section+'","'+key+'",'+str(len(entries))+','+str(logic_count)+',UINT64_C('+hex(stamp)+')}'
     assert anchor in s,anchor
     found.add((file_index,section,key))
     state_rows[(file_index,section)]=sections[section]
     for target in re.findall(r'mob_(?:home|walker|jump)@\w+',value):
      state_rows[(file_index,target)]=sections[target]
  assert len(found)==133,found
  assert len(state_rows)==131,len(state_rows)
  for (file_index,section),entries in state_rows.items():
   canonical=b''.join(key.encode('ascii')+b'\0'+entries[key].encode('ascii')+b'\0' for key in sorted(entries))
   stamp=0xcbf29ce484222325
   for byte in canonical:stamp=(stamp^byte)*1099511628211&((1<<64)-1)
   anchor='{'+str(file_index)+',"'+section+'",'+str(len(entries))+',UINT64_C('+hex(stamp)+')}'
   assert anchor in s,anchor
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  for script in ('bind_monster','mob_walker','mob_home','mob_jump'):
   data=archive.read('scripts/'+script+'.script')
   pin=re.search(r'monster_'+script+r'\{(\d+),\{\{([^}]*)\}\},UINT64_C\((0x[0-9a-f]+)\)\}',s);assert pin,script
   assert int(pin[1])==len(data) and bytes(int(c,16) for c in pin[2].split(','))==hashlib.sha1(data).digest()
   stamp=0xcbf29ce484222325
   for byte in data:stamp=(stamp^byte)*1099511628211&((1<<64)-1)
   assert int(pin[3],16)==stamp
  binder=archive.read('scripts/bind_monster.script').decode('cp1251').splitlines()
  assert binder[39].startswith('function generic_object_binder:update(') and 'xr_logic.try_switch_to_another_section(self.object, st[st.active_scheme], db.actor)' in binder[59] and binder[132]=='end'
  logic=archive.read('scripts/xr_logic.script').decode('cp1251').splitlines()
  assert 'distance_between(actor, npc) <= c.v1 then' in logic[742]
  assert 'xr_conditions[infop.func](actor, npc, infop.params) then' in logic[596]
  assert 'on_actor_dist_le_nvis' in logic[741]
  assert 'pick_section_from_condlist(actor, npc, c.condlist)' in logic[766]
  assert 'if not infop.expected then' in logic[597]
  conditions=archive.read('scripts/xr_conditions.script').decode('cp1251').splitlines()
  assert conditions[189].startswith('function actor_in_zone(') and 'utils.npc_in_zone(db.actor, zone)' in conditions[191]
  assert conditions[101].startswith('function dist_to_actor_le(') and 'npc:position():distance_to_sqr(actor:position()) <= d * d' in conditions[106]
  assert 't.v1 = tonumber(par[1])' in logic[1006] and 't.v1 = par[1]' in logic[1026]
  assert 'st.ini_filename = actual_ini_filename' in logic[191]
  classes=archive.read('scripts/class_registrator.script').decode('cp1251')
  for row in (('CTushkano','SM_TUSHK','tushkano_s'),('CBurer','SM_BURER','burer_s'),('CSnork','SM_SNORK','snork_s'),
              ('CChimera','SM_CHIMS','chimera_s'),('CPseudoGigant','SM_GIANT','gigant_s'),('CController','SM_CONTR','controller_s'),('CAI_Dog','SM_DOG_S','dog_s')):
   assert any(all(part in line for part in row) and 'se_monster.se_monster' in line for line in classes.splitlines())
  print('133 original pinned monster warning-zone/approach/return transitions; stock binder only')
# Reference parser checks the allowed descriptor shape. The actual engine
# still independently binds the current stock Lua row, not this oracle.
def parse_descriptor(text,zone,next_):
 text=''.join(text.split())
 if zone:
  if not text.startswith(zone+'|'):return None
  text=text[len(zone)+1:]
 if next_ and text.startswith(next_+'{'):
  end=text.find('}')
  if end<0 or text[end+1:end+2]!='%':return None
  text=text[len(next_):end+1]+next_+text[end+1:]
 match=re.fullmatch(r'(?:\{([+-][A-Za-z0-9_]+(?:[+-][A-Za-z0-9_]+)*)\})?([^%]*)%([+][A-Za-z0-9_]+(?:[+][A-Za-z0-9_]+)*)%',text)
 if not match or match[2]!=next_:return None
 out=[]
 for fields in (match[1] or '',match[3]):
  flags=re.findall(r'([+-])([A-Za-z0-9_]+)',fields)
  if len(flags)>8 or len({name for sign,name in flags})!=len(flags) or any(len(name)>128 for sign,name in flags):return None
  out.append(flags)
 return tuple(out)
assert parse_descriptor('zone | {-notyet +ready} sr_idle@next %+shared%', 'zone','sr_idle@next')==([('-', 'notyet'),('+','ready')],[('+','shared')])
assert parse_descriptor('zone | sr_idle@next {-a} %+a%','zone','sr_idle@next')==([('-', 'a')],[('+','a')])
assert parse_descriptor('sr_idle@next {-a}sr_idle@next %+a%','','sr_idle@next') is None
assert parse_descriptor('sr_idle@next {=f()} %+a%','','sr_idle@next') is None
assert parse_descriptor('{+a} %+b%', '', '')==([('+','a')],[('+','b')])
for text in ['{=actor_has_item(x)} %+b%', '%=teleport_actor(x)%','%+a -b%','%+a +a%','%+a%, %+b%', '%~20%', '%+a% trailing']:
 assert parse_descriptor(text,'','') is None,text
assert parse_descriptor('other | %+ok%', 'zone','') is None
# Shared world prerequisite evaluation; no other actor-owned effect may be
# synthesized or triggered from the observer. The stock execution is unchanged.
def admissible(checks,effects,next_,flags,guest_inside,all_current):
 return all_current and guest_inside and all((v[1:] in flags)==(v[0]=='+') for v in checks) and (bool(next_) or any((v[1:] in flags)!=(v[0]=='+') for v in effects))
assert admissible(['+stolen','-found'],['+found'],'',{'stolen'},True,True)
assert not admissible(['+stolen','-found'],['+found'],'',{'stolen','found'},True,True)
assert not admissible(['+stolen'],['+found'],'',set(),True,True)
assert not admissible([],['+progress'],'next',set(),True,False)
print('PASS: 22 original source-state triggers: 11 flags-only rows and 11 exact latched stock squad actions, current native guest cohort (source only)')

# Actual original CAI_Stalker motivation-binder active walker route.
stalker=r('adapters/openxray16/stock_story_stalker_data.inc')
assert 'std::array<MonsterFile,9> stalker_files' in stalker
assert 'std::array<MonsterAnchor,101> stalker_anchors' in stalker
assert 'std::array<MonsterSection,165> stalker_sections' in stalker
for want in ['#include "stock_story_stalker_data.inc"','stalker_rule','encounter_file','stalker_next']:
 assert want in s,want
for want in ['frame.currentline!=579','frame.linedefined!=547','frame.lastlinedefined!=585',
 'frame.currentline!=366','frame.linedefined!=354','frame.lastlinedefined!=469',
 'stalker_anchors','stalker_sections','local_at(vm,frames->update,"object")',
 'local_at(vm,frames->update,"st")','local_at(vm,frames->update,"switched")',
 'local_at(vm,frames->binder,"object")','typeid(npc)==typeid(CAI_Stalker)',
 'g_object_factory->OXRMP_MatchesScriptPair','"CAI_Stalker","se_stalker.se_stalker","script_stalker"',
 'stalker_xr_motivator','stalker_xr_walker','stalker_se_stalker',
 'stalker_underpass_general','cop_cover_callback("xr_walker","set_scheme","xr_walker.script",171,202)',
 'cop_cover_callback("xr_motivator","update_logic","xr_motivator.script",547,585)',
 'dynamic_cast<CAI_Stalker*>(&script_zone->object())',
 'source->birth(monster,stalker)','again->birth(monster,stalker)==birth']:
 assert want in n,want
# Reconstruct all explicitly reviewed route metadata from the actual
# original mounted sources, not a copied generated list. Every admitted
# row is pure presence→walker, with one destination even for alternatives.
if args.private_input:
 paths=('evac/pri_a28_arch_zombied','evac/pri_a28_base_zombied','evac/pri_a28_shop_zombied',
        'jupiter/jup_b47_merc','pripyat/pri_b306_logic','underpass/pas_b400_elevator',
        'underpass/pas_b400_track','underpass/pas_b400_way','zaton/zat_b104_zombied_logic')
 def stamp(blob):
  v=0xcbf29ce484222325
  for b in blob:v=(v^b)*1099511628211&0xffffffffffffffff
  return v
 def pin(blob):
  return '{'+str(len(blob))+',{{'+','.join(f'0x{x:02x}' for x in hashlib.sha1(blob).digest())+'}},UINT64_C(0x'+f'{stamp(blob):016x}'+')}'
 def all_sections(source,own,parents):
  active=None
  for line in source.decode('cp1251').splitlines():
   line=line.split(';',1)[0].strip()
   if not line or line.startswith('#'):continue
   if line.startswith('['):
    active,tail=line[1:].split(']',1)
    own.setdefault(active,{})
    parents[active]=[x.strip() for x in tail[1:].split(',')] if tail.startswith(':') else []
   elif active and '=' in line:
    key,value=line.split('=',1);own[active][key.strip()]=''.join(value.split())
 def merged(name,own,parents,trail=()):
  assert name not in trail,name
  out={}
  for parent in parents[name]:out.update(merged(parent,own,parents,trail+(name,)))
  out.update(own[name]);return out
 expected_anchors=set();expected_sections=set()
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  parent=archive.read('configs/scripts/underpass/pas_b400_general.ltx')
  assert 'Pin stalker_underpass_general'+pin(parent) in stalker
  for i,rel in enumerate(paths):
   raw=archive.read('configs/scripts/'+rel+'.ltx')
   level='jupiter_underground' if rel.startswith('underpass/') else 'pripyat' if rel.startswith('evac/') else rel.split('/')[0]
   assert '{"'+level+'","scripts'+chr(92)*2+rel.replace('/',chr(92)*2)+'.ltx",7,'+pin(raw)+'}' in stalker
   own={};parents={}
   if rel.startswith('underpass/'):
    assert raw.decode('cp1251').splitlines()[0]=='#include "pas_b400_general.ltx"'
    all_sections(parent,own,parents)
   all_sections(raw,own,parents)
   touched=set()
   for section in own:
    if not section.startswith('walker@') or section.endswith('_def'):continue
    values=merged(section,own,parents)
    logic=sum(bool(re.fullmatch(r'on_(actor_dist_(?:le|ge)(?:_nvis)?|signal|info|timer|game_timer|actor_(?:not_)?in_zone|actor_inside|actor_outside|npc_(?:not_)?in_zone)\d*',key)) for key in values)
    for key,value in values.items():
     if not (re.fullmatch(r'on_actor_dist_le_nvis\d*',key) and re.fullmatch(r'\d+\|walker@\w+',value) or
             re.fullmatch(r'on_actor_in_zone\d*',key) and re.fullmatch(r'\w+\|walker@\w+',value) or
             re.fullmatch(r'on_info\d*',key) and re.fullmatch(r'(?:\{(?:(?:[=!]actor_in_zone\(\w+\)|[=!]dist_to_actor_le\(\d+\))){1,2}\}walker@\w+,?){1,2}',value)):continue
     dst=re.findall(r'walker@\w+',value)
     if len(set(dst))!=1 or any(int(v)>16 for v in re.findall(r'dist_to_actor_le\((\d+)\)',value)):continue
     expected_anchors.add((str(i),section,key,str(len(values)),str(logic),f'0x{stamp(value.encode("ascii")):016x}'))
     touched.update([section,dst[0]])
   for section in touched:
    values=merged(section,own,parents)
    # No quoted values/empty fields, exactly matching pinned native
    # r_line canonical ordering and its original whitespace handling.
    assert 0<len(values)<=24 and all(v and '"' not in v and len(v)<=1024 for v in values.values()),section
    canonical=b''.join(k.encode('ascii')+b'\0'+values[k].encode('ascii')+b'\0' for k in sorted(values))
    assert len(canonical)<=8192
    expected_sections.add((str(i),section,str(len(values)),f'0x{stamp(canonical):016x}'))
  actual_anchors=set(re.findall(r'\{monster_files\.size\(\)\+(\d+),"([^"]+)","([^"]+)",(\d+),(\d+),UINT64_C\((0x[0-9a-f]+)\)\}',stalker))
  actual_sections=set(re.findall(r'\{monster_files\.size\(\)\+(\d+),"([^"]+)",(\d+),UINT64_C\((0x[0-9a-f]+)\)\}',stalker))
  assert len(expected_anchors)==101 and expected_anchors==actual_anchors,(expected_anchors-actual_anchors,actual_anchors-expected_anchors)
  assert len(expected_sections)==165 and expected_sections==actual_sections
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  for name in ('xr_motivator','xr_walker','bind_stalker','se_stalker'):
   raw=archive.read('scripts/'+name+'.script')
   assert 'Pin stalker_'+name+pin(raw) in stalker,name
  motivator=archive.read('scripts/xr_motivator.script').decode('cp1251').splitlines()
  assert motivator[353].startswith('function motivator_binder:update(') and motivator[468].strip()=='end'
  assert motivator[365].strip()=='update_logic(object)'
  assert motivator[546]=='function update_logic(object)' and motivator[584].strip()=='end'
  assert motivator[578].strip()=='xr_logic.try_switch_to_another_section(object, st[st.active_scheme], actor)'
  assert motivator[563].strip().startswith('if  not xr_logic.try_switch_to_another_section(object, st_combat, actor)')
  walk=archive.read('scripts/xr_walker.script').decode('cp1251').splitlines()
  assert walk[170].startswith('function set_scheme(') and walk[201].strip()=='end'
  assert 'cfg_get_switch_conditions(ini, section, npc)' in walk[175]
  bind=archive.read('scripts/bind_stalker.script').decode('cp1251').splitlines()
  assert bind[1].strip()=='xr_motivator.AddToMotivator(obj)' and 'npc:bind_object(this.motivator_binder(npc))' in motivator[531]
  registration=archive.read('scripts/class_registrator.script').decode('cp1251')
  assert re.search(r'cs_register\s*\(object_factory,\s*"CAI_Stalker",\s*"se_stalker.se_stalker",\s*"AI_STL_S",\s*"script_stalker"\)',registration)
 print('PRIVATE_COP_STALKER_ROUTE_ORACLE_OK 101 authored pure walker rows; 165 exact merged source/destination sections; 9 original maps/files and included parent')
if (engine/'xrGame/ai/stalker/ai_stalker.h').is_file():
 stalker_file=(engine/'xrGame/ai/stalker/ai_stalker.h').read_text(encoding="utf-8-sig")
 assert re.search(r'class\s+CAI_Stalker\s*:\s*public\s+CCustomMonster',stalker_file)
 assert 'bool Alive() const;' in (engine/'xrGame/script_game_object.h').read_text(encoding="utf-8-sig")
 assert '.def("alive", &CScriptGameObject::Alive)' in (engine/'xrGame/script_game_object_script2.cpp').read_text()
 assert 'ADD(CAI_Stalker, CSE_ALifeHumanStalker, CLSID_AI_STALKER' in (engine/'xrServerEntities/object_factory_register.cpp').read_text()
assert 'out.rows.front().next!=next' in s
print('PINNED_ORIGINAL_STALKER_ROUTE_SOURCE_OK original active motivator only, pure current route, same complete native party and original stock transition')
# Original shared base DANGER predicate: no actor0 identity substitution and
# no change to the original alarm timer, attack/goodwill or host safe ID.
base=r('adapters/openxray16/stock_base_alarm_script.hpp')
base_native=r('adapters/openxray16/stock_base_alarm_native.inc')
for want in ['std::array<Rule,4>', 'outside=2249,unarmed=2382', 'matches(cop::cover_inputs[4].pin,source,digest)', 'out.insert(unarmed+1,fallback);out.insert(outside+2,fallback)', 'level.oxrmp_story_party_inside(zone,db.actor)', 'then return true end; ']:
 assert want in base,want
for want in ['stock_base_alarm::adapt(source', 'stock_base_alarm::dependencies_current(', 'stock_base_alarm::rules']:
 assert want in l,want
for want in ['frame.currentline!=69&&frame.currentline!=78','frame.currentline!=51','frame.currentline!=1060','frame.currentline!=69','stock_instance(vm,control,module,"CBaseOnActorControl")','stock_instance(vm,smart_at,smart_module,"se_smart_terrain")','same_field(vm,smart_fields,"base_on_actor_control",control)','same_field(vm,binder_fields,"se_smart_terrain",smart_at)', 'managed_weapon_visual::private_pm(guest,pose,*item)', 'g_object_factory->script_clsid(', 'lua_rawgeti(vm,proof->classes,script_id)', 'managed_sleep_zone::detail::inside(zone,guest.Position())', 'native_guest_host_runtime::visit_managed_sensory_party(inspect)', 'visit_zone_party(', 'physics_world()->StepsNum()!=step']:
 assert want in base_native,want
assert 'base_alarm_party(*owner,script_zone,script_actor)' in n
if args.private_input:
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  rows=[]
  for name in archive.namelist():
   if not name.endswith('.ltx'):continue
   data=archive.read(name);lines=data.decode('cp1251').splitlines();values={};active=False
   for line in lines:
    line=line.split(';',1)[0].strip()
    if line.startswith('['):active=line=='[smart_control]'
    elif active and '=' in line:
     key,value=line.split('=',1);values[key.strip()]=''.join(value.split())
   if 'noweap_zone' not in values:continue
   assert len(values)==4 and '/smart/' in name
   rows.append((name,values))
   canonical=''.join(k+'\0'+v+'\0' for k,v in sorted(values.items())).encode('ascii')
   num=0xcbf29ce484222325
   for byte in canonical:num=((num^byte)*1099511628211)&0xffffffffffffffff
   assert f'0x{num:016x}' in base
   assert name.split('/')[-1][:-4] in base and values['noweap_zone'] in base
   sha=','.join(f'0x{x:02x}' for x in hashlib.sha1(data).digest())
   file_stamp=0xcbf29ce484222325
   for byte in data:file_stamp=((file_stamp^byte)*1099511628211)&0xffffffffffffffff
   assert f'{{{len(data)},{{{{{sha}}}}},UINT64_C(0x{file_stamp:016x})}}' in base
  assert len(rows)==4
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  data=archive.read('scripts/smart_terrain_control.script');lines=data.splitlines(keepends=True)
  assert len(data)==3565 and sum(map(len,lines[:68]))==2249 and sum(map(len,lines[:77]))==2382
  assert lines[68]==b'\t\treturn false\r\n' and lines[77]==b'\treturn false\r\n'
  assert b'current_smart_id = nil' in lines[66] and b'current_smart_id = self.smart.id' in lines[70]
  assert b'self:get_actor_treat() == true' in lines[50] and b'self.status = DANGER' in lines[51]
  terrain=archive.read('scripts/smart_terrain.script').splitlines();binder=archive.read('scripts/bind_smart_terrain.script').splitlines()
  assert b'self.base_on_actor_control:update()' in terrain[1059] and b'self.se_smart_terrain:update()' in binder[68]
  g=archive.read('scripts/_g.script').splitlines();assert b'weapon_classes[id] == true' in g[420]
  assert sum(b'[clsid.' in ln for ln in g[561:582])==21
  for name in ['bind_smart_terrain.script','class_registrator.script','se_actor.script']:
   content=archive.read('scripts/'+name);sha=','.join(f'0x{x:02x}' for x in hashlib.sha1(content).digest());file_stamp=0xcbf29ce484222325
   for byte in content:file_stamp=((file_stamp^byte)*1099511628211)&0xffffffffffffffff
   assert f'{{{len(content)},{{{{{sha}}}}},UINT64_C(0x{file_stamp:016x})}}' in base
  assert b'"ce_smart_zone"' in archive.read('scripts/class_registrator.script') and b'"SMRTTRRN"' in archive.read('scripts/class_registrator.script')
  engine=args.engine/'src'
  assert 'class CSmartZone : public CSpaceRestrictor' in (engine/'xrGame/smart_zone.h').read_text()
  assert 'class_<CSmartZone, IFactoryObject>("ce_smart_zone")' in (engine/'xrGame/script_zone_script.cpp').read_text()
  assert 'IC int CObjectFactory::script_clsid(const CLASS_ID& clsid) const' in (engine/'xrServerEntities/object_factory_inline.h').read_text()
  assert 'int CScriptGameObject::clsid() const { return (object().clsid()); }' in (engine/'xrGame/script_game_object_use.cpp').read_text()
 print('PRIVATE_COP_BASE_DANGER_ORACLE_OK all four stock smart controls, unchanged stock alarm/update and 21 weapon classes')
print('PINNED_ORIGINAL_BASE_DANGER_SOURCE_OK guest exact active custody/zone, stock host safe ID and original alarm timer')
# Original world anomaly cycles (not a synthetic damage pulse or timer).
anom=r('adapters/openxray16/stock_story_anomaly_native.inc')
for want in ['std::array<Rule,2> anomaly_rules','pri_b302_electric_ball','pri_b302_electric_ball_2','all_rules', 'safety.anomaly', 'enable_anomaly(', 'd.required.empty()']:
 assert want in s,want
for want in ['anomaly_effects_current(vm,row,rule.anomaly)','anomaly_ini_current(*ini,rule)','anomaly_ready(vm,*selected)','for(const auto& r:all_rules)']:
 assert want in n,want
for want in ['!zone->IsEnabled()', 'zone->GetHitType()==ALife::eHitTypeShock','managed_zone_stock::entity_matches(*zone,*entity)','host_world_row(entity,&host->local','story_obj_registry','story_id_by_id','id_by_story_id','get_story_object','xr_effects","enable_anomaly','managed_zone_stock::geometry(*zone,*entity)']:
 assert want in anom,want
assert 'stock_story_zone::anomaly_rules' in l
if args.private_input:
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  found=[]
  for name in archive.namelist():
   if not name.endswith('.ltx'):continue
   data=archive.read(name);lines=data.decode('cp1251').splitlines()
   for line in lines:
    x=re.fullmatch(r'\s*on_actor_inside\s*=\s*sr_idle@3\s*%=enable_anomaly\((\w+)\)%\s*',line)
    if not x:continue
    target=x[1];found.append(target)
    assert f'on_info = sr_idle@2 %=disable_anomaly({target})%' in lines
    assert 'on_timer = 15000 | sr_idle' in lines
    f=0xcbf29ce484222325
    for b in data:f=((f^b)*1099511628211)&0xffffffffffffffff
    sha=','.join(f'0x{x:02x}' for x in hashlib.sha1(data).digest())
    assert f'{{{len(data)},{{{{{sha}}}}},UINT64_C(0x{f:016x})}}' in s
  assert set(found)=={'pri_b302_electric_ball','pri_b302_electric_ball_2'} and len(found)==2
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  effect=archive.read('scripts/xr_effects.script').decode('cp1251').splitlines();g=archive.read('scripts/_g.script').decode('cp1251').splitlines()
  assert 'local obj = get_story_object(p[1])' in effect[2026] and 'obj:enable_anomaly()' in effect[2030] and 'obj:disable_anomaly()' in effect[2042]
  assert 'db.storage[obj_id].object' in g[798]
  engine=args.engine/'src';native=(engine/'xrGame/script_game_object3.cpp').read_text()
  assert 'void CScriptGameObject::EnableAnomaly()' in native and 'zone->ZoneEnable();' in native and 'zone->ZoneDisable();' in native
 print('PRIVATE_COP_NATIVE_ANOMALY_CYCLE_ORACLE_OK both original scripted approach cycles; actual original native ZoneEnable/Disable')
print('PINNED_ORIGINAL_ANOMALY_CYCLE_SOURCE_OK stock lifecycle and complete guest party only')
# Original one-shot missing-hunter group relocation (offline group only).
relocation=r('adapters/openxray16/stock_story_relocation_native.inc')
for want in ['std::array<Rule,1> relocation_rules','zat_b38_hunter_point_zone','zat_b38_lair_started','zat_b38_stalker_cop_squad','zat_b38_research_first_hall_walk','safety.relocate.latch']:
 assert want in s,want
for want in ['relocation_effects_current(vm,row,rule.relocate)','relocation_ini_current(*ini,rule)','relocation_ready(vm,*selected)','actor.HasInfo(rule.relocate.prereq)']:
 assert want in n,want
for want in ['group->m_bOnline','group->squad_members().size()!=1','member->m_group_id!=group->ID','member->m_bOnline','Level().Objects.net_Find(member_id)','path->vertex(1)','"set_squad_position"','"force_change_position"','"offline_objects"','squad_fields,"board",board']:
 assert want in relocation,want
if args.private_input:
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  data=archive.read('configs/scripts/zaton/zat_b38_hunter_point_zone.ltx');text0=data.decode('cp1251')
  assert 'on_actor_inside = sr_idle@timer %+zat_b38_lair_started =teleport_squad(zat_b38_stalker_cop_squad:zat_b38_research_first_hall_walk:1)%' in text0
  assert 'on_info = {+zat_b38_disappearance_stalkers_find_to_be_missing_hunter_give_task} sr_idle@wait' in text0
  assert 'on_game_timer = 60 | {-zat_b38_stalker_cop_find_lair_pda_play}' in text0
  descr=archive.read('configs/misc/squad_descr_zaton.ltx').decode('cp1251').split('[zat_b38_stalker_cop_squad]:online_offline_group')[1].split('[',1)[0]
  assert 'npc = zat_b38_stalker_cop' in descr and 'faction = stalker' in descr and 'story_id = zat_b38_stalker_cop_squad' in descr
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  squad=archive.read('scripts/sim_squad_scripted.script').decode('cp1251').splitlines();effects=archive.read('scripts/xr_effects.script').decode('cp1251').splitlines()
  assert 'self:force_change_position(position)' in squad[668] and 'db.offline_objects[k.id].level_vertex_id = level.vertex_id(position)' in squad[673]
  assert 'k.object.position = position' in squad[680] and 'reset_animation(cl_object)' in squad[675]
  logic=archive.read('scripts/xr_logic.script').decode('cp1251').splitlines()
  assert 'n = tonumber(par)' in logic[869] and 'if n then table.insert(lst, n)' in logic[870]
  assert 'lua_type(vm,-1)==LUA_TNUMBER&&lua_tonumber(vm,-1)==1' in n
  assert 'squad:set_squad_position(position)' in effects[394] and 'patrol(patrol_point):point(patrol_point_index)' in effects[389]
  engine=args.engine/'src';group=(engine/'xrServerEntities/xrServer_Objects_ALife_Monsters.h').read_text();native=(engine/'xrGame/alife_online_offline_group.cpp').read_text()
  assert 'MEMBERS const& squad_members() const;' in group and 'void CSE_ALifeOnlineOfflineGroup::force_change_position(Fvector position)' in native
 print('PRIVATE_COP_OFFLINE_HUNTER_GROUP_ORACLE_OK original single-member stock relocation, one-shot flag and destination source')
print('PINNED_ORIGINAL_OFFLINE_HUNTER_RELOCATION_OK canonical offline group only, original stock effect')

# Original wrapper line_count is non-const but forwards to the identical
# const native base CInifile after checking section existence; the public
# FactoryObjectBase field is the exact value returned by nonconst GetClassId.
base_alarm=r('adapters/openxray16/stock_base_alarm_native.inc')
assert 'ini->CInifile::line_count("smart_control")' in base_alarm and 'weapon->stock_weapon().CLS_ID' in base_alarm
assert 'weapon->stock_weapon().GetClassId()' not in base_alarm
ini_h=(args.engine/'src/xrCore/xr_ini.h').read_text(encoding='utf-8-sig')
ini_cpp=(args.engine/'src/xrServerEntities/script_ini_file.cpp').read_text(encoding='utf-8-sig')
factory=(args.engine/'src/xrEngine/EngineAPI.h').read_text(encoding='utf-8-sig')
assert 'u32 line_count(pcstr S) const;' in ini_h and 'return inherited::line_count(S);' in ini_cpp
assert 'CLASS_ID CLS_ID;' in factory and 'GetClassId() override { return CLS_ID; }' in factory
print('PINNED_BASE_ALARM_CONST_API_OK actual const native INI and exact public stock class identity; no const cast')

# Compare the six new entries and every merged section of the three exact
# stock controllers against a separately parsed private local installation.
# No retail LTX/Lua is required for public checkouts or packaged by this test.
for literal in ('std::array<Rule,6> occupancy_rules','exit_insertion=31433,named_exit_insertion=30509','exit_logic_line=803,named_exit_logic_line=786',
                'safety.occupancy&&original_surge_task::fingerprint(compact)!=safety.row_stamp','if(safety.occupancy&&!next.empty()&&text==next)return d;'):
 assert literal in s,literal
for literal in ('exit!=exit_rule(r)','selected->occupancy&&!admitted','exit?(any||managed_sleep_zone::detail::inside(*target,story->Position())):!any',
                '!occupancy_ini_current(*ini,rule)','if(!known)return true;','count!=0&&count==ini.section_count()'):
 assert literal in n,literal
assert 'def("oxrmp_story_party_exit"' in patch and 'stock_story_zone::party_inside(zone,actor,true)' in runtime
assert 'stock_story_zone::occupancy_rules' in l
if args.private_input:
 families=[('pripyat','pri_b304_store_hall','pri_b304_actor_run_away','sr_idle@out','sr_idle@in','on_actor_inside','on_actor_not_in_zone'),
           ('jupiter','jup_b4_monolit_logic_2','jup_b4_space_restrictor','sr_idle@1','sr_idle@2','on_actor_in_zone','on_actor_not_in_zone'),
           ('zaton','zat_b18_sr_actor_in_zone_noah_quest','zat_b18_sr_actor_in_zone_noah_quest','sr_idle@out','sr_idle@in','on_actor_inside','on_actor_outside')]
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  for i,(level,owner,zone,outside,inside,arrival,departure) in enumerate(families):
   file='scripts/'+level+'/'+owner+'.ltx'; raw=archive.read('configs/'+file);own={};parents={};all_sections(raw,own,parents)
   assert 'occupancy_file_'+str(i)+pin(raw) in s
   assert own['logic']=={'active':outside}
   for sec in own:
    v=merged(sec,own,parents);canonical=b''.join(k.encode()+b'\0'+v[k].encode()+b'\0' for k in sorted(v))
    assert f'{{{i+1},"{sec}",{len(v)},UINT64_C(0x{stamp(canonical):016x})}}' in s
   for start,op,end in ((outside,arrival,inside),(inside,departure,outside)):
    row=own[start][op];target=zone if 'zone' in op else owner
    if 'zone' in op:assert row.startswith(zone+'|')
    assert end in row
    assert row.count('%') in (0,2) and '=' not in row  # no new arbitrary Lua callbacks
    desc='"%s","%s","%s",R"(%s)","%s","%s","%s",%s,occupancy_file_%d,{},nullptr,{},%d,UINT64_C(0x%016x)'%(level,owner,target,file.replace('/','\\'),op,start,end,len(own[start]),i,i+1,stamp(row.encode()))
    assert desc in s,desc
  dog=archive.read('configs/scripts/pripyat/pri_b304_dogs_smart_terrain_dog_patrol.ltx')
  assert b'-pri_b304_actor_in_store_hall' in dog
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  original=archive.read('scripts/xr_logic.script')
  for at,num in ((31433,803),(30509,786)):
   assert original[:at].count(b'\n')==num-1 and original[at:at+5]==b' then'
   assert b'if not utils.npc_in_zone(' in original.splitlines()[num-1]
   assert b'if not utils.npc_in_zone(' in new[num-1] and b'and (not level or type(level.oxrmp_story_party_exit)' in new[num-1]
 print('PRIVATE_COP_OCCUPANCY_OK stock controller entry/exit paths, separate Pripyat shapes, original targets/effects and all section data')
print('PINNED_PARTY_OCCUPANCY_SOURCE_OK three stock controllers; solo/unrelated unchanged; last departure needs complete admitted party')
