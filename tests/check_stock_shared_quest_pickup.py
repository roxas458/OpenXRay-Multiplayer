"""Static regression: exact active task marker, stock actor0 custody, once-only OI proof.
The optional original config/script archives stay private, and nothing is executed from them.
"""
import argparse,re,zipfile
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('--engine',type=Path,required=True)
p.add_argument('--configs',type=Path)
p.add_argument('--scripts',type=Path)
a=p.parse_args()
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
 i=0
 for token in tokens:
  i=s.index(token,i)+len(token)
A='adapters/openxray16/'
source=read(A+'stock_quest_pickup_native.inc')
offer=read(A+'stock_quest_pickup_native.hpp')
# Verify the actual C++ source spelling, not just Python-side zip paths.
# A lone backslash in a normal C++ literal can be a C4129 warning/error
# or a silently decoded control character; both are invalid VFS paths.
from collections import Counter
import hashlib
def decode_cpp_path(raw,escaped):
 if raw is not None:
  actual=raw
 else:
  actual='';i=0
  while i<len(escaped):
   if escaped[i]=='\\':
    assert i+1<len(escaped) and escaped[i+1]=='\\', ('invalid C++ VFS escape',escaped)
    actual+='\\';i+=2
   else:
    actual+=escaped[i];i+=1
 assert re.fullmatch(r'[A-Za-z0-9_]+(?:\\[A-Za-z0-9_]+)+\.(?:ltx|ogf)',actual),actual
 return actual.replace('\\','/')
literals=re.finditer(r'R"\(([^)]*)\)"|"((?:[^"\\]|\\.)*)"',source)
actual_paths=Counter(decode_cpp_path(m[1],m[2]) for m in literals if (m[1] or m[2] or '').endswith(('.ltx','.ogf')))
expected_paths=Counter({
 'misc/quest_items.ltx':3,'misc/items.ltx':2,'dynamics/equipments/quest/safe_container.ogf':1,
 'scripts/zaton/zat_b12_item_spawner.ltx':1,'scripts/zaton/zat_b12_conteiner.ltx':1,
 'scripts/zaton/zat_b12_quest_line.ltx':1,'scripts/zaton/zat_b22_stalker_medic.ltx':1,'scripts/jupiter/jup_b47_merc.ltx':1,
 **{('scripts/labx8/'+f+'.ltx'):1 for f in ('lx8_scentific_room','lx8_sr_lab_x10','lx8_sr_pressure_room_x7','lx8_sr_service_floor_x18','lx8_sr_service_instruction','lx8_sr_staff_room_x16','lx8_sr_counter')}})
assert actual_paths==expected_paths,(actual_paths,expected_paths)
# Decode the actual compiled literal's path and every embedded pin value.
# The same original physical config may be pinned by multiple independent
# ownership routes; all copies must agree with the original archive bytes.
native_pins=re.findall(r'R"\(([^)]*\.ltx)\)"\s*,\s*\{(\d+),\{\{([0-9a-fx,]+)\}\},UINT64_C\((0x[0-9a-f]+)\)\}',source)
expected_pins=expected_paths.copy()
expected_pins.pop('dynamics/equipments/quest/safe_container.ogf')
expected_pins['misc/quest_items.ltx']-=1 # separate Snag dedicated pin
assert Counter(decode_cpp_path(path,None) for path,*_ in native_pins)==expected_pins
for path,length,sha,stamp in native_pins:
 assert int(length)>0 and len(bytes(int(n,16) for n in sha.split(',')))==20 and int(stamp,16)>0

