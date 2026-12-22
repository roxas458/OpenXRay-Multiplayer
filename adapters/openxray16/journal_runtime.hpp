#pragma once
#include "journal_capture.hpp"
#include "journal_view_native.hpp"
#include "dialogue_hud.hpp"
#include "campaign_capture.hpp"
#include "GameTask.h"
#include "GametaskManager.h"
#include "UIGameSP.h"
#include "ui/UIPdaWnd.h"
#include <chrono>
#include <array>

namespace oxrmp::journal_runtime {
using Clock=std::chrono::steady_clock;
struct State{std::uint64_t epoch=0,level=0;Clock::time_point next{};std::array<bool,1024> swallowed{};};
inline State& state(){static State s;return s;}
inline void clear(){state()={};journal_view_native::clear();}
inline void update(){
    if(!native::session_ready()||!g_pGameLevel){clear();return;}
    auto& s=state();const auto epoch=native::connection_epoch(), level=native::campaign_level();
    if(epoch!=s.epoch||level!=s.level){clear();s.epoch=epoch;s.level=level;}
    const bool ru=dialogue_hud::russian();
    auto* ui=CurrentGameUI();
    const bool pda=ui&&smart_cast<CUIPdaWnd*>(ui->TopInputReceiver());
    if(ui&&ui->TopInputReceiver()&&!pda&&journal_view_native::visible())journal_view_native::clear();
    journal_view_native::hint(pda,ru);
    auto now=Clock::now();
    if(native::is_host()&&now>=s.next){
        s.next=now+std::chrono::milliseconds(750);
        auto& m=Level().GameTaskManager();
        const CGameTask* tracked[eTaskTypeCount]{};
        for(int i=0;i<eTaskTypeCount;++i)tracked[i]=m.ActiveTask(static_cast<ETaskType>(i));
        auto book=journal_capture::capture(m.GetGameTasks(),[](const SGameTaskKey& entry)->const CGameTask*{
            return entry.game_task&&entry.task_id==entry.game_task->m_ID?entry.game_task:nullptr;
        },[ru](const shared_str& key,std::size_t max){
            if(!key.size())return std::string{};
            shared_str local; // Script-set task fields may already contain display text.
            if(!StringTable().translate(key,local))local=key;
            return dialogue_view::label(local.c_str(),ru,max);
        },campaign_native::task_phase,[&](const CGameTask* t){
            return std::find(std::begin(tracked),std::end(tracked),t)!=std::end(tracked);
        });
        native::observe_journal(std::move(book));
    }
    auto book=native::journal();
    static const JournalBook waiting{};
    journal_view_native::update(book?*book:waiting,ru);
}
inline bool key(int scancode,bool alt){
    if(!native::session_ready() || !g_pGameLevel || !CurrentGameUI())return false;
    auto* top=CurrentGameUI()->TopInputReceiver();
    if(top&&!smart_cast<CUIPdaWnd*>(top))return false;
    if(!journal_view_native::key(scancode,alt)&&!journal_view_native::visible())return false;
    auto& held=state().swallowed;
    if(scancode>=0&&std::size_t(scancode)<held.size())held[scancode]=true;
    return true; // never change a weapon or trigger an NPC behind the page
}
}
