#!/usr/bin/env python3
"""Read-only source/provenance regression for the original shared story restrictors."""
from pathlib import Path
import argparse,hashlib,zipfile,re
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--private-input',type=Path);args=p.parse_args()
r=lambda n:(ROOT/n).read_text()
s=r('adapters/openxray16/stock_story_zone_script.hpp');l=r('adapters/openxray16/stock_task_party_script_native.hpp');n=r('adapters/openxray16/stock_story_zone_native.hpp');patch=r('tools/patch_openxray.py');runtime=r('adapters/openxray16/runtime_impl.hpp')
for want in ['insertion=31200','named_insertion=30281','logic_line=798,named_logic_line=782,logic_begin=720,logic_end=817',
             'matches(logic,source,digest)','source.substr(insertion,5)!=" then"','source.substr(named_insertion,5)!=" then"',
             'out.insert(insertion,fallback);out.insert(named_insertion,fallback)',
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
             'frame.currentline!=(named(rule)?named_logic_line:logic_line)',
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
             'managed_sleep_zone::detail::inside(*target,guest.Position())','visit_zone_party(','visit_managed_sensory_party(inspect)','!complete||malformed||!visited||!any||!still()',
             'cop_cover_callback("xr_logic","pick_section_from_condlist"','cop_cover_callback("xr_logic","switch_to_section"',
             'logic_current(vm,*selected,script_zone,script_actor,target->OXRMP_ExistingLuaGameObject(),owner_id,confirmed)']:
 assert want in n,want
for forbidden in ['OnReceiveInfo(', 'SetTaskState(', 'GiveGameTaskToActor(', 'lua_pcall(', 'luaL_loadbuffer(', 'SetMoney(', 'SetPosition(']:
 assert forbidden not in n,forbidden
assert 'def("oxrmp_story_party_inside"' in patch and 'stock_story_zone::party_inside(zone,actor)' in runtime
# Original native monster binder transitions. No general actor substitution;
# all source metadata must bind real mob_walker/home condition rows.
assert 'std::array<MonsterAnchor,68> monster_anchors' in s
assert 'monster_distance_insertion=28056' in s and 'monster_zone_insertion=23094' in s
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
  adapted=source[:31200]+fallback+source[31200:]
  adapted=adapted[:30281]+fallback+adapted[30281:]
  adapted=adapted[:28056]+fallback+adapted[28056:]
  zone_fallback=re.search(r'monster_zone_fallback="([^"]*)"',s)[1].replace(r'\"','"').encode()
  adapted=adapted[:23094]+zone_fallback+adapted[23094:]
  old=source.splitlines();new=adapted.splitlines();assert len(old)==len(new)
  assert [i+1 for i,(before,after) in enumerate(zip(old,new)) if before!=after]==[597,743,782,798]
  assert b'utils.npc_in_zone(actor, db.zone_by_name[c.v1])' in new[781] and b'oxrmp_story_party_inside(npc,actor)' in new[781]
  assert b'utils.npc_in_zone(actor, npc)' in new[797] and b'oxrmp_story_party_inside(npc,actor)' in new[797]
  assert hashlib.sha1(archive.read('scripts/sr_idle.script')).hexdigest()=='85399254d3dae2e75139af3ec87f0073f853d2e5'
  assert hashlib.sha1(archive.read('scripts/utils.script')).hexdigest()=='08a13b4160ced7150c29397e33be42dd3a5c03e2'
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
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
  found=set()
  for file_index,rel in enumerate(('jupiter/jup_b205_evil_tushkano','pripyat/pri_b303_burer_01')):
   data=archive.read('configs/scripts/'+rel+'.ltx')
   sections={};group=None
   for line in data.decode('cp1251').splitlines():
    line=line.split(';',1)[0].strip()
    if line.startswith('['):group=line[1:].split(']',1)[0];sections.setdefault(group,{})
    elif group and '=' in line:
     key,val=line.split('=',1);sections[group][key.strip()]=''.join(val.split())
   for section,entries in sections.items():
    if not section.startswith(('mob_walker@','mob_home@')):continue
    logic_count=sum(bool(re.fullmatch(r'on_(actor_dist_(?:le|ge)(?:_nvis)?|signal|info|timer|game_timer|actor_(?:not_)?in_zone|actor_inside|actor_outside|npc_(?:not_)?in_zone)\d*',key)) for key in entries)
    for key,value in entries.items():
     if not (key=='on_actor_dist_le_nvis' and re.fullmatch(r'\d+\|mob_home@\w+',value) or re.fullmatch(r'on_info\d*',key) and re.fullmatch(r'(?:\{(?:[=!]actor_in_zone\(\w+\)){1,2}\}mob_(?:walker|home)@\w+,?){1,2}',value)):continue
     stamp=0xcbf29ce484222325
     for byte in value.encode('ascii'):stamp=(stamp^byte)*1099511628211&((1<<64)-1)
     anchor='{'+str(file_index)+',"'+section+'","'+key+'",'+str(len(entries))+','+str(logic_count)+',UINT64_C('+hex(stamp)+')}'
     assert anchor in s,anchor
     found.add((file_index,section,key))
  assert len(found)==68,found
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  for script in ('bind_monster','mob_walker','mob_home'):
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
  classes=archive.read('scripts/class_registrator.script').decode('cp1251')
  for row in (('CTushkano','SM_TUSHK','tushkano_s'),('CBurer','SM_BURER','burer_s')):
   assert any(all(part in line for part in row) and 'se_monster.se_monster' in line for line in classes.splitlines())
  print('68 original pinned monster warning-zone/approach/return transitions; stock binder only')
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
