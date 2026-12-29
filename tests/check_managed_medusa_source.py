#!/usr/bin/env python3
"""Read-only proof of the exact native revealed Jellyfish custody provider."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else r/'engines/openxray16'
def read(p):return (r/p).read_text(encoding='utf-8-sig')
def stock(p):return (engine/'src'/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
factory=stock('xrServerEntities/object_factory_register.cpp')
assert 'ADD(CElectricBall, CSE_ALifeItemArtefact, make_clsid("SCRPTART")' in factory
assert 'ADD(CGraviArtefact, CSE_ALifeItemArtefact, CLSID_ARTEFACT' in factory
assert 'void CElectricBall::Load(LPCSTR section) { inherited::Load(section); }' in stock('xrGame/ElectricBall.cpp')
artefact=stock('xrGame/Artefact.cpp')
ordered(artefact,'void CArtefact::Load','inherited::Load(section)','m_sParticlesName','m_bLightsEnabled','m_fHealthRestoreSpeed',
        'm_fRadiationRestoreSpeed','m_fSatietyRestoreSpeed','m_fPowerRestoreSpeed','m_fBleedingRestoreSpeed',
        'm_ArtefactHitImmunities.LoadImmunities','m_bCanSpawnZone','m_af_rank','m_additional_weight','bool CArtefact::net_Spawn')
assert 'm_fAnomalyValue = 100.f' in stock('xrServerEntities/xrServer_Objects_ALife_Items.cpp')
patch=read('tools/patch_host_resources.py')
assert 'void OXRMP_LoadPassiveArtefactParameters(LPCSTR section);' in patch and 'inherited::Load(section);\\n    OXRMP_LoadPassiveArtefactParameters(section);' in patch
# Compose the actual patched header in memory against pinned stock. NameVisual
# is private in CGameObject, and both LocalMedusa<Base> specializations must
# own the same exact validated model/name pair without the stock reloader.
sys.path.insert(0,str(r/'tools'))
from patch_prepared_guest_actor import replace
from patch_host_resources import private_model_owner_edits
raw=(engine/'src/xrGame/GameObject.h').read_bytes()
for sep in (b'\n',b'\r\n'):
    prepared=raw.replace(b'\r\n',b'\n').replace(b'\n',sep)
    prepared=replace(prepared,"class CGameObject : public IGameObject,",
        "namespace oxrmp::guest_actor { class PreparedView; }\n\nclass CGameObject : public IGameObject,","explicit private visual owner")
    prepared=replace(prepared,"    shared_str NameVisual;",
        "    shared_str NameVisual;\n    friend class oxrmp::guest_actor::PreparedView;","exact private model name owner")
    header=private_model_owner_edits(prepared).decode('utf-8-sig').replace('\r\n','\n')
    assert header.count('template<class> class LocalMedusa;')==1
    assert header.count('template<class> friend class oxrmp::managed_supply::LocalMedusa;')==1
    ordered(header,'template<class> class LocalMedusa;', 'class CGameObject : public IGameObject,',
        'shared_str NameVisual;','template<class> friend class oxrmp::managed_supply::LocalMedusa;', 'protected:')
    fields=header.split('class CGameObject : public IGameObject,',1)[1].split('protected:',1)[0]
    assert 'public:' not in fields # no global exposure
    assert 'virtual shared_str cNameVisual() const override { return NameVisual; }' in header
recipe=read('adapters/openxray16/managed_medusa_recipe.hpp')
assert 'section[]="af_medusa"' in recipe and 'row.kind==personal::Kind::medusa&&row.count==1&&row.condition==1000&&!row.rounds&&!row.condition_bits' in recipe
native=read('adapters/openxray16/managed_stock_medusa.hpp')
ordered(native,'native_class=xray::make_clsid("SCRPTART")','bool load_table','std::optional<Config> config()',
        'r.cls(s,cop_class)','r.cls(s,native_class)','item_script_policy::protected_section','bind_artefact.bind','can_be_controlled','artefact_spawn_zones','hit_absorbation_sect',
        'load_table(r,immune,c.hit,false)','load_table(r,absorb,c.protection,true)','af_rank",1,1','health_restore_speed',
        'native_entity(','typeid(*e)==typeid(CSE_ALifeItemArtefact)','m_fAnomalyValue==100.f',
        'numeric_exact(','a.GetHealthPower()','a.m_ArtefactHitImmunities.GetHitImmunity',
        'template<class Base> class LocalMedusa final:public Base,public LocalUnit','resources_exact()','m_activationObj||this->m_detectorObj||this->m_pTrailLight',
        'bool prepare()','CHudItemObject::_construct()','m_ItemCurrPlace.base_slot_id','CHitImmunity::LoadImmunities',
        'OXRMP_LoadPassiveArtefactParameters','mesh_exists(config_)','renderer->model_Create','model_intact','renderable.invisible=true',
        '~LocalMedusa()','renderer_->model_Delete','ActivateItem()override{return false;}','Action(u16,u32)override{return false;}',
        'medusa_recipe::item(row)','std::optional<personal::Item> exact','native_entity(e,config_)','m_belt.begin()','belted_?1:0','CurrPlace()!=eItemPlaceBelt','CurrPlace()!=eItemPlaceRuck',
        'personal::Kind::medusa,1,1000,0','create_medusa_entity','xr_new<CSE_ALifeItemArtefact>','e->init()','medusa_exact')
# Keep exact identity/pointer publication and inverse, not a second model
# allocation or generic OnChangeVisual callback via cNameVisual_set.
assert 'this->NameVisual=name;' in native and 'this->NameVisual=nullptr;' in native
assert 'cNameVisual_set(' not in native
assert all(x not in native for x in ('net_Spawn(', 'ActivateArtefact(', 'SetParent(', 'OnH_A_Chield(', 'SwitchVisibility(', 'GiveItem('))
ground=read('adapters/openxray16/ground_loot_native.inc')
source=ground[ground.index('CSE_ALifeItem* ordinary_medusa_source('):ground.index('bool visible_jacket(')]
ordered(source,'typeid(obj)!=typeid(CGraviArtefact)','typeid(obj)!=typeid(CElectricBall)','supply.m_pInventory','!obj.getVisible()','obj.GetClassId()!=config->class_id','generated_name',
        'GetScriptBinderObject','supply.GetCondition()!=1.f','OXRMP_DetectorRevealOwner()','numeric_exact(*a,*config)','public_server(obj)',
        'medusa_native::native_entity','m_tSpawnID!=ALife::_SPAWN_ID(-1)','graph().level().object','ground_position','cop_medusa::ordinary(obj.ID(),&obj)','e->match_configuration()')
ordered(ground[ground.index('std::optional<pickup::Key> begin_pickup('):],
        'medusa=kind==personal::Kind::medusa','ordinary_medusa_source(*obj,*kit,at)','geom::visible','if(selected||list.net_Find(obj->ID())!=obj)return {};','if(!selected||!entity)return {};','ordinary_medusa_source(*selected,*item,checked,&anomaly)!=entity',
        'private_placement.emplace()','pickup::journal().begin','selected->DestroyObject()','server_returned(*key,pickup_server_absent(*key)','if(jacket||echo||medusa||weapon||ammo)native_world_props::forget(key->id)')
ruck=read('adapters/openxray16/managed_stock_ruck.hpp')
ordered(ruck,'medusa=u.kind==personal::Kind::medusa','medusa_exact(*u.local,e,u.logical)','bool prepare','medusa=row.kind==personal::Kind::medusa',
        'create_medusa_local(row)','create_medusa_entity(row)','medusa_exact(*next.back().local','capture_inventory','u.kind==personal::Kind::medusa',
        'medusa_exact(*u.local,*u.entity,u.logical)','bool can_pickup','world_pickup::project','else if(medusa)','create_medusa_local(*row)',
        'create_medusa_entity(*row)','medusa_exact(*local,*e,row->id)','grant_removed_supply','journal().claim','key.kind==personal::Kind::medusa',
        'create_medusa_local(*row)','create_medusa_entity(*row)','assign(*u.entity','u.entity->ID==key.id','capture(exact)')
codec=read('core/include/oxrmp/personal_profile.hpp')
assert 'ammo9x18,jacket,echo,medusa' in codec and 'i.kind==Kind::medusa&&(!s.money||i.condition!=1000||i.condition_bits)' in codec
wd=read('adapters/openxray16/managed_world_drop.hpp')
assert 'return supported(kind)||kind==personal::Kind::jacket||kind==personal::Kind::echo;' in wd # no public promotion
assert 'kind==personal::Kind::medusa&&!drop&&!box' in wd and 'kind==personal::Kind::echo||kind==personal::Kind::medusa)return {}' in wd
assert 'box&&(kind==personal::Kind::jacket||kind==personal::Kind::echo||kind==personal::Kind::medusa)' in read('adapters/openxray16/managed_ruck_registry.inc')
handoff=read('adapters/openxray16/managed_supply_checkpoint.hpp')
ordered(handoff,'medusa_expected_','medusa_expected_=medusa==next.items.end()','medusa_matches(','medusa_pickup_source',
        'note_medusa_pickup','receipt.moved_kind!=personal::Kind::medusa','medusa_expected_=*a',
        'bool retire','!medusa_matches(audited)','snapshot_live','!medusa_matches(audited)')
runtime=read('adapters/openxray16/pending_inventory_native.inc')
ordered(runtime,'medusa_available','medusa_native::config()','medusa_native::mesh_exists','kind==personal::Kind::medusa&&(box||!medusa_available(exact))',
        'custody_.medusa_pickup_source','poll_pickup','!(*after==*expected)','journal().credited(key','custody_.note_medusa_pickup')
assert 'medusa_belt_verb' in read('core/include/oxrmp/native_guest_action.hpp') # distinct belt action, no reinterpretation of pickup
fixture=read('tests/pending_inventory_actions.cpp')
assert all(x in fixture for x in ('medusa_custody.medusa_pickup_source','!medusa_custody.snapshot_live(jacket_source,born.mark(),*medusa)',
    'medusa_receipt.medusa_known','!wd::promotion_supported(personal::Kind::medusa)','medusa_custody.note_medusa_pickup',
    '!medusa_custody.retire(other.mark(),jacket)','medusa_decoded->state==*medusa'))
print('MANAGED_NATIVE_MEDUSA_SOURCE_OK actual exact visible ordinary artifact, private direct CGraviArtefact or legacy CElectricBall/CSE and one-use native removal/readback, passive pickup remains distinct from explicit native belt receipt; no public drop promotion')
