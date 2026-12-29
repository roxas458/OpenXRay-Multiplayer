#include "oxrmp/native_npc_identity.hpp"
#include "oxrmp/native_agent_roster.hpp"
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
    // Checkpoint-only community identity extends the same rows without
    // altering any preexisting OV3 legacy packet size or mirror behavior.
    std::size_t old_size=ni::wire::header;for(const auto& row:p.rows)old_size+=ni::wire::row_fixed+row.name.size();
    CHECK(bytes.size()==old_size);
    auto scoped=p;scoped.op=ni::Op::snapshot_community;scoped.rows[0].community=section_id("stalker");
    const auto scoped_bytes=ni::wire::encode(scoped);CHECK(scoped_bytes.size()==old_size+8*scoped.rows.size());
    const auto scoped_decoded=ni::wire::decode(scoped_bytes.data(),scoped_bytes.size());
    CHECK(scoped_decoded&&scoped_decoded->op==ni::Op::snapshot_community&&scoped_decoded->rows==scoped.rows);
    for(std::size_t n=0;n<scoped_bytes.size();++n)CHECK(!ni::wire::decode(scoped_bytes.data(),n));
    ni::Mirror old_lane;CHECK(!old_lane.apply(own,scoped)&&!old_lane.view());
    auto plain=scoped;plain.op=ni::Op::snapshot;CHECK(ni::wire::encode(plain).empty());
    auto creature=scoped;creature.rows[0].kind=AgentKind::mutant;CHECK(ni::wire::encode(creature).empty());
    const auto table=ni::parse_communities(" actor,0, stalker, 9, freedom,4 ");
    CHECK(table&&table->size()==3&&(*table)[1].id=="stalker"&&(*table)[1].token==section_id("stalker"));
    CHECK(!ni::parse_communities("actor,0,actor,1")&&!ni::parse_communities("actor,256")&&
          !ni::parse_communities("actor,0,")&&!ni::parse_communities("actor")&&!ni::parse_communities("actor,-1")&&
          !ni::parse_communities("actor,not_number")&&!ni::parse_communities("../actor,0"));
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
    // Actual near selection can churn while pages are queued. Exact host
    // metadata unchanged permits completion; a real deletion or rename
    // cancels. An abandoned prefix cannot pulse the previous generation.
    ni::Rows pending{rows.begin(),rows.begin()+ni::page_size};
    CHECK(ni::still_exact(pending,rows)&&!ni::can_pulse(2,1)&&ni::can_pulse(1,1));
    auto changed=rows;changed[0].name="Changed";CHECK(!ni::still_exact(pending,changed));
    changed=rows;changed.erase(changed.begin());CHECK(!ni::still_exact(pending,changed));
    using namespace std::chrono;
    ni::Mirror slow;auto first_page=p;auto last_page=second;last_page.sequence=first_page.sequence;
    const auto slow_now=steady_clock::time_point{}+seconds(10);
    CHECK(slow.apply(own,first_page,slow_now)&&!slow.fresh(slow_now));
    auto mismatched=last_page;mismatched.scope.actor_sequence=own.sequence;
    CHECK(!slow.apply(own,mismatched,slow_now+milliseconds(100)));
    CHECK(slow.apply(own,last_page,slow_now+milliseconds(1799)));
    CHECK(slow.fresh(slow_now+milliseconds(1799))&&!slow.fresh(slow_now+milliseconds(1800)));
    ni::Page repair{ni::Op::pulse,scope,first_page.sequence,0,0,{}};repair.scope.actor_sequence=own.sequence;
    CHECK(slow.apply(own,repair,slow_now+seconds(2))&&slow.fresh(slow_now+seconds(2)));
    first_page.sequence=2;first_page.scope.actor_sequence=own.sequence;
    CHECK(slow.apply(own,first_page,slow_now+seconds(3))&&!slow.fresh(slow_now+seconds(3)));
    repair.sequence=2;repair.scope.actor_sequence=++own.sequence;CHECK(!slow.apply(own,repair,slow_now+seconds(3))&&slow.needs_repair());
    ni::Mirror first_gap;first_page.sequence=1;last_page.sequence=1;
    first_page.scope=scope;last_page.scope=scope;
    CHECK(first_gap.apply(own,first_page,slow_now)&&!first_gap.seen());
    CHECK(first_gap.apply(own,last_page,slow_now+milliseconds(1800))&&!first_gap.fresh(slow_now+milliseconds(1800))&&!first_gap.seen()&&first_gap.needs_repair());
    first_page.sequence=2;last_page.sequence=2;
    CHECK(first_gap.apply(own,first_page,slow_now+seconds(3))&&!first_gap.seen());
    CHECK(first_gap.apply(own,last_page,slow_now+seconds(3)+milliseconds(200))&&first_gap.seen());
    CHECK(!first_gap.fresh(slow_now+seconds(5))&&first_gap.seen());
    // A valid ordered continuation can cross a locally unavailable owner
    // observation. Losing its first/middle page is not a connection failure.
    // Discard that generation atomically, don't revive it with a pulse;
    // a strictly newer complete exact repair can restore the labels.
    auto large=rows;for(unsigned i=14;i<=23;++i)large.push_back({i,8,7,AgentKind::stalker,UINT32_MAX,"Коля"+std::to_string(i)});
    ni::Page page_a{ni::Op::snapshot,scope,1,23,0,{large.begin(),large.begin()+10}};
    ni::Page page_b{ni::Op::snapshot,scope,1,23,10,{large.begin()+10,large.begin()+20}};
    ni::Page page_c{ni::Op::snapshot,scope,1,23,20,{large.begin()+20,large.end()}};
    ni::Mirror missing_first;
    CHECK(missing_first.apply(own,page_b,slow_now)&&missing_first.needs_repair()&&!missing_first.fresh(slow_now));
    CHECK(missing_first.apply(own,page_c,slow_now+milliseconds(100))&&!missing_first.seen());
    auto pulse_gap=repair;pulse_gap.sequence=1; // genuine newer actor pulse for a lost catalogue
    CHECK(!missing_first.apply(own,pulse_gap,slow_now+milliseconds(200))&&missing_first.needs_repair()&&!missing_first.fresh(slow_now+milliseconds(201)));
    ni::Mirror missing_middle;
    CHECK(missing_middle.apply(own,page_a,slow_now)&&missing_middle.apply(own,page_c,slow_now+milliseconds(100))&&missing_middle.needs_repair());
    CHECK(missing_middle.apply(own,page_b,slow_now+milliseconds(200))&&!missing_middle.fresh(slow_now+milliseconds(201)));
    page_a.sequence=page_b.sequence=page_c.sequence=2;page_a.scope.actor_sequence=page_b.scope.actor_sequence=page_c.scope.actor_sequence=own.sequence;
    CHECK(missing_middle.apply(own,page_a,slow_now+milliseconds(300))&&missing_middle.apply(own,page_b,slow_now+milliseconds(400))&&missing_middle.apply(own,page_c,slow_now+milliseconds(500)));
    CHECK(!missing_middle.needs_repair()&&missing_middle.fresh(slow_now+milliseconds(501))->rows==large);
    CHECK(first_gap.needs_repair()==false); // actually recovered by a newer complete image above
    ni::Mirror absent;auto gone=revoked;gone.scope.actor_sequence=own.sequence;
    CHECK(absent.apply(own,gone,slow_now)&&absent.retired()&&absent.seen());
    namespace nr=native_agent_roster;
    using namespace std::chrono;
    constexpr std::uint64_t level=12345;
    const auto now=nr::Clock::time_point{}+seconds(10);
    // Dense complete actual membership includes non-rendered alive, dead
    // and retired rows, not just the near OV3 names or ON model list.
    nr::Rows census;
    for(std::uint64_t i=1;i<=max_campaign_agents;++i)census.emplace_back(i,i==2?AgentLife::dead:i==3?AgentLife::retired:AgentLife::alive);
    nr::Frame complete{nr::Op::snapshot,scope,1,level,200,true,census};
    const auto b=nr::wire::encode(complete);CHECK(b.size()==nr::wire::limit);
    CHECK(complete.rows.size()==max_campaign_agents);
    auto wrong_version=b;wrong_version[2]=12;CHECK(!nr::wire::decode(wrong_version.data(),wrong_version.size()));
    wrong_version[2]=13;CHECK(!nr::wire::decode(wrong_version.data(),wrong_version.size())); // world props use OV13
    auto zero_id=b;for(unsigned i=0;i<nr::wire::width;++i)zero_id[nr::wire::header+i]=0;
    CHECK(!nr::wire::decode(zero_id.data(),zero_id.size()));
    auto no_life=b;no_life[nr::wire::header+3]&=63;
    CHECK(!nr::wire::decode(no_life.data(),no_life.size()));
    auto highest=complete;highest.rows={{max_campaign_agent_token,AgentLife::retired}};
    const auto hi=nr::wire::encode(highest);CHECK(hi.size()==nr::wire::header+nr::wire::width);
    const auto hi_decoded=nr::wire::decode(hi.data(),hi.size());CHECK(hi_decoded&&hi_decoded->rows==highest.rows);
    highest.rows[0].first++;CHECK(nr::wire::encode(highest).empty());

    const auto frame=nr::wire::decode(b.data(),b.size());CHECK(frame&&frame->rows==census&&frame->complete);
    for(std::size_t n=0;n<b.size();++n)CHECK(!nr::wire::decode(b.data(),n));
    nr::Mirror roster;CHECK(roster.apply(own,level,*frame,now)&&roster.seen());
    CHECK(nr::life(roster.fresh(now),2)==AgentLife::dead&&nr::life(roster.fresh(now),3)==AgentLife::retired);
    CHECK(roster.fresh(now+milliseconds(1599))&&!roster.fresh(now+milliseconds(1600)));
    nr::Frame unavailable{nr::Op::snapshot,scope,2,level,0,false,{}};
    CHECK(roster.apply(own,level,unavailable,now+seconds(2))&&roster.fresh(now+seconds(2))&&!roster.fresh(now+seconds(2))->complete);
    auto invalid=complete;invalid.sequence=3;invalid.rows.erase(invalid.rows.begin());
    CHECK(!roster.apply(own,level,invalid,now+seconds(2))); // complete cannot forget a last slot
    invalid=complete;invalid.sequence=3;invalid.rows[1].second=AgentLife::alive;
    CHECK(!roster.apply(own,level,invalid,now+seconds(2))); // no same-incarnation resurrection
    invalid=complete;invalid.sequence=3;invalid.rows[2].second=AgentLife::dead;
    CHECK(!roster.apply(own,level,invalid,now+seconds(2))); // no same-incarnation retired->dead
    auto replaced=complete;replaced.sequence=3;replaced.rows.erase(replaced.rows.begin()+2);
    replaced.rows.emplace_back(3+max_campaign_agents,AgentLife::alive);
    CHECK(roster.apply(own,level,replaced,now+seconds(2))&&!nr::life(roster.fresh(now+seconds(2)),3));
    CHECK(nr::life(roster.fresh(now+seconds(2)),3+max_campaign_agents)==AgentLife::alive);
    complete.sequence=4;CHECK(!roster.apply(own,level,complete,now+seconds(2)));
    replaced.sequence=4;replaced.scope.identity.birth++;CHECK(!roster.apply(own,level,replaced,now+seconds(2)));
    replaced.scope=scope;CHECK(!roster.apply(own,level+1,replaced,now+seconds(2)));
}
