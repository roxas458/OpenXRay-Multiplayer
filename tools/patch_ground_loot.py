"""Compose non-mutating drop notifications with the prior ownership observer."""
def hooks(actor, game_object):
    def edit(blob, old, new):
        nl = b"\r\n" if b"\r\n" in blob else b"\n"
        old = old.replace(b"\n", nl)
        new = new.replace(b"\n", nl)
        if blob.count(old) != 1:
            raise SystemExit("Unexpected ground loot context: " + repr(old))
        return blob.replace(old, new, 1)
    include = b'#include "oxrmp_native_bridge.hpp"'
    actor = edit(actor, include, include + b'\n#include "ground_loot_hooks.hpp"')
    game_object = edit(game_object, include, include + b'\n#include "ground_loot_hooks.hpp"')
    take = b'            inventory().Take(_GO, false, true);'
    actor = edit(actor, take, b'            if (type == GE_OWNERSHIP_TAKE) oxrmp::ground_native::stock_host_credit_place_ruck(*this, *_GO);\n' +
                 take + b'\n            oxrmp::ground_native::gone(id);')
    # After the successful DropItem and optional stock MoveTo. Must not report
    # a failed CanTakeItem reject, GE_TRADE_SELL, disposal, or somebody else's drop.
    tail = b'        }\n\n        if (!just_before_destroy)\n            SelectBestWeapon(Obj);'
    actor = edit(actor, tail, b'            if (type == GE_OWNERSHIP_REJECT && !just_before_destroy && Level().CurrentEntity() == this)\n                oxrmp::ground_native::owner_drop(id);\n' + tail)
    # Report only an actually successful stock sell, never a generic reject.
    actor = edit(actor, b'            Level().m_feel_deny.feel_touch_deny(Obj, 1000);',
                 b'            Level().m_feel_deny.feel_touch_deny(Obj, 1000);\n            if (type == GE_TRADE_SELL && !just_before_destroy) oxrmp::stock_plant_custody::sold(*this, *GO);')
    retire = b'    oxrmp::native::retire_native_item(ID());'
    game_object = edit(game_object, retire, retire + b'\n    oxrmp::ground_native::stock_destroying(*this);\n    oxrmp::ground_native::gone(ID());')
    parent = b'    VERIFY2(!new_parent || !old_parent, "Before set parent - execute H_SetParent(0)");'
    game_object = edit(game_object,parent,parent+b'\n    oxrmp::ground_native::stock_parent_changing(*this,new_parent,just_before_destroy);')
    return actor, game_object


