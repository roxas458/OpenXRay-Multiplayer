"""Checked byte substitutions against e9730130; as with the rest of the overlay,
the vendor checkout is an input and the modifications are never committed there."""
from patch_quest_condition import patch_phrase_context
def dialogue_edits(engine):
    root=engine/'src/xrGame'
    files={}
    def change(path, find, repl):
        p=root/path;data=files.get(p,p.read_bytes());nl=b'\r\n' if b'\r\n' in data else b'\n'
        find=find.encode().replace(b'\n',nl);repl=repl.encode().replace(b'\n',nl)
        if data.count(find)!=1:raise SystemExit('Unexpected dialogue source context: '+path+' '+repr(find[:70]))
        files[p]=data.replace(find,repl,1)
    patch_phrase_context(change)
    # The real stock guide member phrase requests a scenario autosave before
    # its actual NPC continuation gives the travel trigger, charges or opens
    # the cutscene. Keep the original callback and original utterance order;
    # refuse to advance THIS choice if its required common writer failed.
    change('PhraseDialog.cpp','#include "PhraseDialog.h"','#include "PhraseDialog.h"\n#include "stock_route_autosave.hpp"')
    # Only the actual two-speaker helper: its original TransferInfo and
    # subsequent stock close stay in native order. The selected paid guest
    # route may consume the exact original relocation via its native wallet.
    change('PhraseScript.cpp','#include "PhraseScript.h"','#include "PhraseScript.h"\n#include "stock_route_autosave.hpp"')
    change('PhraseScript.cpp','''    TransferInfo(smart_cast<const CInventoryOwner*>(pSpeakerGO1));

    for (const auto& action : Actions())
    {''','''    TransferInfo(smart_cast<const CInventoryOwner*>(pSpeakerGO1));

    for (const auto& action : Actions())
    {
        const int oxrmp_fee=oxrmp::stock_route_autosave::paid_action(action.c_str(),pSpeakerGO1,pSpeakerGO2,dialog_id,phrase_id);
        if (oxrmp_fee<0) return; // uncertain original continuation must not execute the host-global fee
        if (oxrmp_fee>0) continue; // exact guest wallet and NPC already settled''')
    change('PhraseDialog.cpp','    phrase_dialog->m_SaidPhraseID = phrase_id;',
        '    const auto oxrmp_previous_phrase = phrase_dialog->m_SaidPhraseID;\n    phrase_dialog->m_SaidPhraseID = phrase_id;')
    change('PhraseDialog.cpp','    last_phrase->GetScriptHelper()->Action(pSpeakerGO1, pSpeakerGO2, phrase_dialog->m_DialogId.c_str(), phrase_id.c_str());',
        """    oxrmp::stock_route_autosave::Guard stock_route(phrase_dialog->m_DialogId.c_str(), phrase_id.c_str(),
        pSpeakerGO1,pSpeakerGO2,*phrase_dialog,*last_phrase->GetScriptHelper(),
        std::find(phrase_dialog->m_PhraseVector.begin(),phrase_dialog->m_PhraseVector.end(),last_phrase)!=phrase_dialog->m_PhraseVector.end());
    const auto oxrmp_dialog_owner = phrase_dialog.get();
    if (!stock_route.denied())
        last_phrase->GetScriptHelper()->Action(pSpeakerGO1, pSpeakerGO2, phrase_dialog->m_DialogId.c_str(), phrase_id.c_str());
    if (!stock_route.finish())
    {
        if (phrase_dialog.get()==oxrmp_dialog_owner)
        {
            phrase_dialog->m_bFirstIsSpeaking = first_is_speaking;
            phrase_dialog->m_SaidPhraseID = oxrmp_previous_phrase;
        }
        return true; // no NPC continuation, no fee, no travel flag
    }
    if (stock_route.tracked() && phrase_dialog.get()!=oxrmp_dialog_owner) return true;""")
    change('ui/UITalkWnd.h','    void AskQuestion();','''    void AskQuestion();
    bool OXRMP_OriginalAskQuestion();
    void OXRMP_ObserveOriginal();
    bool OXRMP_Context();
    bool OXRMP_Blocked();
    bool OXRMP_Commit(bool remote);
    void OXRMP_Update();
    void OXRMP_Close();
    xr_vector<std::pair<shared_str,shared_str>> m_oxrmpRows;
    bool m_oxrmpBusy=false,m_oxrmpRestart=false,m_oxrmpRowsOverflow=false;''')
    change('ui/UITalkWnd.cpp','#include "UITalkDialogWnd.h"','''#include "UITalkDialogWnd.h"
#include "dialogue_transport.hpp"
#include "dialogue_view.hpp"
#include "dialogue_feed.hpp"
#include "runtime_api.hpp"
#include "bridge.hpp"
#include "oxrmp/equipment.hpp"
#include "GametaskManager.h"
#include "GameTask.h"
#include <set>''')
    change('ui/UITalkWnd.cpp','void CUITalkWnd::AskQuestion()','''#include "dialogue_native.inc"
void CUITalkWnd::OXRMP_OriginalAskQuestion()''')
    change('ui/UITalkWnd.cpp','void CUITalkWnd::OXRMP_OriginalAskQuestion()','bool CUITalkWnd::OXRMP_OriginalAskQuestion()')
    change('ui/UITalkWnd.cpp','        return; // quick dblclick:(','        return false; // no native selection')
    change('ui/UITalkWnd.cpp','    SayPhrase(phrase_id);\n    NeedUpdateQuestions();','    SayPhrase(phrase_id);\n    NeedUpdateQuestions();\n    return true; // only after the native player phrase actually ran')
    # A finalizer can hide its own native talk dialog during SayPhrase.
    change('ui/UITalkWnd.cpp','    if (m_pCurrentDialog->IsFinished())\n        ToTopicMode();','    if (!m_pCurrentDialog || m_pCurrentDialog->IsFinished())\n        ToTopicMode();')
    change('ui/UITalkWnd.cpp','    UITalkDialogWnd->ClearQuestions();','    m_oxrmpRows.clear();m_oxrmpRowsOverflow=false;\n    UITalkDialogWnd->ClearQuestions();')
    change('ui/UITalkWnd.cpp','    UITalkDialogWnd->AddQuestion(StringTable().translate(text).c_str(), value.c_str(), number, b_finalizer);','''    const shared_str localized=StringTable().translate(text);
    if(oxrmp::native::talk_enabled() && value.size()){
        if(m_oxrmpRows.size()<oxrmp::dialogue_options_max)m_oxrmpRows.emplace_back(value,localized);
        else m_oxrmpRowsOverflow=true;
    }
    UITalkDialogWnd->AddQuestion(localized.c_str(), value.c_str(), number, b_finalizer);''')
    change('ui/UITalkWnd.cpp','        m_sound.set_position(P);\n    }\n}', '        m_sound.set_position(P);\n    }\n    OXRMP_Update();\n}')
    change('ui/UITalkWnd.cpp','    inherited::Show(status);','    if (status && oxrmp::runtime::campaign_actions_blocked()) { OXRMP_Blocked(); return; }\n    m_oxrmpRestart=false;\n    if (!status) { OXRMP_Close(); m_oxrmpRows.clear(); }\n    inherited::Show(status);')
    change('Level_input.cpp','#include "xrEngine/xr_level_controller.h"','#include "xrEngine/xr_level_controller.h"\n#include "runtime_api.hpp"\n#include "dialogue_input.hpp"')
    change('Level_input.cpp','    if (_curr == kPAUSE)\n    {',
        '    if (_curr == kPAUSE)\n    {\n        if (oxrmp::runtime::shared_host_pause_disabled()) return; // common world clock continues while live guests exist')
    change('HUDManager.h','    void SetRenderable(bool renderable)',
           '    bool OXRMP_CanDrawReplies() const noexcept { return b_online && psHUD_Flags.is(HUD_DRAW_RT2); }\n    void SetRenderable(bool renderable)')
    change('Level_input.cpp','    if (Device.dwPrecacheFrame)\n        return;\n\n    bool b_ui_exist',
           '''    if (Device.dwPrecacheFrame)
        return;
    if (!g_bDisableAllInput && !Device.Paused() && g_actor && pInput &&
        key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_0 && pInput->iGetAsyncKeyState(SDL_SCANCODE_LALT) &&
        oxrmp::runtime::talk_shortcut(static_cast<unsigned>(key-SDL_SCANCODE_1))) {
        oxrmp::dialogue_input::keys().remember(key);
        return;
    }

    bool b_ui_exist''')
    # During rollback, freeze before the stock UpdateQuestions can run automatic
    # phrases. After release dismiss the obsolete window, never replay its rows.
    change('ui/UITalkWnd.cpp','void CUITalkWnd::Update()\n{',
           'void CUITalkWnd::Update()\n{\n    if (OXRMP_Blocked()) { if (!oxrmp::runtime::campaign_actions_blocked()) HideDialog(); return; }')
    # Opening the native PDA's list of tasks shows a view of the host journal,
    # never writes CGameTask objects into a guest save. Don't mask the PDA map.
    change('ui/UITaskWnd.cpp','#include "UITaskWnd.h"','#include "UITaskWnd.h"\n#include "runtime_api.hpp"')
    change('ui/UITaskWnd.cpp','    m_task_wnd->Show(!m_task_wnd->IsShown());',
           '    if (oxrmp::runtime::open_party_task_list()) return;\n    m_task_wnd->Show(!m_task_wnd->IsShown());')
    # CActor::ActorUse calls the generic object's use(this) BEFORE TryToTalk.
    # A guest talking to an unsupported stalker must never fall through there.
    change('ActorInput.cpp','#include "Actor.h"','#include "Actor.h"\n#include "runtime_api.hpp"')
    change('ActorInput.cpp','    if (!psActorFlags.test(AF_MULTI_ITEM_PICKUP))\n        m_bPickupMode = true;',
           '    if (oxrmp::runtime::campaign_guest_use(this)) return;\n    if (!psActorFlags.test(AF_MULTI_ITEM_PICKUP))\n        m_bPickupMode = true;')
    change('actor_communication.cpp','void CActor::RunTalkDialog(CInventoryOwner* talk_partner, bool disable_break)\n{',
           'void CActor::RunTalkDialog(CInventoryOwner* talk_partner, bool disable_break)\n{\n    if (this==g_actor && (oxrmp::runtime::campaign_guest() || oxrmp::runtime::campaign_actions_blocked())) return;')
    change('actor_communication.cpp','#include "Actor.h"','#include "Actor.h"\n#include "runtime_api.hpp"')
    change('actor_communication.cpp','void CActor::TryToTalk()\n{','void CActor::TryToTalk()\n{\n    if (oxrmp::runtime::guest_invite_talk(this)) return;')
    change('Level_input.cpp','    if (!g_bDisableAllInput && !Device.Paused() && g_actor && pInput &&\n        key >= SDL_SCANCODE_1','''    if (!g_bDisableAllInput && !Device.Paused() && g_actor && pInput &&
        key == SDL_SCANCODE_RETURN && pInput->iGetAsyncKeyState(SDL_SCANCODE_LALT) && oxrmp::runtime::host_accept_talk()) {
        oxrmp::dialogue_input::keys().remember(key);
        return;
    }
    if (!g_bDisableAllInput && !Device.Paused() && g_actor && pInput &&
        key >= SDL_SCANCODE_1''')
    change('Level_input.cpp','    if (!g_bDisableAllInput && !Device.Paused() && g_actor && pInput &&\n        key == SDL_SCANCODE_RETURN', '''    if (!g_bDisableAllInput && !Device.Paused() && g_actor && pInput &&
        oxrmp::runtime::journal_key(key,pInput->iGetAsyncKeyState(SDL_SCANCODE_LALT))) return;
    if (!g_bDisableAllInput && !Device.Paused() && g_actor && pInput &&
        key == SDL_SCANCODE_RETURN''')
    change('Level_input.cpp','void CLevel::IR_OnKeyboardPress(int key)\n{',
           'void CLevel::IR_OnKeyboardPress(int key)\n{\n    if (oxrmp::runtime::shared_host_menu_running() || oxrmp::dialogue_input::keys().held(key)) return;')
    # Local-only dead host confirmation; prior to stock/UI/Lua input dispatch.
    # The runtime will consume this key only while an exact death recovery exists.
    change('Level_input.cpp','    if (Device.dwPrecacheFrame)\n        return;',
           '''    if (Device.dwPrecacheFrame)
        return;
    if (g_actor && pInput && Device.b_is_InFocus && Device.b_is_Active && key == SDL_SCANCODE_R &&
        pInput->iGetAsyncKeyState(SDL_SCANCODE_LALT) && pInput->iGetAsyncKeyState(SDL_SCANCODE_LSHIFT) &&
        oxrmp::runtime::host_recovery_key()) {
        oxrmp::dialogue_input::keys().remember(key);
        return;
    }''')
    # Do not fire end-of-action callbacks for presses consumed by the journal.
    # A key already held before opening can still receive its normal release.
    for sig, guard in (('IR_OnKeyboardHold(int key)','if (oxrmp::runtime::shared_host_menu_running() || oxrmp::dialogue_input::keys().held(key) || oxrmp::runtime::journal_hold(key)) return;'),
                       ('IR_OnKeyboardRelease(int key)','const bool oxrmpConsumed=oxrmp::dialogue_input::keys().release(key);\n    if (oxrmp::runtime::journal_release(key) || oxrmpConsumed) return;'),
                       ('IR_OnDeactivate()','oxrmp::dialogue_input::keys().clear();\n    oxrmp::runtime::talk_input_blur();\n    oxrmp::runtime::journal_blur();')):
        anchor='void CLevel::'+sig+'\n{'
        change('Level_input.cpp',anchor,anchor+'\n    '+guard)
    for signature in ('IR_OnMouseMove(int dx, int dy)',
                      'IR_OnMouseWheel(float x, float y)', 'IR_OnControllerPress(int key, const ControllerAxisState& state)',
                      'IR_OnControllerHold(int key, const ControllerAxisState& state)', 'IR_OnControllerAttitudeChange(Fvector change)'):
        anchor='void CLevel::'+signature+'\n{'
        change('Level_input.cpp',anchor,anchor+'\n    if (oxrmp::runtime::shared_host_menu_running() || oxrmp::runtime::journal_open()) return;')
    change('HUDCrosshair.h','    u32 cross_color;', '    u32 cross_color;\n    IUIShader& OXRMP_PanelShader() {return *hShader;}')
    change('../xrEngine/GameFont.h','    virtual void SetAligment(EAligment aligment) override', '    friend EAligment OXRMP_Alignment(const CGameFont& f) { return f.eCurrentAlignment; }\n    virtual void SetAligment(EAligment aligment) override')
    return files
