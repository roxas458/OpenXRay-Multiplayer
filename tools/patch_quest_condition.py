"""Add read-only metadata access only. No script names, invocation or ABI layout change."""
def patch_phrase_context(change):
    anchor='    void SetScriptText(LPCSTR str) { m_sScriptTextFunc = str; }'
    change('PhraseScript.h',anchor,anchor+'''
    // OXRMP diagnostic: describes dependencies, NEVER authorizes a guest action.
    unsigned char OXRMP_ContextFlags() const noexcept
    {
        return (!m_Preconditions.empty()?1u:0u) | (!m_ScriptActions.empty()?2u:0u) |
            (!m_HasInfo.empty()?4u:0u) | (!m_DontHasInfo.empty()?8u:0u) |
            (!m_GiveInfo.empty()?16u:0u) | (!m_DisableInfo.empty()?32u:0u) |
            (!m_sScriptTextFunc.empty()?64u:0u);
    }''')
    # CPhraseDialog::GetPhraseText also has a separate <script_text> branch
    # outside CDialogScriptHelper: inspecting the cached display string is wrong.
    anchor='    LPCSTR GetScriptText() const;'
    change('Phrase.h',anchor,anchor+'''
    bool OXRMP_HasDynamicText() const noexcept { return !m_script_text_id.empty(); }
    const char* OXRMP_DynamicTextId() const noexcept { return m_script_text_id.c_str(); }''')
