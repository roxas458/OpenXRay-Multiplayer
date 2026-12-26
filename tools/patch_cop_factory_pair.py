"""Preserve registered constructor names without constructing any Lua/stock object."""
from patch_prepared_guest_actor import replace


def edits(root, prior):
    base = root/'src/xrServerEntities'
    header, cpp = base/'object_factory.h', base/'object_factory_script.cpp'
    data = prior.get(header, header.read_bytes())
    marker = '    void register_script_classes();'
    declaration = '''    void register_script_classes();
#define OXRMP_SCRIPT_PAIR_WITNESS_PRESENT 1
    bool OXRMP_MatchesScriptPair(const CLASS_ID&, LPCSTR client, LPCSTR server, LPCSTR script_id) const noexcept;'''
    patched_header = replace(data, marker, declaration, 'registered native CoP client/server pair query')
    data = prior.get(cpp, cpp.read_bytes())
    original = 'void CObjectFactory::register_script_class(LPCSTR client_class, LPCSTR server_class, LPCSTR clsid, LPCSTR script_clsid)'
    witness = '''namespace {
class OXRMP_PairedFactoryEntry final : public CObjectItemScript
{
public:
    const shared_str client_name, server_name;
    OXRMP_PairedFactoryEntry(luabind::object client, luabind::object server, const CLASS_ID& cls,
        LPCSTR script_id, LPCSTR client_class, LPCSTR server_class)
        : CObjectItemScript(client, server, cls, script_id), client_name(client_class), server_name(server_class) {}
};
}
bool CObjectFactory::OXRMP_MatchesScriptPair(const CLASS_ID& cls, LPCSTR client, LPCSTR server, LPCSTR script_id) const noexcept
{
    if (!client || !server || !script_id || !*client || !*server || !*script_id) return false;
    actualize();
    const auto& rows = clsids();
    const auto found = std::lower_bound(rows.begin(), rows.end(), cls, CObjectItemPredicate());
    if (found == rows.end() || (*found)->clsid() != cls ||
        (found + 1 != rows.end() && (*(found + 1))->clsid() == cls)) return false;
    const auto* entry = dynamic_cast<const OXRMP_PairedFactoryEntry*>(*found);
    return entry && entry->script_clsid().c_str() && !xr_strcmp(entry->script_clsid().c_str(), script_id) &&
        entry->client_name.c_str() && !xr_strcmp(entry->client_name.c_str(), client) &&
        entry->server_name.c_str() && !xr_strcmp(entry->server_name.c_str(), server);
}

'''
    data = replace(data, original, witness + original, 'read-only exact registered two-sided constructor tuple')
    data = replace(data,
        '    add(xr_new<CObjectItemScript>(client, server, TEXT2CLSID(clsid), script_clsid));',
        '    add(xr_new<OXRMP_PairedFactoryEntry>(client, server, TEXT2CLSID(clsid), script_clsid, client_class, server_class));',
        'retain names only after both original registered constructor lookups succeeded')
    return {header: patched_header, cpp: data}
