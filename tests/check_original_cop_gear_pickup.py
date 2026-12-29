"""Source-only original CoP public jacket/Echo removal, never alias promotion."""
from pathlib import Path
import argparse,zipfile,hashlib,re
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);p.add_argument('--scripts',type=Path);p.add_argument('--configs',type=Path);a=p.parse_args()
r=Path(__file__).resolve().parents[1];q=r/'adapters/openxray16'
def read(n):return (q/n).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:
        idx=s.find(token,at);assert idx>=0,token;at=idx+len(token)
proof=read('cop_equipment_world_script.hpp')
ordered(proof,'se_outfit','cse_alife_item_custom_outfit', '795,930','se_detector','cse_alife_item_detector','16337,16467',
        'cop_medusa::installed()', 'cop_supply::inputs[0]','digest!=pin.stamp','crypto::xr_sha1::calculate','v.end-v.begin>512',
        'luaL_loadbuffer(scratch.vm','lua_pcall(scratch.vm,0,1,0)','code(scratch.vm,1,0)')
ordered(proof,'story_cleanup','get_story_objects_registry','original(vm,getter','lua_getupvalue(vm,getter,1)','story_obj_registry','unregister_by_id','original(vm,cleanup')
ordered(proof,'exact_unregister','crep()->bases().size()!=1','base->get_class_type()','std::strcmp(base->name(),v.base)','"can_save","used_ai_locations"','is_luabind_function','lua_rawequal(vm,native,-1)','member(vm,userdata,"on_unregister")','*actual==expected.unregister','environment(vm,fn,"se_item")','resolve(vm,fn,v.base)','lua_touserdata(vm,-1)!=base','unregister_story_object_by_id','original(vm,helper','environment(vm,helper,nullptr)','resolve(vm,helper,"story_objects")')
ordered(proof,'klass(vm,"se_item",out->kind->alias)','luabind::get_back_reference','exact_instance','no_secret','exact_unregister','story_cleanup','cop_medusa::story_absent','cop_medusa::treasure_absent','lua_cpcall(vm,inspect','lua_settop(vm,top)')
assert 'lua_call(' not in proof and 'lua_gettable(' not in proof
native=read('ground_loot_native.inc')
for kind,alias,stock in [('jacket','E_STLK  ','CSE_ALifeItemCustomOutfit'),('echo','DET_SIMP','CSE_ALifeItemDetector')]:
    section=native.split(f'ordinary_{kind}_source(',1)[1].split('\n}\n',1)[0]
    ordered(section,(f'{kind}_native::config(value)' if kind=='jacket' else f'{kind}_native::config()'), f'xray::make_clsid("{alias}")','obj.GetClassId()!=config->class_id','obj.story_id()!=INVALID_STORY_ID','GetScriptBinderObject','supply.IsQuestItem()','public_server(obj)',f'dynamic_cast<const {stock}*>(e)',f'typeid(*alias)==typeid({stock})','pSettings->line_exist','"story_id"','!alias->m_upgrades.empty()',f'cop_equipment::ordinary(personal::Kind::{kind},*e)',f'{kind}_native::native_entity(*e,*config)','!e->can_save()','m_tSpawnID!=ALife::_SPAWN_ID(-1)','!e->m_ini_file->sections().empty()','e->m_ini_string.size()','graph().level().object','ground_position')
ordered(native,'ordinary_jacket_source(*selected,*item,checked,outfit)','ordinary_echo_source(*selected,*item,checked)','source.cop_gear_alias=','pickup::journal().begin','selected->DestroyObject()','server_returned(*key,pickup_server_absent(*key)','Status poll_pickup','if(current)return S::pending','k.cop_gear_alias','cop_equipment::removed(k.kind,k.id)','complete_removal(k,true')
key=read('managed_world_drop.hpp');ordered(key,'std::optional<Box> box{}','bool cop_gear_alias{}','a.cop_gear_alias==b.cop_gear_alias','k.cop_gear_alias&&(k.kind!=personal::Kind::jacket&&k.kind!=personal::Kind::echo','begin_box(Key k','k.cop_gear_alias&&k.kind!=personal::Kind::jacket&&k.kind!=personal::Kind::echo')
pending=read('pending_inventory_native.inc')
ordered(pending,'jacket_available','jacket_native::mesh_exists','echo_available','echo_native::mesh_exists','jacket_drop_available','actual->class_id==CLSID_EQUIPMENT_STALKER','echo_drop_available','actual->class_id==CLSID_DETECTOR_SIMPLE','poll_pickup','journal().credited','custody_.note_jacket_world','custody_.note_echo_pickup','custody_.note_medusa_pickup')
assert 'object->on_unregister();' in (a.engine/'src/xrGame/alife_simulator_base2.cpp').read_text()
assert 'luabind_class_item1(CSE_ALifeItemCustomOutfit, "cse_alife_item_custom_outfit", CSE_ALifeItem)' in (a.engine/'src/xrServerEntities/xrServer_Objects_ALife_Items_script2.cpp').read_text(encoding='utf-8-sig')
assert 'luabind_class_item1(CSE_ALifeItemDetector, "cse_alife_item_detector", CSE_ALifeItem)' in (a.engine/'src/xrServerEntities/xrServer_Objects_ALife_Items_script.cpp').read_text(encoding='utf-8-sig')
if a.scripts:
    with zipfile.ZipFile(a.scripts) as z:
        data=z.read('scripts/se_item.script')
        for name,begin,end,base in [('se_outfit',795,930,b'cse_alife_item_custom_outfit'),('se_detector',16337,16467,b'cse_alife_item_detector')]:
            sig=f'function {name}:on_unregister()'.encode();assert data[begin-len(sig):begin]==sig
            assert data[begin:end].endswith(b'end')
            assert b'unregister_story_object_by_id(self.id)' in data[begin:end] and base+b'.on_unregister( self )' in data[begin:end]
            assert b'on_register(' not in data[begin:end] and b'treasure_manager' not in data[begin:end]
        pins=read('cop_world_supply_script.hpp');matches=re.findall(r'\{"([^\"]+\.script)",(\d+),UINT64_C\(0x([0-9a-f]+)\),\{\{([^}]+)\}\}\}',pins)
        for name,length,stamp,hexbytes in matches:
            source=z.read('scripts/'+name);digest=14695981039346656037
            for b in source:digest=((digest^b)*1099511628211)&((1<<64)-1)
            assert len(source)==int(length) and digest==int(stamp,16) and hashlib.sha1(source).digest()==bytes(int(x,16) for x in hexbytes.split(','))
if a.configs:
    with zipfile.ZipFile(a.configs) as z:
        for path,section,cls in [('configs/misc/outfit.ltx','novice_outfit','E_STLK'),('configs/misc/devices.ltx','detector_simple','DET_SIMP')]:
            text=z.read(path).decode('cp1251');block=re.split(r'^\s*\[',re.split(r'^\s*\['+section+r'\]',text,flags=re.M)[1],maxsplit=1,flags=re.M)[0]
            assert re.search(r'^\s*class\s*=\s*'+cls+r'(?:\s|;|$)',block,re.M)
            assert not re.search(r'^\s*(script_binding|custom_data|story_id)\s*=',block,re.M)
print('ORIGINAL_COP_GEAR_PICKUP_SOURCE_OK exact original generated stock jacket/Echo server script unregister, retained variant and actual native removal/private receipt; no script alias public drop')
