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
ordered(stock,"host_credit_recipe","private_recipe(kind)","world_drop::supported(kind)","host_credit_entity",
    "e.s_name.c_str(),recipe.section","cop_supply::ordinary(e)","same_host_credit_plan","a.kind==b.kind",
    "host_credit_recipe(w.plan.kind,w.plan.ammo,w.plan.gear)","std::strcmp(object.cNameSect().c_str(),recipe->section)","std::strcmp(entity->s_name.c_str(),recipe->section)",
    "OXRMP_StockMayAttach","prepare_host_supply_credit","host_credit_recipe(kind,ammo,gear)","OXRMP_StockMayAttach","bag,kind","begin_host_supply_credit",
    "prepare_host_supply_credit(sender,plan.bag,plan.kind,plan.ammo,plan.gear)","host_credit_recipe(plan.kind,plan.ammo,plan.gear)","CALifeSimulator__spawn_item2(spawn_owner,recipe->section",
    "host_credit_entity(*item,*actor,plan,*recipe)","poll_host_supply_credit","host_ruck_supply(*item,*actor,k.plan.kind)")
# The actual host item descriptor selects the closed stock item, never a peer ID or story item.
registry=read(A+"native_guest_registry.hpp")
ordered(registry,"stock_menu_transfer_targets","const auto source=ground_native::host_ruck_transfer_source(item)","remote_host_transfer_target(*row,step,false,source->kind,source->outfit,source->weapon,source->ammo)","},source->kind,source->weapon,source->outfit,source->ammo)","pickup_bag(),source->kind","candidate.kind==target.kind","target.bag,ru,target.kind")
reg=read(A+"remote_inventory_registry.inc")
ordered(reg,"remote_host_transfer_target","world_pickup::host_transfer_supported(kind)","world_pickup::project_ruck_pickup(*state,kind,weapon,outfit,ammo)","remote_host_transfer_begin","intent.kind","host_ruck_transfer_source(*item)!=std::optional<wp::HostTransferItem>{wp::HostTransferItem{intent.kind,outfit,intent.weapon,intent.ammo}}","},intent.kind,intent.weapon,outfit,intent.ammo)","begin_host_ruck_transfer(*item,*r.participant->actor_,intent.bag,intent.kind,outfit,intent.weapon,intent.ammo)","key->kind!=intent.kind")
remote=read(A+"remote_gift_registry.inc")
ordered(remote,"remote_host_gift_begin","rg::ordinary_supply(item->kind)","const auto kind=item->kind","prepare_host_supply_credit(*sender.participant->actor_,a.bag,kind,ammo,gear_row)","begin_withdrawal(logical,kind","host_supply_escrow_matches(*withdrawal,logical,kind","poll_host_supply_credit","commit_host_supply_escrow(escrow.withdrawal,escrow.logical,escrow.key.plan.kind","remote_gift_transfer","rg::ordinary_supply(item->kind)","const auto kind=item->kind","wp::project_gift(b.state,selected_item)","row.kind==kind","from.transfer_one(to,logical,kind","remote_gift_moved_units","to.return_exact")
ledger=read(A+"managed_world_drop.hpp");ordered(ledger,"begin_host_ruck","!host_transfer_supported(k.kind)","valid_host_ruck","start(k,t)")
patch=read("tools/patch_live_inventory.py");ordered(patch,"attachment_owner.h","virtual bool can_attach","OXRMP_StockMayAttach","m_attach_item_sections","candidate == section")
print("NATIVE_SIX_SUPPLY_GIFTS_SOURCE_OK typed exact recipe retained in all three actual custody routes; original UI/callbacks and quest exclusion")
# Typed actor0 spare items use the same physical custody journal but never
# the supply-only guest/NPC gift or world-promotion interfaces.
ordered(stock,"struct HostTypedSource","host_ruck_typed","OXRMP_EmptyItemDropCallback","OXRMP_StockMayAttach",
    "obj.H_Parent()!=g_actor","supply.IsQuestItem()","supply.has_any_upgrades()","supply.CurrPlace()!=eItemPlaceRuck",
    "server_custody(*e,*actor.owner","!cop_box::no_story_or_treasure(id)","stock->GetState()!=CHUDState::eHidden",
    "native->wpn_state!=CHUDState::eHidden","pm_native::weapon_class","pm_native::class_exact","pm_native::entity_family",
    "cop_equipment::ordinary(personal::Kind::weapon","LocalPM::loose_record(*stock,*native)",
    "source.item={personal::Kind::weapon,{},row,{}}","LocalAmmo::loose_record(*stock,*native)",
    "cop_equipment::ordinary(personal::Kind::ammo","source.item={personal::Kind::ammo,{},{},row}",
    "valid_host_transfer_item(source.item)","e->can_save()","e->match_configuration()",
    "host_ruck_transfer_source","host_ruck_typed(item,*anchor)","host_ruck_roster","return typed->item",
    "begin_host_ruck_transfer","host_ruck_typed(item,*actor)","typed->item!=pickup::HostTransferItem{kind,outfit,weapon,ammo}",
    "source.host_ruck","source.weapon=weapon;source.ammo=ammo","source.cop_gear_alias=typed->alias",
    "journal().begin_host_ruck","obj.DestroyObject()","host_ruck_after_server(*key)")
