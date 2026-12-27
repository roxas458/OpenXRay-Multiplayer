"""Read-only true private stock PM item and CSE resource/lifetime audit."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=engine/'src/xrGame';entities=engine/'src/xrServerEntities'
assert 'ADD(CWeaponPM, CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_PM' in (entities/'object_factory_register.cpp').read_text(encoding='utf-8-sig')
weapon=(stock/'Weapon.cpp').read_text(encoding='utf-8-sig')
assert 'void CWeapon::SetAmmoElapsed(int ammo_count)' in weapon and 'l_cartridge.Load(m_ammoTypes[m_ammoType].c_str(), m_ammoType)' in weapon
assert 'void CCartridge::Load(' in (stock/'WeaponAmmo.cpp').read_text(encoding='utf-8-sig')
assert 'void CGameObject::cNameVisual_set(' in (stock/'GameObject.cpp').read_text(encoding='utf-8-sig')
native=(root/'adapters/openxray16/managed_stock_pm.hpp').read_text()
recipe=(root/'adapters/openxray16/managed_pm_recipe.hpp').read_text()
patch=(root/'tools/patch_host_resources.py').read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
assert 'template<class Native> class LocalStock final:public Native,public LocalPM' in native and 'friend class oxrmp::managed_supply::LocalPM;' in patch
assert 'row.kind==personal::Kind::pm' in recipe and 'row.rounds<=capacity_for(row)' in recipe
cartridge=(root/'adapters/openxray16/managed_stock_cartridge.hpp').read_text()
ordered(native,'item_script_policy::protected_section', 'weapon_class(r,s,family)','pm_recipe::ammo(', 'cartridge_recipe::read(')
# The supplied stock CoP registration chooses WP_PM and AMMO_S. Accept a
# local alias only after the actual expected script registration is observed.
assert 'xray::make_clsid("WP_PM   ")' in native and '"CWeaponPM","se_item.se_weapon_magazined","wpn_pm_s"' in native
assert 'xray::make_clsid("AMMO_S  ")' in cartridge and '"CWeaponAmmo","se_item.se_ammo","wpn_ammo_s"' in cartridge
assert 'OXRMP_MatchesScriptPair' in cartridge and 'OXRMP_SCRIPT_PAIR_WITNESS_PRESENT' in cartridge
assert 'this->GetClassId()=config_.class_id' in native and 'e.m_tClassID!=config_.class_id' in native
assert 'class_id==b.class_id' in cartridge and 'class_id' in native.split('bool operator==(const Config& b)')[1].split('};')[0]

ordered(cartridge,'GMLib.GetMaterial(WEAPON_MATERIAL_NAME)', 'GMLib.GetMaterialIdx(WEAPON_MATERIAL_NAME)', 'same_params(')
ordered(native,'CHudItemObject::_construct()', 'm_ammoTypes.push_back(', 'm_DefaultCartridge.Load(', 'SetAmmoElapsed(', 'model_Create(', 'model_=visual', 'NameVisual=')
ordered(native,'create_pm_entity(', 'xr_new<CSE_ALifeItemWeaponMagazined>', 'entity->init()', 'entity->a_elapsed=row.rounds', 'entity->m_fCondition=')
assert 'm_magazine.size()' in native and 'same_cartridge' in native and 'e.a_elapsed' in native and 'e.m_addon_flags.get()' in native
assert 'model_Delete(this->renderable.visual)' in native and 'm_pInventory||this->H_Parent()' in native
assert 'std::optional<personal::Item> pm_exact(' in native and 'dynamic_cast<const LocalPM*>' in native
rounds=native[native.index('bool set_rounds(CSE_ALifeItem& base'):native.index('public:\n    ~LocalStock')]
assert 'friend class StockRuck;' in native
ordered(rounds,'expected==row_', 'base.ID_Parent!=this->H_Parent()->ID()', 'm_magazine.capacity()', 'exact(base,expected.id)',
        'SetAmmoElapsed(count)', 'entity->a_elapsed=count;row_.rounds=count', 'set(rounds)', 'set(old)', 'std::terminate()')
for forbidden in ('->net_Spawn(', 'CWeapon::net_Spawn(', '->FireStart(', '->Activate(', '->setReady(', '->cNameVisual_set('):
    assert forbidden not in '\n'.join(line.split('//',1)[0] for line in native.splitlines())
print('actual private stock PM model and loaded cartridge magazine, exact local/CSE proof and inverse, no generic spawn/activation')
