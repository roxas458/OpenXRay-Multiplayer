"""Original passive outfit and detector gift into real actor0 rucksack; source proof only."""
from pathlib import Path
import argparse,hashlib,zipfile,re
ROOT=Path(__file__).resolve().parents[1]
def read(n):return (ROOT/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    p=0
    for token in tokens:
        i=s.find(token,p);assert i>=0,token;p=i+len(token)
A="adapters/openxray16/"
proto=read("core/include/oxrmp/remote_native_gift.hpp")
ordered(proto,"public_gear_row","Kind::echo","Kind::jacket","condition_float(row)","selectable_for","target.slot!=1","public_equipment_row(*row)")
script=read(A+"cop_host_credit_script.hpp")
ordered(script,"outfit_ctor","outfit_registration","echo_ctor","echo_registration","gear_stats","213,243","279,759","15758,15788","15826,16299","16727,16854")
ordered(script,"registration_statistics","lua_getupvalue","registred_items","plain(vm","gear_stats","lua_rawequal",
        "native_section_accessor","cse_abstract","current==expected","current->bases()","if(!abstract)return false","abstract->get_table","section_name","is_luabind_function","lua_rawequal",
        "registration_fn","registration_statistics","native_section_accessor(vm,*cls,*native)")
stock=read(A+"host_ruck_transfer_source.inc")
ordered(stock,"host_ruck_outfit(","float wear=1.f","condition_word(item.GetCondition())","condition_word(e->m_fCondition)")
ordered(stock,"host_credit_recipe","public_equipment_row","jacket_native::config","jacket_native::mesh_exists","echo_native::config","echo_native::world_loader_ready")
ordered(stock,"host_credit_gear_placement","eItemToRuck","ItemFromSlot","return !own","eItemPlaceSlot")
ordered(stock,"host_credit_entity","condition_float","cop_equipment::ordinary(personal::Kind::jacket","cop_equipment::ordinary(personal::Kind::echo")
ordered(stock,"prepare_host_supply_credit","host_credit_gear_placement","OXRMP_OriginalMedkitTakeCallback","host_ruck_roster")
ordered(stock,"spawn_host_gear","CALifeSimulator__spawn_item3","false","ID_to_entity","objects().object","FreeID","F_entity_Destroy",
        "s_flags.is(M_SPAWN_UPDATE)","m_fCondition=*wear","reprocess_spawn")
ordered(stock,"begin_host_supply_credit","spawn_host_gear","host_credit_entity","poll_host_supply_credit","host_ruck_outfit","host_ruck_echo","host_ruck_roster","host_ruck_same")
assert "Process_spawn(" not in stock
ruck=read(A+"managed_stock_ruck.hpp")
ordered(ruck,"struct Pending","host_gear","checkout_world","host_gear","public_equipment_row","pending_.emplace","begin_host_gear_withdrawal","host_gear_escrow_matches","host_gear","commit_host_gear_escrow","restore_withdrawal")
gift=read(A+"remote_gift_registry.inc")
ordered(gift,"remote_host_gift_begin","rg::public_equipment_row","prepare_host_supply_credit","begin_host_gear_withdrawal","host_gear_escrow_matches","begin_host_supply_credit","restore_withdrawal","S::pending",
        "remote_host_gift_settle","host_gear_escrow_matches","poll_host_supply_credit","commit_host_gear_escrow","stock.capture","private_bag_edition","remote_host_gift_removed","note_host_gear_credit","remote_gift_party(false)","finish_host_supply_credit","S::applied")
handoff=read(A+"managed_supply_checkpoint.hpp")
ordered(handoff,"note_host_gear_credit","public_equipment_row","matches_captured_rows","jacket_expected_","echo_expected_","snapshot_live","captured_=std::move")
ap=argparse.ArgumentParser();ap.add_argument("--engine",type=Path);ap.add_argument("--scripts",type=Path);ap.add_argument("--configs",type=Path);args=ap.parse_args()
if args.engine:
    eng=args.engine/"src/xrGame/alife_simulator_script.cpp"
    body=eng.read_text(encoding="utf-8-sig",errors="replace")
    wrapper=body.split("CSE_Abstract* CALifeSimulator__spawn_item3",1)[1].split("CSE_Abstract* CALifeSimulator__spawn_ammo",1)[0]
    ordered(wrapper,"if (reg)","if (!object->m_bOnline)","self->spawn_item(section, position, level_vertex_id, game_vertex_id, id_parent, false)","return item")
    res=body.split("CSE_Abstract* reprocess_spawn",1)[1].split("CSE_Abstract* try_to_clone_object",1)[0]
    ordered(res,"object->Spawn_Write","FreeID","F_entity_Destroy","Process_spawn")
    native=(args.engine/"src/xrServerEntities/xrServer_Objects_ALife_Items.cpp").read_text(encoding="utf-8-sig")
    ordered(native,"void CSE_ALifeInventoryItem::STATE_Write","w_float(m_fCondition)","void CSE_ALifeInventoryItem::STATE_Read","r_float(m_fCondition)")
    ordered(native,"CSE_ALifeItemCustomOutfit::STATE_Write","inherited::STATE_Write","CSE_ALifeItemCustomOutfit::UPDATE_Read","r_float_q8(m_fCondition,")
    base=(args.engine/"src/xrServerEntities/xrServer_Object_Base.cpp").read_text(encoding="utf-8-sig")
    ordered(base,"s_flags.assign(0)","CSE_Abstract::Spawn_Write","STATE_Write(tNetPacket)")
    register=(args.engine/"src/xrServerEntities/xrServer_Objects_script.cpp").read_text(encoding="utf-8-sig")
    ordered(register,"get_section_name(const CSE_Abstract* abstract)","abstract->name()","CSE_Abstract::script_register","cse_abstract",'.def("section_name", &get_section_name)')
    inv=(args.engine/"src/xrGame/Inventory.cpp").read_text(encoding="utf-8-sig")
    ordered(inv,"void CInventory::Take","CanPutInSlot(pIItem, pIItem->BaseSlot())","CanPutInBelt(pIItem)","Ruck(pIItem")
    ordered(inv,"bool CInventory::CanPutInSlot","NULL == ItemFromSlot(slot_id)","bool CInventory::CanPutInBelt","!pIItem->Belt()")
if args.scripts:
    with zipfile.ZipFile(args.scripts) as z:
        b=z.read(next(n for n in z.namelist() if n.endswith("/se_item.script")))
        # The exact private registration table is not consumed by another
        # campaign/quest/economy script. Only the original debug stats in
        # this one pinned module reads the diagnostic counter.
        users=[n for n in z.namelist() if n.endswith(".script") and b"registred_items" in z.read(n)]
        assert len(users)==1 and users[0].endswith("/se_item.script")
    assert hashlib.sha1(b).hexdigest()=="bd29f6418d6fbe951a2eed4b7042df407804a3e3"
    for i,j in [(213,243),(279,759),(15758,15788),(15826,16299),(16727,16854)]:assert b[i:j].strip().endswith(b"end")
if args.configs:
    rows={}
    with zipfile.ZipFile(args.configs) as z:
        for name in z.namelist():
            if not name.startswith("configs/") or not name.endswith(".ltx"):continue
            section=None
            for line in z.read(name).decode("cp1251",errors="replace").splitlines():
                line=line.split(";",1)[0].strip();m=re.match(r"\[([^]]+)\]\s*(?::\s*(.*))?",line)
                if m:
                    section=m[1].strip();rows[section]=({},[q.strip() for q in (m[2] or "").split(",") if q.strip()]);continue
                if section is not None and "=" in line:
                    k,v=map(str.strip,line.split("=",1));rows[section][0][k]=v
    def prop(section,k,seen=()):
        if section not in rows or section in seen:return None
        values,bases=rows[section]
        if k in values:return values[k]
        for base in reversed(bases):
            result=prop(base,k,seen+(section,))
            if result is not None:return result
    for section,cls in (("novice_outfit","E_STLK"),("stalker_outfit","E_STLK"),("detector_simple","DET_SIMP")):
        assert prop(section,"class")==cls and prop(section,"default_to_ruck")=="false",section
        assert prop(section,"belt") in (None,"false","off","0"),section
        assert all(prop(section,key) is None for key in ("story_id","script_binding","custom_data","spawn_ini")),section
        assert prop(section,"quest_item") in (None,"false","off","0"),section
    print("PRIVATE_COP_PUBLIC_GEAR_ORACLE_OK 3/3 original passive families, default-to-slot guard, no protected metadata; no retail contents emitted")
print("GUEST_HOST_COP_GEAR_CREDIT_SOURCE_OK exact original outfit/detector callback and passive host slot, stock float wear transfer, full prior/new owner readbacks, private escrow/inverse or shared recovery")
