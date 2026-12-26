#include "oxrmp/endpoint.hpp"
#include "oxrmp/observer_journal.hpp"
#include "observer_journal_view.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace oxrmp;using namespace std::chrono;
#define CHECK(x) do{if(!(x)){std::cerr<<"observer journal: "<<__LINE__<<" " #x "\n";return 1;}}while(false)
const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{5,6},{7,8}},"journal-test"),wire_version};
const auto level=campaign_level_id(profile.adapter);const party_profile::Guid campaign{1,2};
JournalBook book(bool chain=false){
    JournalBook b;JournalRow old{{11,101,0},0,chain?QuestPhase::completed:QuestPhase::active,!chain,"The guide's errand","Speak with the guide"};
    b.rows.push_back(old);old.objective=1;old.title="Meet the guide";b.rows.push_back(old);
    if(chain){JournalRow next{{12,102,0},0,QuestPhase::active,true,"Next errand","Continue"};b.rows.push_back(next);
        for(unsigned i=1;i<=53;++i){next.objective=static_cast<std::uint16_t>(i);next.title="Objective "+std::to_string(i);b.rows.push_back(next);}}
    return b;
}
bool publish(Endpoint& host,std::uint16_t port){
    if(!host.listen_dropin(port,profile,825)||!host.ready())return false;
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    return host.observe_environment(sky)&&host.publish_agent_scan(true,{})&&host.observe_journal(book())&&host.publish_dropin(profile,campaign,{71,level,678,1024,1});
}
int processes(std::string_view role,std::uint16_t port){
    Endpoint node;const auto started=steady_clock::now();
    if(role=="host"){
        CHECK(publish(node,port));std::cout<<"HOST_UP"<<std::endl;
        bool updated=false;auto current=book();
        while(steady_clock::now()-started<milliseconds(5300)){
            node.poll();const auto elapsed=steady_clock::now()-started;
            if(!updated&&elapsed>milliseconds(1500)){updated=true;current=book(true);CHECK(node.observe_journal(current));std::cout<<"CHAIN_PUBLISHED"<<std::endl;}
            if(updated&&elapsed>milliseconds(4100))current.omitted=1;
            node.observe_journal(current);CHECK(node.sync_members().empty());std::this_thread::sleep_for(milliseconds(10));
        }
        CHECK(updated);std::cout<<"HOST_CLEAN"<<std::endl;return 0;
    }
    const bool live=role!="legacy";const bool late=role=="late";CHECK(live||role=="legacy");
    CHECK(node.connect_dropin(port,profile,"127.0.0.1",live));
    bool early_view=false,chain_view=false,withdrawn=false;std::optional<bootstrap::Offer> exact;
    while(steady_clock::now()-started<milliseconds(late?3300:5000)){
        node.poll();if(!exact&&node.dropin_snapshot_complete())exact=node.dropin_offer();
        if(exact){auto v=node.dropin_journal_view(*exact);if(!live)CHECK(!v);
            if(v){CHECK(v->rows==book().rows||v->rows==book(true).rows);if(v->rows==book().rows)early_view=true;else chain_view=true;}
            else if(chain_view)withdrawn=true;
        }
        CHECK(!node.id()&&!node.is_ready()&&node.sync_members().empty());
        if(live&&withdrawn)break;
        std::this_thread::sleep_for(milliseconds(5));
    }
    CHECK(exact&&(!live||(chain_view&&withdrawn&&(late?!early_view:early_view))));
    std::cout<<(live?(late?"LATE_CURRENT_CHAIN":"EARLY_CHAIN_AND_WITHDRAWAL"):"LEGACY_NO_JOURNAL")<<std::endl;return 0;
}
int main(int argc,char** argv){
    if(argc==3)return processes(argv[1],static_cast<std::uint16_t>(std::stoi(argv[2])));
    Endpoint host,early,late,legacy;std::uint16_t port=42780;Endpoint reserve;while(port<42870&&!reserve.listen(port,profile))++port;
    reserve.close();CHECK(port<42870&&publish(host,port)&&early.connect_dropin(port,profile,"127.0.0.1",true)&&legacy.connect_dropin(port,profile));
    JournalBook current=book();bool refresh=true;
    const auto pump=[&]{if(refresh)host.observe_journal(current);host.poll();early.poll();late.poll();legacy.poll();std::this_thread::sleep_for(milliseconds(3));};
    auto wait=[&](auto condition){const auto end=steady_clock::now()+seconds(5);do{pump();if(condition())return true;}while(steady_clock::now()<end);return false;};
    CHECK(wait([&]{return early.dropin_snapshot_complete()&&legacy.dropin_snapshot_complete();}));
    const auto first=early.dropin_offer(),old=legacy.dropin_offer();CHECK(first&&old);
    CHECK(wait([&]{auto j=early.dropin_journal_view(*first);return j&&j->rows==book().rows;}));
    CHECK(!early.is_ready()&&!early.id()&&!host.sync_members().size()&&!legacy.dropin_journal_view(*old)&&!early.dropin_journal_view(*old));
    const auto initial=early.dropin_journal_view(*first)->revision;
    current=book(true);CHECK(host.observe_journal(current));
    bool partial=false;CHECK(wait([&]{auto j=early.dropin_journal_view(*first);if(j&&j->rows!=book().rows&&j->rows!=current.rows)partial=true;return j&&j->rows==current.rows;}));
    CHECK(!partial&&early.dropin_journal_view(*first)->revision>initial);
    // Bootstrap was pinned BEFORE the chained quest; a late observer receives
    // the live canonical revision instead of reconstructing it from stale metadata.
    CHECK(late.connect_dropin(port,profile,"127.0.0.1",true)&&wait([&]{return late.dropin_snapshot_complete();}));
    const auto newer=late.dropin_offer();CHECK(newer&&!bootstrap::same(*first,*newer));
    CHECK(wait([&]{auto j=late.dropin_journal_view(*newer);return j&&j->rows==current.rows;}));
    CHECK(!late.dropin_journal_view(*first)&&!early.dropin_journal_view(*newer));
    auto altered=*first;++altered.checksum;CHECK(!early.dropin_journal_view(altered));
    const auto text=observer_journal_display::lines(early.dropin_journal_view(*first),false);CHECK(text.front().find("Completed 1")!=std::string::npos);
    current.omitted=1;CHECK(host.observe_journal(current));
    CHECK(wait([&]{return !early.dropin_journal_view(*first)&&!late.dropin_journal_view(*newer);}));
    CHECK(observer_journal_display::lines({},false).front().find("waiting")!=std::string::npos);
    current.omitted=0;CHECK(host.observe_journal(current));CHECK(wait([&]{return early.dropin_journal_view(*first)&&late.dropin_journal_view(*newer);}));
    // Actual localhost fixture: a dense obsolete edition begins transfer.
    // The following short true campaign revision must converge without
    // sending all 1000 old rows first (at two per 25ms that exceeds wait).
    const auto before_supersession=current;
    auto obsolete=current;
    auto tail=obsolete.rows.back();
    for(unsigned n=54;n<1000;++n){tail.objective=std::uint16_t(n);tail.title="Old objective "+std::to_string(n);obsolete.rows.push_back(tail);}
    current=obsolete;CHECK(host.observe_journal(current));
    CHECK(wait([&]{return !early.dropin_journal_view(*first)&&!late.dropin_journal_view(*newer);}));
    current=before_supersession;current.rows.back().title="New canonical objective";CHECK(host.observe_journal(current));
    bool obsolete_visible=false;
    CHECK(wait([&]{const auto e=early.dropin_journal_view(*first),l=late.dropin_journal_view(*newer);
        if((e&&e->rows==obsolete.rows)||(l&&l->rows==obsolete.rows))obsolete_visible=true;
        return e&&l&&e->rows==current.rows&&l->rows==current.rows;}));
    CHECK(!obsolete_visible);
    const auto restored=early.dropin_journal_view(*first)->revision;
    refresh=false;const auto retained=host.journal();host.invalidate_journal_observation();
    CHECK(retained&&host.journal()==retained&&!host.campaign_quest_baseline(profile,host.ground_generation()));
    CHECK(wait([&]{return !early.dropin_journal_view(*first)&&!late.dropin_journal_view(*newer)&&early.dropin_snapshot_complete();}));
    refresh=true;CHECK(wait([&]{return early.dropin_journal_view(*first)&&late.dropin_journal_view(*newer);}));
    CHECK(early.dropin_journal_view(*first)->revision==restored&&host.journal()==retained);
    // Expiration of a source that stopped reporting, without an explicit dirty hint.
    refresh=false;CHECK(wait([&]{return !early.dropin_journal_view(*first)&&!late.dropin_journal_view(*newer)&&early.dropin_snapshot_complete();}));
    refresh=true;CHECK(wait([&]{return early.dropin_journal_view(*first)&&late.dropin_journal_view(*newer);}));
    CHECK(early.dropin_journal_view(*first)->revision==restored);
    // Destructive rollback invalidates this exact offer, not just row caches.
    refresh=false;host.dialogue_barrier(true);CHECK(wait([&]{return !early.dropin_offer()&&!late.dropin_offer();}));
    CHECK(!early.dropin_journal_view(*first)&&!late.dropin_journal_view(*newer)&&!early.id()&&!late.id()&&host.sync_members().empty());
    // Closed typed scope: duplicate/reordered or cross-offer OJ records refuse.
    observer_journal::Mirror mirror;observer_journal::Frame begin;begin.token=first->token;begin.sequence=1;begin.part=observer_journal::Part::header;
    begin.header={level,1,0,0,2,0,0,3};auto bytes=observer_journal::wire::encode(begin);auto decoded=observer_journal::wire::decode(bytes.data(),bytes.size());
    CHECK(decoded&&mirror.apply(*first,*decoded)&&!mirror.view()&&!mirror.apply(*first,*decoded)&&!mirror.apply(*newer,*decoded));
    observer_journal::Frame row;row.token=first->token;row.sequence=2;row.part=observer_journal::Part::row;row.row={level,1,0,book().rows[0],3};
    CHECK(mirror.apply(*first,row)&&!mirror.view());++row.sequence;++row.row.index;row.row.row=book().rows[1];CHECK(mirror.apply(*first,row)&&mirror.view());
    observer_journal::Frame pulse;pulse.token=first->token;pulse.sequence=4;pulse.part=observer_journal::Part::pulse;pulse.epoch=3;pulse.revision=1;
    CHECK(mirror.apply(*first,pulse)&&mirror.view());++pulse.sequence;pulse.part=observer_journal::Part::withdraw;CHECK(mirror.apply(*first,pulse)&&!mirror.view());
    // Same exact offer can resume a stale capture, never a lower journal
    // revision or another offer with the same token but changed metadata.
    begin.sequence=6;begin.header.revision=2;CHECK(!mirror.apply(altered,begin));
    CHECK(mirror.apply(*first,begin));pulse.sequence=7;CHECK(mirror.apply(*first,pulse));
    begin.sequence=8;begin.header.revision=1;CHECK(!mirror.apply(*first,begin));
    begin.header.revision=2;CHECK(mirror.apply(*first,begin));
    // A dense old in-flight journal must not occupy the OJ cursor until
    // its last stale row. New header reuses only the actual complete base.
    auto base=std::make_shared<JournalBook>(book());base->epoch=3;base->revision=1;
    auto dense=std::make_shared<JournalBook>(book(true));dense->epoch=3;dense->revision=2;
    auto replacement=std::make_shared<JournalBook>(*dense);replacement->revision=3;replacement->rows.back().title="Latest objective";
    auto latest=std::make_shared<JournalBook>(*replacement);latest->revision=4;latest->rows.back().title="Confirmed objective";
    observer_journal::Supersession supersession;
    const auto stamp=steady_clock::time_point{}+seconds(10);
    CHECK(supersession.ready({},base,stamp)&&supersession.ready(base,base,stamp));
    CHECK(!supersession.ready(dense,replacement,stamp)&&!supersession.ready(dense,replacement,stamp+milliseconds(99)));
    CHECK(!supersession.ready(dense,latest,stamp+milliseconds(99)));
    CHECK(!supersession.ready(dense,latest,stamp+milliseconds(100)));
    CHECK(supersession.ready(dense,latest,stamp+milliseconds(199)));
    supersession={};CHECK(!supersession.ready(dense,latest,stamp+milliseconds(100)));
    CHECK(supersession.ready(dense,latest,stamp+milliseconds(200)));
    CHECK(!supersession.ready(latest,dense,stamp+milliseconds(201))); // no lower edition
    observer_journal::Mirror superseded;std::uint32_t serial=0;
    auto header=[&](const JournalHeader& h){observer_journal::Frame f;f.token=first->token;f.sequence=++serial;f.part=observer_journal::Part::header;f.header=h;return f;};
    auto piece=[&](const JournalPtr& b,unsigned index){observer_journal::Frame f;f.token=first->token;f.sequence=++serial;f.part=observer_journal::Part::row;f.row={level,b->revision,std::uint16_t(index),b->rows[index],b->epoch};return f;};
    const auto h0=journal_plan(level,{},base);CHECK(superseded.apply(*first,header(h0)));
    for(unsigned index=h0.prefix;index<h0.count-h0.suffix;++index)CHECK(superseded.apply(*first,piece(base,index)));
    CHECK(superseded.view()&&superseded.view()->rows==base->rows);
    const auto old_header=journal_plan(level,base,dense);
    CHECK(superseded.apply(*first,header(old_header))&&!superseded.view());
    CHECK(superseded.apply(*first,piece(dense,old_header.prefix))&&!superseded.view());
    const auto current_header=journal_plan(level,base,latest);
    CHECK(current_header.base==base->revision);
    const auto next_header=header(current_header);CHECK(superseded.apply(*first,next_header)&&!superseded.view());
    const auto stale_row=piece(dense,old_header.prefix+1);CHECK(!superseded.apply(*first,stale_row));--serial;
    for(unsigned index=current_header.prefix;index<current_header.count-current_header.suffix;++index)
        CHECK(superseded.apply(*first,piece(latest,index)));
    CHECK(superseded.view()&&superseded.view()->rows==latest->rows&&superseded.view()->revision==latest->revision);
    std::cout<<"verified pending host journal: live chain, late join, omitted/expiry/rollback withdrawal, no gameplay membership\n";
}
