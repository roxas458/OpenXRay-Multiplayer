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
        ('#include "ui/UIDialogWnd.h"','#include "ui/UIDialogWnd.h"\n#include "coop_menu.hpp"'),
        ('CMainMenu::~CMainMenu()\n{','CMainMenu::~CMainMenu()\n{\n    oxrmp::static_surface::cancel_rejoin();\n    oxrmp::coop_menu::clear_dialog();\n    oxrmp::dropin_menu::file_check().drain();\n    oxrmp::world_asset::archive_job().drain();'),
        ('void CMainMenu::OnFrame()\n{','void CMainMenu::OnFrame()\n{\n    if (IsActive()) oxrmp::static_surface::rejoin_tick();'),
        ('void CMainMenu::IR_OnKeyboardPress(int dik)\n{','void CMainMenu::IR_OnKeyboardPress(int dik)\n{\n    if (IsActive()) oxrmp::static_surface::cancel_rejoin();'),
        ('void CMainMenu::IR_OnControllerPress(int dik, const ControllerAxisState& state)\n{','void CMainMenu::IR_OnControllerPress(int dik, const ControllerAxisState& state)\n{\n    if (IsActive()) oxrmp::static_surface::cancel_rejoin();'),
        ('void CMainMenu::IR_OnMouseWheel(float x, float y)\n{','void CMainMenu::IR_OnMouseWheel(float x, float y)\n{\n    if (IsActive()) oxrmp::static_surface::cancel_rejoin();'),
        ('void CMainMenu::IR_OnTextInput(pcstr text)\n{','void CMainMenu::IR_OnTextInput(pcstr text)\n{\n    if (IsActive()) oxrmp::static_surface::cancel_rejoin();'),
        ('bool CMainMenu::ReloadUI()\n{','bool CMainMenu::ReloadUI()\n{\n    oxrmp::coop_menu::clear_dialog();'),
        ('        m_deactivated_frame = Device.dwFrame;','        oxrmp::coop_menu::clear_dialog();\n        m_deactivated_frame = Device.dwFrame;'),
        ('        m_startDialog->HideDialog();\n        xr_delete(m_startDialog);','        oxrmp::coop_menu::clear_dialog();\n        m_startDialog->HideDialog();\n        xr_delete(m_startDialog);')]
    list_changes=[
        ('#include "MainMenu.h"','#include "MainMenu.h"\n#include "menu_entry.hpp"'),
        ('    for (int i = 0; i < nodes_num; ++i)\n    {\n        auto* st',
         '''    // Insert a genuine entry in the stock root scroll list, not in difficulty or MP submenus.
    const bool add_coop = CallOfPripyatMode && &lst == &m_buttons && nodes_num > 0 &&
        (!g_pGameLevel || !g_pGameLevel->bReady || GameID() == eGameIDSingle);
    for (int row = 0; row < nodes_num + int(add_coop); ++row)
    {
        const bool coop = add_coop && row == 1;
        const int i = row - int(add_coop && row > 0);
        auto* st'''),
        ('        st->SetTextST(xml_doc.ReadAttrib("btn", i, "caption"));',
         '''        if (coop) st->SetText(oxrmp::coop_menu::entry_text());
        else st->SetTextST(xml_doc.ReadAttrib("btn", i, "caption"));'''),
        ('st->SetWindowName(xml_doc.ReadAttrib("btn", i, "name"));','st->SetWindowName(coop ? "oxrmp_cooperative" : xml_doc.ReadAttrib("btn", i, "name"));'),
        ('    if (0 == xr_strcmp("btn_new_game", m_selected->WindowName()))','    if (0 == xr_strcmp("oxrmp_cooperative", m_selected->WindowName()))\n        oxrmp::coop_menu::open(*this);\n    else if (0 == xr_strcmp("btn_new_game", m_selected->WindowName()))')]
    return {menu:change(menu,main_changes),list_ui:change(list_ui,list_changes)}
