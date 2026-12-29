"""Mixed ordinary stock containers: retain every unselected original row."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);a=p.parse_args()
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at)
        assert at>=0,token
        at+=len(token)
A='adapters/openxray16/'
ledger=read(A+'managed_world_drop.hpp')
assert 'struct BoxChildState' in ledger,'missing retained native metadata for mixed containers'
ordered(ledger,'struct BoxChildState','std::string section','std::uint64_t class_id','graph','condition','server_condition','operator==','struct BoxChild','std::optional<BoxChildState> state','state==b.state')
ordered(ledger,'valid(const Box&','(c.kind!=personal::Kind{}&&!native_box_supported(c.kind))','!c.state','c.state->section.empty()','c.state->condition>personal::max_condition_bits','!native_box_supported(k.kind)')
n=read(A+'ground_loot_native.inc')
child=n[n.index('std::optional<pickup::BoxChild> box_child('):n.index('bool box_roster_after(const pickup::Key& k,')]
ordered(child,'obj.H_Parent()!=&box','obj.GetScriptBinderObject()','item->m_pInventory','server_custody','e->m_tClassID!=obj.GetClassId()','m_story_id','personal::condition_word(item->GetCondition())','personal::condition_word(e->m_fCondition)','personal::Kind kind{}','box_item(box,container,obj,*recipe)','kind=recipe->kind','return pickup::BoxChild')
# No arbitrary virtual CSE save or script callback for retained unknown rows.
assert 'e->can_save()' not in child and 'e->match_configuration()' not in child
# Real native passive gear and actual stock CSE proof are separately
# admitted. Unknown script-bearing retained rows remain prohibited.
gear=n[n.index('CSE_ALifeItem* box_equipment_item('):n.index('std::optional<pickup::BoxChild> box_child(')]
ordered(gear,'pickup::box_gear_supported(kind)','box_equipment_kind(section)!=kind','!item->CanTake()','!item->CanTrade()','GetCondition()!=1.f',
        'server_custody(*e,*container.owner','m_story_id!=INVALID_STORY_ID','m_tSpawnID!=ALife::_SPAWN_ID(-1)','cop_box::no_story_or_treasure(id)',
        'kind==personal::Kind::echo','echo_native::config()','OXRMP_StockLooseDetectorOff','cop_equipment::ordinary(kind,*native)',
        'kind==personal::Kind::jacket','jacket_native::config(personal::OutfitSection::sunrise)','GetDefHitTypeProtection','cop_equipment::ordinary(kind,*native)',
        'medusa_native::config()','OXRMP_PassiveLootOwner(&box','medusa_native::numeric_exact','cop_medusa::ordinary(id,&obj)','e->can_save()&&e->match_configuration()')
assert '(obj.GetScriptBinderObject()&&!equipment)' in child and 'if(equipment==e)kind=gear_kind;' in child
ordered(ledger,'native_box_supported(personal::Kind kind)','world_drop::box_supported(kind)||box_gear_supported(kind)','begin_box(Key k','!native_box_supported(k.kind)',
        'valid_host_transfer_item({k.kind,k.outfit,k.weapon,k.ammo})||k.host_ruck||k.anomaly','k.kind==personal::Kind::jacket?k.outfit!=personal::OutfitSection::sunrise',
        'k.cop_gear_alias&&k.kind!=personal::Kind::jacket&&k.kind!=personal::Kind::echo','retained(*k.box,k.id)')
handoff=read(A+'managed_supply_checkpoint.hpp')
for name in ('sunrise','echo','medusa'):
    fn=handoff[handoff.index('bool note_'+name+'_box_pickup('):]
    ordered(fn,'!key.box||key.host_ruck||key.anomaly','world_pickup::valid(*key.box)','world_pickup::retained(*key.box,key.id)',
            'snapshot_live(*base_,owner,before)','world_pickup::project(before,key)','*expected==audited','captured_=audited')
remote=read(A+'remote_inventory_registry.inc')
ordered(remote,'remote_box_readiness','std::any_of(active.box_offer->children.begin()', 'na::corpse_echo_bit','na::corpse_medusa_bit','na::corpse_sunrise_bit',
        'remote_inventory_pickup_begin','offered->same(*owner.box_offer)','begin_box_pickup','bool(offered->corpse)!=bool(key->host_ruck&&key->host_ruck->parent)',
        'remote_inventory_pickup_step','grant_removed_supply','same_independent_equipment_peers','note_sunrise_box_pickup','native_box_code=na::corpse_sunrise_code',
        'note_echo_box_pickup','note_medusa_box_pickup','native_box_code=echo?na::corpse_echo_code:na::corpse_medusa_code')
assert 'include_corpses?pickup::native_box_supported(child.kind):managed_supply::world_drop::box_supported(child.kind)' in n
assert 'pickup::box_gear_supported(kind)&&!prior' in n
ordered(n[n.index('bool box_roster_after(const pickup::Key& k,'):], 'box_child(box,container,*obj)','!(*actual==old)','local_roster!=expected','local_children!=expected','alife_children==expected')
ordered(n[n.index('std::optional<BoxOffer> box_offer(CActor& actor,bool'):], 'box_child(*selected,*container,*obj)','children.push_back(*child)','std::none_of(children.begin(),children.end()','world_drop::box_supported(child.kind)','return BoxOffer','begin_box_pickup(CActor&','offer->same(*prior)','row.kind==kind','box_item(*box,*container,*item,*recipe)','source.box=offer->box','source.box->remaining.push_back(child)','pickup::journal().begin_box','item->DestroyObject()')
stock=(a.engine/'src/xrGame/InventoryBox.cpp').read_text(encoding='utf-8-sig')
ordered(stock,'m_items.push_back(id)','itm->H_SetParent(this)','itm->setVisible(FALSE)','itm->setEnabled(FALSE)','m_items.erase(it)','itm->H_SetParent(NULL, dont_create_shell)','if (m_in_use)')
callback=(a.engine/'src/xrGame/GameObject.cpp').read_text(encoding='utf-8-sig')
ordered(callback,'void CGameObject::net_Relcase(IGameObject* O)','scriptBinder.net_Relcase(O)')
print('REMOTE_NATIVE_MIXED_BOX_SOURCE_OK complete immutable local/CSE/ALife roster retains unknown ordinary items and only eligible supply is removed')
