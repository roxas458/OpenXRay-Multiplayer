"""Contained closed original stock custody: exact local+CSE/ALife, one signed edition, one credit.

Optional private archive audit checks only stock section/factory/capacity metadata;
no retail material is emitted, bundled, or required for public source checks.
"""
from pathlib import Path
import argparse, re, zipfile

arg=argparse.ArgumentParser()
arg.add_argument('--engine',type=Path,required=True)
arg.add_argument('--configs',type=Path)
opts=arg.parse_args()
root=Path(__file__).resolve().parents[1]
A='adapters/openxray16/'
def read(n): return (root/n).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at)
        assert at>=0,token
        at+=len(token)

ground=read(A+'ground_loot_native.inc')
proof=ground.split('std::optional<HostTypedSource> parented_loot_typed(',1)[1].split('template<class Child>',1)[0]
ordered(proof,'!parent.owner','parent.ID!=owner.ID()','obj.H_Parent()!=&owner','obj.GetScriptBinderObject()','supply.IsQuestItem()','supply.has_any_upgrades()','state().stock_edges.pending(id)',
        'server_custody(*e,*parent.owner,sim.objects().object(id,true),&parent,id,section,parent.ID)','e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID',
        '!e->m_upgrades.empty()','!cop_box::no_story_or_treasure(id)','CWeaponMagazined','native_weapon::private_spec','CHUDState::eHidden','pm_native::weapon_class',
        'cop_equipment::ordinary(personal::Kind::weapon','LocalPM::loose_record(*stock,*native)','CWeaponAmmo','LocalAmmo::loose_record(*stock,*native)',
        'cop_equipment::ordinary(personal::Kind::ammo','valid_host_transfer_item(source.item)','e->can_save()','e->match_configuration()')
assert 'DestroyObject' not in proof and 'spawn_item' not in proof
ordered(ground,'retain_loot_stock_counts','stock->m_boxCurr,stock->m_boxSize,native->a_elapsed,native->m_boxSize','stock->GetAmmoElapsed()','native->a_elapsed,native->a_current',
        'box_child(CInventoryBox&','item->m_pInventory','std::count(box.m_items.begin()','std::count(container.children.begin()','retain_loot_stock_counts(retained,obj,*e)',
        'parented_loot_typed(*item,box,container)','native_item=typed->item.weapon','native_alias=typed->alias',
        'box_roster_after(const pickup::Key& k','!(*actual==old)','local_roster!=expected','local_children!=expected','alife_children==expected')
ordered(ground,'begin_box_pickup(CActor& actor','!prior||!typed_choice||!typed_preflight','offer->same(*prior)','row.id==*typed_choice',
        'typed_preflight(*selected->native_item)','selected->spawned','selected->entity','entity->ID_Parent',
        'begin_corpse_loot','parented_loot_typed(*supply,*box,*container)','typed->alias!=selected->native_alias',
        'selected->native_item','source.weapon=kind==personal::Kind::weapon','source.ammo=kind==personal::Kind::ammo',
        'source.box->remaining.push_back','pickup::journal().begin_box','item->DestroyObject()','server_returned(*key,box_after_server')
corpse=read(A+'corpse_ruck_source.inc')
ordered(corpse,'corpse_ruck_roster','retain_loot_stock_counts(retained,obj,*entity)','corpse_ruck_typed','npc.g_Alive()','!corpse_passive_loot_place(inv,item)','npc.attached(&item)',
        'parented_loot_typed(item,npc,actor)','corpse_loot_offer','corpse_ruck_roster','corpse_ruck_typed(npc,*item,entity)','typed->item.weapon?typed->item.weapon:typed->item.ammo','begin_corpse_loot',
        'corpse_ruck_write_available','valid_typed_child(chosen)','corpse_ruck_typed(*npc,*supply,*native)','chosen.native_item','corpse_ruck_roster(*npc,*native,item.ID()',
        'same_host_ruck(expected,*before)','source.weapon=chosen.kind','source.ammo=chosen.kind','journal().begin_corpse_ruck','item.DestroyObject()')
