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
    actor = edit(actor, take, take + b'\n            oxrmp::ground_native::gone(id);')
    # After the successful DropItem and optional stock MoveTo. Must not report
    # a failed CanTakeItem reject, GE_TRADE_SELL, disposal, or somebody else's drop.
    tail = b'        }\n\n        if (!just_before_destroy)\n            SelectBestWeapon(Obj);'
    actor = edit(actor, tail, b'            if (type == GE_OWNERSHIP_REJECT && !just_before_destroy && Level().CurrentEntity() == this)\n                oxrmp::ground_native::owner_drop(id);\n' + tail)
    retire = b'    oxrmp::native::retire_native_item(ID());'
    game_object = edit(game_object, retire, retire + b'\n    oxrmp::ground_native::stock_destroying(*this);\n    oxrmp::ground_native::gone(ID());')
    parent = b'    VERIFY2(!new_parent || !old_parent, "Before set parent - execute H_SetParent(0)");'
    game_object = edit(game_object,parent,parent+b'\n    oxrmp::ground_native::stock_parent_changing(*this,new_parent);')
    return actor, game_object