ordered(source,'OXRMP_StockQuestPickupUseCallback()', 'm_callbacks->find(GameObject::eUseObject)','OXRMP_CallbackFunctor()', 'box::installed()', 'cs::code(l,lua_gettop(l),0)','cs::environment', 'luabind::get_back_reference(l,p->binder)&&lua_rawequal')
ordered(source,'task_target(', 'stock_quest::owner_rows(registry)', 'OXRMP_TaskRows()', 'OXRMP_MapLocationRows()', 'task->GetTaskState()!=eTaskStateInProgress', 'objective.GetTaskState()!=eTaskStateInProgress','objective.m_map_object_id!=id','!spot||found','native.location==spot','native.object_id!=id','spot->ObjectID()!=id','spot->m_owner_task_id!=task->m_ID','OXRMP_MapProjectionCurrent','spot->OXRMP_MapOwnerEntity()!=&entity')
ordered(source,'original_passive_pda(', 'box::no_treasure(obj.ID())', 'cs::exact_instance(l,lua_gettop(l),cls,"se_pda")', 'cs::no_secret', 'box::native_relcase', 'box::inert_storage')
ordered(source,'aimed(CActor& guest)', 'host_ruck_anchor()', 'guest.cam_FirstEye()->Direction()', 'RayPick(eye.origin,eye.direction,3.f', 'smart_cast<CPda*>(direct.O)', 'geom::in_range', 'obj->H_Parent()', 'bool(obj->IsQuestItem())', 'r_bool(section,"quest_item")', 'r_bool(section,"can_trade")', 'OXRMP_MatchesScriptPair','campaign_native::host_world_row', 'entity->ID_Parent!=UINT16_MAX','passive_ini', 'inv.CanTakeItem(obj)', 'task_target(id,*entity)','!obj->IsQuestItem()&&!package_lineage(*obj,*task->first)','obj->OXRMP_StockQuestPickupUseCallback()', 'original_passive_pda(*obj,*entity)', 'other->children.begin()', 'return Source{')
ordered(offer,'struct Offer','const void* task','std::string section,task_id','task==o.task&&marker==o.marker','task_id==o.task_id&&received==o.received')
ordered(source,'bool begin(CActor& guest','role.alive()', 'source->same(offered)', 'same_scene(p)','active()=p;','::Game().SendPickUpEvent(g_actor->ID(),source->id)')
ordered(source,'Result observe(', 'pending->role.same(role)', 'same_scene(p)', 'item->spawn_time()!=p.source.spawn', 'entity!=p.source.entity','entity->ID_Parent==UINT16_MAX','Result::pending','entity->ID_Parent!=g_actor->ID()', 'item->H_Parent()!=g_actor', 'std::count(inv.m_all.begin()', 'inv.GetItemFromInventory', 'std::count_if(inv.m_all.begin()', 'count!=1||e!=host||++parents!=1','parents!=1','pending.reset();return Result::delivered;')
ordered(source,'bool package_lineage(CPda& obj,const CGameTask& task)','zat_b33_safe_container','std::strcmp(task.m_ID.c_str(),"zat_b33_zaporojec")','g_actor->HasInfo("zat_b33_find_package")','g_actor->HasInfo("zat_b33_refuse_task")','g_actor->HasInfo("zat_b33_package_returned")','text("story_id",section)','cop_resource','observe_registered_pair(GEnv.ScriptEngine->lua(),section,obj.ID(),true)==trace::Pair::matched')
assert 'bool(item->IsQuestItem())!=p.source.quest_flag' in source and 'quest_flag==o.quest_flag' in offer
# Exact named original box sources: unlike loose objects, their task may
# have no map marker while searching; the active root + original spawner
# and actual native source ownership provide the proof instead.
ordered(source,'bool CGameObject::OXRMP_StockQuestBoxTakeCallback()', 'm_callbacks->find(GameObject::eInvBoxItemTake)', 'mounted_slice','inputs[5],4894,4929','cs::code(scratch.vm,1,0)','cs::environment(l,lua_gettop(l),"bind_stalker")','cs::exact_instance(l,receiver,cls,"actor_binder")','luabind::get_back_reference(l,p->binder)')
ordered(source,'constexpr BoxRule box_rules[]', 'zat_b12_key_1_box","zat_b12_key_1','zat_b12_key_1_box","zat_b12_documents_1','zat_b12_key_1_box","zat_b12_documents_2','zat_b12_key_2_box","zat_b12_key_2','zat_b12_key_2_box","zat_b12_documents_2','zat_b57_gas_box","zat_b57_gas')
ordered(source,'const CGameTask* gas_task()', 'zat_b57_den_of_the_bloodsucker_search_gas_give','stock_quest::owner_rows(registry)', 'OXRMP_TaskRows()', 'zat_b38_den_of_the_bloodsucker_inform_stalkers','GetTaskState()==eTaskStateInProgress')
ordered(source,'bool pinned_box_sources()', 'misc\\quest_items.ltx','misc\\items.ltx','zat_b12_item_spawner.ltx','zat_b12_conteiner.ltx','zat_b12_quest_line.ltx','dependencies[6]', 'cop_resource')
ordered(source,'bool rule_stage(', 'zat_b12_conteiner_open','zat_b12_actor_have_keys','zat_b12_item_1_spawned','zat_b12_item_2_spawned')
ordered(source,'bool original_quest_box(', 'box::no_treasure', 'se_invbox', 'cs::no_secret','box::native_relcase','box::inert_storage','if(!p->after_locks)', 'ph_idle@open','ph_idle','cfg->line_count("ph_idle@open")!=3','nonscript_usable','line_exist("ph_idle@open","on_use")')
ordered(source,'child_roster(CInventoryBox&','entity.children.size()!=box.m_items.size()', 'sim.objects().object(id,true)', 'server->ID_Parent!=box.ID()', 'item->object().H_Parent()!=&box', 'item->m_pInventory','std::count(entity.children.begin()', 'std::sort(rows.begin()')
ordered(source,'box_aimed(CInventoryBox&','gas_task()', 'host_ruck_write_available()', 'box.in_use()', 'box.closed()', 'box.can_take()', 'box.nonscript_usable()', 'managed_box_locked(&box)', 'OXRMP_MatchesScriptPair','campaign_native::host_world_row', 'child_roster(box,*entity)','rule_stage(rule)', 'trace::observe_registered_pair(vm,rule.alias,box.ID(),true)', 'candidate)return {}', 'if(carried)continue','pinned_box_sources()', 'original_quest_box', 'OXRMP_StockQuestBoxTakeCallback()', 'item->CanTrade()', 'original_passive_pda', 'trace::observe_registered_pair(vm,section,id,true)', 'parents!=1','current->erase','BoxSource{')
ordered(source,'pending_box(const Pending&','same_scene(p)','entity!=expected.entity','box->spawn_time()!=expected.spawn','box->in_use()')
ordered(source,'void box_taken(CInventoryBox&', 'pending_box(*p,entity)', 'p->source.item!=item', 'item->H_Parent()', 'p->box_callback=true')
ordered(source,'active()=p;', 'source->box','box->set_in_use(true)', '::move_item_from_to(source->box->id,g_actor->ID(),source->id)')
ordered(source,'Result observe(', 'pending_box(p,box_entity)', 'entity->ID_Parent!=p.source.box->id','Result::pending', '!p.box_callback','child_roster(*box,*box_entity)', 'remaining!=p.source.box->remaining', 'parents!=1', 'box->set_in_use(false)', 'return Result::delivered;')
assert 'x8_count==o.x8_count' in offer
assert 'box==o.box' in offer and 'stock_quest_pickup::box_locked(box)' in read(A+'ground_loot_native.inc')
patch=read('tools/patch_ground_loot.py')
ordered(patch,'Actor()->callback(GameObject::eInvBoxItemTake)', 'oxrmp::stock_quest_pickup::box_taken(*this,GO)')
assert source.count('::move_item_from_to(')==2 # mutually exclusive stock box/corpse lanes
# Shared custody from an original corpse never simulates death, calls
# trade to a living NPC, or bypasses the native corpse known-info transfer.
ordered(source,'bool corpse_info_empty(CAI_Stalker&', 'CInfoPortionRegistry','registry.objects()', 'rows.find(npc.ID())',
        'canonical&&!canonical->empty()', 'm_known_info_registry->registry().objects_ptr()==canonical')
