"""Read-only closed ordinary CoP consumable transfer audit and optional private config oracle."""
from pathlib import Path
import argparse,re,zipfile
ROOT=Path(__file__).resolve().parents[1]
def read(n):return (ROOT/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    pos=0
    for token in tokens:
        i=s.find(token,pos);assert i>=0,token;pos=i+len(token)
A="adapters/openxray16/"
closed={"medkit":"medkit","bandage":"bandage","antirad":"antirad","bread":"bread","sausage":"kolbasa","tin":"conserva"}
recipe=read(A+"resident_medkit.hpp");proto=read("core/include/oxrmp/remote_native_gift.hpp")
assert dict(re.findall(r'\{personal::Kind::(\w+),"([^"]+)",CLSID_IITEM_\w+\}',recipe))==closed
allow=proto[proto.index("inline constexpr bool ordinary_supply"):proto.index("inline bool selectable")]
assert set(re.findall(r"K::(\w+)",allow))==set(closed)
assert "!row->native_weapon" in proto and "!row->condition_bits" in proto
stock=read(A+"host_ruck_transfer_source.inc")
ordered(stock,"host_ruck_supply(","private_recipe(kind)","GetRemainingUses()!=1","GetMaxUses()!=1","OXRMP_EmptyItemDropCallback","OXRMP_StockMayAttach","std::strcmp(obj.cNameSect().c_str(),recipe->section)","ordinary_metadata","server_custody","cop_supply::ordinary","cop_box::no_treasure","exact_antirad","exact_food","host_ruck_transfer_source","supply_recipes","std::strcmp(section,row.section)","host_ruck_supply(item,*anchor,row.kind)","return pickup::HostTransferItem{row.kind}","begin_host_ruck_transfer","host_ruck_supply(item,*actor,kind)","bag,0,kind","obj.DestroyObject()")
ordered(stock,"same_host_credit_plan","a.kind==b.kind","private_recipe(w.plan.kind)","std::strcmp(object.cNameSect().c_str(),recipe->section)","std::strcmp(entity->s_name.c_str(),recipe->section)","OXRMP_StockMayAttach","prepare_host_supply_credit","private_recipe(kind)","OXRMP_StockMayAttach","bag,kind","begin_host_supply_credit","prepare_host_supply_credit(sender,plan.bag,plan.kind)","private_recipe(plan.kind)","CALifeSimulator__spawn_item2(&ai().alife(),recipe->section","std::strcmp(item->s_name.c_str(),recipe->section)","poll_host_supply_credit","host_ruck_supply(*item,*actor,k.plan.kind)")
# The host inventory's native item ID never chooses a generic weapon or story item.
registry=read(A+"native_guest_registry.hpp")
ordered(registry,"stock_menu_transfer_targets","const auto source=ground_native::host_ruck_transfer_source(item)","remote_host_transfer_target(*row,step,false,source->kind,source->outfit)","},source->kind,{},source->outfit)","pickup_bag(),source->kind","candidate.kind==target.kind","target.bag,ru,target.kind")
reg=read(A+"remote_inventory_registry.inc")
ordered(reg,"remote_host_transfer_target","world_pickup::host_transfer_supported(kind)","world_pickup::project(*state,kind,{},outfit)","remote_host_transfer_begin","intent.kind","host_ruck_transfer_source(*item)!=std::optional<wp::HostTransferItem>{wp::HostTransferItem{intent.kind,outfit}}","},intent.kind,{},outfit)","begin_host_ruck_transfer(*item,*r.participant->actor_,intent.bag,intent.kind,outfit)","key->kind!=intent.kind")
remote=read(A+"remote_gift_registry.inc")
ordered(remote,"remote_host_gift_begin","rg::ordinary_supply(item->kind)","const auto kind=item->kind","prepare_host_supply_credit(*sender.participant->actor_,a.bag,kind)","begin_withdrawal(logical,kind","host_supply_escrow_matches(*withdrawal,logical,kind","poll_host_supply_credit","commit_host_supply_escrow(escrow.withdrawal,escrow.logical,escrow.key.plan.kind","remote_gift_transfer","rg::ordinary_supply(item->kind)","const auto kind=item->kind","wp::project_gift(b.state,selected_item)","row.kind==kind","from.transfer_one(to,logical,kind","remote_gift_moved_units","to.return_exact")
ledger=read(A+"managed_world_drop.hpp");ordered(ledger,"begin_host_ruck","!host_transfer_supported(k.kind)","valid_host_ruck","start(k,t)")
patch=read("tools/patch_live_inventory.py");ordered(patch,"attachment_owner.h","virtual bool can_attach","OXRMP_StockMayAttach","m_attach_item_sections","candidate == section")
print("NATIVE_SIX_SUPPLY_GIFTS_SOURCE_OK typed exact recipe retained in all three actual custody routes; original UI/callbacks and weapon/quest exclusion")
ap=argparse.ArgumentParser();ap.add_argument("--engine",type=Path);ap.add_argument("--configs",type=Path);args=ap.parse_args()
if args.engine:
    stock=args.engine/"src/xrGame";actor=(stock/"Actor.cpp").read_text(encoding="utf-8-sig",errors="replace")
    attach=(stock/"attachment_owner.cpp").read_text(encoding="utf-8-sig",errors="replace")
    ordered(actor,"bool CActor::can_attach","item->can_be_attached()","m_attach_item_sections.end()","std::find(m_attach_item_sections.begin(), m_attach_item_sections.end(), inventory_item->object().cNameSect())","return false")
    ordered(attach,"void CAttachmentOwner::reload","attachable_items","m_attach_item_sections.resize","m_attach_item_sections[i]","void CAttachmentOwner::attach","if (can_attach(inventory_item))","setVisible(true)")
    print("PINNED_ORIGINAL_ACTOR_ATTACHMENT_SOURCE_OK exact live attachable sections exclude carried food where vanilla has attachment offsets")
if args.configs:
    # Audit only selected original inherited recipe metadata. Never emit private config contents.
    sections={}
    with zipfile.ZipFile(args.configs) as z:
        for n in z.namelist():
            if not n.startswith("configs/") or not n.endswith(".ltx"):continue
            current=None
            for s in z.read(n).decode("cp1251",errors="replace").splitlines():
                s=s.split(";",1)[0].strip();m=re.match(r"\[([^]]+)\]\s*(?::\s*(.*))?",s)
                if m:
                    current=m[1].strip();sections[current]=({},[q.strip() for q in (m[2] or "").split(",") if q.strip()]);continue
                if current and "=" in s:
                    a,b=map(str.strip,s.split("=",1));sections[current][0][a]=b
    def prop(s,k,seen=()):
        if s in seen or s not in sections:return None
        own,bases=sections[s]
        if k in own:return own[k]
        for p in reversed(bases):
            v=prop(p,k,seen+(s,))
            if v is not None:return v
    for section in closed.values():
        assert prop(section,"class")=="S_FOOD" and prop(section,"eat_portions_num")=="1",section
        assert all(prop(section,k) is None for k in ("story_id","script_binding","custom_data","spawn_ini")),section
        assert prop(section,"quest_item") in (None,"false","off","0") and float(prop(section,"inv_weight"))>0 and int(prop(section,"cost"))>0,section
    attached={s.strip() for s in (prop("actor","attachable_items") or "").split(",")}
    assert not attached&set(closed.values())
    print("PRIVATE_COP_SIX_SUPPLY_ORACLE_OK 6/6 exact original one-use S_FOOD recipes and no actor live config attachment eligibility; no retail content emitted")