ordered(stock,"host_ruck_roster","retained.stock_counts","stock->m_boxCurr,stock->m_boxSize,server->a_elapsed,server->m_boxSize",
    "retained.stock_counts","stock->GetAmmoElapsed()","server->a_elapsed,server->a_current","roster.remaining.push_back",
    "host_ruck_after_server","current->remaining==source.remaining")
ordered(ledger,"struct HostTransferItem","weapon==other.weapon&&ammo==other.ammo","valid_host_transfer_item",
    "bool(item.weapon)==(item.kind==personal::Kind::weapon)","bool(item.ammo)==(item.kind==personal::Kind::ammo)",
    "struct HostChild","stock_counts==b.stock_counts","std::optional<Key> start","bool(k.weapon)!=(k.kind==personal::Kind::weapon)",
    "begin_host_ruck","valid_host_transfer_item({k.kind,k.outfit,k.weapon,k.ammo})","valid_host_ruck")
ordered(registry,"stock_menu_transfer_targets","source->kind,source->weapon,source->outfit,source->ammo",
    "source->outfit,source->weapon,source->ammo","candidate.weapon==target.weapon","candidate.ammo==target.ammo",
    "target.outfit,target.weapon,target.ammo")
ordered(reg,"remote_host_transfer_begin","intent.weapon,intent.ammo","HostTransferItem{intent.kind,outfit,intent.weapon,intent.ammo}",
    "intent.kind,intent.weapon,outfit,intent.ammo","intent.bag,intent.kind,outfit,intent.weapon,intent.ammo",
    "key->weapon==intent.weapon","key->ammo==intent.ammo","remote_inventory_pickup_step","poll_pickup(key)",
    "grant_removed_supply","if(key.weapon||key.ammo)","journal().credited","note_weapon_pickup","note_ammo_pickup",
    "if(key.host_ruck&&!key.host_ruck->parent)","active.inventory_pickup.reset();remote_host_transfer_notice(ru,true);return true",
    "value.native_weapon_pickup")
ground=read(A+"ground_loot_native.inc")
ordered(ground,"poll_pickup(const pickup::Key& k)","host_ruck_after_server(k)","if(k.kind==personal::Kind::weapon)",
    "cop_equipment::removed(k.kind,k.id,cfg->family==native_weapon::Family::ak74)",
    "if(k.kind==personal::Kind::ammo)","cop_equipment::removed(k.kind,k.id)","complete_removal(k,true")
assert "public_auxiliary_default(e.a_current)" in read(A+"managed_stock_pm.hpp")
assert "e.a_elapsed!=this->GetAmmoElapsed()||e.a_current||" in read(A+"managed_stock_pm.hpp")
assert "public_auxiliary_default(unsigned value)noexcept{return value==0||value==90;}" in read(A+"managed_pm_recipe.hpp")
fixture=read("tests/managed_world_pickup.cpp")
ordered(fixture,"for(const auto& spec:native_weapon::private_specs)","host_typed_item","begin_host_ruck",
    "for(const auto type:native_weapon::private_cartridges)","host_typed_item","begin_host_ruck","!j.claim")
print("HOST_TYPED_NATIVE_ITEM_TRANSFER_SOURCE_OK exact original menu target and native typed game item/box, same immutable host source and retained stock counts; no guest request forgery")
ap=argparse.ArgumentParser();ap.add_argument("--engine",type=Path);ap.add_argument("--configs",type=Path);args=ap.parse_args()
if args.engine:
    stock=args.engine/"src/xrGame";actor=(stock/"Actor.cpp").read_text(encoding="utf-8-sig",errors="replace")
    attach=(stock/"attachment_owner.cpp").read_text(encoding="utf-8-sig",errors="replace")
    ordered(actor,"bool CActor::can_attach","item->can_be_attached()","m_attach_item_sections.end()","std::find(m_attach_item_sections.begin(), m_attach_item_sections.end(), inventory_item->object().cNameSect())","return false")
    ordered(attach,"void CAttachmentOwner::reload","attachable_items","m_attach_item_sections.resize","m_attach_item_sections[i]","void CAttachmentOwner::attach","if (can_attach(inventory_item))","setVisible(true)")
    # Pinned constructor and materialization: a_current's 90 sentinel is
    # only legacy CSE state, not the physical loaded count nor any box.
    cse=(args.engine/"src/xrServerEntities/xrServer_Objects_ALife_Items.cpp").read_text(encoding="utf-8-sig")
    weapon=(stock/"Weapon.cpp").read_text(encoding="utf-8-sig")
    ordered(cse,"CSE_ALifeItemWeapon::CSE_ALifeItemWeapon","a_current = 90","a_elapsed = 0",
        "STATE_Read","r_u16(a_current)","r_u16(a_elapsed)","STATE_Write","w_u16(a_current)","w_u16(a_elapsed)")
    part=weapon.split("bool CWeapon::net_Spawn",1)[1].split("void CWeapon::net_Destroy",1)[0]
    ordered(part,"// iAmmoCurrent","E->a_current","iAmmoElapsed = E->a_elapsed","m_magazine.push_back(m_DefaultCartridge)")
    assert part.count("E->a_current")==1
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