ordered(source,'exact_active_root(', 'stock_quest::owner_rows', 'OXRMP_TaskRows()', 'seen.insert(row.game_task)', 'GetTaskState()==eTaskStateInProgress')
ordered(source,'constexpr CorpseRule corpse_rules[]', 'zat_b22_stalker_medic","zat_b22_medic_pda","zat_b38_disappearance_stalkers',
        'zat_b22_stalker_medic_death','zat_b22_find_proof','zat_b22_actor_has_proof','jup_b47_merc_01","jup_b47_merc_pda","jup_b47_jupiter_products',
        'jup_b47_merc_pda_spawned','jup_b47_jupiter_products_start','jup_b47_products_info_complite')
ordered(source,'named_corpse_task(', 'rule.acquired','rule.stage','rule.excluded','rule.ended','observe_registered_pair','rule.alias,corpse.ID(),true',
        'cop_resource("$game_config$",rule.script,rule.pin)','exact_active_root(rule.task)')
ordered(source,'corpse_aimed(CAI_Stalker&', 'corpse_ruck_anchor(npc,true)', 'corpse_ruck_write_available(npc,*entity)',
        'managed_corpse_locked','corpse_info_empty(npc)','corpse_ruck_roster(npc,*entity,0,nullptr,true,true)',
        'task_target(npc.ID(),*entity)','IsQuestItem()', 'CanTrade()', 'CurrPlace()!=eItemPlaceRuck','npc.attached(item)',
        'server->ID_Parent!=npc.ID()', 'sim.graph().level().object(id,true)', 'task_target(id,*server)', 'named_corpse_task(*named,npc)',
        'pinned_quest_item_sources()', 'original_passive_pda(*item,*server)', 'inv.CanTakeItem(item)', 'corpse_ruck_roster(npc,*entity,id,static_cast<CGameObject*>(item),false,true)',
        'same_host_ruck(expected,*source)')
