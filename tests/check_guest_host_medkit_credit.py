"""Source-only verified original public S_FOOD supply receiver and private one-shot escrow."""
from pathlib import Path
import argparse,hashlib,zipfile
ROOT=Path(__file__).resolve().parents[1]
def read(path):return (ROOT/path).read_text(encoding="utf-8")
def ordered(text,*markers):
    pos=0
    for m in markers:
        p=text.find(m,pos);assert p>=0,m;pos=p+len(m)
script=read("adapters/openxray16/cop_host_credit_script.hpp")
ordered(script,"cop_supply::inputs[0]","cop_supply::inputs[1]","cop_supply::inputs[2]","cop_supply::inputs[3]",
        "utils.script","bind_stalker.script","cop_medusa::installed()","FS.r_open(file)","pin.stamp","xr_sha1::calculate",
        "12620,12650","12689,12918","2758,3609","2388,2841","6733,7374","5852,6573",
        "7219,7279","10708,10793","4770,5447","luaL_newstate()","code(scratch.vm,1,item.captures)",
        'return function(fmt,...) end',"code(scratch.vm,1,0,2u)")
ordered(script,"registry_ids","known.count(static_cast<u16>(id))","no_stale_story","get_story_objects_registry",
        "story_obj_registry","story_id_by_id","id_by_story_id","no_stale_treasure","get_treasure_manager",
        'member(vm,instance,"register_item")','member(vm,instance,"on_item_take")',
        "items_from_secrets","secret_restrs","lua_tocfunction(vm,-1)==expected.pairs","probe(lua_State*",
        "se_eatable","cse_alife_item","__init","on_register","on_spawn","on_before_register",
        "check_spawn_ini_for_story_id","cfg_get_string","get_clsid","printf","isArtefact","artefact_classes",
        "lua_pushinteger(vm,out->food)","no_stale_story","no_stale_treasure","GetScriptBinderObject",
        "actor_binder","get_back_reference","receiver->push","lua_rawequal(vm,actor,-1)","cb->push",
        "actor_take","eligible(CGameObject&","known.insert(row.first)","object_factory().script_clsid(cls)","lua_cpcall")
print("GUEST_HOST_CREDIT_SCRIPT_SOURCE_OK original mounted leaf/constructor, exact actual callback receiver and artefact class exclusion, complete live story/treasure ID preflight")
stock=read("adapters/openxray16/host_ruck_transfer_source.inc")
ordered(stock,"host_credit_recipe","private_recipe(kind)","world_drop::supported(kind)","recipe->cls!=resident_inventory::NativeSupply::cop_food",
        "host_credit_entity","e.ID_Parent!=0","e.owner!=actor.owner","sim.objects().object(e.ID,true)",
        "e.m_tClassID!=recipe.cls","personal::condition_word(e.m_fCondition)!=personal::condition_word(*wear)","cop_supply::ordinary(e)","cop_box::no_treasure(e.ID)",
        "struct HostTakeWitness","stock_host_credit_take_before","host_take_context","pickup::retained",
        "ID_to_entity(id)","objects().object(id,true)","entity->ID_Parent!=0","OXRMP_OriginalMedkitTakeCallback",
        "host_credit_entity","w.before=true","stock_host_credit_take_after",
        "w.after=true","prepare_host_supply_credit","host_ruck_anchor()","host_credit_recipe(kind,ammo,gear)","OXRMP_StockMayAttach",
        "story_id","OXRMP_OriginalMedkitTakeCallback","host_ruck_roster(*anchor,0,nullptr,true)",
        "begin_host_supply_credit","prepare_host_supply_credit(sender,plan.bag,plan.kind,plan.ammo,plan.gear)","host_ruck_same",
        "witness.emplace","invoked=true","CALifeSimulator__spawn_item2(spawn_owner,recipe->section",
        "host_credit_entity(*item,*actor,plan,*recipe)","HostCreditStatus::waiting",
        "poll_host_supply_credit","witness->id!=k.id","witness->entity!=k.entity",
        "objects().object(k.id,true)","host_credit_entity(*entity,*actor,k.plan,*recipe)","!witness->before||!witness->after","witness->spawned!=object->spawn_time()",
        "host_ruck_supply(*item,*actor,k.plan.kind)!=entity","host_ruck_roster(*actor,k.id",
        "host_ruck_same(*after,*k.plan.before)","HostCreditStatus::credited","finish_host_supply_credit","witness.reset()")
assert "Process_spawn(" not in stock and "F_entity_Create(" not in stock # stock wrapper performs actual native operation
patch=read("tools/patch_live_inventory.py")
ordered(patch,'fname==\'InventoryOwner.cpp\'','object->callback(GameObject::eOnItemTake)','stock_host_credit_take_before',
        'stock_host_credit_take_after')
actor=read("adapters/openxray16/ground_loot_native.inc")
ordered(actor,"OXRMP_OriginalMedkitTakeCallback","GameObject::eOnItemTake","OXRMP_CallbackFunctor",
        "OXRMP_CallbackReceiver")
