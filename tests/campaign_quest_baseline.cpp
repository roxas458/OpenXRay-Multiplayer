#include "oxrmp/endpoint.hpp"
#include "oxrmp/party_profile.hpp"
#include "../adapters/openxray16/shared_quest_panel.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace oxrmp;
using namespace std::chrono;
#define CHECK(b) do{if(!(b)){std::cerr<<"campaign journal failure line "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",
        party_profile::manifest({{1,2},{3,4}},"quest-join"),wire_version};
    Endpoint host,early,late;
    std::uint16_t port=38370;while(port<38410&&!host.listen(port,profile))++port;
    CHECK(port<38410 && host.ready() && early.connect(port,profile));
    auto pump=[&]{
        host.poll();
        for(auto* ep:{&early,&late})if(ep->active()){
            for(const auto& m:ep->poll())if(m.kind==Kind::welcome)ep->ready();
        }
    };
    auto wait=[&](auto f){
        const auto until=steady_clock::now()+seconds(4);
        do{pump();if(f())return true;std::this_thread::sleep_for(milliseconds(2));}while(steady_clock::now()<until);
        return false;
    };
    JournalBook first;JournalRow active{{1,100,0},0,QuestPhase::active,true,"Meet the guide","Visit the station"};
    first.rows.push_back(active);
    auto completed=active;completed.key.task=2;completed.phase=QuestPhase::completed;first.rows.push_back(completed);
    auto failed=active;failed.key.task=3;failed.phase=QuestPhase::failed;first.rows.push_back(failed);
    // A compact completed record from the future must not survive QuickLoad in
    // the optional HUD or poison later recapture. Only the canonical journal
    // is a source in Shared Campaign; Free Play still has compact quest_batch.
    QuestState legacy;legacy.id=2;legacy.task=2;legacy.phase=QuestPhase::completed;
    const bool old_compact_accepted=host.observe_quest(legacy);
    CHECK(host.observe_journal(first));
    CHECK(wait([&]{return early.journal() && early.journal()->rows==first.rows;}));
    CHECK(early.campaign_quest_baseline(profile,1)&&host.campaign_quest_baseline(profile,1));
    shared_quest_panel::View hud;
    hud.update(true,early.journal(),false);
    CHECK(hud.lines()->at(0)=="Party quests: active 1 | done 1 | failed 1");
    CHECK(!early.campaign_quest_baseline(profile,3));
    auto wrong=profile;wrong.adapter="openxray16:jupiter";CHECK(!early.campaign_quest_baseline(wrong,1));
    wrong=profile;wrong.manifest=party_profile::manifest({{1,2},{3,5}},"quest-join");
    CHECK(!early.campaign_quest_baseline(wrong,1));
    host.dialogue_barrier(true,true); // passive checkpoint: no world change
    CHECK(host.journal()&&host.journal()->rows==first.rows);
    host.dialogue_barrier(true); // same-level rollback replaces canonical stock task manager
    CHECK(!host.journal());
    CHECK(wait([&]{return !early.journal() && !early.ground_generation();}));
    CHECK(late.connect(port,profile));
    CHECK(wait([&]{return host.identities().size()==3 && late.identities().size()==3;}));
    CHECK(!late.journal()&&!host.observe_journal(first));
    early.dialogue_barrier(true); // delay this guest's actor until AFTER new host book arrives
    host.dialogue_barrier(false);
    CHECK(!host.journal()); // do not resend previous future before fresh capture
    JournalBook past;past.rows={active};past.rows[0].title="Find the guide";
    auto rolled_back=completed;rolled_back.phase=QuestPhase::active;past.rows.push_back(rolled_back);
    for(unsigned i=0;i<48;++i){auto row=completed;row.key.task=4+i;past.rows.push_back(row);}
    past.rows.push_back(failed);
    CHECK(host.observe_journal(past));
    bool partial=false;
    CHECK(wait([&]{
        const auto b=late.journal();if(b && b->rows!=past.rows)partial=true;
        return b && b->rows==past.rows;
    })&&!partial);
    CHECK(!early.journal());
    hud.update(true,early.journal(),false);CHECK(hud.lines()->at(0)=="Party quests: waiting for host journal");
    early.dialogue_barrier(false);
    CHECK(wait([&]{return early.journal()&&early.journal()->rows==past.rows;}));
    CHECK(early.campaign_quest_baseline(profile,3)&&!early.campaign_quest_baseline(profile,1));
    CHECK(!old_compact_accepted&&host.quest_snapshots().empty()&&early.quest_snapshots().empty()&&late.quest_snapshots().empty());
    for(const auto* peer:{&early,&late}){
        hud.update(true,peer->journal(),false);
        CHECK(hud.lines()->at(0)=="Party quests: active 2 | done 48 | failed 1");
    }
    // A second edition is deliberately slow. A visible, older edition may still be read,
    // but cannot satisfy bootstrap once the new header arrived.
    auto next=past;for(auto& row:next.rows)row.description+=" (new)";
    CHECK(host.observe_journal(next));
    CHECK(wait([&]{return late.journal() && late.journal()->rows==past.rows &&
        !late.campaign_quest_baseline(profile,3);}));
    CHECK(wait([&]{auto b=late.campaign_quest_baseline(profile,3);return b&&b->rows==next.rows;}));
    next.omitted=1;CHECK(host.observe_journal(next));
    CHECK(!host.campaign_quest_baseline(profile,3));
    CHECK(wait([&]{return late.journal() && late.journal()->omitted==1;}));
    CHECK(!late.campaign_quest_baseline(profile,3));
    // Canonical empty is distinct from a missing/incomplete book.
    CHECK(host.observe_journal({}));
    CHECK(wait([&]{auto b=late.campaign_quest_baseline(profile,3);return b && b->rows.empty();}));
    hud.update(true,late.journal(),false);CHECK(hud.lines()->at(0)=="Party quests: active 0 | done 0 | failed 0");
    auto omitted=std::make_shared<JournalBook>(*host.journal());omitted->omitted=4;
    hud.update(true,omitted,false);CHECK(hud.lines()->at(1)=="Tasks omitted: 4");
    hud.update(false,{},false);CHECK(!hud.lines()); // ordinary compact HUD remains responsible in Free Play
    CHECK(!early.observe_journal(first)); // read-only; the guest cannot set tasks or award anything
    std::cout<<"Quest join: active/completed/failed, sealed late join, atomic rollback and delayed guest passed\n";
}