ledger=read(A+'managed_world_drop.hpp')
ordered(ledger,'box_typed_supported','BoxChildState','stock_counts==b.stock_counts','BoxChild','native_item==b.native_item','valid_typed_child','valid_host_transfer_item',
        'valid(const Box&','valid_typed_child(c)','begin_box(Key k','valid_host_transfer_item({k.kind,k.outfit,k.weapon,k.ammo})','retained(*k.box,k.id)',
        'begin_host_ruck','begin_corpse_ruck','valid_host_transfer_item({k.kind,k.outfit,k.weapon,k.ammo})','retained(*k.host_ruck,k.id)')
reg=read(A+'remote_inventory_registry.inc')
ordered(reg,'remote_typed_loot_choice','row.kind==kind&&row.native_item','wp::valid_typed_child(row)','wp::project_ruck_pickup(state,kind','remote_box_readiness','active.box_offer->same(*observed)',
        '++active.box_edition','value.box_weapon_section=chosen->native_item->native_weapon->section','value.box_ammo_type=*chosen->native_item->native_ammo','value.box_ammo_count=chosen->native_item->count',
        'remote_inventory_pickup_begin','offered->same(*owner.box_offer)','bag.can_pickup(before','remote_typed_loot_choice(*offered,before,kind)','denied.box_weapon_section','denied.box_ammo_type',
        'ground_native::begin_box_pickup(*r.participant->actor_,mark,kind,&*offered,chosen->id,typed_preflight)','bool(key->ammo)!=ammo',
        'remote_inventory_pickup_step','ground_native::poll_pickup','grant_removed_supply','same_independent_equipment_peers','wp::journal().credited','note_weapon_pickup','note_ammo_pickup',
        'active.box_offer.reset()','value.native_box_code=key.weapon?na::box_weapon_code:na::box_ammo_code','value.native_box_weapon_section=key.weapon->native_weapon->section')
codec=read('core/include/oxrmp/native_guest_action.hpp')
ordered(codec,'take_box_weapon=0x76,take_box_ammo=0x77','box_weapon_code=8,box_ammo_code=9','box_weapon_available{},box_ammo_available{}','box_weapon_section{},native_box_weapon_section{}',
        'private_spec(o.box_weapon_section)','private_spec(o.native_box_weapon_section)','o.weapon.reserves[*channel]','typed_box_code(o.native_box_code)',
        'o.native_box_code==box_weapon_code?!o.native_weapon_pickup','o.native_box_code!=box_weapon_code','o.native_box_code!=box_ammo_code',
        'typed_box_weapon_verb(v)?valid(o)&&o.box_weapon_available','o.native_box_code!=loot_receipt_code(v)','o.native_box_code==box_ammo_code',
        'o.native_box_code==box_weapon_code','start(provider_repair?29:repair?28:typed_box?27:sixth_reserve?26:mode_extension?25','r.value.box_weapon_section','r.value.native_box_weapon_section','ack=read(d,n,26)','ack=read(d,n,27)',
        'typed_box?8:0','out.value.box_weapon_section','out.value.native_box_weapon_section','typed_flags>3','else if(typed_box_code(out.value.native_box_code))return {}')
transport=read('core/include/oxrmp/remote_native_inventory.hpp')
ordered(transport,'box_action(na::Verb op)','na::typed_box_verb(op)','box_ready','o.box_weapon_available||o.box_ammo_available','source_action(na::Verb op)','box_action(op)',
        'follows(const na::Request','matches_verb','reply.value.native_box_weapon_section!=before.box_weapon_section',
        'reply.value.native_ammo_pickup!=before.box_ammo_type','reply.value.native_ammo_count!=before.box_ammo_count','if(expected[*idx])return false','same_bag(projected,reply.value)')
net=read('net/src/checkpoint_native_inventory_impl.inc')
ordered(net,'ri::source_action(req.verb)','inv.stamp->box_edition!=p.box_edition','value.box_weapon_available=value.box_ammo_available=false',
        'ri::same_bag(value,inv.stamp->value)','value.box_weapon_available=inv.stamp->value.box_weapon_available',
        'value.box_weapon_section=inv.stamp->value.box_weapon_section','ri::follows(*original.intent','ri::source_ready(value)?box_edition:0')