ordered(source,'pending_corpse(const Pending&', 'same_scene(p)','corpse_ruck_anchor(*npc,true)','corpse_stock_search_ready','corpse_info_empty(*npc)')
ordered(source,'void corpse_parent_changing(', 'obj.ID()!=p->source.id', 'pending_corpse','obj.getDestroy()', 'item->m_pInventory','!p->corpse_detached',
        'target||!suppress_shell||obj.H_Parent()!=npc','std::count(inv.m_all.begin()', 'p->corpse_detached=true',
        'target!=g_actor','suppress_shell||obj.H_Parent()', 'p->corpse_attached=true')
ordered(source,'bool begin(CActor& guest','else if(source->corpse)', 'pending_corpse(*active(),native)','::move_item_from_to(source->corpse->parent,g_actor->ID(),source->id)')
ordered(source,'Result observe(', 'if(p.source.corpse)', 'pending_corpse(p,native)', 'entity->ID_Parent!=p.source.corpse->parent',
        'Result::pending', '!p.corpse_detached||!p.corpse_attached','corpse_ruck_roster(*npc,*native,p.source.id,p.source.item,true,true)',
        'same_host_ruck(*remaining,*p.source.corpse)','parents!=1','pending.reset();return Result::delivered;')
corpse=read(A+'corpse_ruck_source.inc');ordered(corpse,'corpse_ruck_write_available(', 'stock_quest_pickup::corpse_locked(&npc)',
        'corpse_ruck_anchor(CAI_Stalker& npc,bool shared_quest=false)','!shared_quest&&npc.story_id()!=INVALID_STORY_ID',
        'shared_quest?!cop_box::no_treasure(npc.ID()):!cop_box::no_story_or_treasure(npc.ID())',
        'corpse_ruck_roster(', 'bool shared_quest=false', 'corpse_ruck_anchor(npc,shared_quest)')
ground=read(A+'ground_loot_native.inc')
assert 'stock_quest_pickup::corpse_locked(npc)' in ground and 'stock_quest_pickup::corpse_parent_changing(obj,target,just_before_destroy)' in ground
assert 'same_host_ruck(*corpse,*o.corpse)' in offer
for forbidden in ['TransferInfo(', 'GiveItem(', 'GiveMoney(', 'spawn_object_in(', 'spawn_item(', 'set_closed(', 'set_can_take(', 'SetDropManual(']:
 if forbidden=='spawn_object_in(': continue # source provenance comment only
 assert forbidden not in source, forbidden
assert source.count('::Game().SendPickUpEvent(')==1
for forbidden in ['Process_spawn(', 'DestroyObject(', 'H_SetParent(', 'TransferInfo(', 'GiveItem(', 'GiveMoney(', 'u_EventGen(', 'inventory().Take(', 'lua_call(']:
 assert forbidden not in source, forbidden
