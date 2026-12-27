"""Factory-tag composition, actual CoP private use gates, optional private reference check."""
from pathlib import Path
import argparse
import re
import sys
import zipfile

root = Path(__file__).resolve().parents[1]
p = argparse.ArgumentParser()
p.add_argument('--engine', type=Path, required=True)
p.add_argument('--configs', type=Path)
p.add_argument('--scripts', type=Path)
a = p.parse_args()
sys.path.insert(0, str(root/'tools'))
from patch_cop_factory_pair import edits

base=a.engine/'src/xrServerEntities'
if b'OXRMP_SCRIPT_PAIR_WITNESS_PRESENT' in (base/'object_factory.h').read_bytes():
    cpp=(base/'object_factory_script.cpp').read_text(encoding='utf-8-sig')
else:
    cpp=edits(a.engine,{})[base/'object_factory_script.cpp'].decode('utf-8-sig')
def ordered(s, *tokens):
    cursor=0
    for token in tokens:
        at=s.find(token,cursor); assert at>=0,token
        cursor=at+len(token)

ordered(cpp, 'actualize();', 'std::lower_bound', '(*(found + 1))->clsid() == cls',
        'dynamic_cast<const OXRMP_PairedFactoryEntry*>', 'entry->script_clsid()', 'entry->client_name', 'entry->server_name')
ordered(cpp, 'function_object(client_class, client', 'function_object(server_class, server',
        'add(xr_new<OXRMP_PairedFactoryEntry>', 'void CObjectFactory::register_script_class(LPCSTR unknown_class',
        'add(xr_new<CObjectItemScript>(creator, creator')
q=root/'adapters/openxray16'
cat=(q/'resident_medkit.hpp').read_text()
ordered(cat,'static bool config(personal::Kind','ordinary_config(entry,entry->cls)','private_identity(personal::Kind',
        'if(cls==base->cls)return *base','cls==cop_food&&g_object_factory->OXRMP_MatchesScriptPair','"CFoodItem","se_item.se_eatable","obj_food_s"',
        'private_recipe(personal::Kind','private_identity(kind)','ordinary_config(&*entry,entry->cls)','eat_portions_num','return entry;')
bag=(q/'managed_stock_ruck.hpp').read_text()
ordered(bag,'create_local(', 'r.cls==resident_inventory::NativeSupply::cop_food','std::make_unique<Local<CFoodItem>>',
        'unit_ok(', 'NativeSupply::private_identity(u.kind)','e.m_tClassID!=o.GetClassId()','o.GetClassId()!=r->cls','prepare(const personal::State&',
        'NativeSupply::private_recipe(row.kind)','local=create_local(*r)','e.reset(xr_new<CSE_ALifeItem>(r->section))','unit_ok(next.back(),false)')
promote=(q/'managed_world_drop_registry.inc').read_text()
assert 'NativeSupply::private_recipe' not in promote and 'NativeSupply::config' in promote
ground=(q/'ground_loot_native.inc').read_text()
ordered(ground,'confirm_promoted(', 'obj->GetClassId()!=recipe->cls','exact_cop_food(', 'Native::cop_food',
        'entity.m_ini_file&&!entity.m_ini_file->sections().empty()', 'cop_supply::ordinary(entity)',
        'begin_pickup(CActor&','NativeSupply::private_recipe(kind)','!exact_cop_food(*obj,*kit,*e,*recipe)',
        '!exact_cop_food(*selected,*item,*entity,*recipe)','pickup::journal().begin','selected->DestroyObject()')
items=(q/'managed_consumable_native.hpp').read_text()
ordered(items, 'NativeSupply::private_recipe(kind)','ordinary_script_domain()','SMedicineInfluenceValues values;values.Load',
        'if(timed||stock->cls!=','kind==personal::Kind::antirad&&booster.m_type==eBoostRadiationRestore',
        'effect.radiation_rate','kind!=personal::Kind::antirad&&booster.m_type==eBoostHpRestore','effect.rate','else return {}','managed_medkit::valid(effect)')
