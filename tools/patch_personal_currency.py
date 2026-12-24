"""Private actual native money mirror; matched optional role source only."""
def edits(engine, prior):
    path=engine/'src/xrGame/InventoryOwner.h'
    data=prior.get(path,path.read_bytes());nl=b'\r\n' if b'\r\n' in data else b'\n'
    anchor=b'class CInventoryOwner : public CAttachmentOwner'+nl+b'{'
    if data.count(anchor)!=1:raise SystemExit('Unexpected native currency owner type')
    return {path:data.replace(anchor,b'namespace oxrmp::personal_currency { class NativeFields; }'+nl+anchor+nl+
        b'    friend class oxrmp::personal_currency::NativeFields;',1)}