def box_ui(ENGINE, prior):
    # The only pinned stock host box menu entry owns set_in_use(true). A
    # pending guest extraction must not race host loot UI/callbacks. No
    # general inventory box status or script change is made.
    file=ENGINE/'src/xrGame/UIGameSP.cpp'
    data=prior.get(file,file.read_bytes())
    nl=b"\r\n" if b"\r\n" in data else b"\n"
    include=b'#include "UIGameSP.h"'
    method=b'void CUIGameSP::StartCarBody(CInventoryOwner* pActorInv, CInventoryBox* pBox) // Deadbody search'+nl+b'{'
    corpse=b'void CUIGameSP::StartCarBody(CInventoryOwner* pActorInv, CInventoryOwner* pOtherOwner) // Deadbody search'+nl+b'{'
    if data.count(include)!=1 or data.count(method)!=1 or data.count(corpse)!=1:
        raise SystemExit('Unexpected stock box UI context')
    data=data.replace(include,include+nl+b'#include "ground_loot_hooks.hpp"',1)
    data=data.replace(method,method+nl+b'    if (oxrmp::ground_native::managed_box_locked(pBox)) return;',1)
    data=data.replace(corpse,corpse+nl+b'    if (oxrmp::ground_native::managed_corpse_locked(pOtherOwner)) return;',1)
    # Non-virtual, read-only view: game UI and its actor menu have distinct
    # lifetimes during stock Load/UnLoad. No object layout or vtable change.
    header=ENGINE/'src/xrGame/UIGameCustom.h'
    h=prior.get(header,header.read_bytes())
    hnl=b"\r\n" if b"\r\n" in h else b"\n"
    accessor=b'    IC CUIActorMenu& GetActorMenu() const { return *ActorMenu; }'
    if h.count(accessor)!=1: raise SystemExit('Unexpected stock actor menu accessor')
    h=h.replace(accessor,accessor+hnl+b'    IC CUIActorMenu* OXRMP_StockActorMenuIfLoaded() const { return ActorMenu; }',1)
    # The stock setter and all simulator state remain protected. Supply
    # transactions only need to observe the existing registration gate.
    simulator=ENGINE/'src/xrGame/alife_simulator_base.h'
    s=prior.get(simulator,simulator.read_bytes())
    snl=b"\r\n" if b"\r\n" in s else b"\n"
    gate=b'    bool initialized() const { return m_initialized; }'
    if s.count(gate)!=1: raise SystemExit('Unexpected stock registration gate context')
    s=s.replace(gate,gate+snl+b'    bool OXRMP_StockRegistrationOpen() const { return can_register_objects(); }',1)
    # Native box transfer receipt: the exact existing stock callback must
    # actually return after removing this item from the actual local box.
    box=ENGINE/'src/xrGame/InventoryBox.cpp'
    b=prior.get(box,box.read_bytes())
    bnl=b"\r\n" if b"\r\n" in b else b"\n"
    include=b'#include "InventoryBox.h"'
    taken=b'            Actor()->callback(GameObject::eInvBoxItemTake)(this->lua_game_object(), GO->lua_game_object());'
    if b.count(include)!=1 or b.count(taken)!=1: raise SystemExit('Unexpected stock quest box callback context')
    b=b.replace(include,include+bnl+b'#include "ground_loot_hooks.hpp"',1)
    b=b.replace(taken,taken+bnl+b'            oxrmp::stock_quest_pickup::box_taken(*this,GO);',1)
    # The stock weapon CSE constructor leaves these transient fields
    # uninitialized; STATE-only public creation does not deserialize them.
    # Deterministic native defaults are required for exact ordinary stock
    # custody and never alter any authored item/gameplay parameter.
    cse=ENGINE/'src/xrServerEntities/xrServer_Objects_ALife_Items.cpp'
    c=prior.get(cse,cse.read_bytes());cnl=b"\r\n" if b"\r\n" in c else b"\n"
    init=b'CSE_ALifeItemWeapon::CSE_ALifeItemWeapon(LPCSTR caSection) : CSE_ALifeItem(caSection)'+cnl+b'{'
    if c.count(init)!=1:raise SystemExit('Unexpected stock carrier constructor context')
    c=c.replace(init,init+cnl+b'    timestamp = 0;'+cnl+b'    m_dwAmmoAvailable = 0;'+cnl+b'    m_bZoom = 0;',1)
    # An unparented stock object may become visible while the originating
    # guest's exact private unit is still in physical escrow. Deny only its
    # exact CSE on the real native take/trade path until the drop settlement;
    # all unrelated parents/items and original callbacks continue unchanged.
    ownership=ENGINE/'src/xrGame/xrServer_process_event_ownership.cpp'
    o=prior.get(ownership,ownership.read_bytes());onl=b"\r\n" if b"\r\n" in o else b"\n"
    include=b'#include "xrServer.h"'
    parent=b'    if (0xffff != e_entity->ID_Parent)'+onl+b'        return;'
    if o.count(include)!=1 or o.count(parent)!=1:raise SystemExit('Unexpected stock world take escrow gate context')
    o=o.replace(include,include+onl+b'#include "managed_world_drop.hpp"',1)
    o=o.replace(parent,parent+onl+b'    if (oxrmp::managed_supply::world_drop::journal().locked_public_take(id_entity, e_entity)) return;',1)
    return {file:data,header:h,simulator:s,box:b,cse:c,ownership:o}
