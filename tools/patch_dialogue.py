"""Checked byte substitutions against e9730130; as with the rest of the overlay,
the vendor checkout is an input and the modifications are never committed there."""
def dialogue_edits(engine):
    root=engine/'src/xrGame'
    files={}
    def change(path, find, repl):
        p=root/path;data=files.get(p,p.read_bytes());nl=b'\r\n' if b'\r\n' in data else b'\n'
        find=find.encode().replace(b'\n',nl);repl=repl.encode().replace(b'\n',nl)
        if data.count(find)!=1:raise SystemExit('Unexpected dialogue source context: '+path+' '+repr(find[:70]))
        files[p]=data.replace(find,repl,1)
    change('ui/UITalkWnd.h','    void AskQuestion();','''    void AskQuestion();
    void OXRMP_OriginalAskQuestion();
    bool OXRMP_Context();
    bool OXRMP_Commit(bool remote);
    void OXRMP_Update();
    void OXRMP_Close();
    xr_vector<std::pair<shared_str,shared_str>> m_oxrmpRows;
    bool m_oxrmpBusy=false;''')
    change('ui/UITalkWnd.cpp','#include "UITalkDialogWnd.h"','''#include "UITalkDialogWnd.h"
#include "dialogue_transport.hpp"
#include "dialogue_view.hpp"
#include "runtime_api.hpp"
#include "bridge.hpp"
#include "oxrmp/equipment.hpp"
#include "GametaskManager.h"
#include "GameTask.h"
#include <set>''')
    change('ui/UITalkWnd.cpp','void CUITalkWnd::AskQuestion()','''#include "dialogue_native.inc"
void CUITalkWnd::OXRMP_OriginalAskQuestion()''')
    change('ui/UITalkWnd.cpp','    UITalkDialogWnd->ClearQuestions();','    m_oxrmpRows.clear();\n    UITalkDialogWnd->ClearQuestions();')
    change('ui/UITalkWnd.cpp','    UITalkDialogWnd->AddQuestion(StringTable().translate(text).c_str(), value.c_str(), number, b_finalizer);','''    const shared_str localized=StringTable().translate(text);
    if(oxrmp::native::talk_enabled() && m_oxrmpRows.size()<64 && value.size())
        m_oxrmpRows.emplace_back(value,localized);
    UITalkDialogWnd->AddQuestion(localized.c_str(), value.c_str(), number, b_finalizer);''')
    change('ui/UITalkWnd.cpp','        m_sound.set_position(P);\n    }\n}', '        m_sound.set_position(P);\n    }\n    OXRMP_Update();\n}')
    change('ui/UITalkWnd.cpp','    inherited::Show(status);','    if (!status) { OXRMP_Close(); m_oxrmpRows.clear(); }\n    inherited::Show(status);')
    change('Level_input.cpp','#include "xrEngine/xr_level_controller.h"','#include "xrEngine/xr_level_controller.h"\n#include "runtime_api.hpp"')
    change('Level_input.cpp','    if (Device.dwPrecacheFrame)\n        return;\n\n    bool b_ui_exist',
           '''    if (Device.dwPrecacheFrame)
        return;
    if (!g_bDisableAllInput && !Device.Paused() && g_actor && pInput &&
        key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_8 && pInput->iGetAsyncKeyState(SDL_SCANCODE_LALT) &&
        oxrmp::runtime::talk_shortcut(static_cast<unsigned>(key-SDL_SCANCODE_1)))
        return;

    bool b_ui_exist''')
    change('actor_communication.cpp','#include "Actor.h"','#include "Actor.h"\n#include "runtime_api.hpp"')
    change('actor_communication.cpp','void CActor::TryToTalk()\n{','void CActor::TryToTalk()\n{\n    if (oxrmp::runtime::guest_invite_talk(this)) return;')
    change('Level_input.cpp','    if (!g_bDisableAllInput && !Device.Paused() && g_actor && pInput &&\n        key >= SDL_SCANCODE_1','''    if (!g_bDisableAllInput && !Device.Paused() && g_actor && pInput &&
        key == SDL_SCANCODE_RETURN && pInput->iGetAsyncKeyState(SDL_SCANCODE_LALT) && oxrmp::runtime::host_accept_talk())
        return;
    if (!g_bDisableAllInput && !Device.Paused() && g_actor && pInput &&
        key >= SDL_SCANCODE_1''')
    return files
