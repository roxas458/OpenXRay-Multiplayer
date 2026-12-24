"""Optional inline read-only native metadata, no stock data-layout change."""
def edits(engine,prior):
    root=engine/'src/xrGame';out={}
    def change(n,old,new):
        p=root/n;b=out.get(p,prior.get(p,p.read_bytes()));nl=b'\r\n' if b'\r\n' in b else b'\n'
        a=old.encode().replace(b'\n',nl);r=new.encode().replace(b'\n',nl)
        if b.count(a)!=1:raise SystemExit('Unexpected typed stock metadata boundary '+n)
        out[p]=b.replace(a,r,1)
    change('PhraseScript.h','    unsigned char OXRMP_ContextFlags() const noexcept','''    const auto& OXRMP_GiveInfos() const noexcept { return m_GiveInfo; }
    const auto& OXRMP_HasInfos() const noexcept { return m_HasInfo; }
    const auto& OXRMP_LacksInfos() const noexcept { return m_DontHasInfo; }
    unsigned char OXRMP_ContextFlags() const noexcept''')
    change('GameTask.h','    SGameTaskObjective();','''    const auto& OXRMP_TypedCompleteInfos() const noexcept { return m_completeInfos; }
    bool OXRMP_TypedSideEffects() const noexcept
    {
        return !m_failInfos.empty() || !m_infos_on_complete.empty() || !m_infos_on_fail.empty() ||
            !m_fail_lua_functions.empty() || !m_complete_lua_functions.empty() ||
            !m_lua_functions_on_complete.empty() || !m_lua_functions_on_fail.empty() ||
            !m_pScriptHelper.m_s_complete_lua_functions.empty() || !m_pScriptHelper.m_s_fail_lua_functions.empty() ||
            !m_pScriptHelper.m_s_lua_functions_on_complete.empty() || !m_pScriptHelper.m_s_lua_functions_on_fail.empty();
    }

    SGameTaskObjective();''')
    change('GameObject.h','    void clear_callbacks() const;',
           '    // Read-only witness; never create a callback slot to inspect one.\n    bool OXRMP_NoBoundCallback(GameObject::ECallbackType type) const noexcept;\n    void clear_callbacks() const;')
    return out
