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
ordered(source,'OXRMP_StockQuestPickupUseCallback()', 'm_callbacks->find(GameObject::eUseObject)','OXRMP_CallbackFunctor()', 'box::installed()', 'cs::code(l,lua_gettop(l),0)','cs::environment', 'luabind::get_back_reference(l,p->binder)&&lua_rawequal')
ordered(source,'task_target(', 'stock_quest::owner_rows(registry)', 'OXRMP_TaskRows()', 'OXRMP_MapLocationRows()', 'task->GetTaskState()!=eTaskStateInProgress', 'objective.GetTaskState()!=eTaskStateInProgress','objective.m_map_object_id!=id','!spot||found','native.location==spot','native.object_id!=id','spot->ObjectID()!=id','spot->m_owner_task_id!=task->m_ID','OXRMP_MapProjectionCurrent','spot->OXRMP_MapOwnerEntity()!=&entity')
ordered(source,'original_passive_pda(', 'box::no_treasure(obj.ID())', 'cs::exact_instance(l,lua_gettop(l),cls,"se_pda")', 'cs::no_secret', 'box::native_relcase', 'box::inert_storage')
ordered(source,'aimed(CActor& guest)', 'host_ruck_anchor()', 'guest.cam_FirstEye()->Direction()', 'RayPick(eye.origin,eye.direction,3.f', 'smart_cast<CPda*>(direct.O)', 'geom::in_range', 'obj->H_Parent()', 'bool(obj->IsQuestItem())', 'r_bool(section,"quest_item")', 'r_bool(section,"can_trade")', 'OXRMP_MatchesScriptPair','campaign_native::host_world_row', 'entity->ID_Parent!=UINT16_MAX','passive_ini', 'inv.CanTakeItem(obj)', 'task_target(id,*entity)','!obj->IsQuestItem()&&!package_lineage(*obj,*task->first)','obj->OXRMP_StockQuestPickupUseCallback()', 'original_passive_pda(*obj,*entity)', 'other->children.begin()', 'return Source{')
ordered(offer,'struct Offer','const void* task','std::string section,task_id','task==o.task&&marker==o.marker','task_id==o.task_id&&received==o.received')
ordered(source,'bool begin(CActor& guest','role.alive()', 'source->same(offered)', 'same_scene(p)','active()=p;','::Game().SendPickUpEvent(g_actor->ID(),source->id)')
ordered(source,'Result observe(', 'pending->role.same(role)', 'same_scene(p)', 'item->spawn_time()!=p.source.spawn', 'entity!=p.source.entity','entity->ID_Parent==UINT16_MAX','Result::pending','entity->ID_Parent!=g_actor->ID()', 'item->H_Parent()!=g_actor', 'std::count(inv.m_all.begin()', 'inv.GetItemFromInventory', 'std::count_if(inv.m_all.begin()', 'count!=1||e!=host||++parents!=1','parents!=1','pending.reset();return Result::delivered;')
ordered(source,'bool package_lineage(CPda& obj,const CGameTask& task)','zat_b33_safe_container','std::strcmp(task.m_ID.c_str(),"zat_b33_zaporojec")','g_actor->HasInfo("zat_b33_find_package")','g_actor->HasInfo("zat_b33_refuse_task")','g_actor->HasInfo("zat_b33_package_returned")','text("story_id",section)','cop_resource','observe_registered_pair(GEnv.ScriptEngine->lua(),section,obj.ID(),true)==trace::Pair::matched')
assert 'bool(item->IsQuestItem())!=p.source.quest_flag' in source and 'quest_flag==o.quest_flag' in offer
assert 'zat_b57_gas' not in source # stock task targets a box; not the gas item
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
# Original metadata demonstrates this is a family, not a bespoke quest.
if a.configs:
 with zipfile.ZipFile(a.configs) as z:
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
if a.scripts:
 with zipfile.ZipFile(a.scripts) as z:
  assert re.search(rb'cs_register\s*\(\s*object_factory\s*,\s*"CPda"\s*,\s*"se_item.se_pda"\s*,\s*"S_PDA"\s*,\s*"obj_pda_s"\s*\)',z.read('scripts/class_registrator.script'))
  assert b'callback.use_object' in z.read('scripts/bind_physic_object.script')
print('SHARED_STOCK_QUEST_PICKUP_SOURCE_OK active original task marker exact object, generic original quest PDA family, signed once-only stock actor0 uptake and private bag unchanged')
