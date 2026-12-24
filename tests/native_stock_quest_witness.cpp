// Real pinned CGameTaskRegistry/CGameTask and stock root-state serializer.
// Fixture mutates only its in-memory test task, not a loaded game or scripts.
#include "Common/Common.hpp"
#include "xrCore/xrCore.h"
#include "xrServerEntities/alife_space.h"
#include "xrScriptEngine/ScriptExporter.hpp"
#include "xrGame/GameTask.h"
#include "stock_quest_witness.hpp"
#include <cstdio>
#ifdef OXRMP_NATIVE_TEST_OBSERVER_JOURNAL
#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <thread>
#endif
using namespace oxrmp;namespace q=stock_quest;
bool phase(ETaskState s,QuestPhase& out){
 if(s==eTaskStateInProgress)out=QuestPhase::active;else if(s==eTaskStateCompleted)out=QuestPhase::completed;
 else if(s==eTaskStateFail)out=QuestPhase::failed;else return false;
 return true;
}
void fixture_phase(CGameTask& task,ETaskState phase){
 // Init a fixture through the genuine base serialization layout, not the
 // manager's SetTaskState or its Lua/reward handlers. Only our private buffer.
 CMemoryWriter w;task.SGameTaskObjective::save(w);w.seek(0);w.w_u32(phase);
 IReader r(w.pointer(),static_cast<int>(w.size()));task.SGameTaskObjective::load(r);
}
#ifdef OXRMP_NATIVE_TEST_OBSERVER_JOURNAL
// No manually authored journal rows on this path. Both editions came directly
// from the read-only capture of actual pinned CGameTaskRegistry objects above.
bool pending_native_journal(const JournalBook& before,const JournalBook& after){
 using namespace std::chrono;
 const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"native-observer-stock"),wire_version};
 const auto level=campaign_level_id(profile.adapter);Endpoint host,early,late;
 std::uint16_t port=42700;while(port<42750&&!host.listen_dropin(port,profile,825))++port;
 EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
 if(port==42750||!host.ready()||!host.observe_environment(sky)||!host.publish_agent_scan(true,{})||
    !host.observe_journal(before)||!host.publish_dropin(profile,{9,10},{71,level,678,1024,1})||
    !early.connect_dropin(port,profile,"127.0.0.1",true))return false;
 auto wait=[&](auto condition){auto end=steady_clock::now()+seconds(4);do{host.poll();early.poll();late.poll();if(condition())return true;std::this_thread::sleep_for(milliseconds(3));}while(steady_clock::now()<end);return false;};
 if(!wait([&]{return early.dropin_snapshot_complete();}))return false;
 const auto first=early.dropin_offer();if(!first||!wait([&]{auto b=early.dropin_journal_view(*first);return b&&b->rows==before.rows;}))return false;
 if(!host.observe_journal(after)||!wait([&]{auto b=early.dropin_journal_view(*first);return b&&b->rows==after.rows;})||
    !late.connect_dropin(port,profile,"127.0.0.1",true)||!wait([&]{return late.dropin_snapshot_complete();}))return false;
 auto other=late.dropin_offer();if(!other||bootstrap::same(*first,*other)||!wait([&]{auto b=late.dropin_journal_view(*other);return b&&b->rows==after.rows;}))return false;
 if(early.id()||late.id()||early.is_ready()||late.is_ready()||!host.sync_members().empty()||late.dropin_journal_view(*first))return false;
 host.dialogue_barrier(true);
 return wait([&]{return !early.dropin_offer()&&!late.dropin_offer();})&&!early.dropin_journal_view(*first)&&!late.dropin_journal_view(*other);
}
#endif
int main(){
 Memory._initialize();
 struct Cleanup{~Cleanup(){Memory._destroy();}} cleanup;
 int owner=0;CGameTaskRegistry registry;
 q::Context c{{{1,2},{3,4}},81,15,3,&owner,&registry};
 auto read=[](const vGameTasks& rows){return journal_capture::capture(rows,[](const SGameTaskKey& r){return r.game_task;},
      [](const shared_str& s,std::size_t){return s.size()?std::string(s.c_str()):std::string();},phase,[](CGameTask*){return false;});};
 auto scan=[&](){return q::capture_registry(c,registry,[&](const vGameTasks& rows)->std::optional<JournalBook>{return read(rows);});};
 const q::Caller fox{2,{17,8,15,9,10,12}},raven{3,{41,12,15,9,10,15}};
 // Genuine native rows owned by another actor do not substitute for the
 // missing actor-0 vector. No guest row is read into the canonical task book.
 auto* unrelated=xr_new<CGameTask>();unrelated->m_ID="st_test_private";unrelated->m_ReceiveTime=118;
 unrelated->m_Title="Private task";unrelated->m_icon_rect.set(0,0,1,1);fixture_phase(*unrelated,eTaskStateCompleted);
 vGameTasks private_rows;private_rows.emplace_back(unrelated->m_ID);private_rows.back().game_task=unrelated;registry.add(42,private_rows);
 const auto before=scan();if(!before||!before->book.rows.empty()||q::owner_rows(registry)||!registry.object(42,true))return 1;
 // Same production passive observer accessor, real pinned registry ownership.
 // No manager getter may create a missing actor-0 ALife row just to observe.
 auto missing=q::capture_observation(registry,static_cast<const vGameTasks*>(nullptr),read);
 if(!missing||!missing->rows.empty()||q::owner_rows(registry)||q::capture_observation(registry,registry.object(42,true),read))return 11;
 auto* t=xr_new<CGameTask>();t->m_ID="st_test_stock";t->m_ReceiveTime=119;t->m_Title="Medicine for the mechanic";t->m_icon_rect.set(0,0,1,1);
 fixture_phase(*t,eTaskStateInProgress);
 vGameTasks rows;rows.emplace_back(t->m_ID);rows.back().game_task=t;registry.add(0,rows);
 if(q::owner_rows(registry)!=registry.object(0,true)||q::owner_rows(registry)==registry.object(42,true))return 9;
 const auto active=scan();q::Pass take(before,fox);auto a=take.finish(active,fox);
 auto passive=q::capture_observation(registry,q::owner_rows(registry),read);
 vGameTasks fallback;
 if(!active||!passive||passive->rows!=active->book.rows||q::capture_observation(registry,&fallback,read)||
    q::capture_observation(registry,static_cast<const vGameTasks*>(nullptr),read))return 12;
 if(!a||a->caller.peer!=2||a->key.received!=119||a->card.change!=TaskChange::accepted)return 2;
 q::Pass unchanged(active,raven);if(unchanged.finish(scan(),raven))return 3;
 fixture_phase(*t,eTaskStateCompleted);q::Pass submit(active,raven);auto d=submit.finish(scan(),raven);
 auto fresh=q::capture_observation(registry,q::owner_rows(registry),read);
 if(!fresh||fresh->rows.size()!=1||fresh->rows[0].phase!=QuestPhase::completed)return 13;
 if(!d||d->caller.peer!=3||d->key!=a->key||d->journal.rows.size()!=1||d->journal.rows[0].phase!=QuestPhase::completed)return 4;
 if(submit.finish(scan(),raven))return 5;
 fixture_phase(*t,eTaskStateFail);q::Pass fail(active,raven);auto f=fail.finish(scan(),raven);
 if(!f||f->card.change!=TaskChange::failed)return 6;
 // A single hand-in may complete one native task and register its successor.
 fixture_phase(*t,eTaskStateCompleted);
 auto* next=xr_new<CGameTask>();next->m_ID="st_test_next";next->m_ReceiveTime=120;
 next->m_Title="Visit the guide";next->m_icon_rect.set(0,0,1,1);
 fixture_phase(*next,eTaskStateInProgress);auto* tasks=registry.object(0);
 tasks->emplace_back(next->m_ID);tasks->back().game_task=next;
 q::Pass chain(active,raven);auto updated=chain.finish(scan(),raven);
 if(!updated||updated->key.task||updated->card.change!=TaskChange::none||
    updated->journal.rows.size()!=2)return 7;
 unsigned old_done=0,new_active=0;
 for(const auto& row:updated->journal.rows){
  old_done+=row.key==a->key&&row.phase==QuestPhase::completed;
  new_active+=row.key.task==journal_capture::content("st_test_next")&&row.key.received==120&&row.phase==QuestPhase::active;
 }
 if(old_done!=1||new_active!=1)return 8;
#ifdef OXRMP_NATIVE_TEST_OBSERVER_JOURNAL
 if(!pending_native_journal(active->book,updated->journal))return 10;
 std::puts("actual stock registry chain streamed to early and late pending observers; rollback revoked both scopes");
#endif
 std::puts("actual CoP task registry: accepted/completed/failed from stock actor 0; independent callers and excluded private owner, no extra scripts");
}