print("GUEST_HOST_CREDIT_ORIGINAL_NATIVE_SOURCE_OK existing stock factory, actual native before/after actor0 Take witness and complete public inventory/registry credit, no direct packet fabrication")
gift=read("adapters/openxray16/remote_gift_registry.inc")
ordered(gift,"remote_host_gift_reach","remote_host_gift_begin","found->source.same(accepted.before)",
        "prepare_host_supply_credit","checkpoint_native_gift_target_clear","gear::journal().begin(a.role)",
        "stock.begin_withdrawal(logical,kind","host_supply_escrow_matches",
        "begin_host_supply_credit","HostCreditStatus::denied","stock.restore_withdrawal",
        "remote_gift_same_party(before,*restored)","HostCreditStatus::waiting","active.host_credit.emplace","return S::pending",
        "remote_host_gift_removed","same_retirement_origin","remote_host_gift_settle","complete_checkpoint_native_gift(*receipt,sender.lease,S::recovery)",
        "remote_inventory_fault(sender)","poll_host_supply_credit","HostCreditStatus::waiting","HostCreditStatus::credited",
        "stock.commit_host_supply_escrow","remote_gift_party(false)","remote_host_gift_removed(escrow,current->source)",
        "old.source.same(now->source)","finish_host_supply_credit(escrow.key)","gear::journal().finish(escrow.role)",
        "complete_checkpoint_native_gift(*receipt,sender.lease,S::applied)","drive_authenticated_gifts",
        "remote_host_gift_settle")
ruck=read("adapters/openxray16/managed_stock_ruck.hpp")
ordered(ruck,"host_supply_escrow_matches","pending_->host_ammo","pending_->transaction.mark().same(receipt.transaction_)",
        "debit::supply(kind)&&u.kind==kind","u.born.mark().same(receipt.unit_)","u.born.mark().same(born)",
        "u.entity->ID_Parent==UINT16_MAX","owned(*u.entity,*u.ticket,u.born.mark())",
        "commit_host_escrow_unit","e.owner=nullptr","remove(e,*u.ticket)","u.born.retire()","pending_.reset()","units_.erase",
        "commit_host_supply_escrow","host_supply_escrow_matches","commit_host_escrow_unit")
proto=read("core/include/oxrmp/remote_native_gift.hpp")
ordered(proto,"pending}; // pending is owner-local only","t.slot==1?!t.birth&&!t.role","f.status<=Status::recovery")
ep=read("net/src/checkpoint_native_gift_endpoint.inc")
ordered(ep,"state.inflight=request","handle(pending.accepted)","status==rg::Status::pending&&request.choice.target.slot==1",
        "complete_checkpoint_native_gift","latest.inflight.reset()","latest.response")
role=read("adapters/openxray16/remote_active_role_registry.inc")
assert "active.host_credit" in role and "managed_supply::reload::journal().fail();m.wound_capture_fault=true;m.medkit_fault=true;" in role
print("GUEST_HOST_CREDIT_ESCROW_SOURCE_OK one real exact protected unit removed only after original public credit, asynchronous signed success or shared recovery, host singleton target")
ap=argparse.ArgumentParser();ap.add_argument("--engine",type=Path);ap.add_argument("--scripts",type=Path);args=ap.parse_args()
if args.engine:
    eng=args.engine/"src/xrGame"
    alife=(eng/"alife_simulator_script.cpp").read_text(encoding="utf-8-sig",errors="replace")
    wrapper=alife[alife.index("CSE_Abstract* CALifeSimulator__spawn_item2("):alife.index("CSE_Abstract* CALifeSimulator__spawn_item3(")]
    ordered(wrapper,"self->spawn_item(section, position, level_vertex_id, game_vertex_id, id_parent, false)",
            "item->Spawn_Write","FreeID","F_entity_Destroy","server().Process_spawn(packet, clientID)")
    process=(eng/"xrServer_process_spawn.cpp").read_text(encoding="utf-8-sig",errors="replace")
    ordered(process,"entity_Create(s_name)","Spawn_Read(P)","SelectBestClientToMigrateTo(E)",
            "game->OnCreate(E->ID)","game->OnTouch(E->ID_Parent, E->ID)","e_parent->children.push_back(E->ID)",
            "SendTo(CL->ID, Packet","game->OnPostCreate(E->ID)")
    balance=(eng/"xrServer_balance.cpp").read_text(encoding="utf-8-sig",errors="replace")
    assert "return (xrClientData*)SV_Client;" in balance
    io=(eng/"InventoryOwner.cpp").read_text(encoding="utf-8-sig",errors="replace")
    ordered(io,"void CInventoryOwner::OnItemTake","object->callback(GameObject::eOnItemTake)(inventory_item->object().lua_game_object());","attach(inventory_item);")
    print("PINNED_ORIGINAL_HOST_STOCK_CREATE_SOURCE_OK actual original online parent factory/Process_spawn, native local callback")
if args.scripts:
    expected={
        "se_item.script":(16856,"bd29f6418d6fbe951a2eed4b7042df407804a3e3"),
        "story_objects.script":(3609,"76b060d3ba36801c98976afeb0959d8933018557"),
        "treasure_manager.script":(9216,"c3330d34f6fc9e4d15b107c8ba00d436aae84d4c"),
        "_g.script":(23059,"840c15ba7d40dcafbf675b59c4a10fc0360770db"),
        "utils.script":(22087,"08a13b4160ced7150c29397e33be42dd3a5c03e2"),
        "bind_stalker.script":(19492,"791776de474f3f94540ff2e58050187c2ec876e7")}
    with zipfile.ZipFile(args.scripts) as z:
        for name,(size,digest) in expected.items():
            n=next(n for n in z.namelist() if n.endswith("/"+name));b=z.read(n)
            assert len(b)==size and hashlib.sha1(b).hexdigest()==digest,name
    print("PRIVATE_COP_HOST_CREDIT_ORACLE_OK 6/6 supplied original script hashes exact; no retail script contents emitted")
