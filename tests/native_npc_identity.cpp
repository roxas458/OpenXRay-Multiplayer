#include "oxrmp/native_npc_identity.hpp"
#include <cstdio>
using namespace oxrmp;
namespace ni=native_npc_identity;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"native NPC identity line %d: %s\n",__LINE__,#x);return 1;}}while(false)
int main(){
    native_guest_actor::View own{{17,3,{{100,200,-300},9000,750},3000,6,{44,71,2,7},{5,17},5},11,19};
    const ni::Scope scope{own.offer,own.grant,own.world,own.sequence,native_guest_actor::game_identity(own)};
    ni::Rows rows;for(unsigned i=1;i<=13;++i)rows.push_back({i,8,7,AgentKind::stalker,UINT32_MAX,"Коля"+std::to_string(i)});
    ni::Page p{ni::Op::snapshot,scope,1,13,0,{rows.begin(),rows.begin()+ni::page_size}};
    const auto bytes=ni::wire::encode(p);CHECK(!bytes.empty()&&bytes.size()<=ni::wire::limit);
    const auto decoded=ni::wire::decode(bytes.data(),bytes.size());CHECK(decoded&&decoded->rows==p.rows);
    for(std::size_t n=0;n<bytes.size();++n)CHECK(!ni::wire::decode(bytes.data(),n));
    ni::Mirror m;CHECK(m.apply(own,p)&&!m.view());
    auto second=p;second.offset=ni::page_size;second.rows={rows.begin()+ni::page_size,rows.end()};
    auto oldgrant=second;oldgrant.scope.grant--;CHECK(!m.apply(own,oldgrant));
    CHECK(m.apply(own,second)&&m.view()&&m.view()->rows==rows);
    CHECK(ni::match(m.view(),1,8)&&ni::match(m.view(),1,8)->name=="Коля1");
    CHECK(!ni::match(m.view(),1,9)&&!ni::match(m.view(),1+max_campaign_agents,8));
    // Same physical slot/new incarnation must never inherit an old name,
    // and a partial replacement may not expose an old image.
    auto newer=p;newer.sequence=2;newer.rows[0].name="Другое имя";
    CHECK(m.apply(own,newer)&&!m.view()&&!m.apply(own,p));
    auto duplicate=second;duplicate.sequence=2;duplicate.rows.back().id=1+max_campaign_agents;
    CHECK(!m.apply(own,duplicate)&&!m.view());
    second.sequence=2;CHECK(m.apply(own,second)&&m.view()&&ni::match(m.view(),1,8)->name=="Другое имя");
    ni::Page reincarnated{ni::Op::snapshot,scope,3,1,0,{{1+max_campaign_agents,8,7,AgentKind::stalker,UINT32_MAX,"New"}}};
    CHECK(m.apply(own,reincarnated)&&m.view()&&!ni::match(m.view(),1,8));
    ni::Page resurrect{ni::Op::snapshot,scope,4,1,0,{{1,8,7,AgentKind::stalker,UINT32_MAX,"Old"}}};
    CHECK(!m.apply(own,resurrect)&&m.view()&&ni::match(m.view(),1+max_campaign_agents,8));
    ni::Page empty{ni::Op::snapshot,scope,4,0,0,{}};CHECK(m.apply(own,empty)&&m.view()&&m.view()->rows.empty());
    auto pulse=empty;pulse.op=ni::Op::pulse;pulse.scope.actor_sequence=++own.sequence;
    const auto held=m.view();CHECK(m.apply(own,pulse)&&m.view()==held&&!m.apply(own,pulse));
    auto revoked=pulse;revoked.op=ni::Op::withdraw;revoked.sequence++;CHECK(m.apply(own,revoked)&&!m.view()&&m.retired());
    empty.sequence=6;CHECK(!m.apply(own,empty));
    auto bad=p;bad.rows[0].name="%c[red]";CHECK(ni::wire::encode(bad).empty());
    bad=p;bad.rows[0].name=std::string(65,'A');CHECK(ni::wire::encode(bad).empty());
    bad=p;bad.rows[0].name=std::string("\xff",1);CHECK(ni::wire::encode(bad).empty());
    bad=p;bad.scope.identity.birth++;CHECK(!ni::matches(own,bad.scope));
    ni::Page subscribe{ni::Op::subscribe,scope,0,0,0,{}};CHECK(ni::wire::decode(ni::wire::encode(subscribe).data(),ni::wire::header));
}
