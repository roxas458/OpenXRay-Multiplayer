#include "stock_task_grant.hpp"
#include "stock_task_grant_row.hpp"
#include "stock_task_reward_source.hpp"
#include "stock_task_completion_source.hpp"
#include <iostream>
using namespace oxrmp;
namespace g=stock_task_grant;
#define CHECK(x) do{if(!(x)){std::cerr<<"stock task grant failure "<<__LINE__<<'\n';return 1;}}while(false)
int main(){
    const auto simple=g::authored_row("{+flag -seen} sr_idle@next %=give_task(demo) +seen%","flag","demo","sr_idle");
    CHECK(simple&&simple->task=="demo"&&simple->latch=="seen"&&simple->required.size()==2);
    CHECK(g::authored_row("{+flag} sr_idle@next %=give_task(demo)%","flag","demo","sr_idle"));
    CHECK(g::authored_row("{-seen +flag} %=give_task(demo) +seen%","flag","demo","sr_idle"));
    CHECK(!g::authored_row("{+flag} %=give_task(demo)%","flag","demo","sr_idle"));
    CHECK(!g::authored_row("{+other} idle %=give_task(demo)%","flag","demo","sr_idle"));
    const auto ordered_grant=g::authored_row("{+flag +other -done} sr_idle@next %+done =give_task(first) =set_counter(counter:0) =give_task(second) -flag%","flag","second","sr_idle");
    CHECK(ordered_grant&&ordered_grant->effects.size()==5&&ordered_grant->selected==3&&ordered_grant->required.size()==3);
    CHECK(g::authored_row("{+flag +other} idle %=give_task(demo)%","flag","demo","sr_idle"));
    CHECK(g::authored_row("{+flag +other} idle %=give_task(demo)%","other","demo","sr_idle"));
    CHECK(!g::authored_row("{+flag} idle %-flag =give_task(demo)%","flag","demo","sr_idle"));
    CHECK(!g::authored_row("{+flag} idle %=give_task(demo) =give_task(demo)%","flag","demo","sr_idle"));
    CHECK(!g::authored_row("{+flag} sr_idle %=give_task(demo)%","flag","demo","sr_idle"));
    CHECK(!g::authored_row("{+flag} %=give_task(demo) +unfenced%","flag","demo","sr_idle"));
    CHECK(!g::authored_row("{+flag} idle %=give_task(demo) =anything%","flag","demo","sr_idle"));
    CHECK(!g::authored_row("{+flag} idle %=give_task(other)%","flag","demo","sr_idle"));
    namespace reward_src=stock_dynamic_reward::source;
    const stock_task_party::RewardRule reward_probe{"demo","here","done","1000",1000,0,{},stock_task_party::RewardWorld::source_shared,{},{},0,6};
    const std::string source="[demo]\nstoryline=false\nreward_money=1000\ncondlist_0={+done}complete\non_complete=%+finished =inc_counter(counter)%\n";
    const auto parsed=reward_src::recipe(source,reward_probe);
    CHECK(parsed&&parsed->world_effects.size()==2&&parsed->world_effects[0].flag&&parsed->world_effects[1].name=="inc_counter");
    CHECK(!reward_src::recipe(source+"reward_item=demo_item\n",reward_probe));
    CHECK(!reward_src::recipe(source+"condlist_1={+other}complete\n",reward_probe));
    CHECK(!reward_src::recipe(source+"on_complete=%=unreviewed_script()%\n",reward_probe));
    CHECK(!reward_src::effects("%=give_money(1000)%"));
    CHECK(!reward_src::effects("%=inc_faction_goodwill_to_actor(stalker:99999)%"));
    CHECK(!reward_src::effects("%=give_treasure(foo:)%"));
    namespace task_finish=stock_task_completion;
    const std::string completion="[demo]\ncondlist_0={+ready -blocked} complete %+completed%\non_complete=%+finished%\n";
    const auto completion_row=task_finish::recipe(completion,"demo",6);
    CHECK(completion_row&&completion_row->terminals.size()==1&&completion_row->terminals[0].requirements.size()==2&&completion_row->completion_effects.size()==1&&completion_row->world_effects.size()==1);
    CHECK(task_finish::trigger(*completion_row,"ready")&&!task_finish::trigger(*completion_row,"blocked"));
    CHECK(!task_finish::recipe(completion+"reward_money=50", "demo",6));
    CHECK(!task_finish::recipe(completion+"reward_item=food", "demo",6));
    const auto alternatives=task_finish::recipe(completion+"condlist_1={+other} complete", "demo",6);
    CHECK(alternatives&&alternatives->terminals.size()==2);
    const auto one=task_finish::unique_satisfied(*alternatives,[](const task_finish::Check& c)->std::optional<bool>{return c.name=="ready";});
    CHECK(one&&task_finish::trigger(alternatives->terminals[*one],"ready"));
    CHECK(!task_finish::unique_satisfied(*alternatives,[](const task_finish::Check& c)->std::optional<bool>{return c.name=="ready"||c.name=="other";}));
    CHECK(!task_finish::unique_satisfied(*alternatives,[](const task_finish::Check&)->std::optional<bool>{return false;}));
    CHECK(!task_finish::recipe("[demo]\ncondlist_0={+ready}complete,+unknown", "demo",6));
    CHECK(!task_finish::recipe("[demo]\ncondlist_0={+ready}complete %+other%\ncondlist_1={+other}complete", "demo",6));
    const auto ordered=task_finish::recipe("[demo]\ncondlist_0={+ready}complete,{+other}complete\non_complete={-first} %=set_active_task(task_2)=jup_b32_pda_check%,%-old%", "demo",6);
    CHECK(ordered&&ordered->terminals.size()==2&&ordered->world_rows.size()==2&&ordered->world_effects.size()==3);
    CHECK(!ordered->world_rows[0].effects[1].has_params&&!ordered->world_rows[1].effects[0].required);
    CHECK(!task_finish::recipe("[demo]\ncondlist_0={+ready}complete\non_complete=%+first%,{-other}%+second%", "demo",6));
    CHECK(!task_finish::recipe("[demo]\ncondlist_0={+ready}complete %=unknown_no_args%", "demo",6));
    const auto removed=task_finish::recipe("[demo]\ncondlist_0={-absent}complete", "demo",6);
    CHECK(removed&&task_finish::trigger(*removed,"absent",false)&&!task_finish::trigger(*removed,"absent"));
    const auto shared=task_finish::recipe("[demo]\ncondlist_0={+ready}complete %=set_squad_goodwill(squad:friend)%\non_complete=%=dec_faction_goodwill_to_actor(stalker:200)=inc_counter(counter)%", "demo",6);
    CHECK(shared&&shared->completion_effects.size()==1&&shared->world_effects.size()==2);
    CHECK(!task_finish::recipe("[demo]\ncondlist_0={+ready}complete %=give_money(100)%", "demo",6));
    CHECK(!task_finish::recipe("[demo]\ncondlist_0={+ready}complete\non_complete=%=set_squad_goodwill(squad:enemy)%", "demo",6));
    CHECK(!task_finish::recipe("[demo]\ncondlist_0={=opaque()}complete", "demo",6));
    const auto world=task_finish::recipe("[demo]\ncondlist_0={+ready !squad_exist(idol)}complete,{+doc !actor_on_level(underground)}complete", "demo",8);
    CHECK(world&&world->terminals.size()==2);
    CHECK(task_finish::unique_satisfied(*world,[](const task_finish::Check& c)->std::optional<bool>{
        if(c.kind==task_finish::Condition::squad_exist)return false;return c.name=="ready";
    }));
    CHECK(!task_finish::unique_satisfied(*world,[](const task_finish::Check& c)->std::optional<bool>{
        if(c.kind==task_finish::Condition::squad_exist)return {};return c.name=="ready";
    }));
    CHECK(!task_finish::recipe("[demo]\ncondlist_0={+ready =actor_has_item(item)}complete", "demo",6));
    CHECK(!task_finish::recipe("[demo]\ncondlist_0={+ready}complete %=opaque()%", "demo",6));
    CHECK(!task_finish::recipe(completion+"[demo]\ncondlist_0={+ready}complete", "demo",6));
    int actor{},manager{},registry{},old{},body{},other{};
    const g::Scope scope{{{{1,2},{3,4}},7,19,3,&actor,&registry},&manager,2,0};
    g::Snapshot before{scope,{{"finished_before",&old,10,QuestPhase::completed}}};
    const g::Root root{"original_task",&body,20,QuestPhase::active};
    auto after=before;after.roots.push_back(root);
    g::Pass a(before,&body,root.id);CHECK(a.valid());
    const auto proof=a.finish(after);CHECK(proof);
    CHECK(!a.finish(after)); // no replay
    auto repeated=before;repeated.roots[0].id=root.id;
    g::Pass repeat(repeated,&body,root.id);
    auto repeat_after=repeated;repeat_after.roots.push_back(root);
    CHECK(repeat.valid()&&repeat.finish(repeat_after)); // legitimate completed edition does not block a new one
    repeated.roots[0].phase=QuestPhase::active;
    g::Pass duplicate(repeated,&body,root.id);CHECK(!duplicate.valid());
    {g::Pass p(before,&body,root.id);auto wrong=after;wrong.roots.back().id="other_task";CHECK(!p.finish(wrong));}
    {g::Pass p(before,&body,root.id);auto wrong=after;wrong.roots.back().native=&other;CHECK(!p.finish(wrong));}
    {g::Pass p(before,&body,root.id);auto wrong=after;wrong.roots[0].phase=QuestPhase::active;CHECK(!p.finish(wrong));}
    {g::Pass p(before,&body,root.id);auto wrong=after;wrong.roots.push_back({"also_added",&other,21,QuestPhase::active});CHECK(!p.finish(wrong));}
    {g::Pass p(before,&body,root.id);auto wrong=after;++wrong.scope.load;CHECK(!p.finish(wrong));}
    {g::Pass p(before,&body,root.id);auto wrong=after;wrong.roots.pop_back();CHECK(!p.finish(wrong));}
    const auto now=g::Clock::time_point{}+std::chrono::seconds(1);
    // One original script action may really create several roots. Exact
    // editions and independently bound Lua owners settle singly, including
    // an equal historical name. No ID-only lookup may steal another root.
    {
        g::Ledger group;const auto start=group.cursor(scope,now);
        const g::Root additional{"second",&other,21,QuestPhase::active};
        auto together=after;together.roots.push_back(additional);
        CHECK(group.publish(*proof,now)&&group.publish({scope,additional},now));
        CHECK(!group.consume_exact(start,together,additional,now,[](const auto&){return false;}));
        CHECK(group.consume_exact(start,together,additional,now,[](const auto&){return true;}));
        CHECK(group.consume_exact(start,together,root,now,[](const auto&){return true;}));
        CHECK(!group.consume_exact(start,together,root,now,[](const auto&){return true;}));
    }
    const auto verify=[](const auto&){return true;};
    g::Ledger ledger;const auto cursor=ledger.cursor(scope,now);
    CHECK(ledger.publish(*proof,now)&&!ledger.publish(*proof,now));
    CHECK(!ledger.consume(cursor,after,root.id,now,[](const auto&){return false;})); // Lua row not yet bound
    CHECK(!ledger.consume(cursor,after,"other_task",now,verify));
    CHECK(!ledger.consume(ledger.cursor(scope,now),after,root.id,now,verify)); // older than witness cursor
    auto wrong=after;++wrong.scope.scene;
    CHECK(!ledger.consume(cursor,wrong,root.id,now,verify));
    CHECK(ledger.consume(cursor,after,root.id,now,verify)&&!ledger.consume(cursor,after,root.id,now,verify));
    CHECK(ledger.publish(*proof,now));
    CHECK(!ledger.consume(cursor,after,root.id,now+std::chrono::seconds(30),verify));
    CHECK(ledger.publish(*proof,now+std::chrono::seconds(31)));
    const auto newer=ledger.cursor(wrong.scope,now+std::chrono::seconds(31));
    CHECK(!ledger.consume(newer,wrong,root.id,now+std::chrono::seconds(31),verify));
}
