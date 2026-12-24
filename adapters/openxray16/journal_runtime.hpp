#pragma once
#include "journal_capture.hpp"
#include "stock_quest_witness.hpp"
#include "stock_quest_events.hpp"
#include "ground_loot_transport.hpp"
#include "dropin_authority_transport.hpp"
#include "shared_quest_panel.hpp"
#include "party_reserve_bridge.hpp"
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
struct State{std::uint64_t epoch=0,level=0;std::uint32_t generation=0;Clock::time_point next{},next_dirty{};std::array<bool,1024> swallowed{};};
inline State& state(){static State s;return s;}
inline void clear(){
    // UI failure/owner teardown may abandon the only dirty commit hint.
    // Revoke freshness first, not the last complete host book/revision.
    // The bridge operation is a no-op for a guest and Free Play.
    native::invalidate_journal_observation();
    state()={};stock_quest::events::owner().clear();journal_view_native::clear();shared_quest_panel::local().clear();
}
inline JournalBook read_book(CGameTaskManager& m,const vGameTasks& list,bool ru){
        const CGameTask* tracked[eTaskTypeCount]{};
        for(int i=0;i<eTaskTypeCount;++i)tracked[i]=m.ActiveTask(static_cast<ETaskType>(i));
        return journal_capture::capture(list,[](const SGameTaskKey& entry)->const CGameTask*{
            return entry.game_task&&entry.task_id==entry.game_task->m_ID?entry.game_task:nullptr;
        },[ru](const shared_str& key,std::size_t max){
            if(!key.size())return std::string{};
            shared_str local; // Script-set task fields may already contain display text.
            if(!StringTable().translate(key,local))local=key;
            return dialogue_view::label(local.c_str(),ru,max);
        },campaign_native::task_phase,[&](const CGameTask* t){
            return std::find(std::begin(tracked),std::end(tracked),t)!=std::end(tracked);
        });
}
inline void update(){
    if(!native::session_ready()||!g_pGameLevel){clear();return;}
    auto& s=state();const auto epoch=native::connection_epoch(), level=native::campaign_level();
    const bool shared=native::shared_campaign();const auto generation=shared?native::ground_generation():0u;
    if(epoch!=s.epoch||level!=s.level||generation!=s.generation){clear();s.epoch=epoch;s.level=level;s.generation=generation;}
    const bool ru=dialogue_hud::russian();
    auto* ui=CurrentGameUI();
    const bool pda=ui&&smart_cast<CUIPdaWnd*>(ui->TopInputReceiver());
    if(ui&&ui->TopInputReceiver()&&!pda&&journal_view_native::visible())journal_view_native::clear();
    journal_view_native::hint(pda,ru);
    auto now=Clock::now();
    if(native::is_host()){
        if(shared){
            // Preserve a bounded periodic fallback for selection-only changes;
            // successful stock quest commits wake the next owner frame (at
            // most 20 refreshes/s). A dirty hint is never a quest attribution.
            const bool dirty=stock_quest::events::owner().pending();
            // A commit can occur after the early transport poll. Withdraw
            // its old witness even if the bounded refresh is not due yet.
            if(dirty)native::invalidate_journal_observation();
            if(now>=s.next||((dirty||native::canonical_journal_due())&&now>=s.next_dirty)){
                const bool current=stock_quest::refresh_canonical_journal();
                s.next=now+std::chrono::milliseconds(current?750:100);
                s.next_dirty=now+std::chrono::milliseconds(50);
            }
        }else if(now>=s.next){ // original Free Play behavior unchanged
            s.next=now+std::chrono::milliseconds(750);
            auto& m=Level().GameTaskManager();
            auto book=read_book(m,m.GetGameTasks(),ru);
            native::observe_journal(std::move(book));
        }
    }
    auto book=native::journal();
    shared_quest_panel::local().update(shared,book,ru);
    static const JournalBook waiting{};
    journal_view_native::update(book?*book:waiting,ru);
}
inline bool key(int scancode,bool alt){
    if(!native::session_ready() || !g_pGameLevel || !CurrentGameUI())return false;
    auto* top=CurrentGameUI()->TopInputReceiver();
    if(top&&!smart_cast<CUIPdaWnd*>(top))return false;
    if(alt && scancode==SDL_SCANCODE_U && native::shared_campaign() && !journal_view_native::visible()){
        const bool ru=dialogue_hud::russian();const auto stock=native::party_reserve();
        if(!stock)native::talk_local(journal_view::tr(ru,"Waiting for host reserve",u8"Ожидание резерва хоста"));
        else {
            auto line=[&](const char* title,const std::array<std::uint8_t,3>& counts){
                std::string out=title;
                out+=journal_view::tr(ru,": bandages ",u8": бинты ");out+=std::to_string(counts[0]);
                out+=journal_view::tr(ru,", medkits ",u8", аптечки ");out+=std::to_string(counts[1]);
                out+=journal_view::tr(ru,", antirad ",u8", антирад ");out+=std::to_string(counts[2]);
                native::talk_local(std::move(out));
            };
            line(journal_view::tr(ru,"Squad reserve",u8"Резерв отряда"),stock->general);
            line(journal_view::tr(ru,"Reserved for tasks",u8"Резерв заданий"),stock->task);
        }
    }else if(!journal_view_native::key(scancode,alt)&&!journal_view_native::visible())return false;
    auto& held=state().swallowed;
    if(scancode>=0&&std::size_t(scancode)<held.size())held[scancode]=true;
    return true; // never change a weapon or trigger an NPC behind the page
}
}
