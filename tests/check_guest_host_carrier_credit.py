"""Source-only closed original carrier custody and strict native Take placement."""
from pathlib import Path
import argparse,hashlib,re,zipfile
ROOT=Path(__file__).resolve().parents[1]
def read(n):return (ROOT/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    p=0
    for token in tokens:
        i=s.find(token,p);assert i>=0,token;p=i+len(token)
A="adapters/openxray16/"
proto=read("core/include/oxrmp/remote_native_gift.hpp")
ordered(proto,"public_carrier_row","private_stock_row","mode_count-1","matches_public_carrier","condition_word","public_equipment_row","selectable_for","public_equipment_row(*row)")
script=read(A+"cop_host_credit_script.hpp")
ordered(script,"carrier_ctor","carrier_registration","wgl_ctor","wgl_registration","5323,5353","5399,5880","6379,6409","6460,6946","se_weapon_magazined","registration_statistics")
stock=read(A+"host_ruck_transfer_source.inc")
ordered(stock,"host_credit_recipe","public_equipment_row","public_carrier_row","pm_native::config","host_credit_gear_placement","eItemToRuck","host_credit_entity","recipe.carrier","a_elapsed","m_u8CurFireMode","cop_equipment::ordinary")
ordered(stock,"stock_host_credit_place_ruck","w.id!=object.ID()","host_credit_entity","eItemPlaceUndefined","m_ItemCurrPlace.type=eItemPlaceRuck","w.ruck_ready=true","stock_host_credit_take_before","w.ruck_ready")
ordered(stock,"spawn_host_gear","CALifeSimulator__spawn_item3","false","recipe.carrier","a_elapsed=plan.gear->rounds","ammo_type","wpn_state","m_fCondition=*wear","reprocess_spawn")
ordered(stock,"poll_host_supply_credit","recipe->carrier","host_ruck_typed","matches_public_carrier","host_ruck_roster","host_ruck_same")
ruck=read(A+"managed_stock_ruck.hpp")
ordered(ruck,"unit_ok(","pm&&in_escrow","public_carrier_row","pm_exact","pending_->host_gear","exact_host_gear","pm_exact","checkout_world","public_equipment_row","host_gear_escrow_matches","public_equipment_row")
gift=read(A+"remote_gift_registry.inc")
ordered(gift,"remote_host_gift_begin","rg::public_equipment_row","begin_host_gear_withdrawal","host_gear_escrow_matches","remote_host_gift_settle","commit_host_gear_escrow","remote_host_gift_removed","note_host_gear_credit","remote_gift_party(false)")
handoff=read(A+"managed_supply_checkpoint.hpp")
ordered(handoff,"note_host_gear_credit","public_equipment_row","matches_captured_rows","public_carrier_row","captured_=std::move","snapshot_live")
patch=read("tools/patch_ground_loot.py")
ordered(patch,"inventory().Take(_GO, false, true);","stock_host_credit_place_ruck","take +","m_bZoom = 0")
ap=argparse.ArgumentParser();ap.add_argument("--engine",type=Path);ap.add_argument("--scripts",type=Path);ap.add_argument("--configs",type=Path);args=ap.parse_args()
if args.engine:
    eng=args.engine/"src/xrGame"
    inv=(eng/"Inventory.cpp").read_text(encoding="utf-8-sig")
    ordered(inv,"void CInventory::Take","switch (pIItem->m_ItemCurrPlace.type)","case eItemPlaceRuck:","Ruck(pIItem, strict_placement)","if (pIItem->CurrPlace() == eItemPlaceUndefined)","g_auto_ammo_unload","OnItemTake(pIItem)")
    stock=(eng/"Actor_Weapon.cpp").read_text(encoding="utf-8-sig")
    ordered(stock,"void CActor::SelectBestWeapon","if (IsGameTypeSingle())","return;")
    cse=(args.engine/"src/xrServerEntities/xrServer_Objects_ALife_Items.cpp").read_text(encoding="utf-8-sig")
    ordered(cse,"CSE_ALifeItemWeapon::STATE_Write","w_u16(a_current)","w_u16(a_elapsed)","w_u8(wpn_state)","w_u8(m_addon_flags.get())","w_u8(ammo_type)")
    ordered(cse,"CSE_ALifeItemWeaponMagazined::CSE_ALifeItemWeaponMagazined","m_u8CurFireMode = 0","UPDATE_Read","m_u8CurFireMode = P.r_u8()","UPDATE_Write","P.w_u8(m_u8CurFireMode)","STATE_Read","STATE_Write")
    magazined=(eng/"WeaponMagazined.cpp").read_text(encoding="utf-8-sig")
    ordered(magazined,"fire_modes","m_iCurFireMode = ModesCount - 1")
    for path in (args.engine/"src/xrNetServer/NET_Client.cpp",args.engine/"src/xrNetServer/empty/NET_Client.cpp"):
        source=path.read_text(encoding="utf-8-sig").split("void IPureClient::OnMessage(void* data, u32 size)",1)[1]
        ordered(source,"net_Queue.Create()","P->construct(data, size)","net_Queue.Unlock")
if args.scripts:
    with zipfile.ZipFile(args.scripts) as z:b=z.read(next(n for n in z.namelist() if n.endswith("/se_item.script")))
    assert hashlib.sha1(b).hexdigest()=="bd29f6418d6fbe951a2eed4b7042df407804a3e3"
    for i,j in [(5323,5353),(5399,5880),(6379,6409),(6460,6946)]:assert b[i:j].strip().endswith(b"end")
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
    cat=read("core/include/oxrmp/native_weapon_catalog.hpp")
    entries=dict(re.findall(r'\{Section::(\w+),Family::\w+,"([^"]+)"\}',cat))
    specs=cat.split("inline constexpr PrivateSpec private_specs[]",1)[1].split("};",1)[0]
    supported=re.findall(r'\{Section::(\w+),Family::(\w+),Ammo::\w+,(\d+)',specs)
    classes={"pistol":"WP_PM","hpsa":"WP_HPSA","magazined":"WP_LR300","ak74":"WP_AK74","svd":"WP_SVD","svu":"WP_SVU"}
    assert len(supported)==19
    for name,family,capacity in supported:
        section=entries[name]
        assert prop(section,"class")==classes[family] and int(prop(section,"ammo_mag_size"))==int(capacity),section
        assert all(prop(section,k) is None for k in ("story_id","script_binding","custom_data","spawn_ini")),section
        assert prop(section,"quest_item") in (None,"false","off","0") and prop(section,"belt") in (None,"false","off","0"),section
    print("PRIVATE_COP_PUBLIC_CARRIER_ORACLE_OK 19/19 exact original class/capacity and no protected metadata; no retail contents emitted")
print("GUEST_HOST_CARRIER_CREDIT_SOURCE_OK exact passive carrier state, original public stock factory, strict private gift placement, full original actor0 and guest custody")