assert 'if(na::typed_box_verb(verb))return false;' in read('net/src/native_guest_action_impl.inc')
ui=read(A+'remote_private_bag_display.hpp')
ordered(ui,'draw_box_menu','n<11','native_weapon::find(panel.view()->box_weapon_section)','native_weapon::ammo_section(panel.view()->box_ammo_type)',
        'icon_rect(sect)','StringTable().translate','panel.view()->box_ammo_count')
input_=read(A+'remote_checkpoint_scene_owner.inc')
ordered(input_,'box_press(int key)','SDL_SCANCODE_0)inventory_actions_.box_choose(9,true)','SDL_SCANCODE_MINUS)inventory_actions_.box_choose(10,true)',
        'IR_OnKeyboardRelease','SDL_SCANCODE_0)inventory_actions_.box_choose(9,false)','SDL_SCANCODE_MINUS)inventory_actions_.box_choose(10,false)')
stock=(opts.engine/'src/xrGame/InventoryBox.cpp').read_text(encoding='utf-8-sig')
ordered(stock,'case GE_OWNERSHIP_REJECT','m_items.erase(it)','itm->H_SetParent(NULL, dont_create_shell)','if (m_in_use)')
stock_ammo=(opts.engine/'src/xrGame/WeaponAmmo.cpp').read_text(encoding='utf-8-sig')
ordered(stock_ammo,'void CWeaponAmmo::OnH_B_Independent','if (!Useful())','DestroyObject()','inherited::OnH_B_Independent','bool CWeaponAmmo::Useful() const')
assert 'class CSE_ALifeInventoryBox : public CSE_ALifeDynamicObjectVisual' in (opts.engine/'src/xrServerEntities/xrServer_Objects_ALife.h').read_text()
assert 'for(const auto& spec:native_weapon::private_specs)' in read('tests/managed_world_pickup.cpp')
assert 'wrong_box_weapon' in read('tests/native_guest_action.cpp') and 'wrong_box_count' in read('tests/native_guest_action.cpp')
print('REMOTE_NATIVE_TYPED_LOOT_SOURCE_OK: actual contained full native roster, exact stock typed descriptor/section/count, source edition and OV27, verified removal then one private credit; no new legacy ingress.')
if opts.configs:
    catalogue=read('core/include/oxrmp/native_weapon_catalog.hpp')
    families={'pistol':'WP_PM','hpsa':'WP_HPSA','magazined':'WP_LR300','ak74':'WP_AK74','svd':'WP_SVD','svu':'WP_SVU'}
    specs=re.findall(r'\{Section::(\w+),Family::(\w+),Ammo::(\w+),(\d+)',catalogue.split('inline constexpr PrivateSpec private_specs[]{',1)[1].split('};',1)[0])
    sections=dict(re.findall(r'\{Section::(\w+),Family::\w+,"([^"]+)"\}',catalogue))
    ammo=dict(re.findall(r'case Ammo::(\w+):return "([^"]+)"',catalogue))
    boxes=re.findall(r'Ammo::(\w+)',catalogue.split('private_cartridges{{',1)[1].split('}}',1)[0])
    parsed={}
    with zipfile.ZipFile(opts.configs) as z:
        for path in z.namelist():
            if not path.startswith('configs/weapons/') or not path.endswith('.ltx') or '/upgrades/' in path: continue
            current=None
            for line in z.read(path).decode('cp1251').splitlines():
                line=line.split(';',1)[0].strip()
                if line.startswith('[') and ']' in line:
                    current=line[1:line.index(']')].strip()
                    parsed.setdefault(current,{})
                elif current and '=' in line:
                    key,value=line.split('=',1);parsed[current][key.strip()]=value.strip()
    for spec,family,cartridge,capacity in specs:
        data=parsed[sections[spec]]
        assert data['class']==families[family],spec
        assert data['ammo_mag_size']==capacity and data['ammo_class'].split(',')[0].strip()==ammo[cartridge],spec
        assert data.get('quest_item','false') in ('false','0') and 'story_id' not in data,spec
    for box in boxes:
        data=parsed[ammo[box]]
        assert data['class']=='AMMO_S' and 0<int(data['box_size'])<=64 and 'story_id' not in data,box
    assert len(specs)==19 and len(boxes)==6
    print(f'PRIVATE_COP_TYPED_LOOT_ORACLE_OK: {len(specs)} native stock sections, {len(boxes)} original complete-box sections; no retail data emitted.')
