"""Matched prepared-body constructor empty inventory owner, no item or admission."""
def edits(engine):
    root=engine/'src/xrGame';out={}
    def change(name,old,new):
        p=root/name;data=out.get(p,p.read_bytes());nl=b'\r\n' if b'\r\n' in data else b'\n'
        find=old.encode().replace(b'\n',nl);repl=new.encode().replace(b'\n',nl)
        if data.count(find)!=1:raise SystemExit('Unexpected prepared empty inventory context: '+name)
        out[p]=data.replace(find,repl,1)
    # Actual stock ctor omits m_pOwner initialization until reload().  The
    # detached constructor must never read that indeterminate pointer.
    # Only the explicit matched fixture source receives this zero-init.
    change('Inventory.h','    CInventoryOwner* m_pOwner;','    CInventoryOwner* m_pOwner{nullptr};')
    change('InventoryOwner.h','class CInventory;','namespace oxrmp::guest_actor { class Prepared; }\nclass CInventory;')
    change('InventoryOwner.h','    virtual ~CInventoryOwner();','''    virtual ~CInventoryOwner();
private:
    friend class oxrmp::guest_actor::Prepared;
    bool OXRMP_PreparedEmptyInventory(const CInventoryOwner* expected) const noexcept;
    bool OXRMP_BindPreparedEmptyInventory() noexcept;
    bool OXRMP_PreparedEmptyInventoryOwned() const noexcept;
    bool OXRMP_ReleasePreparedEmptyInventory() noexcept;
public:''')
    change('InventoryOwner.cpp','#include "xrNetServer/NET_Messages.h"','#include "xrNetServer/NET_Messages.h"\n#include "prepared_empty_inventory.inc"')
    return out
