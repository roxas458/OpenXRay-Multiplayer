"""Static regression: exact private CoP jacket/detector class, no public alias spawn."""
import sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
ENGINE=Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/'engines/openxray16'
def text(rel):return (ROOT/rel).read_text()
def view(filename,start,stop):return text(filename).split(start,1)[1].split(stop,1)[0]
def ordered(s,*tokens):
    i=0
    for t in tokens:
        assert t in s[i:],t
        i=s.index(t,i)+len(t)
directory='adapters/openxray16/'
cartridge=directory+'managed_stock_cartridge.hpp'
reader=view(cartridge,'std::optional<CLASS_ID> stock_class(', 'inline std::optional<CLASS_ID> jacket_class(')
ordered(reader,'if(cls(section,native))return native;','#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT)',
        'if(cls(section,alias)&&g_object_factory&&g_object_factory->OXRMP_MatchesScriptPair(alias,client,server,script_id))return alias;',
        'return {};')
source=(ENGINE/'src/xrServerEntities/xrServer_Object_Base.cpp').read_text(encoding='utf-8-sig')
assert 'm_tClassID = TEXT2CLSID(pSettings->r_string(caSection, "class"));' in source
for name,legacy,alias,client,server,script,se,curr in (
        ('jacket','CLSID_EQUIPMENT_STALKER','E_STLK  ','CStalkerOutfit','se_item.se_outfit','equ_stalker_s','CSE_ALifeItemCustomOutfit','OUTFIT_SLOT'),
        ('echo','CLSID_DETECTOR_SIMPLE','DET_SIMP','CSimpleDetector','se_item.se_detector','detector_simple_s','CSE_ALifeItemDetector','DETECTOR_SLOT')):
    helpers=text(cartridge)
    func=view(cartridge,f'std::optional<CLASS_ID> {name}_class(', f'\n}}\n')
    ordered(func,f'{name}_recipe::section','!g_object_factory','item_script_policy::protected_section(r.ini,s)',
        f'return r.stock_class(s,{legacy},xray::make_clsid("{alias}"),"{client}","{server}","{script}");')
    slot=view(cartridge,f'inline bool matches_{name}(', '\n}\n')
    ordered(slot,(f'{name}_class(Reader{{}},value)' if name=='jacket' else f'{name}_class(Reader{{}})'),'item.object().GetClassId()==*cls',
        ('!std::strcmp(actual,jacket_recipe::section_for(value))' if name=='jacket' else f'!std::strcmp(item.object().cNameSect().c_str(),{name}_recipe::section)'))
    fn=directory+f'managed_stock_{name}.hpp'
    s=text(fn)
    ordered(s,'struct Config {','CLASS_ID class_id{};',('std::tie(section,class_id,' if name=='jacket' else 'std::tie(class_id,'),('std::tie(b.section,b.class_id,' if name=='jacket' else 'std::tie(b.class_id,'),
        (f'cartridge_recipe::{name}_class(r,section)' if name=='jacket' else f'cartridge_recipe::{name}_class(r)'),'if(!cls||',('Config c;c.section=section;c.class_id=*cls' if name=='jacket' else 'Config c;c.class_id=*cls'),
        'inline bool native_entity(',f'dynamic_cast<const {se}*>(&base)',f'typeid(*e)==typeid({se})',
        'e->m_tClassID==c.class_id',('!std::strcmp(e->s_name.c_str(),jacket_recipe::section_for(c.section))' if name=='jacket' else f'!std::strcmp(e->s_name.c_str(),{name}_recipe::section)'),
        ('const auto now=jacket_native::config(row_.native_outfit)' if name=='jacket' else 'const auto now='+name+'_native::config()'),'!(*now==config_)',
        'GetClassId()=config_.class_id;',('cNameSect_set(section)' if name=='jacket' else f'cNameSect_set({name}_recipe::section)'),
        f'm_ItemCurrPlace.base_slot_id={curr}','exact(const CSE_ALifeItem& e','GetClassId()!=config_.class_id',
        f'{name}_native::native_entity(e,config_', 'public_drop_ready(',f'return config_.class_id=={legacy}&&',
        f'create_{name}_entity(',(f'xr_new<{se}>(section)' if name=='jacket' else f'xr_new<{se}>({name}_recipe::section)'),'e->init()',f'{name}_native::native_entity(*e,*cfg')
    # Exact CSE constructor result, never overwrite a mounted class ID to
    # native or use the script factory to fabricate an owned row.
    assert 'm_tClassID=' not in s.replace('m_tClassID==','')
    assert all(t not in s for t in ('g_object_factory->client_object(', 'g_object_factory->server_object(', 'script_engine().create('))
    public=view(directory+'pending_inventory_native.inc', f'bool {name}_available(const guest_story::Scope& exact)const', '#else')
    ordered(public,f'{name}_native::config()',f'{name}_native::mesh_exists(*actual)')
    drop=view(directory+'pending_inventory_native.inc', f'bool {name}_drop_available(const guest_story::Scope& exact)const', '#else')
    ordered(drop,f'{name}_native::config()',f'actual->class_id=={legacy}',f'{name}_available(exact)')
    # Original public aliases may now be removed only with their precise
    # original script cleanup proof; direct promotion remains unavailable.
    ground=view(directory+'ground_loot_native.inc',f'ordinary_{name}_source(', '\n}\n')
    ordered(ground,(f'{name}_native::config(value)' if name=='jacket' else f'{name}_native::config()'), f'xray::make_clsid("{alias}")','obj.GetClassId()!=config->class_id',
        f'cop_equipment::ordinary(personal::Kind::{name},*e)',f'{name}_native::native_entity(*e,*config)')
    assert f'obj.GetClassId()=={legacy}' in text(directory+'native_world_props_capture.hpp')
    assert f'e.m_tClassID!={legacy}' in text(directory+'managed_world_drop_registry.inc')
pm=text(directory+'managed_stock_pm.hpp')
echo=text(directory+'managed_stock_echo.hpp')
ordered(pm,'!cartridge_recipe::matches_echo(*detector)','detector->m_pInventory!=inv',
    'detector->object().H_Parent()!=actor','std::count(inv->m_all.begin(),inv->m_all.end(),detector)',
    '!cartridge_recipe::matches_jacket(*outfit)','outfit->m_pInventory!=inv','outfit->object().H_Parent()!=actor',
    'std::count(inv->m_all.begin(),inv->m_all.end(),outfit)')
ordered(echo,'!cartridge_recipe::matches_jacket(*outfit)','outfit->m_pInventory!=inv',
    'outfit->object().H_Parent()!=actor','std::count(inv->m_all.begin(),inv->m_all.end(),outfit)')
ruck=text(directory+'managed_stock_ruck.hpp')
ordered(ruck,'e.m_tClassID!=o.GetClassId()','else if(jacket)','jacket_exact(*u.local','else if(echo)','echo_exact(*u.local')
assert 'state.outfit||(state.detector&&state.hand)' in text(directory+'pending_inventory_activation.hpp')
print('COP_PRIVATE_EQUIPMENT_SOURCE_OK exact mounted class pair, native local/CSE readback and co-presence; original removal proof separated from direct public drop')
