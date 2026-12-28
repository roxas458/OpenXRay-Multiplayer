"""Checked, no-write transformation of the pinned CoP main menu sources."""
def menu_edits(engine):
    menu=engine/"src/xrGame/MainMenu.cpp"
    list_ui=engine/"src/xrGame/ui/UIMMShniaga.cpp"
    def change(file,changes):
        data=file.read_bytes()
        nl=b"\r\n" if b"\r\n" in data else b"\n"
        for before,after in changes:
            old=before.encode().replace(b"\n",nl)
            if data.count(old)!=1:
                raise ValueError(f"{file.name}: unexpected co-op menu context: {before[:70]}")
            data=data.replace(old,after.encode().replace(b"\n",nl),1)
        return data
    main_changes=[
        ('#include "ui/UIDialogWnd.h"','#include "ui/UIDialogWnd.h"\n#include "coop_menu.hpp"\n#include "runtime_api.hpp"'),
        ('    bool b_is_single = IsGameTypeSingle();', """    if (bActivate)
    {
        m_oxrmp_live_host_menu = false;
        if (oxrmp::runtime::shared_host_pause_disabled())
        {
            m_oxrmp_live_host_menu = oxrmp::runtime::shared_host_menu_begin();
            if (!m_oxrmp_live_host_menu)
            {
                Msg("OXRMP: finish the current cooperative transaction before opening the menu");
                return;
            }
        }
    }
    // Real native co-op continues the Level owner frame and clock while
    // the original menu draws. Never change stock single-player GameID.
    const bool b_is_single = IsGameTypeSingle() && !m_oxrmp_live_host_menu;"""),
        ('        if (!ReloadUI())\n            return;', """        if (!ReloadUI())
        {
            if (m_oxrmp_live_host_menu) oxrmp::runtime::shared_host_menu_end();
            m_oxrmp_live_host_menu = false;
            return;
        }"""),
        ('        Device.Pause(FALSE, TRUE, TRUE, "mm_deactivate2");', """        Device.Pause(FALSE, TRUE, TRUE, "mm_deactivate2");
        if (m_oxrmp_live_host_menu) oxrmp::runtime::shared_host_menu_end();
        m_oxrmp_live_host_menu = false;"""),
        ('            Device.seqFrame.Remove(g_pGameLevel);\n            Device.seqRender.Remove(g_pGameLevel);', """            if (!m_oxrmp_live_host_menu) Device.seqFrame.Remove(g_pGameLevel);
            Device.seqRender.Remove(g_pGameLevel);"""),
        ('            Device.seqFrame.Add(g_pGameLevel);\n            Device.seqRender.Add(g_pGameLevel);', """            if (!m_oxrmp_live_host_menu) Device.seqFrame.Add(g_pGameLevel);
            Device.seqRender.Add(g_pGameLevel);"""),
        ('CMainMenu::~CMainMenu()\n{','CMainMenu::~CMainMenu()\n{\n    if (m_oxrmp_live_host_menu) oxrmp::runtime::shared_host_menu_end();\n    oxrmp::static_surface::cancel_rejoin();\n    oxrmp::coop_menu::clear_dialog();\n    oxrmp::dropin_menu::file_check().drain();\n    oxrmp::world_asset::archive_job().drain();'),
        ('void CMainMenu::OnFrame()\n{','void CMainMenu::OnFrame()\n{\n    if (IsActive()) oxrmp::static_surface::rejoin_tick();'),
        ('void CMainMenu::IR_OnKeyboardPress(int dik)\n{','void CMainMenu::IR_OnKeyboardPress(int dik)\n{\n    if (IsActive()) oxrmp::static_surface::cancel_rejoin();'),
        ('void CMainMenu::IR_OnControllerPress(int dik, const ControllerAxisState& state)\n{','void CMainMenu::IR_OnControllerPress(int dik, const ControllerAxisState& state)\n{\n    if (IsActive()) oxrmp::static_surface::cancel_rejoin();'),
        ('void CMainMenu::IR_OnMouseWheel(float x, float y)\n{','void CMainMenu::IR_OnMouseWheel(float x, float y)\n{\n    if (IsActive()) oxrmp::static_surface::cancel_rejoin();'),
        ('void CMainMenu::IR_OnTextInput(pcstr text)\n{','void CMainMenu::IR_OnTextInput(pcstr text)\n{\n    if (IsActive()) oxrmp::static_surface::cancel_rejoin();'),
        ('bool CMainMenu::ReloadUI()\n{','bool CMainMenu::ReloadUI()\n{\n    oxrmp::coop_menu::clear_dialog();'),
        ('        m_deactivated_frame = Device.dwFrame;','        oxrmp::coop_menu::clear_dialog();\n        m_deactivated_frame = Device.dwFrame;'),
        ('        m_startDialog->HideDialog();\n        xr_delete(m_startDialog);','        oxrmp::coop_menu::clear_dialog();\n        m_startDialog->HideDialog();\n        xr_delete(m_startDialog);')]
    header_ui=engine/"src/xrGame/ui/UIMMShniaga.h"
    header_changes=[
        ('        epi_none','        epi_none,\n        epi_cooperative'),
        ('    void ShowPage(enum_page_id page_id);','    void ShowPage(enum_page_id page_id);\n    void OXRMPShowStockLoad();'),
        ('    void ShowNewGame();','    void ShowNewGame();\n    void ShowCooperative();'),
        ('    xr_vector<CUIStatic*> m_buttons_new_network;','    xr_vector<CUIStatic*> m_buttons_new_network;\n    xr_vector<CUIStatic*> m_buttons_cooperative;')]
    list_changes=[
        ('#include "MainMenu.h"','#include "MainMenu.h"\n#include "menu_entry.hpp"\n#include "menu_session.hpp"'),
        ('    delete_data(m_buttons_new_network);','    delete_data(m_buttons_new_network);\n    delete_data(m_buttons_cooperative);'),
        ('    for (int i = 0; i < nodes_num; ++i)\n    {\n        auto* st',
         '''    // A native root entry after stock New Game (or Return when paused).
    // No original captions, rows, music or animations are replaced.
    const bool add_coop = CallOfPripyatMode && &lst == &m_buttons && nodes_num > 0 &&
        (!g_pGameLevel || !g_pGameLevel->bReady || GameID() == eGameIDSingle);
    int coop_row = 1;
    if (add_coop)
    {
        for (int i = 0; i < nodes_num; ++i)
        {
            const auto* name = xml_doc.ReadAttrib("btn", i, "name");
            if (name && (0 == xr_strcmp(name, "btn_new_game") || 0 == xr_strcmp(name, "btn_ret")))
            { coop_row = i + 1; break; }
        }
    }
    for (int row = 0; row < nodes_num + int(add_coop); ++row)
    {
        const bool coop = add_coop && row == coop_row;
        const int i = row - int(add_coop && row > coop_row);
        auto* st'''),
        ('        st->SetTextST(xml_doc.ReadAttrib("btn", i, "caption"));',
         '''        if (coop) st->SetText(oxrmp::coop_menu::entry_text());
        else st->SetTextST(xml_doc.ReadAttrib("btn", i, "caption"));'''),
        ('st->SetWindowName(xml_doc.ReadAttrib("btn", i, "name"));','st->SetWindowName(coop ? "oxrmp_cooperative" : xml_doc.ReadAttrib("btn", i, "name"));'),
        ('        lst.push_back(st);\n    }\n    xml_doc.SetLocalRoot(xml_doc.GetRoot());',
         '''        lst.push_back(st);
    }
    if (add_coop)
    {
        delete_data(m_buttons_cooperative);
        constexpr const char* names[] = {"oxrmp_create", "oxrmp_join", "oxrmp_continue", "oxrmp_settings", "oxrmp_back"};
        for (unsigned n = 0; n < 5; ++n)
        {
            auto* st = xr_new<CUIStatic>("Button");
            st->SetWndPos(Fvector2().set(0, 0));
            st->SetWndSize(Fvector2().set(m_view->GetDesiredChildWidth(), button_height));
            st->SetFont(pF);
            st->SetTextComplexMode(false);
            st->SetText(oxrmp::coop_menu::submenu_text(n));
            st->SetTextColor(color);
            st->SetTextAlignment(CGameFont::alCenter);
            st->SetVTextAlignment(valCenter);
            st->SetWindowName(names[n]);
            st->SetMessageTarget(this);
            m_buttons_cooperative.push_back(st);
        }
    }
    xml_doc.SetLocalRoot(xml_doc.GetRoot());'''),
        ('    delete_data(*lst);','    if (!lst) return; // cooperative page is generated from stock root styling\n    const bool reset_coop = m_page == epi_cooperative && page_id == epi_main;\n    if (reset_coop) m_view->Clear();\n    delete_data(*lst);'),
        ('    CreateList(*lst, tmp_xml, xml_path);','    CreateList(*lst, tmp_xml, xml_path);\n    if (reset_coop) ShowMain();'),
        ('    b_shniaganeed_pp = f;', '''    // The original load dialog's Back explicitly restores its owning root
    // and magnifier. Loading an actual selection does not re-show the root.
    if (f && m_page == epi_main && !g_pGameLevel)
        oxrmp::menu_session::cancel_cold_host_selection();
    b_shniaganeed_pp = f;'''),
        ('void CUIMMShniaga::ShowMain()',
         '''void CUIMMShniaga::ShowCooperative()
{
    if (m_buttons_cooperative.empty()) return;
    m_page = epi_cooperative;
    m_view->Clear();
    for (u32 i = 0; i < m_buttons_cooperative.size(); ++i)
        m_view->AddWindow(m_buttons_cooperative[i], false);
    SelectBtn(0);
}

void CUIMMShniaga::OXRMPShowStockLoad()
{
    ShowMain();
    for (auto* st : m_buttons)
        if (0 == xr_strcmp(st->WindowName(), "btn_load"))
        {
            SelectBtn(st);
            OnBtnClick(); // original Lua stock load dialog; no auto-selected save
            return;
        }
    // A replacement menu without the original Load action created no picker.
    if (!g_pGameLevel) oxrmp::menu_session::cancel_cold_host_selection();
}

void CUIMMShniaga::ShowMain()'''),
        ('    m_page = epi_main;','''    // Both the stock difficulty Back button and keyboard/gamepad Back
    // converge here. Init, actual difficulty selection and live worlds do not.
    if (m_page == epi_new_game && !g_pGameLevel)
        oxrmp::menu_session::cancel_cold_host_selection();
    m_page = epi_main;'''),
        ('bool CUIMMShniaga::IsButton(CUIWindow* st)\n{','bool CUIMMShniaga::IsButton(CUIWindow* st)\n{\n    for (auto* row : m_buttons_cooperative) if (row == st) return true;'),
        ('        m_selected = m_buttons_new_network[btn];','        m_selected = m_buttons_new_network[btn];\n    else if (epi_cooperative == m_page)\n        m_selected = m_buttons_cooperative[btn];'),
        ('''void CUIMMShniaga::SelectBtn(CUIWindow* btn)
{
    R_ASSERT(m_page >= 0);
    for (int i = 0; i < (int)m_buttons.size(); ++i)
    {
        if (0 == m_page)
        {
            if (m_buttons[i] == btn)
            {
                SelectBtn(i);
                return;
            }
        }
        else if (1 == m_page)
        {
            if (m_buttons_new[i] == btn)
            {
                SelectBtn(i);
                return;
            }
        }
        else if (2 == m_page)
        {
            if (m_buttons_new_network[i] == btn)
            {
                SelectBtn(i);
                return;
            }
        }
    }
}''','''void CUIMMShniaga::SelectBtn(CUIWindow* btn)
{
    // Match only the actual current page. Adding a root row must not
    // change the bounds for any other original menu list.
    const auto* buttons = m_page == epi_main ? &m_buttons :
        m_page == epi_new_game ? &m_buttons_new :
        m_page == epi_new_network_game ? &m_buttons_new_network :
        m_page == epi_cooperative ? &m_buttons_cooperative : nullptr;
    if (!buttons) return;
    for (u32 i = 0; i < buttons->size(); ++i)
        if ((*buttons)[i] == btn) { SelectBtn(int(i)); return; }
}'''),
        ('    if (0 == xr_strcmp("btn_new_game", m_selected->WindowName()))',
         '''    if (0 == xr_strcmp("oxrmp_cooperative", m_selected->WindowName()))
        ShowCooperative();
    else if (0 == xr_strcmp("oxrmp_create", m_selected->WindowName()))
        oxrmp::coop_menu::open(*this, oxrmp::coop_menu::Entry::create);
    else if (0 == xr_strcmp("oxrmp_join", m_selected->WindowName()))
        oxrmp::coop_menu::open(*this, oxrmp::coop_menu::Entry::join);
    else if (0 == xr_strcmp("oxrmp_continue", m_selected->WindowName()))
        oxrmp::coop_menu::open(*this, oxrmp::coop_menu::Entry::continue_campaign);
    else if (0 == xr_strcmp("oxrmp_settings", m_selected->WindowName()))
        oxrmp::coop_menu::open(*this, oxrmp::coop_menu::Entry::settings);
    else if (0 == xr_strcmp("oxrmp_back", m_selected->WindowName()))
        ShowMain();
    else if (0 == xr_strcmp("btn_new_game", m_selected->WindowName()))'''),
        ('        return (int)m_buttons_new_network.size();','        return (int)m_buttons_new_network.size();\n    else if (m_page == epi_cooperative)\n        return (int)m_buttons_cooperative.size();')]
    menu_header=engine/"src/xrGame/MainMenu.h"
    return {menu:change(menu,main_changes),menu_header:change(menu_header,[('    Flags16 m_Flags;',
        '    Flags16 m_Flags;\n    bool m_oxrmp_live_host_menu = false;')]),list_ui:change(list_ui,list_changes),header_ui:change(header_ui,header_changes)}
