"""Native opt-in consent negotiation, no inventory mutation or patched xrUICore."""
def transfer_preview_edits(engine, prior=None):
    result={}
    def edit(path, replacements):
        p=engine/path;data=prior[p] if prior and p in prior else p.read_bytes()
        nl=b'\r\n' if b'\r\n' in data else b'\n'
        for old,new in replacements:
            a,b=(s.encode('ascii').replace(b'\n',nl) for s in (old,new))
            if data.count(a)!=1: raise SystemExit('Unexpected transfer preview context: '+str(path))
            data=data.replace(a,b,1)
        result[p]=data
    edit('src/xrGame/ui/UIActorMenuInventory.cpp',[
      ('#include "script_game_object_impl.h"','#include "script_game_object_impl.h"\n#include "coop_transfer_preview.hpp"'),
      ('    switch (m_UIPropertiesBox->GetClickedItem()->GetTAG())',
       '    if(m_currMenuMode==mmInventory && oxrmp::transfer_preview::clicked(m_UIPropertiesBox->GetClickedItem()->GetTAG(),*item,cell_item->ChildsCount()==0)) return;\n'
       '    switch (m_UIPropertiesBox->GetClickedItem()->GetTAG())'),
      ('        if (m_currMenuMode == mmInventory)\n            PropertiesBoxForDrop(cell_item, item, b_show);',
       '''        if (m_currMenuMode == mmInventory)
        {
            PropertiesBoxForDrop(cell_item, item, b_show);
            if (cell_item && oxrmp::transfer_preview::add_rows(*m_UIPropertiesBox, *item, cell_item->ChildsCount() == 0))
                b_show = true;
        }''')])
    edit('src/xrGame/ui/UIActorMenu_action.cpp',[
      ('#include "UIActorMenu.h"','#include "UIActorMenu.h"\n#include "handoff_transport.hpp"'),
      ('bool CUIActorMenu::OnKeyboardAction(int dik, EUIMessages keyboard_action)\n{',
       'bool CUIActorMenu::OnKeyboardAction(int dik, EUIMessages keyboard_action)\n{\n'
       '    if (m_currMenuMode==mmInventory && keyboard_action==WINDOW_KEY_PRESSED && pInput &&\n'
       '        pInput->iGetAsyncKeyState(SDL_SCANCODE_LCTRL) && (dik==SDL_SCANCODE_Y || dik==SDL_SCANCODE_N) &&\n'
       '        oxrmp::native::handoff_answer(dik==SDL_SCANCODE_Y)) return true;')])
    # Central native inventory hook covers trade, scripts, drops and same-ID
    # repicks between presentation frames; it observes, never changes ownership.
    edit('src/xrGame/Inventory.cpp',[
      ('#include "Inventory.h"','#include "Inventory.h"\n#include "party_reserve_bridge.hpp"'),
      ('    pIItem->m_pInventory = NULL;',
       '    pIItem->m_pInventory = NULL;\n    if(g_actor && &g_actor->inventory()==this) oxrmp::native::lost_reserve_item(pObj->ID());')])
    edit('src/xrGame/alife_update_manager.cpp',[
      ('#include "alife_update_manager.h"','#include "alife_update_manager.h"\n#include "oxrmp/handoff_receipts.hpp"\n#include "oxrmp/party_reserve_store.hpp"\n#include "party_rollback_hooks.hpp"'),
      ('void CALifeUpdateManager::new_game(LPCSTR save_name)\n{',
       'void CALifeUpdateManager::new_game(LPCSTR save_name)\n{\n    oxrmp::handoff_receipts::replace({}, false);\n    oxrmp::reserve::local_store().loaded({});\n    oxrmp::party_rollback::local_lineage_new_game();'),
      ('    Msg("* New game is successfully created!");',
       '    Msg("* New game is successfully created!");\n    oxrmp::party_rollback::managed_emission_native_history_loaded();\n    oxrmp::party_rollback::local_lineage_new_game_completed();')])
    return result
