#include "oxrmp/protocol.hpp"
#include <iostream>
using namespace oxrmp;
#define CHECK(x) do {if(!(x)){std::cerr<<"failed line "<<__LINE__<<'\n';return 1;}}while(false)
int main(){
    agent_roster::Frame f{123,1,1,true,{{1,AgentLife::alive},{2,AgentLife::dead}}};
    Message m{Kind::agent_roster,1};m.agent_roster=f;
    auto b=encode(m);CHECK(b.size()==31+2*agent_roster::width);auto parsed=decode(b.data(),b.size());CHECK(parsed&&parsed->agent_roster.rows==f.rows);
    for(std::size_t n=0;n<b.size();++n)CHECK(!decode(b.data(),n));
    m.id=2;CHECK(encode(m).empty());m.id=1; m.agent_roster.rows.push_back({1+max_campaign_agents,AgentLife::alive});CHECK(encode(m).empty());
    m.agent_roster=f;m.agent_roster.complete=false;CHECK(encode(m).empty());
    m.agent_roster=f;m.agent_roster.rows.clear();for(unsigned i=1;i<=max_campaign_agents;++i)m.agent_roster.rows.emplace_back(i,AgentLife::alive);
    b=encode(m);CHECK(b.size()==agent_roster::max_packet&&decode(b.data(),b.size()));
    b[29]=1;CHECK(!decode(b.data(),b.size()));b[29]=0;b[30]=2;
    b.pop_back();CHECK(!decode(b.data(),b.size()));
    // Packed rows must never alias wide tokens and must distinguish all
    // life values. Legacy complete ONLINE roster rejects retired rows.
    for(const auto token:{UINT64_C(1),max_campaign_agent_token}){
        for(const auto life:{AgentLife::alive,AgentLife::dead,AgentLife::retired}){
            const packed_agent_life::Row row{token,life};
            const auto v=packed_agent_life::encode(row);CHECK(v&&packed_agent_life::decode(*v)==row);
        }
    }
    CHECK(!packed_agent_life::encode({max_campaign_agent_token+1,AgentLife::alive}));
    CHECK(!packed_agent_life::decode(0)&&!packed_agent_life::decode(UINT32_C(1)<<30));
    CHECK(!packed_agent_life::decode(UINT32_C(1))); // missing life
    m.agent_roster=f;m.agent_roster.rows={{max_campaign_agent_token,AgentLife::dead}};
    b=encode(m);CHECK(!b.empty()&&decode(b.data(),b.size())->agent_roster.rows==m.agent_roster.rows);
    m.agent_roster.rows[0].first++;CHECK(encode(m).empty());
    std::map<std::uint64_t,AgentState> data;
    for(unsigned i=1;i<=2;++i){AgentState a{};a.id=i;a.level=123;a.section=7;a.story=42;a.revision=1;a.health=i==1?1000:0;a.life=i==1?AgentLife::alive:AgentLife::dead;data[i]=a;}
    const auto& live=data.at(1);auto same=data.at(2);auto wrong=live;wrong.section++;
    CHECK(agent_roster::living_story({live},123,42,7,AgentKind::stalker)==1);
    CHECK(!agent_roster::living_story({live,same},123,42,7,AgentKind::stalker));
    CHECK(!agent_roster::living_story({live,wrong},123,42,7,AgentKind::stalker));
    same.life=AgentLife::retired;CHECK(agent_roster::living_story({live,same},123,42,7,AgentKind::stalker)==1);
    CHECK(!agent_roster::living_story({live},123,UINT32_MAX,7,AgentKind::stalker));
    agent_roster::Mirror mirror;
    CHECK(!mirror.receive(f,42,1));CHECK(mirror.receive(f,123,1));CHECK(!mirror.receive(f,123,1));
    CHECK(mirror.matches(data,123,1));CHECK(!mirror.matches(data,123,3));
    auto missing=data;missing.erase(2);CHECK(!mirror.matches(missing,123,1));
    auto extra=data;extra[3]=data[1];extra[3].id=3;CHECK(!mirror.matches(extra,123,1));
    extra[3].life=AgentLife::retired;CHECK(mirror.matches(extra,123,1));
    extra[1].life=AgentLife::dead;CHECK(!mirror.matches(extra,123,1));
    auto bad=f;bad.revision=2;bad.rows.pop_back();bad.rows.emplace_back(1+max_campaign_agents,AgentLife::alive);
    CHECK(!mirror.receive(bad,123,1));CHECK(mirror.matches(data,123,1));
    f.complete=false;f.rows.clear();++f.revision;CHECK(mirror.receive(f,123,1));CHECK(!mirror.matches(data,123,1));
    f.epoch=3;f.revision=1;f.complete=true;CHECK(mirror.receive(f,123,3));data.clear();CHECK(mirror.matches(data,123,3));f.epoch=1;f.revision=50;CHECK(!mirror.receive(f,123,1));
    return 0;
}
