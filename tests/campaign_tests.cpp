#include "oxrmp/protocol.hpp"
#include <iostream>
#include <limits>
using namespace oxrmp;
#define CHECK(x) do { if(!(x)) { std::cerr<<"campaign check failed at "<<__LINE__<<": " #x "\n"; return 1; } } while(0)
int main() {
    const auto level=campaign_level_id("openxray16:zaton");
    CHECK(level && campaign_level_id("")==0 && campaign_level_id("openxray16:jupiter")!=level);
    CampaignState host(level),client(level);
    AgentState a; a.id=101; a.section=11; a.level=level; a.health=1000; a.position={100,200,-300};
    CHECK(host.observe(a) && !host.observe(a));
    auto first=*host.agent(a.id);
    CHECK(first.revision==1 && client.apply(first) && !client.apply(first));
    a.position[0]+=10; a.health=400;a.hostile_to_host=true; CHECK(host.observe(a));
    auto moved=*host.agent(a.id); CHECK(moved.hostile_to_host && moved.revision==2 && client.apply(moved) && !client.apply(first));
    auto invalid=moved; invalid.revision++; invalid.level++; CHECK(!client.apply(invalid));
    invalid=moved; invalid.revision++; invalid.section++; CHECK(!client.apply(invalid));
    invalid=moved; invalid.revision++; invalid.story=234; CHECK(!client.apply(invalid));
    invalid=moved; invalid.revision++; invalid.kind=AgentKind::mutant; CHECK(!client.apply(invalid));
    invalid=moved; invalid.revision++; invalid.health=1001; CHECK(!client.apply(invalid));
    a.life=AgentLife::dead; a.health=0; CHECK(host.observe(a)); CHECK(client.apply(*host.agent(a.id)));
    a.health=900; a.life=AgentLife::alive; CHECK(!host.observe(a));
    a.life=AgentLife::retired; a.health=0; CHECK(host.observe(a)); auto retired=*host.agent(a.id);CHECK(client.apply(retired));
    CHECK(!client.apply(moved) && !host.observe(a));
    a.id=2; a.life=AgentLife::alive; a.health=1000;
    for(std::size_t n=1;n<max_campaign_agents;n++){a.id=1000+n; CHECK(host.observe(a));}
    a.id=10000; CHECK(!host.observe(a));
    {
        CampaignState sender(level), live_peer(level), late_peer(level);
        auto resident=first; resident.id=17; resident.revision=0;
        CHECK(sender.observe(resident));
        auto old_alive=*sender.agent(resident.id); CHECK(live_peer.apply(old_alive));
        auto newcomer=resident; newcomer.id+=max_campaign_agents; newcomer.section++;
        CHECK(!sender.observe(newcomer)); // a live resident cannot be evicted by the host
        resident.life=AgentLife::retired;resident.health=0;
        CHECK(sender.observe(resident));auto old_retired=*sender.agent(resident.id);
        CHECK(sender.observe(newcomer));auto replacement=*sender.agent(newcomer.id);
        CHECK(!sender.agent(resident.id) && sender.agents().size()==1);
        // Retirement may coalesce before the reliable queue is flushed.
        CHECK(live_peer.apply(replacement) && late_peer.apply(replacement));
        ++old_alive.revision;old_retired.revision=UINT32_MAX;
        CHECK(!live_peer.apply(old_alive) && !live_peer.apply(old_retired));
        CHECK(!late_peer.apply(old_alive) && !late_peer.apply(old_retired));
        CHECK(!sender.observe(resident) && live_peer.agents().size()==1);
        CHECK(live_peer.agent(newcomer.id)->section==newcomer.section);
    }
    CampaignState limits(level);
    auto maxrev=first;maxrev.revision=UINT32_MAX;CHECK(limits.apply(maxrev));
    a=first;a.revision=0;a.position[0]++;CHECK(!limits.observe(a));
    auto foreign=first;foreign.level=campaign_level_id("openxray16:jupiter");CHECK(!limits.apply(foreign));
    QuestState q; q.id=21; q.objectives={QuestPhase::active,QuestPhase::active};
    CHECK(host.observe(q) && !host.observe(q)); auto qs=*host.quest(q.id);
    CHECK(qs.task==q.id && qs.revision==1 && client.apply(qs) && !client.apply(qs));
    q.objectives[0]=QuestPhase::completed; CHECK(host.observe(q));q.objectives[0]=QuestPhase::active; CHECK(!host.observe(q));
    q.objectives[0]=QuestPhase::completed; q.phase=QuestPhase::completed; CHECK(host.observe(q));
    q.phase=QuestPhase::active; CHECK(!host.observe(q));
    q.id=22; q.objectives.resize(max_campaign_objectives+1); CHECK(!host.observe(q));
    for(std::size_t n=1;n<max_campaign_quests;n++) {QuestState t;t.id=2000+n;CHECK(host.observe(t));}
    QuestState extra;extra.id=10000;CHECK(!host.observe(extra));
    auto locked=qs;locked.task++;locked.revision++;CHECK(!client.apply(locked));
    QuestState repeat;repeat.id=300;repeat.task=qs.task;CHECK(client.observe(repeat));
    auto pending=*client.quest(repeat.id); CHECK(pending.task==qs.task && pending.phase==QuestPhase::active);
    Message actors{Kind::agent_batch,1}; actors.agents={first,moved}; CHECK(encode(actors).empty()); // duplicate identity
    actors.agents={first}; auto bytes=encode(actors); CHECK(!bytes.empty());
    auto round=decode(bytes.data(),bytes.size());CHECK(round && encode(*round)==bytes);
    for(std::size_t n=0;n<bytes.size();++n) CHECK(!decode(bytes.data(),n));
    auto badFlag=bytes;badFlag.back()=2;CHECK(!decode(badFlag.data(),badFlag.size()));
    auto previous=bytes; previous[2]=11; CHECK(!decode(previous.data(),previous.size()));
    actors.id=2; CHECK(encode(actors).empty()); actors.id=1;
    actors.agents.clear(); for(unsigned n=0;n<campaign_batch_size;++n){ auto s=first;s.id=n+1;actors.agents.push_back(s);}
    auto full=encode(actors);CHECK(!full.empty() && full.size()<=max_packet);
    actors.agents.push_back(first); CHECK(encode(actors).empty());
    Message quests{Kind::quest_batch,1}; quests.quests={qs}; auto qb=encode(quests);CHECK(!qb.empty());
    auto qr=decode(qb.data(),qb.size());CHECK(qr && encode(*qr)==qb);
    for(std::size_t n=0;n<qb.size();++n) CHECK(!decode(qb.data(),n));
    qb.back()=255; CHECK(!decode(qb.data(),qb.size()));
    quests.id=2; CHECK(encode(quests).empty());quests.id=1;quests.quests.clear();
    auto longq=qs;longq.objectives.resize(max_campaign_objectives,QuestPhase::active);
    for(unsigned n=0;n<campaign_quest_batch_size;n++) {longq.id=100+n;quests.quests.push_back(longq);}
    qb=encode(quests);CHECK(qb.size()==13+campaign_quest_batch_size*(22+max_campaign_objectives));
    qr=decode(qb.data(),qb.size());CHECK(qr && encode(*qr)==qb);
    auto truncated=qb;truncated[12]=5;CHECK(!decode(truncated.data(),truncated.size()));
    auto changed=qb;changed[34]=255;CHECK(!decode(changed.data(),changed.size()));
    auto trailing=qb;trailing.push_back(0);CHECK(!decode(trailing.data(),trailing.size()));
    for(std::size_t n=0;n<qb.size();++n) CHECK(!decode(qb.data(),n));
    quests.quests[1].id=quests.quests[0].id;CHECK(encode(quests).empty());
}
