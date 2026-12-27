"""Original CoP S_INVBOX/S_FOOD closed stock container source regression only."""
import argparse
from pathlib import Path
import re,zipfile,hashlib
p=argparse.ArgumentParser()
p.add_argument('--engine',type=Path,required=True)
p.add_argument('--configs',type=Path)
p.add_argument('--scripts',type=Path)
a=p.parse_args()
r=Path(__file__).resolve().parents[1]
q=r/'adapters/openxray16'
def read(n):return (q/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        at=s.find(token,start)
        assert at>=0,token
        start=at+len(token)
# The real stock container rejects just-before-destroy without a physics
# shell or actor0 item-take callback when its actual in-use bit is false.
stock=a.engine/'src/xrGame'
event=(stock/'InventoryBox.cpp').read_text(encoding='utf-8-sig')
ordered(event,'case GE_OWNERSHIP_TAKE:', 'm_items.push_back(id)','itm->H_SetParent(this)','itm->setVisible(FALSE)','itm->setEnabled(FALSE)','case GE_OWNERSHIP_REJECT:', 'm_items.erase(it)','just_before_destroy','itm->H_SetParent(NULL, dont_create_shell)','if (m_in_use)','eInvBoxItemTake')
assert 'void CInventoryBox::net_Relcase(IGameObject* O) { inherited::net_Relcase(O); }' in event
assert 'void CScriptBinderObject::net_Relcase(CScriptGameObject* object) {}' in (stock/'script_binder_object.cpp').read_text(encoding='utf-8-sig')
config=read('resident_medkit.hpp')
assert 'static std::optional<CLASS_ID> box_class()' in config,'original stock S_INVBOX factory hidden behind direct native only'
ordered(config,'box_class()','class','CLSID_INVENTORY_BOX','S_INVBOX','CInventoryBox','se_item.se_invbox','inventory_box_s','bind_physic_object.init')
binder=read('cop_box_script.hpp')
ordered(binder,'bind_physic_object.script','xr_logic.script','modules.script','cop_medusa::installed','crypto::xr_sha1::calculate','luaL_loadbuffer','code(scratch.vm')
ordered(binder,'exact_instance','net_Relcase','lua_rawequal')
assert 'active_section' in binder and 'active_scheme' in binder and 'ph_on_hit' in binder and 'overrides' in binder
assert 'story_absent' in binder and 'treasure_absent' in binder and 'no_secret' in binder and 'generic_physics_binder' in binder
assert 'lua_cpcall' in binder and 'lua_settop' in binder
native=read('ground_loot_native.inc')
proof=native.split('CSE_ALifeInventoryBox* ordinary_box',1)[1].split('Status poll_pickup(',1)[0]
ordered(proof,'NativeSupply::box_class','GetScriptBinderObject','box.in_use()','cop_box::ordinary')
ordered(proof,'box_item(CInventoryBox&','recipe.cls','cop_food','exact_cop_food','box_child(CInventoryBox&','NativeSupply::private_recipe(candidate.kind)','box_item(box,container,obj,*recipe)','box_roster_after(const pickup::Key& k,','box_child(box,container,*obj)')
ordered(proof,'box_offer(CActor&','NativeSupply::box_class()','geom::visible','box_child(*selected,*container,*obj)','begin_box_pickup(CActor&','offer->same(*prior)','pickup::journal().begin_box','item->DestroyObject()','server_returned(*key,box_after_server(*key)')
pending=read('pending_inventory_native.inc')
avail=pending.split('bool box_available(',1)[1].split('wd::Outcome begin_pickup',1)[0]
assert 'NativeSupply::box_class()' in avail and 'NativeSupply::private_recipe' in avail
mask=read('managed_medkit_registry.inc').split('managed_expanded_box_mask(',1)[1].split('static bool managed_extended_drop_ready',1)[0]
assert 'NativeSupply::private_recipe' in mask
if a.configs or a.scripts:
    assert a.configs and a.scripts
    with zipfile.ZipFile(a.configs) as z:
        dev=z.read('configs/misc/devices.ltx').decode('cp1251')
        block=dev.split('[inventory_box]',1)[1].split('[device_flare]',1)[0]
        assert re.search(r'class\s*=\s*S_INVBOX',block)
        assert re.search(r'script_binding\s*=\s*bind_physic_object.init',block)
    with zipfile.ZipFile(a.scripts) as z:
        reg=z.read('scripts/class_registrator.script').decode('cp1251')
        assert re.search(r'cs_register\s*\(\s*object_factory\s*,\s*"CInventoryBox"\s*,\s*"se_item.se_invbox"\s*,\s*"S_INVBOX"\s*,\s*"inventory_box_s"\s*\)',reg)
        for n in ('bind_physic_object.script','xr_logic.script','modules.script'):
            b=z.read('scripts/'+n)
            assert ','.join('0x'+hashlib.sha1(b).hexdigest()[i:i+2] for i in range(0,40,2)) in binder
        p=z.read('scripts/bind_physic_object.script')
        assert b'function generic_physics_binder:use_callback(obj, who)' in p
        assert b'net_Relcase' not in p and b'self.st.active_section' in p
print('ORIGINAL_COP_BOX_PICKUP_SOURCE_OK exact stock S_INVBOX bound inert roster, six S_FOOD recipe custody, real removed child credit only')
