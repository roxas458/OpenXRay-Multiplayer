"""Original CoP direct gravitational Medusa; exact ordinary scripted frontend cleanup."""
import argparse,zipfile,hashlib,re
from pathlib import Path
r=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser()
p.add_argument('--engine',type=Path,required=True)
p.add_argument('--configs',type=Path)
p.add_argument('--scripts',type=Path)
a=p.parse_args()
def read(path):return (r/path).read_text()
def ordered(s,*tokens):
    i=0
    for t in tokens:
        at=s.find(t,i);assert at>=0,t;i=at+len(t)
stock=a.engine/'src'
assert 'ADD(CGraviArtefact, CSE_ALifeItemArtefact, CLSID_ARTEFACT' in (stock/'xrServerEntities/object_factory_register.cpp').read_text()
assert 'm_fJumpHeight = pSettings->r_float(section, "jump_height");' in (stock/'xrGame/GraviArtifact.cpp').read_text()
assert 'm_ItemCurrPlace.base_slot_id = sl + 1;' in (stock/'xrGame/inventory_item.cpp').read_text()
assert 'm_bCanSpawnZone = !!pSettings->line_exist("artefact_spawn_zones", section)' in (stock/'xrGame/Artefact.cpp').read_text()
native=read('adapters/openxray16/managed_stock_medusa.hpp')
ordered(native,'cop_class=CLSID_ARTEFACT','const bool gravi=r.cls(s,cop_class)','bind_artefact.bind','r.present(s,"story_id")','use1_functor','c.class_id=gravi?cop_class:native_class','c.spawn_zone=r.ini->line_exist','if(!gravi&&c.spawn_zone)return {}','r.number(s,"jump_height"','raw_slot=r.text(s,"slot")','"-1"','r.ini->r_u32(s,"slot")==UINT32_MAX','c.slot=*slot==UINT32_MAX?NO_ACTIVE_SLOT','e->m_tClassID==c.class_id','dynamic_cast<const CGraviArtefact*>','OXRMP_PassiveJumpHeight()!=c.jump_height','a.m_bCanSpawnZone!=c.spawn_zone','template<class Base> class LocalMedusa','this->GetClassId()=config_.class_id','OXRMP_LoadPassiveArtefactParameters','this->m_fJumpHeight=config_.jump_height','ActivateItem()override{return false;}','Action(u16,u32)override{return false;}','this->CurrPlace()!=eItemPlaceRuck','LocalMedusa<CGraviArtefact>::create(row)','LocalMedusa<CElectricBall>::create(row)')
patch=read('tools/patch_host_resources.py')
assert 'OXRMP_PassiveJumpHeight() const noexcept { return m_fJumpHeight; }' in patch
binder=read('adapters/openxray16/cop_medusa_script.hpp')
ordered(binder,'bind_artefact.script','db.script','bind_anomaly_zone.script','treasure_manager.script','cop_supply::installed()','FS.GetFileDesc(file)','crypto::xr_sha1::calculate','constexpr Slice slices[]','luaL_loadbuffer(scratch.vm','exact_code(','story_absent(','"story_id_by_id"','"id_by_story_id"','treasure_absent(','"items_from_secrets"','anomaly_absent(','"artefact_ways_by_id"','"artefact_points_by_id"','"parent_zones_by_artefact_id"','native_cleanup(','"object_binder"','member(vm,userdata,"net_destroy")','exact_code(vm,destroy,expected,0)','is_luabind_function(vm,-1)','property_tag','lua_rawequal(vm,property,-1)','exact_code(vm,del,expected,1)','storage(','registered_class<CScriptGameObject>::id','binder->m_object->object()!=out->object','get_back_reference(vm,binder)','native_cleanup','storage(vm,out->id,binder->m_object)','storage(vm,out->id,nullptr)','anomaly_absent(vm,out->id)','story_absent(vm,out->id','treasure_absent(vm,out->id','lua_cpcall(vm,inspect')
assert 'lua_call(' not in binder and 'lua_gettable(' not in binder
ground=read('adapters/openxray16/ground_loot_native.inc')
ordered(ground,'ordinary_medusa_source(','typeid(obj)!=typeid(CGraviArtefact)','bool(obj.GetScriptBinderObject())!=config->script_binding','medusa_native::native_entity','cop_medusa::ordinary(obj.ID(),&obj)','ordinary_medusa_source(*obj,*kit,at)','ordinary_medusa_source(*selected,*item,checked,&anomaly)','selected->DestroyObject()','poll_pickup(const pickup::Key& k)','if(current)return S::pending','cop_medusa::ordinary(k.id,nullptr)','complete_removal(k,true')
if a.configs:
    with zipfile.ZipFile(a.configs) as z:
        cfg=z.read('configs/misc/artefacts.ltx').decode('cp1251')
        base=z.read('configs/defines.ltx').decode('cp1251')
    def fields(text,key):
        match=re.search(r'(?ms)^\['+key+r'\]([^\r\n]*)(.*?)(?=^\[|\Z)',text);assert match,key
        d={}
        for line in match[2].splitlines():
            line=line.partition(';')[0]
            if '=' in line:
                k,v=line.split('=',1);d[k.strip()]=v.strip()
        return match[1].strip(),d
    parent,b=fields(cfg,'af_base');assert parent==':identity_immunities'
    parent,c=fields(cfg,'af_medusa');assert parent==':af_base'
    orig={**fields(base,'identity_immunities')[1],**b,**c}
    assert orig['class']=='ARTEFACT' and orig['slot']=='-1' and orig['script_binding']=='bind_artefact.bind'
    assert float(orig['jump_height'])>0 and orig['can_be_controlled']=='true' and orig['belt']=='true'
    assert 'af_medusa' in fields(cfg,'artefact_spawn_zones')[1]
if a.scripts:
    with zipfile.ZipFile(a.scripts) as z:
        pins=re.findall(r'\{"([^"]+\.script)",(\d+),UINT64_C\(0x([0-9a-f]+)\),\{\{([^}]+)\}\}\}',binder)
        expected={'bind_artefact.script','db.script','bind_anomaly_zone.script','treasure_manager.script',
                  'pda.script','xr_conditions.script'}
        assert len(pins)==len(expected) and {row[0] for row in pins}==expected
        for name,length,stamp,hexbytes in pins:
            data=z.read('scripts/'+name);digest=14695981039346656037
            for byte in data:digest=((digest^byte)*1099511628211)&((1<<64)-1)
            assert len(data)==int(length) and digest==int(stamp,16)
            assert hashlib.sha1(data).digest()==bytes(int(x,16) for x in hexbytes.split(','))
        for name,begin,end,signature in [('bind_artefact',2131,2196,b'function artefact_binder:net_destroy(server_object)'),
             ('db',1317,1351,b'function del_obj( obj )'),('treasure_manager',9070,9214,b'function get_treasure_manager()')]:
            data=z.read('scripts/'+name+'.script')
            assert data[begin-len(signature):begin]==signature and data[begin:end].endswith(b'end')
print('ORIGINAL_MEDUSA_NATIVE_SOURCE_OK direct original gravitational artifact class, original binder removal and exact postcondition, guarded passive native custody; anomaly and treasure untouched')
