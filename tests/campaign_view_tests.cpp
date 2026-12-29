#include "campaign_view.hpp"
#include "oxrmp/snapshot_slot.hpp"
#include <limits>
using namespace oxrmp;
using namespace oxrmp::campaign_view;
int main() {
    Labels sections,tasks; const auto dog=sections.learn("dog_weak"),qname=tasks.learn("survey");
    Labels collisions; if(!collisions.learn("Story_A") || collisions.learn("story_a") || !collisions.get(section_id("Story_A")).empty()) return 1;
    if(sections.learn("../alien") || !dog || !qname) return 2;
    AgentSlots slots; AgentState a; a.section=dog; a.kind=AgentKind::mutant; a.story=10; a.level=7; a.hostile_to_host=true;
    if(!pose(1.f,0.f,3.f,1.f,0.f,0.0001f,a) || a.yaw!=9000 || a.health!=1 || a.position[2]!=300) return 3;
    if(pose(std::numeric_limits<float>::quiet_NaN(),0,0,1,1,1,a)) return 4;
    std::vector<AgentState> retired; auto rm=[&](const AgentState& state){retired.push_back(state);};
    if(!slots.assign(33,a,rm) || a.id!=1) return 5;
    AgentState dead=a; dead.life=AgentLife::dead; dead.health=0;
    if(!slots.assign(33,dead,rm) || dead.id!=1 || !retired.empty()) return 6;
    AgentState live=a; if(!slots.assign(33,live,rm) || live.id!=2 || retired.size()!=1 || retired[0].life!=AgentLife::retired) return 7;
    slots.remove(33,rm); if(!slots.assign(33,live,rm) || live.id!=3 || slots.slots.size()!=1) return 8;
    // A long session can see more than 512 lifetimes, but never more than
    // 512 simultaneous actors. Keep 511 old residents while one slot churns.
    {
        AgentSlots busy; AgentState sample=a;
        const auto cap=static_cast<std::uint16_t>(max_campaign_agents);
        for(std::uint16_t i=0;i<cap;++i)
            if(!busy.assign(i,sample,rm)||sample.id!=std::uint64_t(i)+1)return 17;
        if(busy.assign(cap,sample,rm))return 18;
        std::uint64_t prev=busy.slots.at(11).id;
        for(unsigned n=0;n<12;++n){
            busy.remove(11,rm);
            if(!busy.assign(11,sample,rm)||sample.id<=prev||
               (sample.id-1)%cap!=(prev-1)%cap||busy.slots.size()!=cap)return 19;
            prev=sample.id;
        }
        // Every untouched incarnation is identical, not reset at a boundary.
        for(std::uint16_t i=0;i<cap;++i)
            if(i!=11&&busy.slots.at(i).id!=std::uint64_t(i)+1)return 20;
    }
    // A native scan at capacity swaps an offline object for a new one
    // atomically; an incomplete or duplicate pass publishes no prefix, does
    // not retire the old object, and does not burn an incarnation token.
    {
        AgentSlots live_slots;
        const auto cap=static_cast<std::uint16_t>(max_campaign_agents);
        AgentState sample=a;sample.id=sample.revision=0;sample.story=UINT32_MAX; // distinct anonymous native NPCs
        for(std::uint16_t i=1;i<=cap;++i)if(!live_slots.assign(i,sample,rm))return 21;
        sample.id=0;
        HostCensus<unsigned> interrupted,full;
        if(!interrupted.add(2,sample,42)||interrupted.add(2,sample,99))return 22;
        unsigned drops=0,updates=0;
        auto retire=[&](const AgentState& r){if(r.id==1&&r.life==AgentLife::retired)++drops;};
        auto update=[&](unsigned source,const AgentState& r){if(source==r.id)++updates;};
        if(interrupted.commit(true,live_slots,retire,update)||drops||updates||live_slots.issued!=cap)return 23;
        for(std::uint16_t i=cap+1;i>=2;--i)if(!full.add(i,sample,i))return 24;
        if(full.commit(false,live_slots,retire,update)||drops||updates||live_slots.slots.size()!=cap)return 25;
        if(!full.commit(true,live_slots,retire,update)||drops!=1||updates!=cap||live_slots.issued!=cap+1u||
           live_slots.slots.count(1)||live_slots.slots.at(cap+1).id!=cap+1u)return 26;
        if(!full.commit(true,live_slots,retire,update)||drops!=1||updates!=2*cap)return 27;
        // A valid story ID is one canonical CSE, regardless of different
        // local IDs, models, sections or alive/dead observations. Never
        // publish or retire a prefix from a contradictory census.
        HostCensus<unsigned> named_duplicate;
        auto named=sample;named.story=10;auto other=named;other.section=qname;other.life=AgentLife::dead;other.health=0;
        if(!named_duplicate.add(9,named,9)||named_duplicate.add(10,other,10)||
           named_duplicate.commit(true,live_slots,retire,update)||drops!=1||updates!=2*cap||live_slots.issued!=cap+1u)return 29;
        HostCensus<unsigned> unique;
        if(!unique.add(9,named,9))return 30;
        other.story=11;if(!unique.add(10,other,10)||!unique.add(11,sample,11)||!unique.add(12,sample,12))return 31;
        HostCensus<unsigned> bad;
        auto invalid=sample;invalid.health=0;
        if(bad.add(17,invalid,17)||bad.commit(true,live_slots,retire,update)||live_slots.issued!=cap+1u)return 28;
    }
    {
        // Exhaustion must not retire an old body or alias an issued token;
        // the complete reverse-verified HostCensus remains all-or-nothing.
        AgentSlots exhausted;AgentState sample=a;sample.id=sample.revision=0;
        exhausted.issued=max_campaign_agent_token-1;
        unsigned removed=0;auto release=[&](const AgentState&){++removed;};
        if(!exhausted.assign(1,sample,release)||sample.id!=max_campaign_agent_token)return 40;
        auto replacement=sample;replacement.section++;
        if(exhausted.assign(1,replacement,release)||removed||exhausted.slots.at(1).id!=max_campaign_agent_token)return 41;
        if(exhausted.assign(2,replacement,release)||exhausted.slots.size()!=1)return 42;
    }
    // Native slot identity is not section/story/life alone. An exact
    // complete new scene/CSE birth at the same local ID must issue a new
    // incarnation even if all public fields are identical. Incomplete
    // reverse proof may not consume the old row or the next token.
    {
        AgentSlots owner;AgentState sample=a;sample.id=sample.revision=0;
        const NativeBirth one{100,200,300,17},two{100,200,300,18},three{100,202,300,18};
        unsigned removals=0,updates=0;
        auto retire=[&](const AgentState& r){if(r.life==AgentLife::retired)++removals;};
        auto publish=[&](unsigned,const AgentState&){++updates;};
        HostCensus<unsigned> first; if(!first.add(7,sample,1,one)||!first.commit(true,owner,retire,publish)||
           owner.slots.at(7).id!=1||!owner.same_birth(7,one)||removals||updates!=1)return 32;
        HostCensus<unsigned> same;sample.name="Actual changed host name";
        if(!same.add(7,sample,1,one)||!same.commit(true,owner,retire,publish)||owner.slots.at(7).id!=1||removals)return 33;
        HostCensus<unsigned> pending;
        if(!pending.add(7,sample,1,two)||pending.commit(false,owner,retire,publish)||!owner.same_birth(7,one)||owner.issued!=1||removals)return 34;
        if(!pending.commit(true,owner,retire,publish)||!owner.same_birth(7,two)||owner.slots.at(7).id!=2||removals!=1)return 35;
        HostCensus<unsigned> cse_replaced;
        if(!cse_replaced.add(7,sample,1,three)||!cse_replaced.commit(true,owner,retire,publish)||owner.slots.at(7).id!=3||removals!=2)return 36;
        HostCensus<unsigned> dead_same;sample.life=AgentLife::dead;sample.health=0;
        if(!dead_same.add(7,sample,1,three)||!dead_same.commit(true,owner,retire,publish)||owner.slots.at(7).id!=3||removals!=2)return 37;
        HostCensus<unsigned> bad;
        if(bad.add(8,sample,2,NativeBirth{})||bad.commit(true,owner,retire,publish)||owner.issued!=3)return 38;
    }
    AgentState wrong=live; wrong.level=8; wrong.id=4; AgentState absent=live; absent.life=AgentLife::retired;
    QuestState q; q.id=3; q.task=qname; q.phase=QuestPhase::active; q.objectives={QuestPhase::completed,QuestPhase::active,QuestPhase::failed};
    auto rows=panel(false,{wrong,absent,live},{q},7,sections,tasks,{1,0,3},0);
    if(rows.size()!=5 || rows[1]!="Observed: Stalkers 0  Mutants 1  Hostile 1" || rows[2].find("dog_weak #3  hostile  1%  0 m")==std::string::npos || rows.back()!="survey: active [+ox]") return 9;
    live.name="Host nickname";auto duplicate=live;duplicate.id=17;duplicate.name="Other host NPC";
    rows=panel(false,{duplicate,live},{},7,sections,tasks,{0,0,0},0);
    if(rows[2].find("Host nickname")==std::string::npos || rows[3].find("Other host NPC")==std::string::npos) return 10;
    duplicate.life=AgentLife::retired;
    rows=panel(false,{duplicate,live},{},7,sections,tasks,{0,0,0},0);
    if(rows[2].find("Host nickname")==std::string::npos || rows[3].find("Other host NPC")!=std::string::npos)return 12;
    rows=panel(false,{},{},7,sections,tasks,{0,0,0},0);
    if(rows.size()!=2 || rows.back().find("No host records received")==std::string::npos) return 13;
    SnapshotSlot<Lines> display;
    if(display.load()) return 14;
    display.store(std::make_shared<const Lines>(rows));
    const auto frame=display.load();
    display.store(std::make_shared<const Lines>());
    if(!frame || *frame!=rows || !display.load()->empty()) return 15;
    display.store({});
    if(display.load() || *frame!=rows) return 16;
    return 0;
}