apply=(q/'managed_consumable_native.inc').read_text()
ordered(apply, 'HostParticipant::apply_metabolism_supply','if(r.timed&&!paid.apply_stock(*r.timed))return false','OXRMP_CommitMetabolismSupply','if(r.timed)wound_medicine_=paid')
stock=(a.engine/'src/xrGame/ActorCondition.cpp').read_text(encoding='utf-8-sig')
assert 'BoostRadiationRestore(const float value) { m_change_v.m_fV_Radiation += value; }' in stock
w=(q/'managed_wound_native.inc').read_text()
ordered(w,'BoostHpRestore(health_restore)','CEntityCondition::UpdateHealth();','BoostRadiationRestore(radiation_restore);',
        'CEntityCondition::UpdateRadiation();','m_change_v.m_fV_Radiation=rad_base;',
        'wound_medicine_.advance','OXRMP_TickWounds(actor_,seconds,restore->bleeding,restore->hp,metabolism_clock_bound_,psy_clock_bound_,restore->radiation,armor,medusa?medusa->due:0.f,worn_paid,worn_rad_paid,worn_belt_treatment_paid)')
assert 'wound_medicine_.active()||r->managed->medkit_fault)return false' in (q/'native_guest_registry.hpp').read_text()
if bool(a.configs)!=bool(a.scripts):p.error('supply both private references or neither')
if a.configs:
    # Private check: load only known entries as data, never execute a script.
    with zipfile.ZipFile(a.configs) as z:ini=z.read('configs/misc/items.ltx').decode('cp1251')
    def fields(key):
        body=re.search(r'(?ms)^\['+key+r'\]([^\r\n]*)(.*?)(?=^\[|\Z)',ini);assert body,key
        d={}
        for row in body[2].splitlines():
            row=row.partition(';')[0].strip()
            if '=' in row and not row.startswith('//'):
                k,v=row.split('=',1);d[k.strip()]=v.strip()
        return body[1].strip(),d
    _,base=fields('booster')
    for name in ['medkit','bandage','antirad','bread','kolbasa','conserva']:
        parent,own=fields(name);assert parent==':booster'
        merged={**base,**own};assert merged['class']=='S_FOOD'
        rates={k for k,v in merged.items() if k.startswith('boost_') and k!='boost_time' and float(v)}
        expected={'medkit':{'boost_health_restore','boost_bleeding_restore'},'bandage':{'boost_bleeding_restore'},'antirad':{'boost_radiation_restore'}}
        assert rates==expected.get(name,{'boost_health_restore'}) and float(merged['boost_time'])>0
        if name in {'bread','kolbasa','conserva'}:
            # Exact original positive satiety + HP-only timer is the only
            # food coexistence lane, not active radiation or wound medicine.
            assert float(merged['eat_satiety'])>0 and float(merged['boost_health_restore'])>0
            assert all(float(merged.get(k,0))==0 for k in ('eat_health','eat_power','eat_radiation','eat_max_power','wounds_heal_perc','eat_alcohol'))
        if name in {'medkit','bandage'}:
            # Both original supplies are timed positive wound medicine,
            # never an arbitrary immediate HP, wound or radiation effect.
            assert float(merged['boost_bleeding_restore'])>0
            assert all(float(merged.get(k,0))==0 for k in ('eat_health','eat_power','eat_satiety','eat_radiation','eat_max_power','wounds_heal_perc','eat_alcohol'))
        if name=='antirad':
            assert float(merged['boost_radiation_restore'])>0
            # No immediate dose is folded into the queued V13 artifact delta.
            assert all(float(merged.get(k,0))==0 for k in ('eat_health','eat_power','eat_satiety','eat_radiation','eat_max_power','wounds_heal_perc','eat_alcohol'))
    with zipfile.ZipFile(a.scripts) as z:
        reg=z.read('scripts/class_registrator.script').decode('cp1251')
        assert re.search(r'cs_register\s*\(\s*object_factory\s*,\s*"CFoodItem"\s*,\s*"se_item.se_eatable"\s*,\s*"S_FOOD"\s*,\s*"obj_food_s"\s*\)',reg)
        se=z.read('scripts/se_item.script')
        assert b'function se_eatable:on_register()' in se and b'function se_eatable:on_unregister()' in se
    print('Private CoP references matched all six installed recipe classes and their active boost families.')
print('COP_PRIVATE_CONSUMABLE_SOURCE_OK registered original private supply factory, native medical, timed food and radiation paths; public ALife remains separate')
