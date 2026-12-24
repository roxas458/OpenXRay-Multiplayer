"""Private native carried ruck item owner mutation; optional full source only."""
def edits(engine, prior):
    root=engine/'src/xrGame';out={}
    for name,anchor in (('Inventory.h','class CInventory\n{'),('GameObject.h','class CGameObject : public IGameObject,'),('attachment_owner.h','class CAttachmentOwner\n{')):
        p=root/name;data=prior.get(p,p.read_bytes());nl=b'\r\n' if b'\r\n' in data else b'\n'
        find=anchor.encode().replace(b'\n',nl)
        if data.count(find)!=1:raise SystemExit('Unexpected native ruck transfer type context '+name)
        # Forward declaration immediately before the exact class definition.
        data=data.replace(find,b'namespace oxrmp::native_item_move { class RuckTransfer; }'+nl+find,1)
        at=data.index(b'{',data.index(find))
        data=data[:at+1]+nl+b'    friend class oxrmp::native_item_move::RuckTransfer;'+data[at+1:]
        out[p]=data
    return out
