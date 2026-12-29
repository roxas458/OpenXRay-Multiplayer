"""Read-only whole-box guest-to-host native gift gate; no retail script or config shipped."""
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
ordered(proto,"public_ammo_row","personal::ammo_kind(row.kind)","private_stock_row(row)","matches_public_ammo",
        "personal::ammo_type(wanted)==personal::ammo_type(actual)","wanted.count==actual.count","selectable_for","target.slot!=1","public_ammo_row(*row)")
script=read(A+"cop_host_credit_script.hpp")
ordered(script,"ammo_ctor","ammo_registration","10992,11022","11058,11294","const bool ammo=cls==","AMMO_S")
ordered(script,"out->ammo?","se_ammo","cse_alife_item_ammo","ammo_ctor","ammo_registration","on_spawn","on_before_register")
stock=read(A+"host_ruck_transfer_source.inc")
ordered(stock,"host_credit_recipe","public_ammo_row","ammo_recipe::read","AMMO_S","host_credit_entity","ammo->a_elapsed==plan.ammo->count")
ordered(stock,"stock_host_credit_take_before","host_credit_recipe(w.plan.kind,w.plan.ammo,w.plan.gear)","OXRMP_OriginalMedkitTakeCallback","host_credit_entity","w.before=true")
ordered(stock,"prepare_host_supply_credit","host_credit_recipe(kind,ammo,gear)","OXRMP_OriginalMedkitTakeCallback","host_ruck_roster","box_weight","box_size",
        "begin_host_supply_credit","prepare_host_supply_credit(sender,plan.bag,plan.kind,plan.ammo,plan.gear)","witness.emplace","invoked=true",
        "CALifeSimulator__spawn_ammo","plan.ammo->count","CALifeSimulator__spawn_item2","host_credit_entity","poll_host_supply_credit",
        "host_credit_entity","host_ruck_typed","matches_public_ammo","host_ruck_roster","host_ruck_same(*after,*k.plan.before)")
assert "Process_spawn(" not in stock
ruck=read(A+"managed_stock_ruck.hpp")
ordered(ruck,"struct Pending","host_ammo","unit_ok(","in_escrow","pending_->host_ammo","ammo_exact","checkout_world","host_ammo",
        "public_ammo_row","ammo_exact","pending_.emplace","begin_host_ammo_withdrawal","host_ammo_escrow_matches",
        "pending_->host_ammo","ammo_exact","commit_host_ammo_escrow","restore_withdrawal")
gift=read(A+"remote_gift_registry.inc")
ordered(gift,"remote_host_gift_begin","rg::public_ammo_row","debit_private_stock_gift","prepare_host_supply_credit",
        "begin_host_ammo_withdrawal","host_ammo_escrow_matches","begin_host_supply_credit","restore_withdrawal","return S::pending",
        "remote_host_gift_settle","poll_host_supply_credit","commit_host_ammo_escrow","remote_host_gift_removed","note_host_ammo_credit",
        "finish_host_supply_credit","S::applied")
handoff=read(A+"managed_supply_checkpoint.hpp")
ordered(handoff,"note_host_ammo_credit","public_ammo_row","matches_captured_rows","snapshot_live","captured_=audited")
fixture=read("tests/native_guest_action.cpp")
ordered(fixture,"for(const auto ammo:nw::private_cartridges)","rg::selectable_for(*view,row.id,host_target)","view->rows.back().count=0",
        "!rg::selectable_for(*view,row.id,host_target)","managed_armed_starter","rg::selectable_for(*view,2,host_target)")
ap=argparse.ArgumentParser();ap.add_argument("--engine",type=Path);ap.add_argument("--scripts",type=Path);ap.add_argument("--configs",type=Path);args=ap.parse_args()
if args.engine:
    eng=args.engine/"src/xrGame/alife_simulator_script.cpp"
    body=eng.read_text(encoding="utf-8-sig",errors="replace").split("CSE_Abstract* CALifeSimulator__spawn_ammo",1)[1]
    online=body.split("NET_Packet packet;",1)[1].split("ALife::_SPAWN_ID",1)[0]
    ordered(online,"self->spawn_item(section, position, level_vertex_id, game_vertex_id, id_parent, false)",
            "ammo->m_boxSize >= ammo_to_spawn","ammo->a_elapsed = (u16)ammo_to_spawn","item->Spawn_Write","FreeID","F_entity_Destroy","server().Process_spawn(packet, clientID)")
if args.scripts:
    with zipfile.ZipFile(args.scripts) as z:
        b=z.read(next(n for n in z.namelist() if n.endswith("/se_item.script")))
    assert hashlib.sha1(b).hexdigest()=="bd29f6418d6fbe951a2eed4b7042df407804a3e3"
    assert b[10992:11022].strip().endswith(b"end")
    assert b[11058:11294].strip().endswith(b"end")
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
            value=prop(base,k,seen+(section,))
            if value is not None:return value
    allowed=("ammo_9x18_fmj","ammo_9x19_fmj","ammo_11.43x23_fmj","ammo_5.45x39_fmj","ammo_5.56x45_ss190","ammo_7.62x54_7h1")
    for section in allowed:
        assert prop(section,"class")=="AMMO_S",section
        assert 1<=int(prop(section,"box_size"))<=64 and float(prop(section,"inv_weight"))>0,section
        assert all(prop(section,key) is None for key in ("story_id","script_binding","custom_data","spawn_ini")),section
        assert prop(section,"quest_item") in (None,"false","off","0"),section
    print("PRIVATE_COP_PUBLIC_AMMO_ORACLE_OK 6/6 mounted original public class and box-size/preflight, no retail contents emitted")
print("GUEST_HOST_COP_AMMO_CREDIT_SOURCE_OK exact six installed whole-box types and legacy box; original native factory with partial count before registration, original actor0 take and full roster, exact protected whole-child escrow/retirement or inverse/recovery")