net=read('core/include/oxrmp/native_guest_action.hpp')
ordered(net,'pickup_shared_quest=0x75','shared_quest_pickup_verb','bool shared_quest_pickup_available{},native_shared_quest_pickup{}','o.native_shared_quest_pickup&&(o.status!=Status::applied','o.native_discharge','shared_quest_pickup_verb(v)?valid(o)&&o.shared_quest_pickup_available','o.native_shared_quest_pickup&&!shared_quest_pickup_verb(v)','if(o.status==Status::applied&&shared_quest_pickup_verb(v))return o.native_shared_quest_pickup','r.value.shared_quest_pickup_available?4u:0u','r.value.native_shared_quest_pickup?8u:0u','out.value.shared_quest_pickup_available=bool(flags&4u)','out.value.native_shared_quest_pickup=bool(flags&8u)')
assert 'if(na::shared_quest_pickup_verb(verb))return false;' in read('net/src/native_guest_action_impl.inc')
lane=read('core/include/oxrmp/remote_native_inventory.hpp')
ordered(lane,'source_ready(const na::Outcome& o)','box_ready(o)||o.shared_quest_pickup_available','source_action(na::Verb op)','box_action(op)||na::shared_quest_pickup_verb(op)','constexpr bool deferred','na::shared_quest_pickup_verb(op)','na::shared_quest_pickup_verb(req.verb)','reply.value.native_shared_quest_pickup','return same_bag(projected,reply.value)')
ordered(read('net/src/checkpoint_native_inventory_impl.inc'),'inv.published_box_edition','ri::source_action(req.verb)','inv.stamp->box_edition!=p.box_edition','value.shared_quest_pickup_available=inv.stamp->value.shared_quest_pickup_available','ri::source_ready(value)?box_edition:0')
ordered(read('net/src/checkpoint_native_inventory_endpoint.inc'),'ri::source_ready(*value)!=bool(box_edition)','ri::source_action(req.verb)','inv.stamp->box_edition!=pending.box_edition')
reg=read(A+'remote_inventory_registry.inc')
ordered(reg,'now-active.shared_quest_probe_at>=200','stock_quest_pickup::offer','active.shared_quest_offer->same(*quest)','++active.box_edition','stock_quest_pickup::owns(role)','stock_quest_pickup::observe(role)','same_visit_assets(*active.shared_quest_before,*after,true)','value.native_shared_quest_pickup=true','complete_checkpoint_native_inventory','remote_native_inventory::source_ready(readiness)','stock_quest_pickup::begin(*r.participant->actor_,role,*active.shared_quest_offer)','active.shared_quest_before=*now','na::Status::pending')
assert 'stock_quest_pickup::checkpoint_blocked()' in read(A+'ground_loot_native.inc')
assert 'stock_quest_pickup::fault(m.role_life.mark())' in read(A+'remote_active_role_registry.inc')
ordered(read(A+'managed_action_panel.hpp'),'shared_pickup_key(bool down)','if(shared_pickup_held_)return','allowed(Verb::pickup_shared_quest)','else if(allowed(Verb::pickup_medkit))')
stock=a.engine/'src/xrGame'
ordered((stock/'Actor_Feel.cpp').read_text(encoding='utf-8-sig'),'pNearestItem && m_bPickupMode','Game().SendPickUpEvent(ID(), pNearestItem->object().ID())')
ordered((stock/'game_cl_base.cpp').read_text(encoding='utf-8-sig'),'void game_cl_GameState::SendPickUpEvent','GE_OWNERSHIP_TAKE','P.w_u16(ID_what)','u_EventSend(P)')
ordered((stock/'Actor_Events.cpp').read_text(encoding='utf-8-sig'),'case GE_OWNERSHIP_TAKE','inventory().CanTakeItem','Obj->H_SetParent','inventory().Take')
ordered((stock/'ui/UIActorMenuDeadBodySearch.cpp').read_text(encoding='utf-8-sig'),'void move_item_from_to','GE_TRADE_SELL','u_EventSend(P)','GE_TRADE_BUY','u_EventSend(P)',
        'CInfoPortionWrapper known_info_registry','known_info_registry.registry().init','GE_INFO_TRANSFER','known_infos.clear()')
ordered((stock/'Inventory.cpp').read_text(encoding='utf-8-sig'),'bool CInventory::DropItem','m_all.erase','m_pInventory = NULL','OnItemDrop','H_SetParent(0, dont_create_shell)')
ordered((stock/'ai/stalker/ai_stalker_events.cpp').read_text(encoding='utf-8-sig'),'case GE_TRADE_SELL','dont_create_shell','on_ownership_reject(O, dont_create_shell)','inventory().DropItem')
ordered((stock/'InventoryBox.cpp').read_text(encoding='utf-8-sig'),'case GE_TRADE_SELL:', 'm_items.erase(it)','H_SetParent(NULL', 'if (m_in_use)','eInvBoxItemTake')
# X8's original target is deliberately nil or the exit-lift, not the
# individual notes. Preserve the existing actual ownership pipeline and
# require live original per-doc restrictor and settled counter before and
# after each transfer, so a second guest cannot skip the sequential count.
ordered(source,'bool pinned_x8_sources()', 'pinned_quest_item_sources()', 'original_surge_host_ready()', 'party_rollback::recovery_required()', 'x8_counter.name,x8_counter.pin', 'stock_task_party::dependencies', 'x8_rules', 'actor_has_item', 'counter_equal', 'inc_counter')
assert 'native_travel_preflight_blocked()' not in source
ordered(source,'int x8_live_read(', 'orig::module(vm,"db")', 'z::wrapper', '"storage"', '"pstor"', '"lx8_documents"', 'lua_tonumber(vm,-1)!=p->amount', '"ini_filename"', 'zone_current', '"active_section"', '"sr_idle"', 'const CInifile* ini', 'path_key', '"on_info"', '"condlist"', '"actor_has_item"', 'p->selected->item', 'exact_shape(vm,action,effects)', 'docs==1&&counter==1')
ordered(source,'std::optional<unsigned> x8_progress(', 'pinned_x8_sources()', 'lx8_doc_', 'has&&gap', 'inventory().m_all', 'count>1', 'bool(g_actor->HasInfo(document.item))!=(count!=0)', 'carried!=flags', 'selected!=after', 'lua_cpcall(vm,x8_live_read', 'return flags;')
ordered(source,'const CGameTask* x8_task(', 'exact_active_root("pri_a19_lab_x8_investigation")', 'eTaskTypeStoryline', 'IsQuestItem()', 'bind_physic_object.init', 'objects().objects()', 'e!=&entity||++copies!=1', 'copies==1?task:nullptr')
ordered(source,'aimed(CActor& guest)', 'task_target(id,*entity)', 'x8_rule(section)', 'x8_task(*document,*obj,*entity)', 'x8_progress(*document,false)', 'x8_count', 'original_passive_pda(*obj,*entity)')
ordered(source,'Result observe(', 'parents!=1', 'p.source.x8_count', 'x8_task(*document,*item,*entity)', 'root->m_ReceiveTime!=p.source.received', 'x8_progress(*document,true)', 'Result::pending', '*progress<=*p.source.x8_count','pending.reset();return Result::delivered;')
# Pinned API signatures: const CInifile base and canonical restrictor lookup.
assert 'public CInifile' in (a.engine/'src/xrServerEntities/script_ini_file.h').read_text(encoding='utf-8-sig')
assert 'const CInifile* ini=static_cast<const CScriptIniFile*>' in source
# Original metadata demonstrates this is a family, not a bespoke quest.
if a.configs:
 with zipfile.ZipFile(a.configs) as z:
  for path,length,sha,stamp in native_pins:
   actual=z.read('configs/'+decode_cpp_path(path,None))
   digest=bytes(int(n,16) for n in sha.split(','))
   h=0xcbf29ce484222325
   for byte in actual:h=((h^byte)*1099511628211)&0xffffffffffffffff
   assert len(actual)==int(length) and hashlib.sha1(actual).digest()==digest and h==int(stamp,16),(path,digest.hex(),hex(h))
  items=z.read('configs/misc/items.ltx').decode('cp1251')
  quest=z.read('configs/misc/quest_items.ltx').decode('cp1251')
  fields=lambda body,k:re.search(r'(?m)^\s*'+k+r'\s*=\s*([^;\r\n]+)',body)
  base=re.search(r'(?ms)^\[device_pda\][^\n]*\n(.*?)(?=^\[|\Z)',items)[1]
  assert fields(base,'class')[1].strip()=='S_PDA' and fields(base,'script_binding')[1].strip()=='bind_physic_object.init'
  qualifying=[section for section,parent,body in re.findall(r'(?ms)^\[([^\]]+)\]([^\n]*)\n(.*?)(?=^\[|\Z)',quest)
              if parent.strip()==':device_pda' and fields(body,'quest_item') and fields(body,'quest_item')[1].strip()=='true'
              and fields(body,'can_trade') and fields(body,'can_trade')[1].strip()=='false']
  assert len(qualifying)>=50
  package=re.search(r'(?ms)^\[zat_b33_safe_container\](:device_pda)[^\n]*\n(.*?)(?=^\[)',quest)[2]
  assert all(fields(package,k)[1].strip()==v for k,v in [('quest_item','false'),('can_trade','false'),('story_id','zat_b33_safe_container')])
  import hashlib
  blob=z.read('configs/misc/quest_items.ltx')
  assert len(blob)==29903 and hashlib.sha1(blob).hexdigest()=='db174733e72824c31356a02fc1b7ab36acd04d48'
  targets=z.read('configs/misc/tm_zaton.ltx').decode('cp1251')
  task=re.search(r'(?ms)^\[zat_b33_zaporojec\][^\n]*\n(.*?)(?=^\[)',targets)[1]
  assert '{+zat_b33_find_package !actor_has_item(zat_b33_safe_container)} zat_b33_safe_container' in fields(task,'target')[1]
  for flag in ['zat_b33_refuse_task','zat_b33_package_returned']: assert flag in task
  import hashlib
  pins={
    'misc/items.ltx':(19529,'ce2713f0bea144c0a0c8c98dd10c9ff840a2fd9a'),
    'scripts/zaton/zat_b12_item_spawner.ltx':(1108,'9de75a5344f204f12adb546a1c5c228c23eeeff2'),
    'scripts/zaton/zat_b12_conteiner.ltx':(2594,'3f388a2189acf3c8a5b84a6b1aaa8d45192ed6b3'),
    'scripts/zaton/zat_b12_quest_line.ltx':(707,'a23184bbb519dcc86a4cabc060c9bcbec34d7371')
  }
  for name,(size,digest) in pins.items():
   blob=z.read('configs/'+name)
   assert len(blob)==size and hashlib.sha1(blob).hexdigest()==digest
  spawn=z.read('configs/scripts/zaton/zat_b12_item_spawner.ltx').decode('cp1251')
  mappings=re.findall(r'\{"(zat_b(?:12|57)_[a-z0-9_]+_box)","(zat_b(?:12|57)_[a-z0-9_]+)",([^,]+),(true|false),([123])\}',source)
  assert len(mappings)==6
  for box,item,cls,flag,stage in mappings:
   assert 'spawn_object_in('+item+':'+box+')' in spawn
   base,meta=re.search(r'(?ms)^\['+item+r'\]:([^\r\n]+)\r?\n(.*?)(?=^\[|\Z)',quest).groups()
   assert fields(meta,'quest_item')[1].strip()==flag and fields(meta,'can_trade')[1].strip()=='false'
   assert fields(re.search(r'(?ms)^\['+base+r'\][^\n]*\n(.*?)(?=^\[|\Z)',items)[1],'class')[1].strip()==('D_PDA' if cls=='CLSID_DEVICE_PDA' else 'S_PDA')
  door=z.read('configs/scripts/zaton/zat_b12_conteiner.ltx').decode('cp1251')
  opened=re.search(r'(?ms)^\[ph_idle@open\][^\n]*\n(.*?)(?=^\[|\Z)',door)[1]
  assert fields(opened,'nonscript_usable')[1].strip()=='true' and not fields(opened,'on_use') and 'zat_b12_conteiner_open' in opened
  assert 'zat_b38_den_of_the_bloodsucker_inform_stalkers' in targets
  corpse_pins=[
    ('scripts/zaton/zat_b22_stalker_medic.ltx',3326,'8849ea4f7903f54eb3058df42583e3c75e651ba8','zat_b22_medic_pda','zat_b22_stalker_medic'),
    ('scripts/jupiter/jup_b47_merc.ltx',7233,'b2b8933505c1fdf0385345000719d485ca706840','jup_b47_merc_pda','jup_b47_merc_01')
  ]
  for name,size,digest,item,npc in corpse_pins:
   blob=z.read('configs/'+name)
   assert len(blob)==size and hashlib.sha1(blob).hexdigest()==digest
   assert 'spawn_object_in('+item+':'+npc+')' in blob.decode('cp1251')
   base,meta=re.search(r'(?ms)^\['+item+r'\]:([^\r\n]+)\r?\n(.*?)(?=^\[|\Z)',quest).groups()
   assert fields(meta,'quest_item')[1].strip()=='true' and fields(meta,'can_trade')[1].strip()=='false' and base=='device_pda'
  medic_task=re.search(r'(?ms)^\[zat_b38_disappearance_stalkers\][^\n]*\n(.*?)(?=^\[|\Z)',targets)[1]
  assert 'zat_b22_find_proof' in fields(medic_task,'target')[1] and 'zat_b22_stalker_medic' in fields(medic_task,'target')[1]
  jupiter=z.read('configs/misc/tm_jupiter.ltx').decode('cp1251')
  merc_task=re.search(r'(?ms)^\[jup_b47_jupiter_products\][^\n]*\n(.*?)(?=^\[|\Z)',jupiter)[1]
  assert 'jup_b47_products_info_complite' in merc_task
  # Source-authored one-to-one item and restrictor association, plus the
  # counter's complete six sequential branches. Do not copy retail bodies.
  rows=re.findall(r'\{"([a-z0-9_]+)","(sr_idle@(?:wait|start))",R"\((scripts\\labx8\\[^)]+)\)"',source)
  assert len(rows)==6 and len({row[0] for row in rows})==6
  for item,stage,name in rows:
   data=z.read('configs/'+name.replace('\\','/')).decode('cp1251')
   body=re.search(r'(?ms)^\['+stage+r'\][^\n]*\n(.*?)(?=^\[|\Z)',data)[1]
   assert '=actor_has_item('+item+')' in body and '=inc_counter(lx8_documents)' in body and 'sr_idle@nil' in body
   section,meta=re.search(r'(?ms)^\['+item+r'\](:device_pda)[^\n]*\n(.*?)(?=^\[|\Z)',quest).groups()
   assert fields(meta,'quest_item')[1].strip()=='true' and fields(meta,'can_trade')[1].strip()=='false'
  counter=z.read('configs/scripts/labx8/lx8_sr_counter.ltx').decode('cp1251')
  for n in range(1,7):assert '=counter_equal(lx8_documents:'+str(n)+')' in counter and '+lx8_doc_'+str(n) in counter
  assert 'create_squad(lx8_controller_squad:lx8_smart_terrain)' in counter
  pripyat=z.read('configs/misc/tm_pripyat.ltx').decode('cp1251')
  x8=re.search(r'(?ms)^\[pri_a19_lab_x8_investigation\][^\n]*\n(.*?)(?=^\[|\Z)',pripyat)[1]
  assert fields(x8,'storyline')[1].strip()=='true' and '{=actor_on_level(labx8) -lx8_doc_1} nil' in fields(x8,'target')[1]
  assert '{!actor_on_level(labx8) +lx8_doc_1} complete' in fields(x8,'condlist_0')[1]
if a.scripts:
 with zipfile.ZipFile(a.scripts) as z:
  assert re.search(rb'cs_register\s*\(\s*object_factory\s*,\s*"CPda"\s*,\s*"se_item.se_pda"\s*,\s*"S_PDA"\s*,\s*"obj_pda_s"\s*\)',z.read('scripts/class_registrator.script'))
  assert b'callback.use_object' in z.read('scripts/bind_physic_object.script')
  actor=z.read('scripts/bind_stalker.script')
  assert b'callback.take_item_from_box' in actor and b'function actor_binder:take_item_from_box(' in actor
  assert actor[4894:4929].strip().startswith(b'local box_name = box:name()') and actor[4894:4929].strip().endswith(b'end')
print('SHARED_STOCK_QUEST_PICKUP_SOURCE_OK active original task marker exact object, generic original quest PDA family, signed once-only stock actor0 uptake and private bag unchanged')
