#include "stock_dialogue_graph.hpp"
#include "stock_registered_contact.hpp"
#include "stock_member_predicates.hpp"
#include "stock_dialogue_final_receipt.hpp"
#include "stock_dialogue_party.hpp"
#include "pending_resident_book.hpp"
#include <new>
#include <algorithm>
#include <iostream>
using namespace oxrmp;namespace sd=stock_dialogue;namespace tq=typed_stock_quest;
#define CHECK(x) do{if(!(x)){std::cerr<<"stock dialogue graph "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const stock_quest::Context ctx{{{1,2},{3,4}},12,13,1,reinterpret_cast<void*>(1),reinterpret_cast<void*>(2)};
    lifetime::Owner lease,actor,scene,owner;int npc=1,body=2,client=3,bag=4,story=5;
    tq::Scope scope{ctx,3,7,9,10,11,12,{4,5},lease.mark(),actor.mark(),scene.mark(),owner.mark(),&npc,&body,&client};
    {
        namespace ml=stock_story_life_condition;
        // Exact original Monolith leader faction precedence and direct
        // hired/faction outcomes. All other cases require actual native
        // story-object life; missing evidence is never a dead NPC.
        for(const auto& rule:ml::rules)for(unsigned mask=0;mask<8;++mask){
            const auto outcome=ml::decide(rule,[&](std::string_view flag)->std::optional<bool>{
                if(flag==ml::freedom)return (mask&1)!=0;if(flag==ml::duty)return (mask&2)!=0;if(flag==ml::hired)return (mask&4)!=0;return {};});
            CHECK(outcome);const unsigned selected=(mask&1)?1u:((mask&2)?2u:0u);
            const bool direct=rule.mode!=ml::Mode::alive&&((mask&4)||(rule.mode==ml::Mode::dead_or_dolg&&selected==1)||(rule.mode==ml::Mode::dead_or_freedom&&selected==2));
            CHECK(bool(outcome->direct)==direct);if(direct)CHECK(*outcome->direct);else CHECK(outcome->leader==selected&&outcome->invert==(rule.mode!=ml::Mode::alive));
        }
        CHECK(!ml::decide(ml::rules.front(),[](std::string_view)->std::optional<bool>{return {};}));
    }
    {
        namespace raid=stock_raid;namespace world=stock_registry_world;
        for(unsigned mask=0;mask<8;++mask){
            auto flags=[&](std::string_view key)->std::optional<bool>{
                if(key==raid::met)return bool(mask&1);if(key==raid::gone)return bool(mask&2);return {};
            };
            for(const auto& r:raid::rules){
                const bool present=bool(mask&4);const bool want=r.absent?mask==0:present;
                world::Snapshot snapshot;const auto cb=std::string(r.callback);
                const std::string source=present?"stock_raid_squad:29":"stock_raid_squad:absent";
                CHECK(world::matches(snapshot,cb,source,want,flags));
                CHECK(!world::matches(snapshot,cb,source,!want,flags));
                CHECK(!world::matches(snapshot,cb,"stock_raid_squad:30",want,flags));
                CHECK(!world::matches(snapshot,cb,"stock_raid_squad:000",want,flags));
                CHECK(!world::matches(snapshot,cb,"stock_raid_squad:65535",want,flags));
            }
        }
        const auto missing=[](std::string_view)->std::optional<bool>{return {};};
        CHECK(!raid::result(raid::rules[1],false,missing));
        CHECK(!raid::contact(raid::rules[1],"zat_a2_stalker_barmen","stalker"));
        CHECK(raid::contact(raid::rules[0],"zat_b38_stalker_cop","stalker"));
        CHECK(!raid::contact(raid::rules[0],"zat_b38_stalker_cop","bandit"));
    }
    {
        namespace faction=stock_faction_dialogue;
        sd::Graph hello{"jup_a6_freedom_leader_start_dialog","",0,{},{},{},{
            {"0","","",{},{},{},"",{"1"},false},
            {"1","","",{},{},{},"",{"11","12","13"},false},
            {"11","jup_a6_freedom_leader_start_dialog_11","Hello",{},{},{},"",{},false},
            {"12","jup_a6_freedom_leader_start_dialog_12","Greetings",{},{},{},"",{},false},
            {"13","jup_a6_freedom_leader_start_dialog_13","Good day",{},{},{},"",{},false}
        },"",true};
        CHECK(sd::source_opening_roles(hello));
        const auto all=sd::opening_successors(hello,*hello.get("1"),{"11","12","13"});
        CHECK(all&&*all==sd::Strings({"11","12","13"}));
        CHECK(sd::opening_successors(hello,*hello.get("1"),{"12"})==sd::Strings({"12"}));
        CHECK(!sd::opening_successors(hello,*hello.get("1"),{}));
        auto bad=hello;bad.nodes.back().action="arbitrary_action";
        CHECK(!sd::source_opening_roles(bad)&&!sd::opening_successors(bad,*bad.get("1"),{"11","13"}));
        bad=hello;bad.nodes.back().info="foreign_flag";
        CHECK(!sd::opening_successors(bad,*bad.get("1"),{"11","13"}));
        bad=hello;bad.nodes.back().text.clear();
        CHECK(!sd::opening_successors(bad,*bad.get("1"),{"11","13"}));
        auto duty=hello;duty.id=std::string(faction::duty_start);
        for(std::size_t n=2;n<duty.nodes.size();++n){
            auto& row=duty.nodes[n];row.text=duty.id+"_"+row.id;
            // Original rules are enemy, friend, neutral; authored line
            // order is enemy, neutral, friend.
            row.conditions={std::string(faction::rules[row.id=="11"?5u:row.id=="12"?7u:6u].callback)};
        }
        CHECK(sd::duty_opening_shape(duty)&&sd::source_opening_roles(duty));
        for(unsigned state=0;state<3;++state){
            std::set<std::string> eligible{"0","1"};
            for(const auto& row:duty.nodes)if(!row.conditions.empty()){
                const auto* rule=faction::find(row.conditions.front());
                CHECK(rule&&faction::allows_start(*rule,duty.id,row.id));
                if(faction::evaluate(*rule,static_cast<faction::Relation>(state)))eligible.insert(row.id);
            }
            const auto one=sd::opening_successors(duty,*duty.get("1"),eligible);
            CHECK(one&&one->size()==1&&one->front()==(state==0?"13":state==1?"12":"11"));
        }
        bad=duty;bad.nodes[2].conditions=bad.nodes[3].conditions;
        CHECK(!sd::duty_opening_shape(bad)&&!sd::source_opening_roles(bad));
    }
    const tq::BagStamp bags{{&bag,7,100,1,{}},{&story,0,500,2,{}}};
    const stock_quest::View journal{ctx,{},{}};
    sd::Graph graph{"guide_topic","Talk",0,{}, {}, {},{
        {"0","Ask","Ask",{}, {}, {}, "",{"1"},false},
        {"1","Can you help?","Can you help?",{}, {}, {}, "",{"2","3"},false},
        {"2","Yes","Yes",{}, {}, {}, "",{"4"},false},
        {"3","No","No",{}, {}, {}, "",{},true},
        {"4","Thank you","Thank you",{}, {}, {}, "accept_info",{},false}
    }};
    tq::Definition grant{tq::Kind::grant,"guide_topic","4","accept_info","stock_task","done_info","Thank you",{}, {},{},{"source", "caption","task","objective","1"}};
    sd::Frame f{scope,graph,journal,bags,{"0","1","2","3","4"},{{"4",grant}}, {},"Guide"};
    {
        // Actual original Pripyat medic introduction, including the
        // later three passive variants. The new flag is automatic, never
        // a clickable NPC line, and cannot be granted after re-entry.
        const std::string topic="pri_a25_army_medic_start_dialog",meet="pri_a25_army_medic_acquaintance_done",
            fifth="pri_b305_fifth_cam_end",instructions="pri_a28_colonel_instructions_sound_end";
        auto first=f;first.scope.story=UINT32_MAX;first.scope.script=script_dialogue::Person::registered;
        first.scope.registry_identity=47;first.scope.managed=tq::ManagedVisit{1,2,3,&body};
        first.registry_source="gameplay\\dialogs_pripyat.xml";
        first.graph={topic,"",0,{},{},{},{
            {"0","","",{},{},{},"",{"1"},false},
            {"1","","",{},{},{},"",{"11","12","14","13"},false},
            {"11",topic+"_11","Greeting",{},{meet},{},meet,{},false},
            {"12",topic+"_12","Already met",{meet},{fifth},{},"",{},false},
            {"14",topic+"_14","Later",{fifth},{instructions},{},"",{},false},
            {"13",topic+"_13","Evacuation",{instructions},{},{},"",{},false}},"",true};
        first.info_reads={{meet,false},{fifth,false},{instructions,false}};
        first.eligible=sd::intro_eligible(first.graph,{});
        tq::Definition effect{tq::Kind::story,topic,"11",meet,{},{},"Greeting",{},{meet},{},
            {topic+"_11",topic+"_11","pure_original_info",meet,"0"}};
        int index=0,data=0;effect.story_info=tq::StoryInfo{&index,&data,{}};effect.passive_roots=std::vector<tq::PassiveRoot>{};
        first.effects={{"11",effect}};
        const auto* introductory=sd::intro_terminal(first.graph,first.eligible);
        CHECK(sd::intro_shape(first.graph)&&sd::roles(first.graph)&&introductory&&introductory->id=="11");
        CHECK(sd::registry_source_frame(first)&&sd::automatic_intro(first)&&sd::valid(first));
        CHECK(sd::opening_text_key(first)==std::optional<std::string>(topic+"_11"));
        sd::Session forbidden;CHECK(!forbidden.begin(first,tq::Clock::now())&&!forbidden.begin_topics({first},tq::Clock::now()));
        auto changed=first;changed.info_reads[meet]=true;changed.eligible=sd::intro_eligible(changed.graph,{meet});
        CHECK(!sd::automatic_intro(changed)&&!sd::valid(changed));
        changed=first;changed.eligible.insert("12");CHECK(!sd::automatic_intro(changed));
        changed=first;changed.scope.script=script_dialogue::Person::beard;CHECK(!sd::automatic_intro(changed));
        changed=first;changed.registry_source="gameplay\\dialogs_zaton.xml";CHECK(!sd::automatic_intro(changed));
        changed=first;changed.graph.nodes[2].info="wrong_flag";CHECK(!sd::intro_shape(changed.graph)&&!sd::automatic_intro(changed));
        changed=first;changed.effects.clear();CHECK(!sd::automatic_intro(changed));
    }
    CHECK(sd::valid(f));sd::Session s;auto now=tq::Clock::now();
    auto offer=s.begin(f,now);CHECK(offer&&offer->options.size()==1&&offer->options.front().id=="0");
    auto first=s.choose(f,offer->token,"0",now);
    CHECK(first&&first->selected=="Ask"&&first->npc_reply=="Can you help?"&&first->next&&first->next->options.size()==2&&!first->quest);
    CHECK(!s.choose(f,offer->token,"2",now)); // old click cannot advance new choice.
    auto other=f;other.scope.peer=4;CHECK(!s.current(other,now));
    auto ready=first->next;auto done=s.choose(f,ready->token,"2",now);
    CHECK(done&&done->selected=="Yes"&&done->npc_reply=="Thank you"&&!done->next&&done->quest&&done->quest->phrase=="4"&&!s.active());
    CHECK(!s.choose(f,ready->token,"2",now));
    {
        namespace route=stock_route_autosave;
        auto r=f;r.scope.managed=tq::ManagedVisit{1,2,3,&body};
        r.scope.script=script_dialogue::Person::registered;r.scope.story=UINT32_MAX;r.scope.registry_identity=47;
        r.registry_source="gameplay\\dialogs_jupiter.xml";r.stock_remote_route=true;r.effects.clear();
        r.eligible={"0","1","11","12"};r.graph={std::string(route::remote_topic),"",0,{},{},{},{}};
        for(const auto* id:{"0","1","11","12"}){
            const std::string_view row=id;
            r.graph.nodes.push_back({id,r.graph.id+"_"+id,id,{},{},{},"",row=="0"?sd::Strings{"1"}:row=="1"?sd::Strings{"11","12"}:sd::Strings{},false});
        }
        CHECK(sd::valid(r));sd::Session visit;auto topic=visit.begin_topics({r},now);CHECK(topic&&topic->options.size()==1);
        auto question=visit.choose(r,topic->token,r.graph.id,now);CHECK(question&&question->next&&question->npc_reply=="1"&&question->next->options.size()==2);
        auto confirmed=visit.choose(r,question->next->token,"11",now);CHECK(confirmed&&confirmed->stock_route_choice&&!confirmed->quest&&!confirmed->next&&confirmed->npc_reply.empty());
        CHECK(!visit.choose(r,question->next->token,"11",now));
        topic=visit.begin_topics({r},now);CHECK(topic);question=visit.choose(r,topic->token,r.graph.id,now);CHECK(question&&question->next);
        auto refused=visit.choose(r,question->next->token,"12",now);CHECK(refused&&!refused->stock_route_choice&&!refused->quest&&!refused->next);
        auto wrong=r;wrong.stock_remote_route=false;CHECK(!sd::valid(wrong));
        wrong=r;wrong.graph.nodes.back().action="dialogs.break_dialog";CHECK(!sd::valid(wrong));
        wrong=r;wrong.graph.nodes.front().next={"11"};CHECK(!sd::valid(wrong));
        wrong=r;wrong.scope.managed.reset();CHECK(!sd::valid(wrong));
        // The paid stock return has genuine affirmative/decline choices
        // only with a proved personal finite wallet. Decline speaks 121;
        // affirmative is a one-shot route request, not a pure flag/debit.
        auto paid=r;paid.graph.id=std::string(route::paid_topic);paid.eligible.insert("121");
        for(auto& node:paid.graph.nodes)node.text=paid.graph.id+"_"+node.id;
        paid.graph.nodes.back().next={"121"};paid.graph.nodes.push_back({"121",paid.graph.id+"_121","Later",{},{},{},"",{},false});
        paid.bags.guest.money=5000;paid.bags.guest.custody=personal::State{};paid.bags.guest.custody->money=5000;
        paid.bags.guest.read_only_custody=true;paid.bags.guest.wallet_settlement=true;
        CHECK(sd::valid(paid));topic=visit.begin_topics({paid},now);CHECK(topic);
        question=visit.choose(paid,topic->token,paid.graph.id,now);CHECK(question&&question->next);
        refused=visit.choose(paid,question->next->token,"12",now);CHECK(refused&&refused->npc_reply=="Later"&&!refused->stock_route_choice);
        wrong=paid;wrong.bags.guest.money=4999;wrong.bags.guest.custody->money=4999;CHECK(!sd::valid(wrong));
        wrong=paid;wrong.bags.guest.wallet_settlement=false;CHECK(!sd::valid(wrong));
        // A map changes actual spoken rows and the exact original charge,
        // not an arbitrary client price. Reusing an old offer after the
        // host changes that flag is refused without a route request.
        for(auto direction:{route::to_jupiter,route::to_zaton,route::to_pripyat,route::return_zaton}){
            const auto make_pilot=[&](bool maps){
                const auto* t=route::fare(direction,maps);
                auto v=paid;v.graph.id=std::string(direction);v.registry_source=route::pilot_route(direction)?"gameplay\\dialogs_zaton.xml":"gameplay\\dialogs_jupiter.xml";
                v.bags.guest.money=t->threshold;v.bags.guest.custody->money=t->threshold;
                v.graph.nodes.clear();v.eligible={"0",t->offer,t->choose,t->decline};
                for(auto id:{"0",t->offer,t->choose,t->decline}){
                    v.graph.nodes.push_back({id,v.graph.id+"_"+id,id,{},{},{},"",sd::fare_edges(*t,id),false});
                }
                if(t->decline_reply){v.eligible.insert(t->decline_reply);v.graph.nodes.push_back({t->decline_reply,v.graph.id+"_"+t->decline_reply,t->decline_reply,{},{},{},"",{},false});}
                return v;
            };
            for(bool maps:{false,true}){
                const auto* t=route::fare(direction,maps);CHECK(t&&t->price==(direction==route::to_pripyat?(maps?4000u:6000u):(maps?1000u:3000u)));
                CHECK(t->threshold==(direction==route::return_zaton?(maps?3000u:5000u):t->price));
                CHECK(route::funded(*t,t->threshold)&&!route::funded(*t,t->threshold-1));
                CHECK(route::fee_turn(*t,false,false,false)==!t->close_first);
                CHECK(route::close_turn(*t,false,false,false)==t->close_first);
                CHECK(route::fee_turn(*t,false,false,true)==t->close_first);
                CHECK(route::close_turn(*t,true,true,false)==!t->close_first);
                CHECK(!route::fee_turn(*t,true,true,t->close_first)&&!route::close_turn(*t,true,true,true));
                auto p=make_pilot(maps);CHECK(sd::valid(p)&&sd::shown_route_fare(p.graph)==t);auto open=visit.begin_topics({p},now);CHECK(open);
                auto opts=visit.choose(p,open->token,p.graph.id,now);CHECK(opts&&opts->next&&opts->npc_reply==t->offer);
                auto yes=visit.choose(p,opts->next->token,t->choose,now);CHECK(yes&&yes->stock_route_choice&&!yes->next&&!yes->quest);
                CHECK(!visit.choose(p,opts->next->token,t->choose,now));
                open=visit.begin_topics({p},now);CHECK(open);opts=visit.choose(p,open->token,p.graph.id,now);CHECK(opts&&opts->next);
                auto no=visit.choose(p,opts->next->token,t->decline,now);CHECK(no&&!no->stock_route_choice&&no->npc_reply==(t->decline_reply?t->decline_reply:""));
                open=visit.begin_topics({p},now);CHECK(open);opts=visit.choose(p,open->token,p.graph.id,now);CHECK(opts&&opts->next);
                CHECK(!visit.choose(make_pilot(!maps),opts->next->token,t->choose,now));visit.clear();
                auto short_wallet=p;short_wallet.bags.guest.money=t->threshold-1;short_wallet.bags.guest.custody->money=t->threshold-1;
                CHECK(!sd::valid(short_wallet));
                auto wrong_source=p;wrong_source.registry_source=route::pilot_route(direction)?"gameplay\\dialogs_jupiter.xml":"gameplay\\dialogs_zaton.xml";CHECK(!sd::valid(wrong_source));
                auto mixed=p;const auto* other_terms=route::fare(direction,!maps);
                mixed.graph.nodes.push_back({other_terms->offer,mixed.graph.id+"_"+other_terms->offer,"Other price",{},{},{},"",{},false});
                CHECK(!sd::shown_route_fare(mixed.graph)&&!sd::valid(mixed));
            }
        }
        // Actual Zulus root requests NPC's original save. It does NOT
        // accept/complete departure until a fresh retained answer visit.
        auto zulus=r;zulus.graph.id=std::string(route::zulus_topic);zulus.eligible={"0"};
        zulus.graph.nodes.resize(1);zulus.graph.nodes.front().text=zulus.graph.id+"_0";zulus.graph.nodes.front().next.clear();
        CHECK(sd::valid(zulus));topic=visit.begin_topics({zulus},now);CHECK(topic);
        auto save_request=visit.choose(zulus,topic->token,zulus.graph.id,now);
        CHECK(save_request&&save_request->stock_route_choice&&!save_request->quest&&!save_request->next&&save_request->npc_reply.empty());
        auto resumed=r;resumed.graph.id=zulus.graph.id;resumed.zulus_after_save=true;
        for(auto& node:resumed.graph.nodes)node.text=resumed.graph.id+"_"+node.id;
        auto answer=visit.begin_topics({resumed},now);CHECK(answer&&answer->options.size()==2&&answer->options.front().id=="11");
        CHECK(!visit.choose(resumed,topic->token,"11",now));
        confirmed=visit.choose(resumed,answer->token,"11",now);CHECK(confirmed&&confirmed->stock_route_choice&&!confirmed->quest&&!confirmed->next);
        CHECK(!visit.choose(resumed,answer->token,"11",now));
        answer=visit.begin_topics({resumed},now);CHECK(answer);
        refused=visit.choose(resumed,answer->token,"12",now);CHECK(refused&&!refused->stock_route_choice&&!refused->quest);
        wrong=resumed;wrong.zulus_after_save=false;CHECK(!sd::valid(wrong));
        wrong=zulus;wrong.zulus_after_save=true;CHECK(!sd::valid(wrong));
        // Full recruited crew is a distinct immutable original branch.
        // Same initial guest utterance, but no second member confirmation;
        // a counter change invalidates a previously offered visit.
        auto full=zulus;full.zulus_full_crew=true;
        CHECK(sd::valid(full)&&!sd::same(zulus,full));
        topic=visit.begin_topics({zulus},now);CHECK(topic);
        CHECK(!visit.choose(full,topic->token,zulus.graph.id,now));visit.clear();
        topic=visit.begin_topics({full},now);CHECK(topic);
        const auto all=visit.choose(full,topic->token,full.graph.id,now);
        CHECK(all&&all->stock_route_choice&&!all->next&&!all->quest);
        CHECK(!visit.choose(full,topic->token,full.graph.id,now));
        wrong=resumed;wrong.zulus_full_crew=true;CHECK(!sd::valid(wrong));
        wrong=r;wrong.zulus_full_crew=true;CHECK(!sd::valid(wrong));
    }
    {
        namespace qi=stock_quest_inquiry;
        const auto* smart_rule=qi::terrain_rule("dialogs.squad_not_in_smart_b6");
        const auto* base_rule=qi::terrain_rule("dialogs.squad_in_smart_jup_b25");
        CHECK(smart_rule&&base_rule&&!qi::terrain_pass(*smart_rule,std::nullopt));
        const stock_universal::Smart assigned{&npc,&story,52,"jup_b41"};
        CHECK(qi::terrain_pass(*smart_rule,assigned)==false&&qi::terrain_pass(*base_rule,assigned)==false);
        const stock_universal::Smart none{&npc,nullptr,UINT16_MAX,{}};
        CHECK(qi::terrain_pass(*smart_rule,none)==true&&qi::terrain_pass(*base_rule,none)==false);
        auto frame=f;frame.scope.managed=tq::ManagedVisit{1,2,3,&body};
        frame.scope.script=script_dialogue::Person::registered;frame.scope.story=UINT32_MAX;frame.scope.registry_identity=47;
        frame.registry_source="gameplay\\dialogs.xml";frame.effects.clear();frame.eligible={"0","1","98"};
        const std::string topic="about_quests_dialog_bandit";
        frame.graph={topic,"",0,{},{},{"dialogs.npc_bandit"},{}};
        const auto append=[&](std::string id,sd::Strings next={},sd::Strings pre={},std::string action={}){
            frame.graph.nodes.push_back({id,topic+"_"+id,id,{},{},std::move(pre),"",std::move(next),false,std::move(action)});
        };
        append("0",{"1"});append("1",qi::original_choices());append("98");
        qi::Cache cache{&npc,&client,&bag,&body,nullptr,nullptr,{}};
        for(const auto& id:qi::original_choices()){
            if(id=="98")continue;
            sd::Strings replies{id+"1",id+"2"};if(id=="2")replies.push_back("23");if(id=="3")replies.push_back("33");
            append(id,replies,{std::string(qi::disabled)},std::string(qi::disable));
            for(const auto& r:replies)append(r);
            cache.states.emplace(id,std::make_pair(-1,-1));
        }
        // Two additional direct replies bring the pure fixture to the
        // exact original bandit graph size. Test the transport projection,
        // not an assertion that the synthetic fixture is the retail XML.
        CHECK(frame.graph.nodes.size()==71&&sd::inquiry_roles(frame.graph)&&qi::valid(cache));
        frame.inquiry=qi::Read{&story,cache,{{"2",{"21","22","23"}}}};
        frame.eligible.insert("2");frame.eligible.insert("21");frame.eligible.insert("22");frame.eligible.insert("23");
        CHECK(sd::stock_inquiry_frame(frame)&&sd::valid(frame)&&!sd::registry_source_topic(frame.graph));
        auto on_terrain=frame;
        for(auto& node:on_terrain.graph.nodes)if(node.id=="2")node.conditions.push_back("dialogs.squad_not_in_smart_b6");
        on_terrain.inquiry->terrain=none;CHECK(sd::valid(on_terrain));
        on_terrain.inquiry->terrain=assigned;CHECK(!sd::valid(on_terrain));
        on_terrain.inquiry->terrain.reset();CHECK(!sd::valid(on_terrain));

        auto unsupported=frame;unsupported.inquiry.reset();CHECK(!sd::valid(unsupported));
        auto mutated=frame;mutated.graph.nodes.back().action="arbitrary.effect";CHECK(!sd::valid(mutated));
        auto effect=frame;for(auto& node:effect.graph.nodes)if(node.id=="21")node.info="story_effect";
        CHECK(!sd::valid(effect)); // can't omit a real eligible effect or speak it without its transaction.
        auto masked=frame;masked.inquiry->cache.quest_owner=&story;masked.inquiry->cache.states["2"].second=1;
        CHECK(!sd::valid(masked));
        sd::Session session;auto opened=session.begin_topics({frame},now);CHECK(opened);
        auto root_reply=session.choose(frame,opened->token,topic,now);
        CHECK(root_reply&&root_reply->next&&root_reply->next->options.size()==2&&root_reply->npc_reply=="1");
        CHECK(!session.choose(masked,root_reply->next->token,"2",now));
        sd::Session fresh;opened=fresh.begin_topics({frame},now);CHECK(opened);
        root_reply=fresh.choose(frame,opened->token,topic,now);CHECK(root_reply&&root_reply->next);
        auto finish=fresh.choose(frame,root_reply->next->token,"2",now);
        CHECK(finish&&finish->inquiry_choice==std::optional<std::string>("2")&&!finish->quest&&!finish->next&&!fresh.active());
    }
    {
        namespace uni=stock_universal;
        uni::Row row{"100","dm_job_test","stalker",{"zaton"},{{"requires",true},{"closed",false}}};
        CHECK(uni::priority(row,"stalker","zaton",{{"requires",true},{"closed",false}})==3);
        CHECK(uni::priority(row,"stalker","jupiter",{{"requires",true},{"closed",false}})== -1);
        CHECK(uni::priority(row,"bandit","zaton",{{"requires",true},{"closed",false}})== -1);
        CHECK(!uni::priority(row,"stalker","zaton",{{"requires",true}}));
        auto un=f;un.scope.managed=tq::ManagedVisit{1,2,3,&body};
        un.scope.script=script_dialogue::Person::registered;un.scope.story=UINT32_MAX;un.scope.registry_identity=47;
        un.registry_source="gameplay\\dialogs.xml";un.effects.clear();
        uni::Read u;u.graph=&story;u.community="stalker";u.level="zaton";u.npc_id="1";u.npc_label="What?";u.exit_id="902";u.exit_label="Nothing";
        for(unsigned c=0;c<2;++c){
            uni::Question q;q.category=c==0?uni::Category::job:uni::Category::information;q.id=std::to_string(900+c);q.label=c==0?"Jobs?":"News?";
            q.cache.catalogue=&npc;q.cache.table=&bag;
            for(unsigned k=0;k<(c==0?15u:63u);++k)q.cache.values.emplace(std::to_string(100+c*100+k),k==0?3:-1);
            q.replies.push_back({std::to_string(100+c*100),"dm_test","Actual stock reply",true});
            u.questions.push_back(std::move(q));
        }
        un.universal=u;un.graph={"dm_universal_dialog","",0,{},{},{"dialog_manager.uni_dialog_precond"},{
            {"0","dm_universal_actor_start","Ask",{},{},{},"",{"1"},false},
            {"1","dm_universal_npc_start_0","What?",{},{},{},"",{"900","901","902"},false},
            {"900","dm_job_general","Jobs?",{},{},{},"",{},false,"dialog_manager.fill_priority_job_table"},
            {"901","dm_information_general","News?",{},{},{},"",{},false,"dialog_manager.fill_priority_information_table"},
            {"902","dm_universal_actor_exit","Nothing",{},{},{},"",{},false}
        }};
        un.eligible={"0","1","900","901","902"};
        CHECK(uni::valid(u)&&sd::stock_universal_frame(un)&&sd::valid(un)&&!sd::registry_source_topic(un.graph));
        sd::Session session;auto opened=session.begin_topics({un},now);CHECK(opened&&opened->options.size()==1);
        auto root_reply=session.choose(un,opened->token,"dm_universal_dialog",now);
        CHECK(root_reply&&root_reply->selected=="Ask"&&root_reply->npc_reply=="What?"&&root_reply->next&&root_reply->next->options.size()==3);
        auto chosen=session.choose(un,root_reply->next->token,"901",now);
        CHECK(chosen&&chosen->universal_choice==uni::Category::information&&!chosen->quest&&!chosen->next&&!session.active());
        CHECK(!session.choose(un,root_reply->next->token,"901",now));
        auto wrong=un;wrong.universal->questions[0].cache.values.begin()->second=255;CHECK(!sd::valid(wrong));
        wrong=un;wrong.universal->questions[0].replies[0].id="unknown";CHECK(!sd::valid(wrong));
        wrong=un;wrong.universal.reset();CHECK(!sd::valid(wrong));
        // Anomaly preconditions lower the current row on the exact native
        // edge order, *after* original fallback evaluation.
        uni::Anomaly proof;
        for(unsigned k=0;k<24;++k){const auto key=std::to_string(600+k);proof.order.push_back(key);proof.filled[key]=-1;}
        proof.filled["600"]=2;proof.filled["601"]=3;proof.filled["602"]=2;proof.masked.insert("601");
        auto result=uni::decide_anomalies(proof,-1);
        CHECK(result&&result->values.at("601")==-1&&result->authored==std::set<std::string>{"602"}&&!result->more&&!result->unknown);
        auto swapped=proof;std::swap(swapped.order[0],swapped.order[1]);
        auto changed=uni::decide_anomalies(swapped,-1);
        CHECK(changed&&changed->authored==std::set<std::string>({"600","602"}));
        auto empty=proof;for(auto& x:empty.filled)x.second=-1;
        CHECK(uni::decide_anomalies(empty,1)->more&&uni::decide_anomalies(empty,1)->unknown);
        auto duplicate=proof;duplicate.order[1]=duplicate.order[0];CHECK(!uni::decide_anomalies(duplicate,-1));
        auto extra=un;extra.universal->smart=uni::Smart{&npc,&story,52,"native_smart"};
        uni::Question question;question.category=uni::Category::anomalies;question.id="903";question.label="Anomalies?";
        question.cache.catalogue=&npc;question.cache.table=&bag;question.cache.values=result->values;question.anomaly=proof;
        question.replies.push_back({"602","dm_anomalies_test","Stock anomaly reply",true});
        extra.universal->questions.insert(extra.universal->questions.begin()+1,question);
        extra.graph.nodes[1].next={"900","903","901","902"};
        extra.graph.nodes.push_back({"903","dm_anomalies_general","Anomalies?",{},{},{},"",{},false,"dialog_manager.fill_priority_anomalies_table"});
        extra.eligible.insert("903");CHECK(sd::valid(extra));
        sd::Session with_anomaly;auto offered=with_anomaly.begin_topics({extra},now);
        CHECK(offered);
        auto start=with_anomaly.choose(extra,offered->token,"dm_universal_dialog",now);
        CHECK(start&&start->next&&start->next->options.size()==4);
        auto stale=extra;stale.universal->smart->id=53;
        CHECK(!with_anomaly.choose(stale,start->next->token,"903",now));
        sd::Session fresh;offered=fresh.begin_topics({extra},now);CHECK(offered);
        start=fresh.choose(extra,offered->token,"dm_universal_dialog",now);
        CHECK(start&&start->next);
        auto selected=fresh.choose(extra,start->next->token,"903",now);
        CHECK(selected&&selected->universal_choice==uni::Category::anomalies&&!selected->next);
        auto wrong_terrain=extra;wrong_terrain.universal->smart=uni::Smart{&npc,nullptr,UINT16_MAX,{}};
        CHECK(!sd::valid(wrong_terrain)); // masked replies require concrete terrain evidence
    }
    {
        auto bye=f;bye.scope.managed=tq::ManagedVisit{1,2,3,&body};
        bye.scope.script=script_dialogue::Person::registered;bye.scope.story=UINT32_MAX;bye.scope.registry_identity=47;
        bye.registry_source="gameplay\\dialogs.xml";
        bye.graph={"actor_break_dialog","",-5,{},{},{},{{"0","actor_break_dialog_0","Bye",{},{},{},"",{},true,"dialogs.break_dialog"}}};
        bye.eligible={"0"};bye.effects.clear();bye.passive_closes={{"0",true}};bye.farewell=sd::FarewellRead{&npc,0};
        CHECK(sd::stock_farewell_frame(bye)&&sd::valid(bye));
        sd::Session pending;CHECK(!pending.begin_topics({bye},now)); // unmaterialized preview
        CHECK(!pending.begin(bye,now));
        for(unsigned k=1;k<=99;++k){
            bye.farewell->seed=k;CHECK(sd::farewell_key(k)==(k>=66?"actor_break_dialog_1":k>=33?"actor_break_dialog_2":"actor_break_dialog_3"));
            sd::Session exact;auto offered=exact.begin_topics({bye},now);CHECK(offered&&offered->options.size()==1);
            auto speech=exact.choose(bye,offered->token,"actor_break_dialog",now);
            CHECK(speech&&speech->selected=="Bye"&&speech->npc_reply.empty()&&!speech->next&&!speech->quest&&speech->passive_close&&*speech->passive_close);
            CHECK(!exact.active()&&!exact.choose(bye,offered->token,"actor_break_dialog",now));
        }
        auto changed=bye;changed.farewell->seed=98;CHECK(!sd::same(bye,changed));
        changed=bye;changed.farewell->closure=&actor;CHECK(!sd::same(bye,changed));
        changed=bye;changed.graph.nodes[0].action="unknown_action";CHECK(!sd::valid(changed));
        changed=bye;changed.registry_source="gameplay\\dialogs_zaton.xml";CHECK(!sd::valid(changed));
        changed=bye;changed.farewell.reset();CHECK(!sd::registry_source_topic(changed.graph)&&!sd::registry_source_frame(changed)&&!sd::valid(changed));
        changed=bye;changed.passive_closes.clear();CHECK(!sd::valid(changed));
    }
    {
        // Original simulation-contact inquiry: a real source-derived NPC
        // reply gives one canonical once-flag. Exercise the fully integrated
        // Frame, stock world witness and Session's actual ordinal/token lane.
        for(bool stalker : {true,false}){
            const std::string faction=stalker?"stalker":"bandit";
            const std::string topic=stalker?"about_skadovsk_dialog_stalkers":"about_skadovsk_dialog_bandit";
            const std::string callback="dialogs.npc_"+faction;
            const std::string flag="about_skadovsk_dialog_done";
            auto sim=f;sim.scope.managed=tq::ManagedVisit{1,2,3,&body};
            sim.scope.script=script_dialogue::Person::registered;sim.scope.story=UINT32_MAX;
            sim.scope.registry_identity=stock_registered_contact::stamp("sim_default_"+faction+"_0","simulation","profile","specific");
            sim.registry_source="gameplay\\dialogs.xml";
            sim.graph={topic,"",0,{},{flag},{callback},{
                {"0",topic+"_0","Ask",{},{},{},"",{"1"},false},
                {"1",topic+"_1","Answer",{},{},{},flag,{},false}
            }};
            int source_index=0,source_data=0;
            tq::Definition effect{tq::Kind::story,topic,"1",flag,{},{},"Answer",{},{},{},
                {"fixture","fixture","pure_original_info",flag,"0"}};
            effect.story_info=tq::StoryInfo{&source_index,&source_data,{}};
            effect.passive_roots=std::vector<tq::PassiveRoot>{};
            sim.effects={{"1",effect}};sim.eligible={"0","1"};sim.info_reads={{flag,false}};
            const auto shape="stock_npc_community:"+std::to_string(sim.scope.npc)+":"+faction;
            sim.reviewed[""]={{shape,true}};
            CHECK(sd::simulation_skadovsk_topic(sim.graph)&&sd::registry_source_topic(sim.graph)&&sd::registry_source_frame(sim)&&sd::valid(sim));
            sd::Session conversation;
            auto offered=conversation.begin_topics({sim},now);
            CHECK(offered&&offered->options.size()==1&&offered->options.front().id==topic);
            auto received=conversation.choose(sim,offered->token,topic,now);
            CHECK(received&&received->selected=="Ask"&&received->npc_reply=="Answer"&&received->quest&&
                  received->quest->give_info==flag&&received->quest->phrase=="1"&&!conversation.active());
            CHECK(!conversation.choose(sim,offered->token,topic,now));
            auto wrong=sim;wrong.reviewed[""][0].shape="stock_npc_community:11:"+faction;CHECK(!sd::registry_source_frame(wrong));
            wrong=sim;wrong.reviewed[""][0].shape="stock_npc_community:10:"+std::string(stalker?"bandit":"stalker");CHECK(!sd::registry_source_frame(wrong));
            wrong=sim;wrong.reviewed[""][0].passed=false;CHECK(!sd::registry_source_frame(wrong));
            wrong=sim;wrong.reviewed.clear();CHECK(!sd::registry_source_frame(wrong));
            wrong=sim;wrong.info_reads[flag]=true;CHECK(!sd::registry_source_frame(wrong));
            wrong=sim;wrong.registry_source="gameplay\\dialogs_zaton.xml";CHECK(!sd::registry_source_frame(wrong));
            wrong=sim;wrong.graph.nodes[1].info="other_flag";CHECK(!sd::registry_source_topic(wrong.graph));
            wrong=sim;wrong.graph.nodes[0].conditions={callback};CHECK(!sd::registry_source_topic(wrong.graph));
            wrong=sim;wrong.graph.nodes[1].action="unknown_action";CHECK(!sd::registry_source_topic(wrong.graph));
            wrong=sim;wrong.effects.at("1").give_info="other_flag";CHECK(!sd::registry_source_frame(wrong));
            wrong=sim;wrong.effects.clear();sd::Session unavailable;
            CHECK(!unavailable.begin_topics({wrong},now)); // incomplete original effect is never a successful no-op
        }
    }
    {
        // Original NPC-terminal debt reports and quest leads. Prove the actual
        // catalogue->signed choice resolves the NPC's flag, not a member
        // side invention. Native actor/registry and custody remain provider
        // responsibilities, not claimed by this local graph fixture.
        for(const auto& rule:script_dialogue::commits)if(std::string_view(rule.phrase)=="1"){
            auto report=f;report.scope.managed=tq::ManagedVisit{1,2,3,&body};
            report.scope.script=rule.person;report.scope.story=UINT32_MAX;
            const std::string topic=rule.topic;
            sd::Strings have{rule.required},lacks;
            if(rule.other_have)have.emplace_back(rule.other_have);
            if(rule.before_lack)lacks.emplace_back(rule.before_lack);
            if(rule.before_lack2)lacks.emplace_back(rule.before_lack2);
            lacks.emplace_back(rule.flag);
            if(rule.other_lack)lacks.emplace_back(rule.other_lack);
            report.graph={topic,"",0,have,lacks,{},{
                {"0",topic+"_0","Report",{},{},{},"",{"1"},false},
                {"1",topic+"_1","Thanks",{},{},{},rule.flag,{},false}
            }};
            int native_task=0,native_objective=0,source_index=0,source_data=0;
            const JournalKey key{journal_capture::content(rule.task),102,0};
            report.journal.roots.emplace(key,&native_task);
            report.journal.book.rows.push_back({key,0,QuestPhase::active,true,"Task","Objective"});
            tq::PassiveObjective native{&native_objective,0,1,1,{102,0,103,103}};
            native.source[4]={"task_manager.task_complete"};native.counts[0]=1;native.storage[0]=&native_task;
            tq::Definition effect{tq::Kind::story,topic,"1",rule.flag,{},{},"Thanks",{},{},{},
                {"fixture","fixture","pure_original_info",rule.flag,"0"}};
            effect.story_info=tq::StoryInfo{&source_index,&source_data,{}};
            effect.passive_roots=std::vector<tq::PassiveRoot>{{key,&native_task,rule.task,1,0,false,{native}}};
            report.effects={{"1",effect}};report.eligible={"0","1"};
            report.info_reads.clear();
            for(const auto& id:have)report.info_reads.emplace(id,true);
            for(const auto& id:lacks)report.info_reads.emplace(id,false);
            CHECK(sd::registry_effect_topic(rule.person,report.graph)&&tq::registry_flag_effect(rule.person,effect));
            CHECK(sd::valid(report));
            sd::Session debt;const auto offer=debt.begin_topics({report},now);CHECK(offer&&debt.selecting_topic());
            const auto result=debt.choose(report,offer->token,topic,now);
            CHECK(result&&result->quest&&result->quest->phrase=="1"&&result->quest->give_info==rule.flag&&
                  result->selected=="Report"&&result->npc_reply=="Thanks"&&!result->next&&!result->resume&&!debt.active());
            CHECK(!debt.choose(report,offer->token,topic,now));
            auto wrong=report;wrong.graph.nodes[1].info="foreign_flag";CHECK(!sd::valid(wrong));
            wrong=report;wrong.effects.at("1").passive_roots->front().id="unrelated";CHECK(!sd::valid(wrong));
            wrong=report;wrong.effects.at("1").reward=tq::MintReward{"unreviewed_fee",100};CHECK(!sd::valid(wrong));
            wrong=report;wrong.graph.have.pop_back();CHECK(!sd::valid(wrong));
            wrong=report;wrong.info_reads.erase(rule.required);CHECK(!sd::valid(wrong));
            wrong=report;wrong.info_reads[rule.flag]=true;CHECK(!sd::valid(wrong));
            for(const auto& id:lacks){
                wrong=report;wrong.info_reads[id]=true;CHECK(!sd::valid(wrong));
            }
            if(lacks.size()>1){
                wrong=report;std::swap(wrong.graph.lacks.front(),wrong.graph.lacks.back());CHECK(!sd::valid(wrong));
            }
            wrong=report;wrong.eligible.erase("1");CHECK(!sd::valid(wrong));
        }
    }
    {
        const auto paid=stock_registry_xml::paid_completion_flags(
            "[paid]\ncondlist_0 = {+paid_end -unpaid} complete %+post%\nreward_money = 10\n"
            "[free]\ncondlist_0 = {+free_end} complete\n"
            "[later]\nreward_item = a\ncondlist_0 = {+next_end} complete\n");
        CHECK(paid==std::set<std::string>({"paid_end","next_end"}));
        // Source-derived path with an unrelated topic/flag, not one of the
        // legacy closed quest IDs. The actual pure flag may open a stock
        // task later; this transaction creates no replacement native task.
        auto generic=f;generic.scope.managed=tq::ManagedVisit{1,2,3,&body};
        generic.scope.script=script_dialogue::Person::beard;generic.scope.story=UINT32_MAX;
        generic.registry_source="gameplay\\dialogs_zaton.xml";
        generic.graph={"unlisted_native_topic","",0,{"earned"},{"ended"},{},{
            {"0","Question","Question",{},{},{},"",{"1"},false},
            {"1","Explain","Explain",{},{},{},"",{"2"},false},
            {"2","Accept","Accept",{},{},{},"",{"3","4"},false},
            {"3","Reply","Reply",{"actual_outcome"},{},{},"new_original_lead",{},false},
            {"4","Other reply","Other reply",{},{"actual_outcome"},{},"different_original_lead",{},false}
        }};
        generic.info_reads={{"earned",true},{"ended",false},{"new_original_lead",false},{"actual_outcome",true}};
        generic.eligible={"0","1","2","3"};generic.effects.clear();
        int source_index=0,source_data=0;
        tq::Definition effect{tq::Kind::story,generic.graph.id,"3","new_original_lead",{},{},"Reply",{"actual_outcome"},{},{},
            {"fixture","fixture","pure_original_info","new_original_lead","0"}};
        effect.story_info=tq::StoryInfo{&source_index,&source_data,{}};
        effect.passive_roots=std::vector<tq::PassiveRoot>{};generic.effects.emplace("3",effect);
        CHECK(sd::registry_source_topic(generic.graph)&&sd::registry_source_frame(generic)&&sd::valid(generic));
        {
            // Cardan's authored first-spoken flag and terminal stock flag
            // are tied to the same deferred physical dialogue choice.
            const auto* rule=stock_shared_turnin::find("zat_b3_stalker_tech_produce_62_end");
            CHECK(rule&&rule->split_flags()&&rule->needs_story_registration());
            auto cardan=generic;int docs=0,secondary_index=0,secondary_data=0;
            const std::string first=rule->gives[0],last=rule->gives[1],topic=rule->topic;
            cardan.graph={topic,"",0,{},{first},{rule->condition},{
                {"0",topic+"_0","Here are the documents",{},{},{},first,{"1"},false,rule->action},
                {"1",topic+"_1","I'll examine them",{},{},{},last,{},false}
            }};
            cardan.eligible={"0","1"};cardan.info_reads={{first,false},{last,false}};
            cardan.bags.host.items={{30,&docs,1.0f}};
            cardan.bags.guest.custody=personal::State{};cardan.bags.guest.custody->money=cardan.bags.guest.money;
            cardan.bags.guest.read_only_custody=true;
            cardan.reviewed={{"",{{"stock_shared_turnin:"+std::to_string(cardan.scope.npc)+":30",true}}}};
            tq::Definition receipt{tq::Kind::story_sequence,topic,"1",first,{},{},"I'll examine them",{},{},{},
                {"fixture","fixture","pure_original_info_sequence",first,"0"}};
            receipt.story_info=effect.story_info;receipt.passive_roots=std::vector<tq::PassiveRoot>{};
            receipt.story_additions={{last,{&secondary_index,&secondary_data,{}}}};
            cardan.effects={{"1",receipt}};
            CHECK(sd::shared_turnin_shape(cardan.graph)&&sd::registry_source_topic(cardan.graph)&&sd::valid(cardan));
            sd::Session turnin;auto offered=turnin.begin(cardan,now);CHECK(offered);
            const auto take=turnin.choose(cardan,offered->token,"0",now);
            CHECK(take&&take->quest&&take->quest->give_info==first&&take->quest->story_additions.front().flag==last&&!take->next);
            auto counterfeit=cardan;counterfeit.graph.nodes.front().info="foreign_flag";CHECK(!sd::shared_turnin_shape(counterfeit.graph)&&!sd::valid(counterfeit));
            counterfeit=cardan;counterfeit.effects["1"].story_additions.clear();CHECK(!sd::valid(counterfeit));
            counterfeit=cardan;counterfeit.effects["1"].story_additions.front().flag="foreign_flag";CHECK(!sd::valid(counterfeit));
            counterfeit=cardan;counterfeit.info_reads[last]=true;CHECK(!sd::valid(counterfeit));
            counterfeit=cardan;counterfeit.effects["0"]=receipt;CHECK(!sd::valid(counterfeit));
            counterfeit=cardan;counterfeit.bags.host.items.clear();CHECK(!sd::valid(counterfeit));
            tq::Gate deferred;
            const tq::Snapshot before{cardan.scope,receipt,cardan.journal,cardan.bags};
            const auto offer=deferred.publish(before,now);CHECK(offer);
            const auto owner=deferred.take(offer->token,before,now);CHECK(owner);
            CHECK(deferred.begin_shared_handoff(*owner,before,cardan.bags.host.items,now));
            CHECK(!deferred.claim_shared_handoff(*owner,cardan.scope,cardan.journal,cardan.bags,cardan.bags.host.items,now));
            auto delivered=cardan.bags;delivered.host.items.clear();++delivered.host.modify_frame;
            CHECK(deferred.claim_shared_handoff(*owner,cardan.scope,cardan.journal,delivered,cardan.bags.host.items,now));
            CHECK(deferred.shared_handoff_ready(*owner)&&!deferred.claim_shared_handoff(*owner,cardan.scope,cardan.journal,delivered,cardan.bags.host.items,now));
        }

        // Original Beard sale and returned twisted artifact: preserve the
        // actual flag-bearing speaker and all authored original flags.
        // Physical object/paid task/wallet verification remains native.
        for(const auto* topic:{"zat_a2_linker_b14_quest_sell_artefact","zat_a2_linker_b14_quest_done"}){
            const auto* rule=stock_shared_turnin::find(topic);CHECK(rule&&rule->twisted()&&rule->paid);
            auto beard=generic;int artifact=0,secondary_index=0,secondary_data=0,third_index=0,third_data=0;
            const bool member=rule->member_receipt();const std::string first=rule->gives[0],id=rule->topic;
            sd::Strings have,lacks;
            for(const auto* flag:rule->have)if(flag)have.emplace_back(flag);
            for(const auto* flag:rule->lacks)if(flag)lacks.emplace_back(flag);
            beard.graph={id,"",0,have,lacks,{rule->condition},{
                {"0",id+"_0","Here is the artifact",{},{},{},member?first:"",{"1"},false,rule->action},
                {"1",id+"_1","Thanks",{},{},{},member?"":first,{},false}
            }};
            if(!member)beard.graph.nodes[1].more_info={rule->gives[1],rule->gives[2]};
            beard.eligible={"0","1"};beard.info_reads.clear();
            for(const auto& flag:have)beard.info_reads[flag]=true;
            for(const auto& flag:lacks)beard.info_reads[flag]=false;
            for(const auto* flag:rule->gives)if(flag)beard.info_reads[flag]=false;
            beard.bags.host.items={{30,&artifact,1.0f}};
            beard.bags.guest.custody=personal::State{};beard.bags.guest.custody->money=beard.bags.guest.money;
            beard.bags.guest.read_only_custody=true;
            beard.reviewed={{"",{{"stock_shared_turnin:"+std::to_string(beard.scope.npc)+":30",true}}}};
            tq::Definition receipt{member?tq::Kind::story:tq::Kind::story_sequence,id,rule->terminal(),first,{},{},
                member?"Here is the artifact":"Thanks",{},{},{},
                {"fixture","fixture",member?"pure_original_info":"pure_original_info_sequence",first,"0"}};
            receipt.story_info=effect.story_info;receipt.passive_roots=std::vector<tq::PassiveRoot>{};
            if(!member)receipt.story_additions={{rule->gives[1],{&secondary_index,&secondary_data,{}}},{rule->gives[2],{&third_index,&third_data,{}}}};
            beard.effects={{rule->terminal(),receipt}};
            CHECK(sd::shared_turnin_shape(beard.graph)&&sd::registry_source_topic(beard.graph)&&sd::valid(beard));
            sd::Session turnin;const auto offered=turnin.begin(beard,now);CHECK(offered);
            const auto take=turnin.choose(beard,offered->token,"0",now);
            CHECK(take&&take->quest&&take->quest->phrase==rule->terminal()&&take->quest->give_info==first&&
                take->quest->story_additions.size()==(member?0u:2u)&&take->npc_reply=="Thanks"&&!take->next);
            auto wrong=beard;wrong.bags.host.items.clear();CHECK(!sd::valid(wrong));
            wrong=beard;wrong.graph.nodes[0].action="unknown_action";CHECK(!sd::shared_turnin_shape(wrong.graph)&&!sd::valid(wrong));
            wrong=beard;wrong.info_reads[first]=true;CHECK(!sd::valid(wrong));
            wrong=beard;wrong.effects.clear();sd::Session unavailable;CHECK(!unavailable.begin(wrong,now));
            tq::Gate deferred;
            const tq::Snapshot before{beard.scope,receipt,beard.journal,beard.bags};
            const auto offer=deferred.publish(before,now);CHECK(offer);
            const auto owner=deferred.take(offer->token,before,now);CHECK(owner);
            CHECK(deferred.begin_shared_handoff(*owner,before,beard.bags.host.items,now));
            CHECK(!deferred.claim_shared_handoff(*owner,beard.scope,beard.journal,beard.bags,beard.bags.host.items,now));
            auto delivered=beard.bags;delivered.host.items.clear();++delivered.host.modify_frame;
            auto minted=delivered;minted.host.money+=3000;
            CHECK(!deferred.claim_shared_handoff(*owner,beard.scope,beard.journal,minted,beard.bags.host.items,now));
            CHECK(deferred.claim_shared_handoff(*owner,beard.scope,beard.journal,delivered,beard.bags.host.items,now));
            CHECK(deferred.shared_handoff_ready(*owner)&&!deferred.claim_shared_handoff(*owner,beard.scope,beard.journal,delivered,beard.bags.host.items,now));
        }

        // One pinned registry topic uses the host's actual level and surge state.
        // Another original condition is read even on an already-masked answer.
        auto conditioned=generic;
        const std::string flag_cb="dialogs_jupiter.jup_b47_actor_can_take_task";
        conditioned.graph.conditions={"dialogs.level_jupiter",flag_cb};
        conditioned.reviewed[""]={{"stock_level_is=jupiter;current=jupiter",true},{"stock_alife_info:"+flag_cb,true}};
        conditioned.info_reads["jup_b6_task_done"]=true;conditioned.info_reads["jup_b6_task_fail"]=false;
        conditioned.graph.nodes[3].conditions={"dialogs.is_surge_not_running"};
        conditioned.reviewed["3"]={{"stock_surge_finished:01",true}};
        conditioned.graph.nodes[4].conditions={"dialogs.not_level_pripyat","dialogs.is_surge_running"};
        conditioned.reviewed["4"]={{"stock_level_not=pripyat;current=jupiter",true},{"stock_surge_running:01",false}};
        CHECK(sd::registry_source_topic(conditioned.graph)&&sd::registry_source_frame(conditioned)&&sd::valid(conditioned));
        // A registered dialogue's original personal-wallet predicate
        // is not actor0's money. It needs the independent finite wallet
        // owner proof; unknown never authorizes an insufficient branch.
        auto wallet_view=conditioned;const std::string wallet_cb="dialogs_zaton.zat_b30_actor_has_200";
        wallet_view.graph.conditions.push_back(wallet_cb);
        wallet_view.reviewed[""].push_back({"stock_actor_wallet:"+wallet_cb,true});
        wallet_view.bags.guest.custody=personal::State{};wallet_view.bags.guest.money=200;
        wallet_view.bags.guest.custody->money=200;wallet_view.bags.guest.read_only_custody=true;
        wallet_view.bags.guest.wallet_settlement=true;
        CHECK(sd::valid(wallet_view));
        auto wrong_wallet=wallet_view;wrong_wallet.bags.guest.money=199;wrong_wallet.bags.guest.custody->money=199;CHECK(!sd::valid(wrong_wallet));
        wrong_wallet=wallet_view;wrong_wallet.bags.guest.wallet_settlement=false;CHECK(!sd::valid(wrong_wallet));
        wrong_wallet=wallet_view;wrong_wallet.reviewed[""].back().shape="stock_actor_wallet:unknown";CHECK(!sd::valid(wrong_wallet));
        auto stale=conditioned;stale.info_reads.erase("jup_b6_task_fail");CHECK(!sd::valid(stale));
        stale=conditioned;stale.info_reads["jup_b6_task_fail"]=true;CHECK(!sd::valid(stale));
        stale=conditioned;stale.reviewed["4"][0].shape="stock_level_not=pripyat;current=zaton";CHECK(!sd::valid(stale));
        stale=conditioned;stale.reviewed["4"][1]={"stock_surge_running:10",true};CHECK(!sd::valid(stale));
        stale=conditioned;stale.reviewed["4"].pop_back();CHECK(!sd::valid(stale));
        stale=conditioned;stale.reviewed["x"]=stale.reviewed["4"];CHECK(!sd::valid(stale));
        stale=conditioned;std::swap(stale.reviewed["4"][0],stale.reviewed["4"][1]);CHECK(!sd::valid(stale));
        stale=conditioned;stale.graph.conditions[0]="unreviewed_script";CHECK(!sd::registry_source_topic(stale.graph));
        // A missing stock story object is not proof of death when the
        // engine's registry/readback is unavailable. Only the exact native
        // review can emit "absent:dead"; ordinary frame consistency also
        // rejects two identities or conflicting life states for one leader.
        namespace story=stock_story_life_condition;
        const std::string living="dialogs.monolith_leader_is_alive",dead="dialogs.monolith_leader_dead_or_hired";
        conditioned.info_reads[std::string(story::freedom)]=false;conditioned.info_reads[std::string(story::duty)]=false;
        conditioned.info_reads[std::string(story::hired)]=false;
        conditioned.graph.nodes[3].conditions.push_back(living);conditioned.reviewed["3"].push_back({"stock_monolith:"+living+":0:23:alive",true});
        conditioned.graph.nodes[4].conditions.push_back(dead);conditioned.reviewed["4"].push_back({"stock_monolith:"+dead+":0:23:alive",false});
        CHECK(sd::valid(conditioned));
        stale=conditioned;stale.reviewed["4"].back()={"stock_monolith:"+dead+":0:24:alive",false};CHECK(!sd::valid(stale));
        stale=conditioned;stale.reviewed["4"].back()={"stock_monolith:"+dead+":0:absent:dead",true};CHECK(!sd::valid(stale));
        stale=conditioned;stale.info_reads[std::string(story::hired)]=true;CHECK(!sd::valid(stale));
        auto wrong=generic;wrong.registry_source.clear();CHECK(!sd::valid(wrong));
        wrong=generic;wrong.registry_source="gameplay\\edited.xml";CHECK(!sd::valid(wrong));
        wrong=generic;wrong.graph.nodes[3].action="unknown.lua";CHECK(!sd::valid(wrong));
        wrong=generic;wrong.info_reads["new_original_lead"]=true;CHECK(!sd::valid(wrong));
        wrong=generic;wrong.effects.at("3").story_info->unlocks={"hidden"};CHECK(!sd::valid(wrong));
        wrong=generic;wrong.effects.clear();
        // An unsupported source effect is retained in the real graph but
        // is not a selectable path. No fabricated successful no-op.
        CHECK(sd::valid(wrong)&&!sd::Session::reachable_topic_root(wrong));
        wrong=generic;wrong.info_reads["earned"]=false;CHECK(!sd::valid(wrong));
        wrong=generic;wrong.eligible.erase("3");CHECK(!sd::valid(wrong));
        wrong=generic;wrong.eligible.insert("4");CHECK(!sd::valid(wrong));
        sd::Session progress;const auto offer=progress.begin_topics({generic},now);CHECK(offer);
        const auto initial=progress.choose(generic,offer->token,generic.graph.id,now);
        CHECK(initial&&initial->next&&!initial->quest&&initial->npc_reply=="Explain");
        const auto choose=progress.choose(generic,initial->next->token,"2",now);
        CHECK(choose&&choose->quest&&choose->quest->give_info=="new_original_lead"&&choose->npc_reply=="Reply"&&!choose->next);
        CHECK(!progress.choose(generic,initial->next->token,"2",now));
        // A stock actor-only terminal flag is a complete utterance,
        // without any NPC alternative. Keep the actual choice and commit
        // receipt but do not synthesize a reply to satisfy the transport.
        auto only=generic;
        only.graph.nodes={{"0","Report","Report",{},{},{},"new_original_lead",{},false}};
        only.eligible={"0"};only.effects.clear();only.info_reads.erase("actual_outcome");
        auto declared=effect;declared.phrase="0";declared.label="Report";declared.have.clear();
        only.effects.emplace("0",declared);
        CHECK(sd::valid(only)&&sd::registry_terminal_member_effect(only,declared,"Report"));
        CHECK(!sd::registry_terminal_member_effect(only,declared,"Not the chosen phrase"));
        CHECK(!sd::registry_terminal_member_effect(generic,effect,"Reply")); // effect is actually from NPC
        sd::Session terminal;const auto choice=terminal.begin_topics({only},now);CHECK(choice&&terminal.selecting_topic());
        const auto committed=terminal.choose(only,choice->token,only.graph.id,now);
        CHECK(committed&&committed->quest&&committed->selected=="Report"&&committed->npc_reply.empty()&&!committed->next&&!committed->resume);
        CHECK(!terminal.choose(only,choice->token,only.graph.id,now)); // exact rejected replay
        // A registered original terminal break_dialog is real native
        // close work, with its exact speaker order and any proved flag.
        auto member_close=only;
        member_close.graph.nodes[0].action="dialogs.break_dialog";
        member_close.effects["0"].close_member_first=true;
        CHECK(tq::registry_source_effect(member_close.effects.at("0"))&&sd::valid(member_close));
        auto close_offer=terminal.begin_topics({member_close},now);CHECK(close_offer);
        auto close_result=terminal.choose(member_close,close_offer->token,member_close.graph.id,now);
        CHECK(close_result&&close_result->quest&&close_result->quest->close_member_first==true&&close_result->npc_reply.empty());
        auto bad_close=member_close;bad_close.effects["0"].close_member_first=false;CHECK(!sd::valid(bad_close));
        bad_close=member_close;bad_close.effects["0"].close_member_first.reset();CHECK(!sd::valid(bad_close));
        bad_close=member_close;bad_close.graph.nodes[0].action.clear();CHECK(!sd::valid(bad_close));
        bad_close=member_close;bad_close.graph.nodes[0].next={"0"};CHECK(!sd::registry_source_topic(bad_close.graph));
        auto passive_close=member_close;
        passive_close.graph.nodes[0].info.clear();passive_close.effects.clear();
        passive_close.passive_closes={{"0",true}};CHECK(sd::valid(passive_close));
        close_offer=terminal.begin_topics({passive_close},now);CHECK(close_offer);
        close_result=terminal.choose(passive_close,close_offer->token,passive_close.graph.id,now);
        CHECK(close_result&&close_result->passive_close==true&&!close_result->quest&&!close_result->next);
        bad_close=passive_close;bad_close.passive_closes["0"]=false;CHECK(!sd::valid(bad_close));
        bad_close=passive_close;bad_close.passive_closes.clear();
        CHECK(sd::valid(bad_close)&&!sd::Session::reachable_topic_root(bad_close)); // unproved native close is not an implicit success
        auto npc_close=generic;
        npc_close.graph.nodes[3].action="dialogs.break_dialog";
        npc_close.effects["3"].close_member_first=false;CHECK(sd::valid(npc_close));
        close_offer=terminal.begin_topics({npc_close},now);CHECK(close_offer);
        close_result=terminal.choose(npc_close,close_offer->token,npc_close.graph.id,now);CHECK(close_result&&close_result->next);
        close_result=terminal.choose(npc_close,close_result->next->token,"2",now);
        CHECK(close_result&&close_result->quest&&close_result->quest->close_member_first==false&&close_result->npc_reply=="Reply");
        // Original literal positive Lua credits use the actual individual
        // wallet plus complete shared stock info receipt, never actor zero.
        auto credit=only;credit.graph.nodes[0].action="dialogs_zaton.zat_b14_bar_transfer_money";
        credit.bags.guest.custody=personal::State{};credit.bags.guest.custody->money=credit.bags.guest.money;
        credit.bags.guest.read_only_custody=true;credit.bags.guest.wallet_settlement=true;
        auto cash=declared;cash.reward=tq::MintReward{credit.graph.nodes[0].action,1000,false,false,true};credit.effects["0"]=cash;
        CHECK(tq::registry_cash_credit(cash)&&sd::valid(credit));
        auto credit_offer=terminal.begin_topics({credit},now);CHECK(credit_offer);
        auto credit_choice=terminal.choose(credit,credit_offer->token,credit.graph.id,now);
        CHECK(credit_choice&&credit_choice->quest&&credit_choice->quest->reward==cash.reward&&!credit_choice->next);
        tq::Gate cash_gate;
        const tq::Snapshot receipt{credit.scope,cash,credit.journal,credit.bags};
        const auto cash_offer=cash_gate.publish(receipt,now);CHECK(cash_offer);
        const auto cash_take=cash_gate.take(cash_offer->token,receipt,now);CHECK(cash_take);
        CHECK(!cash_gate.claim_reward(*cash_take,credit.scope,credit.journal,credit.bags));
        CHECK(cash_gate.prepare_progress(*cash_take,{"earned"}));
        CHECK(cash_gate.confirm_progress(*cash_take,credit.scope,credit.journal,credit.bags,{"earned","new_original_lead"}));
        CHECK(cash_gate.claim_reward(*cash_take,credit.scope,credit.journal,credit.bags)==cash.reward);
        CHECK(!cash_gate.claim_reward(*cash_take,credit.scope,credit.journal,credit.bags));
        auto cash_after=tq::projected_bags(cash,credit.scope,credit.bags);CHECK(cash_after);
        CHECK(cash_after->guest.money==credit.bags.guest.money+1000&&cash_after->host==credit.bags.host);
        CHECK(cash_gate.finish(*cash_take,credit.scope,credit.journal,*cash_after));
        auto wrong_credit=credit;wrong_credit.effects["0"].reward->amount=1001;CHECK(!sd::valid(wrong_credit));
        wrong_credit=credit;wrong_credit.effects["0"].reward->stock_member_first=false;CHECK(!sd::valid(wrong_credit));
        wrong_credit=credit;wrong_credit.bags.guest.wallet_settlement=false;CHECK(!sd::valid(wrong_credit));
        wrong_credit=credit;wrong_credit.graph.nodes[0].action="dialogs_jupiter.jup_a10_actor_give_outfit_money";CHECK(!sd::registry_source_topic(wrong_credit.graph));
        wrong_credit=credit;wrong_credit.effects.clear();CHECK(sd::valid(wrong_credit)&&!sd::Session::reachable_topic_root(wrong_credit));
        // Original ordered XML groups remain complete transactions even
        // for actor-only closing choices. No received flag is omitted or
        // replayed; a removal must have its exact previously held witness.
        auto sequence=only;sequence.graph.nodes[0].more_info={"second_original","third_original"};
        sequence.info_reads["second_original"]=false;sequence.info_reads["third_original"]=false;
        auto grouped=declared;grouped.kind=tq::Kind::story_sequence;grouped.source_identity[2]="pure_original_info_sequence";
        int second_index=0,second_data=0,third_index=0,third_data=0,old_index=0,old_data=0;
        grouped.story_additions={{"second_original",{&second_index,&second_data,{}}},
                                 {"third_original",{&third_index,&third_data,{}}}};
        sequence.effects["0"]=grouped;
        CHECK(tq::registry_source_effect(grouped)&&!tq::registry_pure_effect(grouped)&&sd::valid(sequence));
        CHECK(sd::registry_terminal_member_effect(sequence,grouped,"Report"));
        auto bad_group=sequence;std::swap(bad_group.graph.nodes[0].more_info[0],bad_group.graph.nodes[0].more_info[1]);
        CHECK(!sd::valid(bad_group));
        bad_group=sequence;bad_group.effects["0"].story_additions.pop_back();CHECK(!sd::valid(bad_group));
        bad_group=sequence;bad_group.effects["0"].story_additions[1].source.unlocks={"hidden_unlock"};CHECK(!sd::valid(bad_group));
        bad_group=sequence;bad_group.info_reads["second_original"]=true;CHECK(!sd::valid(bad_group));
        auto replace=sequence;replace.graph.nodes[0].disable="old_original";replace.info_reads["old_original"]=true;
        grouped.kind=tq::Kind::story_replace;grouped.source_identity[2]="pure_original_info_replace";
        grouped.replacement=tq::StoryRemoval{"old_original",{&old_index,&old_data,{}}};replace.effects["0"]=grouped;
        CHECK(sd::valid(replace)&&sd::registry_terminal_member_effect(replace,grouped,"Report"));
        const std::set<std::string> before_group{"earned","old_original"},after_group{"earned","new_original_lead","second_original","third_original"};
        CHECK(tq::progress_delta(grouped,before_group,after_group));
        auto unfinished=after_group;unfinished.insert("old_original");CHECK(!tq::progress_delta(grouped,before_group,unfinished));
        bad_group=replace;bad_group.info_reads["old_original"]=false;CHECK(!sd::valid(bad_group));
        bad_group=replace;bad_group.effects["0"].replacement->source.unlocks={"hidden_unlock"};CHECK(!sd::valid(bad_group));
        bad_group=replace;bad_group.effects["0"].replacement->flag="a_different_flag";CHECK(!sd::valid(bad_group));
        const auto group_offer=terminal.begin_topics({replace},now);CHECK(group_offer);
        const auto group_result=terminal.choose(replace,group_offer->token,replace.graph.id,now);
        CHECK(group_result&&group_result->quest&&group_result->quest->story_additions==grouped.story_additions&&
              group_result->quest->replacement==grouped.replacement&&group_result->npc_reply.empty());
        auto remove=only;remove.graph.nodes[0].info.clear();remove.graph.nodes[0].disable="old_original";
        remove.info_reads["old_original"]=true;auto removal=declared;removal.kind=tq::Kind::story_disable;
        removal.give_info="old_original";removal.source_identity[2]="pure_original_info_disable";removal.source_identity[3]="old_original";
        removal.story_info=tq::StoryInfo{&old_index,&old_data,{}};remove.effects["0"]=removal;
        CHECK(sd::valid(remove)&&sd::registry_terminal_member_effect(remove,removal,"Report"));
        CHECK(tq::progress_delta(removal,before_group,{"earned"})&&!tq::progress_before(removal,{"earned"}));
        // A missing stock effect on one branch must not erase a separate
        // original question with a real independently proved effect.
        auto mixed_source=generic;mixed_source.graph.nodes[1].next.push_back("5");
        mixed_source.graph.nodes.push_back({"5","Other question","Other question",{},{},{},"",{"6"},false});
        mixed_source.graph.nodes.push_back({"6","Other answer","Other answer",{},{},{},"second_original_lead",{},false});
        int extra_index=0,extra_data=0;
        auto extra=effect;extra.phrase="6";extra.give_info="second_original_lead";
        extra.label="Other answer";extra.have.clear();extra.source_identity[3]=extra.give_info;
        extra.story_info=tq::StoryInfo{&extra_index,&extra_data,{}};
        mixed_source.effects.clear();mixed_source.effects.emplace("6",extra);
        mixed_source.info_reads.erase("new_original_lead");mixed_source.info_reads["second_original_lead"]=false;
        mixed_source.eligible.insert("5");mixed_source.eligible.insert("6");
        CHECK(sd::valid(mixed_source)&&sd::Session::reachable_topic_root(mixed_source));
        sd::Session independent;auto mixed_offer=independent.begin_topics({mixed_source},now);CHECK(mixed_offer);
        auto mixed_reply=independent.choose(mixed_source,mixed_offer->token,mixed_source.graph.id,now);
        CHECK(mixed_reply&&mixed_reply->next&&mixed_reply->next->options.size()==1&&mixed_reply->next->options.front().id=="5");
        CHECK(!independent.choose(mixed_source,mixed_reply->next->token,"2",now));
        const auto selected_extra=independent.choose(mixed_source,mixed_reply->next->token,"5",now);
        CHECK(selected_extra&&selected_extra->quest&&selected_extra->quest->give_info=="second_original_lead");
        auto no_answer=mixed_source;no_answer.graph.nodes[4].lacks.clear();no_answer.graph.nodes[4].have={"other_unreceived"};
        no_answer.info_reads["actual_outcome"]=false;no_answer.info_reads["other_unreceived"]=false;no_answer.eligible.erase("3");
        CHECK(sd::valid(no_answer));mixed_offer=independent.begin_topics({no_answer},now);CHECK(mixed_offer);
        mixed_reply=independent.choose(no_answer,mixed_offer->token,no_answer.graph.id,now);
        CHECK(mixed_reply&&mixed_reply->next&&mixed_reply->next->options.size()==1&&mixed_reply->next->options.front().id=="5");
        independent.clear();
        auto two_answers=mixed_source;two_answers.graph.nodes[4].lacks.clear();two_answers.eligible.insert("4");
        // Neither the missing grant nor a different simultaneous original
        // reply may be chosen while that branch is ambiguous.
        CHECK(sd::valid(two_answers));mixed_offer=independent.begin_topics({two_answers},now);CHECK(mixed_offer);
        mixed_reply=independent.choose(two_answers,mixed_offer->token,two_answers.graph.id,now);
        CHECK(mixed_reply&&mixed_reply->next&&mixed_reply->next->options.size()==1&&mixed_reply->next->options.front().id=="5");
        independent.clear();
        auto flavor=mixed_source;flavor.graph.nodes[2].next={"3","4"};
        flavor.graph.nodes[3].info.clear();flavor.graph.nodes[3].have.clear();flavor.graph.nodes[4].info.clear();flavor.graph.nodes[4].lacks.clear();
        flavor.eligible.insert("4");CHECK(sd::valid(flavor));mixed_offer=independent.begin_topics({flavor},now);CHECK(mixed_offer);
        mixed_reply=independent.choose(flavor,mixed_offer->token,flavor.graph.id,now);
        CHECK(mixed_reply&&mixed_reply->next&&mixed_reply->next->options.size()==2);
        const auto flavor_reply=independent.choose(flavor,mixed_reply->next->token,"2",now);
        CHECK(flavor_reply&&!flavor_reply->quest&&flavor_reply->npc_reply=="Reply");
        // A registered original forward dialogue can write a genuine
        // source-ordered intermediate list and a later NPC's flag before
        // the final answer. The first grant consumes the original topic
        // lack condition; only this exact live continuation can keep it.
        auto forward=generic;
        forward.graph={"registered_forward_story","",0,{"earned"},{"opened"},{},{
            {"0","Begin","Begin",{},{},{},"opened",{"1"},false,"","",{"part_two"}},
            {"1","Intro","Intro",{},{},{},"",{"2"},false},
            {"2","Continue","Continue",{},{},{},"",{"3"},false},
            {"3","Details","Details",{},{},{},"second_stage",{"4"},false},
            {"4","Finish","Finish",{"second_stage"},{},{},"final_original",{"5"},false},
            {"5","Thanks","Thanks",{},{},{},"",{},false}}};
        forward.eligible={"0","1","2","3","5"};
        forward.info_reads={{"earned",true},{"opened",false},{"part_two",false},{"second_stage",false},{"final_original",false}};
        int forward_index=0,forward_data=0,second_stage_index=0,second_stage_data=0,final_index=0,final_data=0;
        const auto definition=[&](const char* phrase,const void* index,const void* data){
            auto d=declared;const auto* n=forward.graph.get(phrase);
            d.dialogue=forward.graph.id;d.phrase=n->id;d.label=n->label;d.give_info=n->info;d.have=n->have;d.lacks=n->lacks;
            d.source_identity={"fixture","fixture","pure_original_info",d.give_info,"0"};
            d.story_info=tq::StoryInfo{index,data,{}};return d;
        };
        auto initial_list=definition("0",&forward_index,&forward_data);
        initial_list.kind=tq::Kind::story_sequence;initial_list.source_identity[2]="pure_original_info_sequence";
        initial_list.story_additions={{"part_two",{&second_index,&second_data,{}}}};
        const auto npc_stage=definition("3",&second_stage_index,&second_stage_data);
        const auto terminal_stage=definition("4",&final_index,&final_data);
        forward.effects={{"0",initial_list},{"3",npc_stage}};
        CHECK(sd::valid(forward)&&sd::registry_staged_effect(forward,initial_list)&&sd::registry_staged_effect(forward,npc_stage));
        CHECK(!sd::registry_staged_effect(forward,terminal_stage));
        sd::Session staged_visit;const auto started=staged_visit.begin_topics({forward},now);CHECK(started);
        auto stage=staged_visit.choose(forward,started->token,forward.graph.id,now);
        CHECK(stage&&stage->quest&&stage->resume&&stage->quest->give_info=="opened"&&stage->npc_reply=="Intro"&&!stage->next);
        auto after_first=forward;
        after_first.info_reads["opened"]=true;after_first.info_reads["part_two"]=true;after_first.resumed_gives={"opened","part_two"};
        after_first.effects.erase("0");
        CHECK(sd::valid(after_first)&&!staged_visit.begin(after_first,now)); // never a new initial offer
        auto incomplete=after_first;incomplete.resumed_gives.erase("part_two");
        CHECK(!sd::valid(incomplete)&&!staged_visit.resume(forward,incomplete,*stage->resume,now));
        auto wrong_source=after_first;wrong_source.registry_source="gameplay\\dialogs_jupiter.xml";
        CHECK(!staged_visit.resume(forward,wrong_source,*stage->resume,now));
        auto forged_transition=*stage->resume;forged_transition.successors={"4"};
        CHECK(!staged_visit.resume(forward,after_first,forged_transition,now));
        auto next=staged_visit.resume(forward,after_first,*stage->resume,now);
        CHECK(next&&next->options.size()==1&&next->options.front().id=="2"&&next->token!=started->token);
        CHECK(!staged_visit.choose(after_first,started->token,"2",now));
        stage=staged_visit.choose(after_first,next->token,"2",now);
        CHECK(stage&&stage->quest&&stage->resume&&stage->quest->give_info=="second_stage"&&stage->npc_reply=="Details");
        auto after_second=after_first;after_second.info_reads["second_stage"]=true;after_second.resumed_gives.insert("second_stage");
        after_second.effects.erase("3");after_second.effects.emplace("4",terminal_stage);after_second.eligible.insert("4");
        CHECK(sd::valid(after_second));
        next=staged_visit.resume(after_first,after_second,*stage->resume,now);
        CHECK(next&&next->options.size()==1&&next->options.front().id=="4");
        const auto finished=staged_visit.choose(after_second,next->token,"4",now);
        CHECK(finished&&finished->quest&&finished->quest->give_info=="final_original"&&finished->npc_reply=="Thanks"&&!finished->resume&&!staged_visit.active());
        CHECK(!staged_visit.resume(after_first,after_second,*stage->resume,now));
        sd::Graph greeting{"unlisted_native_greeting","",0,{},{},{},{
            {"0","","",{},{},{},"",{"1"},false},
            {"1","","",{},{},{},"",{"2"},false},
            {"2","Greeting","Greeting",{},{},{},"",{},false}
        }};
        greeting.generic_npc_opening=true;
        const auto speakers=sd::roles(greeting);CHECK(speakers&&!speakers->at("2"));
        greeting.nodes[2].info="would_mutate";CHECK(!sd::roles(greeting));
    }
    // A managed guest may ask a real side-quest question without inventing
    // a task transaction. Lost eligibility cancels an already displayed row.
    {
        auto inquiry=f;inquiry.scope.managed=tq::ManagedVisit{1,2,3,&body};
        inquiry.graph={"inquiry","",0,{"begun"},{"finished"},{},{
            {"0","inquiry_0","Question",{}, {}, {}, "",{"1"},false},
            {"1","inquiry_1","Answer",{}, {}, {}, "",{"2","3"},false},
            {"2","inquiry_2","More",{}, {}, {}, "",{"4"},false},
            {"3","inquiry_3","Leave",{}, {}, {}, "",{},false},
            {"4","inquiry_4","More information",{}, {}, {}, "",{},false}}};
        inquiry.effects.clear();inquiry.info_reads={{"begun",true},{"finished",false}};
        const auto sides=sd::roles(inquiry.graph);CHECK(sides);
        CHECK(sd::valid(inquiry)&&sd::passive_story_inquiry(inquiry,*sides));auto op=s.begin(inquiry,now);CHECK(op);
        auto mid=s.choose(inquiry,op->token,"0",now);
        CHECK(mid&&mid->npc_reply=="Answer"&&mid->next&&mid->next->options.size()==2&&!mid->quest);
        auto close=s.choose(inquiry,mid->next->token,"2",now);
        CHECK(close&&close->npc_reply=="More information"&&!close->quest&&!close->next&&!s.active());
        op=s.begin(inquiry,now);CHECK(op);
        auto stale=inquiry;stale.info_reads["finished"]=true;
        CHECK(!sd::passive_story_inquiry(stale,*sides)&&!s.choose(stale,op->token,"0",now)&&!s.active());
        auto bad=inquiry;bad.graph.nodes.back().action="quest.unsupported";
        CHECK(!sd::passive_story_inquiry(bad,*sides));
        bad=inquiry;bad.graph.nodes.back().info="reward";CHECK(!sd::passive_story_inquiry(bad,*sides));
        bad=inquiry;bad.graph.nodes.front().next.push_back("4");CHECK(!sd::passive_story_inquiry(bad,*sides));
        bad=inquiry;bad.scope.managed.reset();CHECK(!sd::passive_story_inquiry(bad,*sides));
    }
    // A stock passive member/NPC dummy pair loops to the same original
    // options without an extra click, fabricated speech or replayed effects.
    {
        auto hub=f;hub.effects.clear();hub.graph.id="passive_menu";
        hub.graph.nodes={
            {"0","Topic","Topic",{}, {}, {}, "",{"a"},false},
            {"a","Greeting","Greeting",{}, {}, {}, "",{"b"},false},
            {"b","","",{}, {}, {}, "",{"c"},false},
            {"c","","",{}, {}, {}, "",{"d","e"},false},
            {"d","Ask","Ask",{}, {}, {}, "",{"f"},false},
            {"e","Leave","Leave",{}, {}, {}, "",{},true},
            {"f","Reply","Reply",{}, {}, {}, "",{"b"},false}};
        hub.eligible={"0","a","b","c","d","e","f"};
        CHECK(sd::valid(hub));
        auto h=s.begin(hub,now);CHECK(h);
        auto pick=s.choose(hub,h->token,"0",now);
        CHECK(pick&&pick->selected=="Topic"&&pick->npc_reply=="Greeting"&&!pick->quest&&pick->next);
        CHECK(pick->next->options.size()==2&&pick->next->options[0].id=="d"&&pick->next->options[1].id=="e");
        const auto initial=pick->next->token;
        CHECK(!s.choose(hub,initial,"b",now)&&!s.choose(hub,initial,"c",now));
        for(unsigned n=0;n<3;++n){
            pick=s.choose(hub,pick->next->token,"d",now);
            CHECK(pick&&pick->selected=="Ask"&&pick->npc_reply=="Reply"&&!pick->quest&&pick->next);
            CHECK(!s.choose(hub,initial,"d",now));
        }
        pick=s.choose(hub,pick->next->token,"e",now);
        CHECK(pick&&pick->selected=="Leave"&&pick->npc_reply.empty()&&!pick->next&&!pick->quest&&!s.active());
        auto bad=hub;bad.graph.nodes[2].info="hidden";CHECK(!sd::valid(bad));
        bad=hub;bad.graph.nodes[4].action="mod.unknown";CHECK(!sd::valid(bad));
        bad=hub;bad.graph.nodes[1].next.push_back("d");CHECK(!sd::valid(bad));
        bad=hub;bad.graph.nodes[5].next={"f"};bad.graph.nodes[5].finalizer=false;CHECK(!sd::valid(bad)); // no exit
        bad=hub;bad.graph.nodes[6].next={"d"};CHECK(!sd::valid(bad)); // loop bypasses the proven connector
        bad=hub;bad.graph.nodes[2].label="?";CHECK(!sd::valid(bad));
        bad=hub;bad.eligible.erase("b");CHECK(!sd::valid(bad));
        h=s.begin(hub,now);CHECK(h);bad=hub;std::reverse(bad.graph.nodes[3].next.begin(),bad.graph.nodes[3].next.end());
        CHECK(sd::valid(bad)&&!s.choose(bad,h->token,"0",now)&&!s.active());
    }
    {
        auto npc_close=f;npc_close.scope.managed=tq::ManagedVisit{1,2,3,&body};
        npc_close.graph.nodes[4].action="dialogs.break_dialog";npc_close.effects.at("4").close_member_first=false;
        CHECK(sd::valid(npc_close));auto op=s.begin(npc_close,now);CHECK(op);
        auto mid=s.choose(npc_close,op->token,"0",now);CHECK(mid&&mid->next);
        auto end=s.choose(npc_close,mid->next->token,"2",now);
        CHECK(end&&end->quest&&end->quest->close_member_first==false&&end->npc_reply=="Thank you"&&!s.active());
        auto member_close=npc_close;member_close.graph.nodes[2].next.clear();member_close.graph.nodes[2].info="accept_info";
        member_close.graph.nodes[2].action="dialogs.break_dialog";member_close.graph.nodes.pop_back();member_close.eligible.erase("4");
        auto personal=grant;personal.phrase="2";personal.label="Yes";personal.close_member_first=true;member_close.effects={{"2",personal}};
        CHECK(sd::valid(member_close));op=s.begin(member_close,now);CHECK(op);
        mid=s.choose(member_close,op->token,"0",now);CHECK(mid&&mid->next);
        end=s.choose(member_close,mid->next->token,"2",now);
        CHECK(end&&end->quest&&end->quest->close_member_first==true&&!s.active());
        auto bad=npc_close;bad.scope.managed.reset();CHECK(!sd::valid(bad));
        bad=npc_close;bad.effects.at("4").close_member_first=true;CHECK(!sd::valid(bad));
        bad=npc_close;bad.graph.nodes[4].action="extra_reward";CHECK(!sd::valid(bad));
        bad=npc_close;bad.graph.nodes[4].more_info={"another"};CHECK(!sd::valid(bad));
    }
    {
        auto passive_terminal=f;passive_terminal.scope.managed=tq::ManagedVisit{1,2,3,&body};
        passive_terminal.effects.clear();passive_terminal.graph.nodes[4].info.clear();
        passive_terminal.graph.nodes[4].action="dialogs.break_dialog";
        passive_terminal.passive_closes={{"4",false}};
        CHECK(sd::valid(passive_terminal));auto op=s.begin(passive_terminal,now);CHECK(op);
        auto mid=s.choose(passive_terminal,op->token,"0",now);CHECK(mid&&mid->next);
        auto end=s.choose(passive_terminal,mid->next->token,"2",now);
        CHECK(end&&end->passive_close==false&&!end->quest&&!end->next&&!s.active());
        CHECK(!s.choose(passive_terminal,mid->next->token,"2",now)); // consumed exactly once
        auto bad=passive_terminal;bad.passive_closes.at("4")=true;CHECK(!sd::valid(bad));
        bad=passive_terminal;bad.graph.nodes[4].info="extra_flag";CHECK(!sd::valid(bad));
        bad=passive_terminal;bad.scope.managed.reset();CHECK(!sd::valid(bad));
        bad=passive_terminal;bad.passive_closes.clear();op=s.begin(bad,now);CHECK(op);
        mid=s.choose(bad,op->token,"0",now);CHECK(mid&&mid->next&&mid->next->options.size()==1&&mid->next->options.front().id=="3");s.clear();
        auto member=passive_terminal;member.graph.nodes[2].next.clear();member.graph.nodes.pop_back();member.eligible.erase("4");
        member.graph.nodes[2].action="dialogs.break_dialog";member.passive_closes={{"2",true}};
        CHECK(sd::valid(member));op=s.begin(member,now);CHECK(op);
        mid=s.choose(member,op->token,"0",now);CHECK(mid&&mid->next);
        end=s.choose(member,mid->next->token,"2",now);
        CHECK(end&&end->passive_close==true&&!end->quest&&!end->next&&!s.active());
        // A root-only original close is still a real selectable utterance.
        member.graph.nodes.resize(1);member.graph.nodes.front().next.clear();member.graph.nodes.front().action="dialogs.break_dialog";
        member.eligible={"0"};member.passive_closes={{"0",true}};
        CHECK(sd::valid(member));op=s.begin(member,now);CHECK(op);
        end=s.choose(member,op->token,"0",now);CHECK(end&&end->passive_close==true&&!end->quest&&!s.active());
    }
    {
        auto npc_level=f;npc_level.graph.nodes[1].conditions={"dialogs.level_zaton"};
        npc_level.reviewed={{"1",{{"stock_level_is=zaton;current=zaton",true}}}};
        CHECK(sd::valid(npc_level));auto op=s.begin(npc_level,now);CHECK(op);
        auto different=npc_level;different.reviewed.at("1").front().shape="stock_level_is=zaton;current=jupiter";
        CHECK(!s.choose(different,op->token,"0",now)&&!s.active());
        op=s.begin(npc_level,now);CHECK(op);
        auto step=s.choose(npc_level,op->token,"0",now);CHECK(step&&step->next);s.clear();
        // NPC-side inventory/currency/private-state callback is never
        // evaluated as the managed member, even if it has a valid shape.
        auto bad=npc_level;bad.graph.nodes[1].conditions={"stock_fixture.has_supply"};CHECK(!sd::valid(bad));
        bad=npc_level;bad.graph.nodes[1].conditions.push_back("stock_fixture.has_supply");
        bad.reviewed.at("1").push_back({"medkit",true});CHECK(!sd::valid(bad));
    }
    {
        // Original world-phase conditions are allowed on either speaker
        // but a changed actual manager observation invalidates the visit.
        auto npc_surge=f;npc_surge.graph.nodes[1].conditions={"dialogs.is_surge_not_running"};
        npc_surge.reviewed={{"1",{{"stock_surge_finished:01",true}}}};
        CHECK(sd::valid(npc_surge));auto op=s.begin(npc_surge,now);CHECK(op);
        auto active=npc_surge;active.reviewed.at("1").front()={"stock_surge_finished:10",false};active.eligible.erase("1");
        CHECK(sd::valid(active)&&!s.choose(active,op->token,"0",now)&&!s.active());
        CHECK(!s.begin(active,now));
        op=s.begin(npc_surge,now);CHECK(op);
        auto step=s.choose(npc_surge,op->token,"0",now);CHECK(step&&step->next);s.clear();
        // NPC-private methods cannot leak through the speaker-independent
        // predicate exception, even alongside a genuine surge predicate.
        auto bad=npc_surge;bad.graph.nodes[1].conditions.push_back("stock_fixture.has_supply");
        bad.reviewed.at("1").push_back({"medkit",true});CHECK(!sd::valid(bad));
    }
    {
        namespace sa=stock_alife_condition;
        // Real original Jupiter scientist products gate: completed OR failed,
        // never both. A different guest cannot keep a stale world choice.
        const auto* rule=sa::find("dialogs_jupiter.jup_b47_actor_can_take_task");
        CHECK(rule);
        const auto original_products_condition=[&](sd::Frame& frame,const sd::InfoFlags& flags){
            frame.info_reads.clear();
            const auto value=sa::evaluate(*rule,[&](std::string_view id){
                return sd::info_predicate(flags,frame.info_reads,std::string(id),true);
            });
            if(value)frame.reviewed[""]={{"stock_alife_info:dialogs_jupiter.jup_b47_actor_can_take_task",*value}};
            return value;
        };
        auto products=f;products.graph.conditions={std::string(rule->callback)};
        CHECK(original_products_condition(products,{"jup_b6_task_done"})==true&&products.info_reads.size()==2);
        CHECK(sd::valid(products));auto op=s.begin(products,now);CHECK(op);
        auto original_products_recheck=products;
        CHECK(original_products_condition(original_products_recheck,{"jup_b6_task_fail"})==true);
        CHECK(!s.choose(original_products_recheck,op->token,"0",now)&&!s.active()); // same result, different world flags
        CHECK(original_products_condition(products,{"jup_b6_task_done","jup_b6_task_fail"})==false);
        CHECK(original_products_condition(products,{})==false);
        // Original scientist hiring is exactly the disjunction of its two
        // actual pending tasks, and every canonical input is always read.
        const auto* employment=sa::find("dialogs_jupiter.jup_b47_employ_squad");
        const auto* sokolov=sa::find("dialogs_pripyat.pri_a17_sokolov_is_not_at_base");
        const auto* owl=sa::find("dialogs_zaton.zat_b30_owl_can_say_about_heli");
        CHECK(employment&&sokolov&&owl);
        const auto mask=[&](const sa::Rule& r,unsigned bits){return sa::evaluate(r,[&](std::string_view flag)->std::optional<bool>{
            for(unsigned n=0;n<r.count;++n)if(flag==r.flags[n])return (bits&(1u<<n))!=0;return {};});};
        for(unsigned bits=0;bits<16;++bits)CHECK(mask(*employment,bits)==bool(((bits&1)&&!(bits&2))||((bits&4)&&!(bits&8))));
        for(unsigned bits=0;bits<4;++bits)CHECK(mask(*sokolov,bits)==(bits==3));
        for(unsigned bits=0;bits<64;++bits)CHECK(mask(*owl,bits)==bool((!(bits&1)&&!(bits&8))||(!(bits&2)&&!(bits&16))||(!(bits&4)&&!(bits&32))));
        // Every supported rule reads its complete fixed flag set. An
        // unavailable later flag refuses even an otherwise permitted branch.
        for(const auto& item:sa::rules){
            unsigned reads=0;
            CHECK(!sa::evaluate(item,[&](std::string_view)->std::optional<bool>{
                return ++reads==item.count?std::nullopt:std::optional<bool>(true);
            }));
            CHECK(reads==item.count);
        }
        auto npc=f;npc.graph.nodes[1].conditions={std::string(rule->callback)};
        npc.reviewed={{"1",{{"stock_alife_info:"+std::string(rule->callback),true}}}};
        CHECK(sd::valid(npc));
        npc.graph.nodes[1].conditions.push_back("stock_fixture.has_supply");CHECK(!sd::valid(npc));
        CHECK(!sa::find("dialogs_jupiter.unknown"));
    }
    // A real local observer-control Lease provides the live lifetime
    // witness. Throw after the actual provider produced its immutable
    // final result but before the exact deferred ordinal was consumed.
    namespace nd=native_guest_dialogue;namespace nr=native_guest_role;
    const bootstrap::Token receipt_token{44,71,2,7};
    const Profile receipt_profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"final-quest-receipt"),wire_version};
    const auto receipt_level=campaign_level_id(receipt_profile.adapter);
    const observer_control::Scope receipt_scope{&client,&body,&story,71,7,receipt_level};
    lifetime::Owner receipt_socket;
    const bootstrap::Offer receipt_offer{receipt_token,receipt_profile,{71,receipt_level,821,45000,1},0,0,123,{700,414},bootstrap::Basis::live_after_save};
    observer_control::Links receipt_links{};receipt_links.world=7;receipt_links.size=1;
    receipt_links.members[0]={receipt_offer,receipt_socket.mark(),7};
    struct ReceiptBody{};observer_control::Book<ReceiptBody> receipt_lease_book,replacement_book;
    const auto make_receipt_body=[](const auto&){return std::make_unique<ReceiptBody>();};
    CHECK(receipt_lease_book.sync(receipt_scope,receipt_links,make_receipt_body)==1);
    CHECK(replacement_book.sync(receipt_scope,receipt_links,make_receipt_body)==1);
    const auto receipt_lease=receipt_lease_book.lease(receipt_token),replacement_receipt_lease=replacement_book.lease(receipt_token);
    CHECK(receipt_lease&&replacement_receipt_lease&&receipt_lease->alive()&&!receipt_lease->same_lifetime(*replacement_receipt_lease));
    const nr::Frame receipt_ack{nr::Op::acknowledge,{receipt_token,5,7,9,10,{11,12,13,{14,15}}},16,{17,18}};
    const nd::Request original_receipt_request{receipt_ack,nd::Verb::choose,11,101,0};
    const std::optional<nd::Outcome> immutable_final{nd::Outcome{nd::Status::committed,{51,61,71,"Guide"},0,{},"Yes","Thank you"}};
    const auto initial_final=*immutable_final;
    unsigned retained_checks=0,send_attempts=0;
    const auto retained=[&](const observer_control::Lease& current,const nd::Request& request){
        ++retained_checks;return receipt_lease->same_lifetime(current)&&nd::same_request(request,original_receipt_request);
    };
    auto failed_send=[&](){try{++send_attempts;throw std::bad_alloc();}
        catch(...){return sd::retry_final_receipt(*receipt_lease,*receipt_lease,original_receipt_request,immutable_final,retained);}};
    CHECK(failed_send()&&send_attempts==1&&retained_checks==1&&*immutable_final==initial_final);
    CHECK(sd::retry_final_receipt(*receipt_lease,*receipt_lease,original_receipt_request,immutable_final,retained)); // receipt only
    auto wrong_receipt_request=original_receipt_request;++wrong_receipt_request.ordinal;
    CHECK(!sd::retry_final_receipt(*receipt_lease,*receipt_lease,wrong_receipt_request,immutable_final,retained));
    const auto checks_before=retained_checks;
    wrong_receipt_request=original_receipt_request;++wrong_receipt_request.ack.scope.token.serial;
    CHECK(!sd::retry_final_receipt(*receipt_lease,*receipt_lease,wrong_receipt_request,immutable_final,retained));
    CHECK(!sd::retry_final_receipt(*receipt_lease,*replacement_receipt_lease,original_receipt_request,immutable_final,retained));
    CHECK(!sd::retry_final_receipt(*receipt_lease,*receipt_lease,original_receipt_request,std::nullopt,retained));
    auto malformed_final=immutable_final;malformed_final->status=nd::Status::pending;
    CHECK(!sd::retry_final_receipt(*receipt_lease,*receipt_lease,original_receipt_request,malformed_final,retained));
    CHECK(retained_checks==checks_before); // do not even consult another lifetime or unfinished receipt
    CHECK(!sd::retry_final_receipt(*receipt_lease,*receipt_lease,original_receipt_request,immutable_final,
        [](const auto&,const auto&)->bool{throw std::bad_alloc();})); // guard itself cannot throw
    const std::optional<nd::Outcome> recovery_final{nd::Outcome{nd::Status::recovery,{},{},{},{},{}}};
    CHECK(sd::retry_final_receipt(*receipt_lease,*receipt_lease,original_receipt_request,recovery_final,retained));
    receipt_lease_book.clear();CHECK(!receipt_lease->alive());
    CHECK(!sd::retry_final_receipt(*receipt_lease,*receipt_lease,original_receipt_request,immutable_final,retained));
    {
        // Three independent real local control leases, with different
        // native contact/body/owner witnesses and one canonical journal.
        observer_control::Book<ReceiptBody> party_book;
        observer_control::Links links{};links.world=7;links.size=3;
        std::array<lifetime::Owner,3> sockets,actors,owners;
        std::array<int,3> targets{},bodies{},clients{},inventories{};
        std::array<sd::Frame,3> frames;
        std::array<sd::Session*,3> visits{};
        std::array<std::uint64_t,3> tokens{};
        sd::PartySessions party;
        for(std::size_t i=0;i<links.size;++i){
            auto next=receipt_offer;next.token.peer=2+i;next.token.serial=7+i;
            links.members[i]={next,sockets[i].mark(),7};
        }
        CHECK(party_book.sync(receipt_scope,links,make_receipt_body)==3);
        for(std::size_t i=0;i<links.size;++i){
            const auto admitted=party_book.lease(links.members[i].offer.token);CHECK(admitted);
            frames[i]=f;auto& sc=frames[i].scope;
            sc.context.epoch=71;sc.context.level=receipt_level;sc.context.generation=7;
            frames[i].journal.context=sc.context;sc.peer=admitted->peer();sc.actor=std::uint16_t(20+i);
            sc.client=std::uint32_t(40+i);sc.npc=std::uint16_t(60+i);sc.story=std::uint32_t(80+i);sc.agent=100+i;
            sc.member={std::uint64_t(200+i),std::uint64_t(300+i)};
            sc.lease=admitted->body_lifetime();sc.actor_life=actors[i].mark();sc.owner_life=owners[i].mark();
            sc.contact=&targets[i];sc.actor_object=&bodies[i];sc.native_owner=&clients[i];
            sc.managed=tq::ManagedVisit{400+i,500+i,600+i,&bodies[i]};
            frames[i].bags.guest.actor=sc.actor;frames[i].bags.guest.inventory=&inventories[i];
            CHECK(sd::valid(frames[i]));
            visits[i]=party.acquire(*admitted,now);CHECK(visits[i]&&party.bound(*visits[i],sc));
            if(i){CHECK(visits[i]!=visits[0]);CHECK(!party.bound(*visits[0],sc));
                auto occupied=sc;occupied.npc=frames[0].scope.npc;
                CHECK(party.occupied(occupied,visits[i]));}
            CHECK(!party.occupied(sc,visits[i]));
            auto offered=visits[i]->begin(frames[i],now);CHECK(offered);tokens[i]=offered->token;
        }
        CHECK(party.active(now)&&visits[0]->active()&&visits[1]->active()&&visits[2]->active());
        const auto first_lease=party_book.lease(links.members[0].offer.token);
        const auto second_lease=party_book.lease(links.members[1].offer.token);
        const auto third_lease=party_book.lease(links.members[2].offer.token);
        CHECK(first_lease&&second_lease&&third_lease);
        auto middle=visits[0]->choose(frames[0],tokens[0],"0",now);
        CHECK(middle&&middle->next&&visits[1]->offer()->token==tokens[1]&&visits[2]->offer()->token==tokens[2]);
        party.cancel(*second_lease);
        CHECK(party.find(*second_lease,now)==visits[1]&&!visits[1]->active()&&visits[0]->active()&&visits[2]->active());
        auto* reopened=party.acquire(*second_lease,now);CHECK(reopened);
        auto again=reopened->begin(frames[1],now);CHECK(again&&again->token>tokens[1]);
        CHECK(!reopened->choose(frames[1],tokens[1],"0",now));
        observer_control::Book<ReceiptBody> replacement;
        CHECK(replacement.sync(receipt_scope,links,make_receipt_body)==3);
        const auto wrong= replacement.lease(links.members[1].offer.token);CHECK(wrong);
        CHECK(!party.acquire(*wrong,now));party.cancel(*wrong);
        CHECK(reopened->active()&&visits[2]->active()); // old exact offer on another body
        // A shared write invalidates every pre-write dialogue token, not just
        // the winning member. A later turn must examine the new canonical data.
        party.invalidate_after_write();
        CHECK(!party.active(now)&&party.find(*first_lease,now)==visits[0]&&party.find(*third_lease,now)==visits[2]);
        CHECK(!visits[2]->choose(frames[2],tokens[2],"0",now));
        const auto current=party.acquire(*third_lease,now);CHECK(current);
        auto fresh=current->begin(frames[2],now);CHECK(fresh&&fresh->token>tokens[2]);
        party_book.clear();
        CHECK(!party.active(now)&&!party.find(*third_lease,now)&&!current->active());
    }
    {
        // Deferred NPC custody holds the single story mutation owner across
        // frames, including ordinary host stock dialogue UI.
        std::unique_ptr<stock_quest::Window::Deferred> fence;
        {stock_quest::Window writer(true);CHECK(writer.permitted());
         fence=std::make_unique<stock_quest::Window::Deferred>(writer);CHECK(fence->held());}
        {stock_quest::Window unrelated(true);CHECK(!unrelated.permitted());}
        {stock_quest::Window resumed(true,fence.get());CHECK(resumed.permitted()&&resumed.clean());
         stock_quest::Window nested(true);CHECK(!nested.permitted()&&!resumed.clean());}
        fence.reset();stock_quest::Window ordinary(true);CHECK(ordinary.permitted());
    }
    // The genuine original closing line can grant a pure story flag even
    // when it has no task. Then the next original topic's exact condition
    // reads that flag from the canonical host store.
    int narrative_index=0,narrative_data=0;
    tq::Definition flag{tq::Kind::story,"guide_topic","4","narrative_ready",{},{}, "Thank you",{}, {},{},
        {"source","caption","pure_original_info","narrative_ready","0","later_topic"}};
    flag.story_info=tq::StoryInfo{&narrative_index,&narrative_data,{"later_topic"}};
    auto narrative_frame=f;narrative_frame.graph.nodes[4].info=flag.give_info;narrative_frame.effects={{"4",flag}};
    CHECK(sd::valid(narrative_frame));offer=s.begin(narrative_frame,now);CHECK(offer);
    first=s.choose(narrative_frame,offer->token,"0",now);CHECK(first&&first->next);
    done=s.choose(narrative_frame,first->next->token,"2",now);
    CHECK(done&&done->quest&&done->quest->kind==tq::Kind::story&&!done->quest->root&&done->quest->task.empty());
    const tq::Snapshot narrative_visit{scope,*done->quest,journal,bags};tq::Gate narrative_gate;
    auto flag_offer=narrative_gate.publish(narrative_visit,now);CHECK(flag_offer);
    auto flag_receipt=narrative_gate.take(flag_offer->token,narrative_visit,now);CHECK(flag_receipt);
    sd::InfoFlags actual_flags;sd::InfoReads before_unlock;
    CHECK(sd::info_predicate(actual_flags,before_unlock,"narrative_ready",true)==false);
    CHECK(narrative_gate.prepare_progress(*flag_receipt,actual_flags));
    CHECK(actual_flags.insert(flag.give_info).second); // fixture's actual host info-store change
    CHECK(narrative_gate.confirm_progress(*flag_receipt,scope,journal,bags,actual_flags));
    CHECK(narrative_gate.finish(*flag_receipt,scope,journal,bags));
    sd::InfoReads after_unlock;CHECK(sd::info_predicate(actual_flags,after_unlock,"narrative_ready",true)==true);
    {
        namespace sa=stock_alife_condition;
        const auto* can=sa::find("dialogs_jupiter.jup_b6_actor_can_start");
        const auto* cannot=sa::find("dialogs_jupiter.jup_b6_actor_can_not_start");
        const auto* heli=sa::find("dialogs.quest_dialog_heli_precond");
        CHECK(can&&cannot&&heli&&cannot->delegate==can->callback);
        const auto eval=[](const sa::Rule& r,unsigned bits){
            unsigned index=0;
            return sa::evaluate(r,[&](std::string_view)->std::optional<bool>{return bool(bits&(1u<<index++));});
        };
        // Full Boolean truth tables for the exact stock conditions, and
        // their delegated inverse. Do not lose a later employed-squad flag.
        for(unsigned bits=0;bits<32;++bits){
            const bool available=!(bits&1u)||bool(bits&30u);
            CHECK(eval(*can,bits)==available&&eval(*cannot,bits)==!available);
        }
        const auto original_heli_gate=[&](unsigned bits){return eval(*heli,bits);};
        for(unsigned bits=0;bits<64;++bits)CHECK(original_heli_gate(bits)==(!(bits&32u)&&(bits&31u)!=31u));

        // Original scientist scan topic and original phrase IDs, edges,
        // campaign gate names and effect IDs. Fixture labels and source
        // pointers are synthetic; no stock text or assets are shipped.
        auto scan=f;scan.graph.id="jup_b6_scientist_nuclear_physicist_scan_anomaly";
        scan.graph.conditions={"dialogs_jupiter.jup_b6_scientist_nuclear_physicist_scan_anomaly_precond"};
        scan.graph.nodes={
            {"0","Ask","Ask",{},{},{},"",{"1","131"},false},
            {"1","Explain","Explain",{},{},{"dialogs_jupiter.jup_b32_task_give_dialog_precond"},"",{"11","12"},false},
            {"131","Pending","Pending",{"jup_b32_task_start"},{"jup_b32_task_end"},{},"",{},true},
            {"11","Measure","Measure",{"jup_b32_task_end"},{"jup_b6_give_task","jup_b6_task_fail"},{},"",{"112","113"},false},
            {"112","Prepare","Prepare",{},{},{std::string(can->callback)},"",{"1121","1122"},false},
            {"113","No squad","No squad",{},{},{std::string(cannot->callback)},"jup_b6_scientists_have_no_stalkers",{},false},
            {"1121","Agree","Agree",{},{},{},"",{"11211"},false},
            {"11211","Accepted","Accepted",{},{},{},"jup_b6_give_task",{},false},
            {"1122","Decline","Decline",{},{},{},"",{},true},
            {"12","Scanners","Scanners",{},{"jup_b32_task_start"},{},"",{"121","122"},false},
            {"121","Offer","Offer",{},{"jup_b32_task_end"},{},"",{"1211","1212"},false},
            {"1211","Take","Take",{},{},{},"",{"12111"},false},
            {"12111","Received","Received",{},{},{},"jup_b32_task_start",{},false},
            {"1212","Decline","Decline",{},{},{},"",{},true},
            {"122","More","More",{"jup_b32_task_end"},{},{},"",{"1221","1222"},false},
            {"1221","Agree","Agree",{},{},{},"",{"12211"},false},
            {"12211","Accepted","Accepted",{},{},{},"jup_b32_task_addon_start",{},false},
            {"1222","Decline","Decline",{},{},{},"",{},true}
        };
        scan.graph.nodes[16].more_info={"jup_b32_task_start"};
        scan.effects.clear();
        // These three actual single-info terminal branches exercise the
        // unchanged stock story transaction. The compound branch is not
        // assigned a fixture effect here, so cannot falsely pass.
        std::array<int,3> indices{},data{};
        unsigned index=0;
        for(const auto& id:{"113","11211","12111"}){
            const auto* n=scan.graph.get(id);CHECK(n);
            auto d=flag;d.dialogue=scan.graph.id;d.phrase=n->id;d.give_info=n->info;d.label=n->label;
            d.source_identity={"fixture","fixture","pure_original_info",d.give_info,"0"};
            d.story_info=tq::StoryInfo{&indices[index],&data[index],{}};
            scan.effects.emplace(n->id,std::move(d));++index;
        }
        const auto original_scientist_scan_gate=[&](sd::Frame& frame,const sd::InfoFlags& known){
            frame.info_reads.clear();frame.reviewed.clear();frame.eligible.clear();
            auto local=[&](const std::string& id,const std::vector<std::string>& have,const std::vector<std::string>& lacks,
                           const std::vector<std::string>& conditions)->std::optional<bool>{
                bool eligible=true;
                for(const auto& n:have){const auto pass=sd::info_predicate(known,frame.info_reads,n,true);if(!pass)return {};eligible&=*pass;}
                for(const auto& n:lacks){const auto pass=sd::info_predicate(known,frame.info_reads,n,false);if(!pass)return {};eligible&=*pass;}
                if(conditions.empty())return eligible;
                return sd::callback_conjunction(conditions,eligible,frame.reviewed[id],[&](const std::string& callback,std::string& identity){
                    const auto* rule=sa::find(callback);if(!rule)return std::optional<bool>{};
                    identity="stock_alife_info:"+callback;
                    return sa::evaluate(*rule,[&](std::string_view name){return sd::info_predicate(known,frame.info_reads,std::string(name),true);});
                });
            };
            const auto topic=local("",frame.graph.have,frame.graph.lacks,frame.graph.conditions);
            if(!topic||!*topic)return false;
            for(const auto& n:frame.graph.nodes){
                const auto pass=local(n.id,n.have,n.lacks,n.conditions);if(!pass)return false;
                if(*pass)frame.eligible.insert(n.id);
            }
            return sd::valid(frame);
        };
        sd::InfoFlags status{"jup_b6_b32_quest_active"};
        CHECK(original_scientist_scan_gate(scan,status));
        auto op=s.begin(scan,now);CHECK(op);
        auto step=s.choose(scan,op->token,"0",now);CHECK(step&&step->next&&step->next->options.size()==1&&step->next->options.front().id=="12");
        step=s.choose(scan,step->next->token,"12",now);CHECK(step&&step->next);
        step=s.choose(scan,step->next->token,"1211",now);
        CHECK(step&&step->quest&&step->quest->give_info=="jup_b32_task_start"&&!s.active());
        status.insert("jup_b32_task_start");status.insert("jup_b32_task_end");status.insert("jup_b1_squad_is_dead");
        CHECK(original_scientist_scan_gate(scan,status));
        op=s.begin(scan,now);CHECK(op);
        step=s.choose(scan,op->token,"0",now);CHECK(step&&step->next&&step->next->options.size()==1&&step->next->options.front().id=="11");
        step=s.choose(scan,step->next->token,"11",now);
        CHECK(step&&step->quest&&step->quest->give_info=="jup_b6_scientists_have_no_stalkers"&&!s.active());
        status.insert("jup_b6_freedom_employed");
        CHECK(original_scientist_scan_gate(scan,status));op=s.begin(scan,now);CHECK(op);
        auto original_scientist_masked_recheck=scan;status.insert("jup_b6_gonta_employed");
        CHECK(original_scientist_scan_gate(original_scientist_masked_recheck,status));
        CHECK(scan.eligible==original_scientist_masked_recheck.eligible&&scan.reviewed==original_scientist_masked_recheck.reviewed);
        CHECK(!s.choose(original_scientist_masked_recheck,op->token,"0",now)&&!s.active()); // masked flag changed
        scan=original_scientist_masked_recheck;op=s.begin(scan,now);CHECK(op);
        step=s.choose(scan,op->token,"0",now);CHECK(step&&step->next);
        step=s.choose(scan,step->next->token,"11",now);CHECK(step&&step->next&&step->next->options.size()==2);
        step=s.choose(scan,step->next->token,"1121",now);
        CHECK(step&&step->quest&&step->quest->give_info=="jup_b6_give_task"&&!s.active());
    }
    {
        namespace fr=stock_faction_dialogue;
        // Exact original recruitment branch shape (Freedom). Synthetic
        // labels/source pointers only. NPC speaks the reputation predicate.
        auto recruit=narrative_frame;recruit.scope.managed=tq::ManagedVisit{1,2,3,&body};
        recruit.graph.id=std::string(fr::topic(false));
        const auto told=std::string(fr::told(false));
        const auto ready=std::string("jup_b4_freedom_redy_go_to_monolit_squad");
        const auto not_enemy=std::string(fr::rules[0].callback),enemy=std::string(fr::rules[1].callback);
        const auto friendly=std::string(fr::rules[2].callback),neutral=std::string(fr::rules[3].callback);
        recruit.graph.nodes={
            {"0","Ask","Ask",{},{},{},"",{"1","3","2"},false},
            {"1","Explain","Explain",{},{told},{not_enemy},told,{"11"},false},
            {"2","Again","Again",{told},{},{},"",{"1111","1112"},false},
            {"3","Refusal","Refusal",{},{},{enemy},"",{},false},
            {"11","Continue","Continue",{},{},{},"",{"111"},false},
            {"111","Discuss","Discuss",{},{},{},"",{"1111","1112"},false},
            {"1111","Request","Request",{},{},{},"",{"11111","11112"},false},
            {"1112","Leave","Leave",{},{},{},"",{},false},
            {"11111","Neutral","Neutral",{},{},{neutral},"",{},false},
            {"11112","Agreed","Agreed",{},{},{friendly},ready,{},false}};
        recruit.effects.clear();recruit.reviewed.clear();recruit.info_reads.clear();
        auto make_definition=[&](const std::string& id){
            auto d=flag;const auto* n=recruit.graph.get(id);d.dialogue=recruit.graph.id;d.phrase=n->id;d.label=n->label;d.give_info=n->info;
            d.story_info=tq::StoryInfo{&narrative_index,&narrative_data,{}};d.source_identity={"fixture","fixture","pure_original_info",d.give_info,"0"};return d;
        };
        const auto explanation=make_definition("1"),agreement=make_definition("11112");
        auto set_relation=[&](sd::Frame& frame,fr::Relation relation,bool already_told){
            frame.effects.clear();frame.reviewed.clear();frame.info_reads={{told,already_told}};
            frame.eligible.clear();
            for(const auto& n:frame.graph.nodes){
                bool pass=(n.id!="1"||!already_told)&&(n.id!="2"||already_told);
                if(!n.conditions.empty()){
                    const auto* r=fr::find(n.conditions.front());
                    if(!r||!fr::allows(*r,frame.graph.id,n.id,true))return false;
                    const bool stock=fr::evaluate(*r,relation);pass&=stock;
                    frame.reviewed[n.id]={{"story_relation:"+std::to_string(unsigned(relation)),stock}};
                }
                if(pass)frame.eligible.insert(n.id);
            }
            if(frame.eligible.count("1"))frame.effects.emplace("1",explanation);
            if(frame.eligible.count("11112"))frame.effects.emplace("11112",agreement);
            return sd::valid(frame);
        };
        CHECK(set_relation(recruit,fr::Relation::friend_,false));
        CHECK(fr::evaluate(fr::rules[0],fr::Relation::neutral)&&!fr::evaluate(fr::rules[0],fr::Relation::enemy));
        CHECK(!fr::allows(fr::rules[0],recruit.graph.id,"1",false));
        auto root=s.begin(recruit,now);CHECK(root);
        auto reply=s.choose(recruit,root->token,"0",now);
        CHECK(reply&&reply->quest&&reply->quest->give_info==told&&reply->resume&&!s.active());
        auto post=recruit;CHECK(set_relation(post,fr::Relation::friend_,true));post.resumed_gives={told};
        CHECK(sd::valid(post));auto changed=post;CHECK(set_relation(changed,fr::Relation::neutral,true));
        CHECK(!s.resume(recruit,changed,*reply->resume,now)); // actual original relation changed after explanation
        auto onward=s.resume(recruit,post,*reply->resume,now);CHECK(onward&&onward->options.size()==1&&onward->options.front().id=="11");
        CHECK(!s.choose(post,root->token,"11",now));
        auto step=s.choose(post,onward->token,"11",now);CHECK(step&&step->next&&step->next->options.size()==2);
        auto recruited=s.choose(post,step->next->token,"1111",now);
        CHECK(recruited&&recruited->quest&&recruited->quest->give_info==ready&&!s.active()); // actual stock ready flag, not hired flag
        // Neutral relationship never produces the actual friend's ready flag.
        auto denied=recruit;CHECK(set_relation(denied,fr::Relation::neutral,true));
        root=s.begin(denied,now);CHECK(root);step=s.choose(denied,root->token,"0",now);CHECK(step&&step->next);
        recruited=s.choose(denied,step->next->token,"1111",now);CHECK(recruited&&!recruited->quest&&recruited->npc_reply=="Neutral");
        // Original script-registered Freedom leader: same real staged
        // reply, now bound to the exact canonical role/read and all flags.
        const auto registered_view=[&](sd::Frame view,fr::Relation relation){
            view.scope.script=script_dialogue::Person::registered;view.scope.registry_identity=47;view.scope.story=UINT32_MAX;
            view.registry_source="gameplay\\dialogs_jupiter.xml";view.graph.caption.clear();
            view.graph.have={"jup_b4_monolith_squad_help"};
            view.graph.lacks={"jup_b4_duty_go_to_monolit_squad","jup_b4_monolith_squad_in_duty","jup_b4_monolith_squad_in_freedom",
                "jup_b4_monolith_squad_out",ready};
            for(const auto& key:view.graph.have)view.info_reads[key]=true;
            for(const auto& key:view.graph.lacks)view.info_reads[key]=false;
            for(auto& [id,rows]:view.reviewed){
                const auto* node=view.graph.get(id);
                rows.front().shape="stock_relation:"+node->conditions.front()+":npc="+std::to_string(view.scope.npc)+
                    ":canonical="+std::to_string(unsigned(relation));
            }
            for(auto& [id,effect]:view.effects){
                const auto* node=view.graph.get(id);effect.have=node->have;effect.lacks=node->lacks;
                effect.passive_roots=std::vector<tq::PassiveRoot>{};
            }
            return view;
        };
        auto named=registered_view(recruit,fr::Relation::friend_);
        auto warm=registered_view(post,fr::Relation::friend_);
        CHECK(sd::registry_source_topic(named.graph)&&sd::registry_source_frame(named)&&sd::valid(named)&&sd::valid(warm));
        sd::Session joined;auto topic=joined.begin_topics({named},now);CHECK(topic);
        auto explained=joined.choose(named,topic->token,named.graph.id,now);CHECK(explained&&explained->resume&&explained->quest);
        auto relation_changed=registered_view(changed,fr::Relation::neutral);
        CHECK(sd::valid(relation_changed)&&!joined.resume(named,relation_changed,*explained->resume,now));
        auto mixed_relation=named;mixed_relation.reviewed["3"][0].shape="stock_relation:"+enemy+":npc="+std::to_string(named.scope.npc)+":canonical=2";
        CHECK(!sd::valid(mixed_relation)); // complementary masked reads must use the same actual relation
        auto other_contact=named;other_contact.reviewed["1"][0].shape="stock_relation:"+not_enemy+":npc=999:canonical=0";
        CHECK(!sd::valid(other_contact));
        auto received=joined.resume(named,warm,*explained->resume,now);CHECK(received);
        auto continue_named=joined.choose(warm,received->token,"11",now);CHECK(continue_named&&continue_named->next);
        auto actual_named=joined.choose(warm,continue_named->next->token,"1111",now);
        CHECK(actual_named&&actual_named->quest&&actual_named->quest->give_info==ready&&!joined.active());
        auto foreign=recruit;foreign.graph.id="mod_recruit";CHECK(!sd::roles(foreign.graph));
        foreign=recruit;foreign.graph.nodes[1].info="other_hiring";CHECK(!sd::roles(foreign.graph));
    }
    {
        namespace rp=stock_party_recruitment;
        CHECK(rp::allowed(rp::predicate,rp::vano,"")&&!rp::allowed(rp::predicate,rp::vano,"0"));
        CHECK(rp::available(false,false)&&!rp::available(true,false)&&!rp::available(false,true)&&!rp::available(true,true));
        auto agree=narrative_frame;agree.scope.managed=tq::ManagedVisit{1,2,3,&body};
        agree.graph.id=std::string(rp::vano);agree.graph.have={"jup_b218_pripyat_group_gathering"};agree.graph.lacks={"jup_b218_stalker_agreed","jup_b218_gather_squad_complete"};
        agree.graph.conditions={std::string(rp::predicate)};
        agree.graph.nodes={
            {"0","Ask","Ask",{},{},{},"",{"1","2"},false},
            {"1","Yes","Yes",{"jup_a10_vano_give_task_end"},{},{},"jup_b218_stalker_agreed",{},false},
            {"2","Not yet","Not yet",{},{"jup_a10_vano_give_task_end"},{},"",{},false}};
        agree.eligible={"0","1"};agree.reviewed={{"",{{"topic_disabled:0:0",true}}}};
        auto actual_agreed=flag;actual_agreed.dialogue=agree.graph.id;actual_agreed.phrase="1";actual_agreed.give_info=agree.graph.nodes[1].info;actual_agreed.label="Yes";
        actual_agreed.source_identity={"fixture","fixture","pure_original_info",actual_agreed.give_info,"0"};actual_agreed.story_info=tq::StoryInfo{&narrative_index,&narrative_data,{}};
        agree.effects={{"1",actual_agreed}};
        CHECK(sd::valid(agree));auto offered=s.begin(agree,now);CHECK(offered);
        auto disabled=agree;disabled.reviewed.at("").front().passed=false;CHECK(!sd::valid(disabled)&&!s.choose(disabled,offered->token,"0",now)&&!s.active());
        offered=s.begin(agree,now);CHECK(offered);
        auto result=s.choose(agree,offered->token,"0",now);CHECK(result&&result->quest&&result->quest->give_info=="jup_b218_stalker_agreed"&&!s.active());
        CHECK(!s.choose(agree,offered->token,"0",now));
        auto not_paid=agree;not_paid.eligible={"0","2"};not_paid.effects.clear();offered=s.begin(not_paid,now);CHECK(offered);
        result=s.choose(not_paid,offered->token,"0",now);CHECK(result&&!result->quest&&result->npc_reply=="Not yet");
        // The live Vano contact may have a script-registered story
        // identity, not a numeric CSE story ID. Its real recruitment
        // choice must still reach the exact source-owned GiveInfo gate.
        auto registry_vano=agree;registry_vano.scope.story=UINT32_MAX;
        registry_vano.scope.script=script_dialogue::Person::vano;
        registry_vano.registry_source="gameplay\\dialogs_jupiter.xml";
        registry_vano.reviewed[""]={{"original_topic_disabled:"+std::to_string(registry_vano.scope.npc)+":0:0",true}};
        registry_vano.info_reads={{"jup_b218_pripyat_group_gathering",true},{"jup_b218_stalker_agreed",false},
            {"jup_b218_gather_squad_complete",false},{"jup_a10_vano_give_task_end",true}};
        registry_vano.effects["1"].have=registry_vano.graph.get("1")->have;
        registry_vano.effects["1"].passive_roots=std::vector<tq::PassiveRoot>{};
        CHECK(sd::registry_source_frame(registry_vano)&&sd::valid(registry_vano));
        sd::Session registered_visit;const auto offered_vano=registered_visit.begin_topics({registry_vano},now);
        CHECK(offered_vano);
        const auto result_vano=registered_visit.choose(registry_vano,offered_vano->token,registry_vano.graph.id,now);
        CHECK(result_vano&&result_vano->quest&&result_vano->quest->give_info=="jup_b218_stalker_agreed");
        auto stale_recruit=registry_vano;stale_recruit.reviewed[""].front().shape="original_topic_disabled:10:0:1";
        CHECK(!sd::valid(stale_recruit));
        stale_recruit=registry_vano;stale_recruit.reviewed[""].front().shape="original_topic_disabled:42:0:0";CHECK(!sd::valid(stale_recruit));
        auto waiting_vano=registry_vano;waiting_vano.info_reads["jup_a10_vano_give_task_end"]=false;
        waiting_vano.eligible={"0","2"};waiting_vano.effects.clear();
        CHECK(sd::valid(waiting_vano));
        auto monolith=agree;monolith.graph.id=std::string(rp::monolith);monolith.graph.topic_action=std::string(rp::inert_action);
        monolith.graph.lacks={"jup_b218_monolith_agreed","jup_b218_gather_squad_complete"};
        monolith.graph.nodes={
            {"0","Ask","Ask",{},{},{},"",{"1","2","3"},false},
            {"1","Not here","Not here",{},{"jup_b4_monolith_squad_on_base"},{},"",{},false},
            {"2","Freedom","Freedom",{"jup_b4_monolith_squad_in_freedom","jup_b4_monolith_squad_on_base"},{},{},"jup_b218_monolith_agreed",{},false},
            {"3","Duty","Duty",{"jup_b4_monolith_squad_in_duty","jup_b4_monolith_squad_on_base"},{},{},"jup_b218_monolith_agreed",{},false}};
        actual_agreed.dialogue=monolith.graph.id;actual_agreed.phrase="2";actual_agreed.give_info=monolith.graph.nodes[2].info;actual_agreed.label="Freedom";
        actual_agreed.source_identity={"fixture","fixture","pure_original_info",actual_agreed.give_info,"0"};
        monolith.effects={{"2",actual_agreed}};monolith.eligible={"0","2"};
        CHECK(sd::valid(monolith));offered=s.begin(monolith,now);CHECK(offered);
        result=s.choose(monolith,offered->token,"0",now);CHECK(result&&result->quest&&result->quest->give_info=="jup_b218_monolith_agreed"&&!s.active());
        auto registry_monolith=monolith;registry_monolith.scope.story=UINT32_MAX;
        registry_monolith.scope.script=script_dialogue::Person::registered;registry_monolith.scope.registry_identity=27;
        registry_monolith.registry_source="gameplay\\dialogs_jupiter.xml";
        registry_monolith.reviewed[""]=registry_vano.reviewed[""];
        registry_monolith.info_reads={{"jup_b218_pripyat_group_gathering",true},{"jup_b218_monolith_agreed",false},
            {"jup_b218_gather_squad_complete",false},{"jup_b4_monolith_squad_on_base",true},
            {"jup_b4_monolith_squad_in_freedom",true},{"jup_b4_monolith_squad_in_duty",false}};
        registry_monolith.effects["2"].have=registry_monolith.graph.get("2")->have;
        registry_monolith.effects["2"].passive_roots=std::vector<tq::PassiveRoot>{};
        CHECK(sd::valid(registry_monolith)&&sd::registry_source_topic(registry_monolith.graph));
        auto forged_monolith=registry_monolith;forged_monolith.graph.nodes[2].action=std::string(rp::inert_action);
        CHECK(!sd::valid(forged_monolith));
        forged_monolith=registry_monolith;forged_monolith.info_reads["jup_b4_monolith_squad_in_duty"]=true;
        CHECK(!sd::valid(forged_monolith)); // ambiguous original faction cannot authorize a choice
        auto tampered=monolith;tampered.graph.topic_action.clear();CHECK(!sd::valid(tampered));
        tampered=monolith;tampered.graph.nodes[2].action=std::string(rp::inert_action);CHECK(!sd::valid(tampered)); // no real action bypass
        tampered=monolith;tampered.graph.nodes[2].info="jup_b218_monolith_hired";CHECK(!sd::valid(tampered)); // an agreement is not a hire
        tampered=monolith;tampered.graph.id="third_party_topic";CHECK(!sd::valid(tampered));
    }
    {
        auto inquiry=narrative_frame;inquiry.scope.managed=tq::ManagedVisit{1,2,3,&body};
        inquiry.graph.id="pri_a15_sokolov_evacuation_point";
        inquiry.graph.have={"pri_a15_sokolov_jupiter_told"};
        inquiry.graph.lacks={"pri_a15_sokolov_evacuation_point_told","pri_a15_sokolov_evacuation_note_told"};
        inquiry.graph.conditions={"dialogs_jupiter.pri_a15_sokolov_actor_has_not_note"};
        inquiry.graph.nodes={{"0","Ask","Ask",{},{},{},"pri_a15_sokolov_evacuation_point_told",{"1"},false},
                             {"1","Location","Location",{},{},{},"",{},false}};
        inquiry.eligible={"0","1"};inquiry.passive_closes.clear();inquiry.info_reads.clear();
        inquiry.reviewed={{"",{{"original_sokolov_evacuation_note:42:1",true}}}};
        auto actual=flag;actual.dialogue=inquiry.graph.id;actual.phrase="0";actual.give_info=inquiry.graph.nodes.front().info;actual.label="Ask";
        actual.source_identity={"fixture","fixture","pure_original_info",actual.give_info,"0"};actual.story_info=tq::StoryInfo{&narrative_index,&narrative_data,{}};
        inquiry.effects={{"0",actual}};
        CHECK(sd::valid(inquiry));auto offered=s.begin(inquiry,now);CHECK(offered);
        auto present=inquiry;present.reviewed.at("").front().passed=false;
        CHECK(!sd::valid(present)&&!s.choose(present,offered->token,"0",now)&&!s.active());
        offered=s.begin(inquiry,now);CHECK(offered);auto reply=s.choose(inquiry,offered->token,"0",now);
        CHECK(reply&&reply->quest&&reply->quest->give_info==actual.give_info&&reply->npc_reply=="Location");
        auto registry_sokolov=inquiry;registry_sokolov.scope.story=UINT32_MAX;
        registry_sokolov.scope.script=script_dialogue::Person::registered;registry_sokolov.scope.registry_identity=28;
        registry_sokolov.registry_source="gameplay\\dialogs_pripyat.xml";
        registry_sokolov.info_reads={{"pri_a15_sokolov_jupiter_told",true},{"pri_a15_sokolov_evacuation_point_told",false},{"pri_a15_sokolov_evacuation_note_told",false}};
        registry_sokolov.reviewed[""]={{"original_sokolov_evacuation_note:"+std::to_string(registry_sokolov.scope.npc)+":1",true}};
        registry_sokolov.effects["0"].passive_roots=std::vector<tq::PassiveRoot>{};
        CHECK(sd::valid(registry_sokolov));
        sd::Session registry_visit;const auto registry_offer=registry_visit.begin_topics({registry_sokolov},now);
        CHECK(registry_offer);
        const auto registry_choice=registry_visit.choose(registry_sokolov,registry_offer->token,registry_sokolov.graph.id,now);
        CHECK(registry_choice&&registry_choice->quest&&registry_choice->npc_reply=="Location");
        auto stale_note=registry_sokolov;stale_note.reviewed[""].front().shape="original_sokolov_evacuation_note:42:1";CHECK(!sd::valid(stale_note));
        stale_note=registry_sokolov;stale_note.reviewed[""].front().passed=false;CHECK(!sd::valid(stale_note));
        auto tampered=inquiry;tampered.graph.nodes[1].action="dialogs_jupiter.pri_a15_sokolov_actor_give_note";
        CHECK(!sd::roles(tampered.graph));tampered=inquiry;tampered.graph.nodes[0].info="other_reward";CHECK(!sd::roles(tampered.graph));
    }
    {
        namespace k=stock_kovalsky;
        auto colonel=narrative_frame;colonel.scope.managed=tq::ManagedVisit{1,2,3,&body};
        colonel.graph={k::topic,"",0,{},{"pri_a17_colonel_question_unavailable","pri_b305_fifth_cam_end"},{},{}};
        colonel.eligible.clear();colonel.effects.clear();
        for(const auto& v:k::vertices){
            sd::Node n{v.id,std::string(k::topic)+"_"+v.id,v.id};n.next.assign(v.next.begin(),v.next.end());
            if(n.id=="14")n.lacks={k::heli};
            if(n.id=="1411")n.info=k::heli;
            if(n.id=="11121")n.conditions={k::source_callback};
            if(n.id=="12111")n.lacks={"jup_b43_stalker_assistant_met"};
            if(n.id=="12112")n.have={"jup_b43_stalker_assistant_met"};
            if(n.id=="11122")n.lacks={"pri_a15_sokolov_out"};
            if(n.id=="11123"){n.have={"pri_a15_sokolov_out"};n.lacks={"pas_b400_sokolov_dead"};}
            if(n.id!="11121"&&n.id!="12112"&&n.id!="11123")colonel.eligible.insert(n.id);
            colonel.graph.nodes.push_back(std::move(n));
        }
        colonel.reviewed={{"11121",{{std::string("stock_alife_info:")+k::source_callback,false}}}};
        colonel.info_reads={{k::heli,false},{"pri_a17_colonel_question_unavailable",false},{"pri_b305_fifth_cam_end",false},
            {"jup_b43_stalker_assistant_met",false},{"pri_a15_sokolov_out",false},{"pas_b400_sokolov_dead",false}};
        auto actual=flag;actual.dialogue=k::topic;actual.phrase="1411";actual.give_info=k::heli;actual.label="1411";
        actual.source_identity={"fixture","fixture","pure_original_info",actual.give_info,"0"};actual.story_info=tq::StoryInfo{&narrative_index,&narrative_data,{}};
        colonel.effects={{"1411",actual}};CHECK(sd::valid(colonel));auto op=s.begin(colonel,now);CHECK(op);
        auto answer=s.choose(colonel,op->token,"0",now);CHECK(answer&&answer->next&&answer->next->options.size()==5);
        // Original spoken return edges, no automatic empty lines or synthetic close.
        for(int round=0;round<3;++round){
            answer=s.choose(colonel,answer->next->token,"11",now);CHECK(answer&&answer->next);
            answer=s.choose(colonel,answer->next->token,"1113",now);CHECK(answer&&answer->next&&answer->next->options.size()==5);
        }
        answer=s.choose(colonel,answer->next->token,"14",now);CHECK(answer&&answer->next);
        const auto once=answer->next->token;
        answer=s.choose(colonel,once,"1411",now);
        CHECK(answer&&answer->quest&&answer->quest->give_info==k::heli&&answer->resume&&answer->npc_reply=="14111"&&!s.active());
        CHECK(!s.choose(colonel,once,"1411",now));
        auto after=colonel;after.eligible.erase("14");after.effects.clear();after.resumed_gives={k::heli};after.info_reads[k::heli]=true;
        auto wrong=after;wrong.info_reads["jup_b43_stalker_assistant_met"]=true;
        wrong.eligible.erase("12111");wrong.eligible.insert("12112");
        CHECK(sd::valid(wrong)&&!s.resume(colonel,wrong,*answer->resume,now));
        auto onward=s.resume(colonel,after,*answer->resume,now);CHECK(onward&&onward->options.size()==2);
        answer=s.choose(after,onward->token,"1113",now);CHECK(answer&&answer->next&&answer->next->options.size()==4);
        for(const auto& id:answer->next->options)CHECK(id.id!="14");
        answer=s.choose(after,answer->next->token,"15",now);CHECK(answer&&!answer->quest&&!answer->next&&!s.active());
        auto tampered=colonel;tampered.graph.nodes.front().next={"1411"};CHECK(!sd::roles(tampered.graph));
        tampered=colonel;tampered.graph.id="mod.cyclic";CHECK(!sd::roles(tampered.graph));
        tampered=colonel;tampered.graph.nodes.back().action="mod.unreviewed";CHECK(!sd::roles(tampered.graph));
    }
    {
        namespace z=stock_zulus_counter;
        CHECK(z::evaluate(z::rules[0],0)==true&&z::evaluate(z::rules[0],3)==false&&z::evaluate(z::rules[1],3)==true);
        CHECK(!z::evaluate(z::rules[1],4)&&!z::allowed(z::rules[1],z::topic,"1"));
        auto report=narrative_frame;report.scope.managed=tq::ManagedVisit{1,2,3,&body};
        report.graph.id=std::string(z::topic);report.graph.have={"jup_b218_pripyat_group_gathering"};report.graph.lacks={std::string(z::told),"jup_b218_gather_squad_complete"};
        report.graph.nodes={
            {"0","Ask","Ask",{},{},{},std::string(z::told),{"1","2"},false},
            {"1","Partial","Partial",{},{},{std::string(z::rules[0].callback)},"",{},false},
            {"2","Complete","Complete",{},{},{std::string(z::rules[1].callback)},"",{},false}};
        report.eligible={"0","2"};report.reviewed={{"1",{{"stock_zulus_count:3",false}}},{"2",{{"stock_zulus_count:3",true}}}};
        auto actual=flag;actual.dialogue=report.graph.id;actual.phrase="0";actual.give_info=std::string(z::told);actual.label="Ask";
        actual.source_identity={"fixture","fixture","pure_original_info",actual.give_info,"0"};actual.story_info=tq::StoryInfo{&narrative_index,&narrative_data,{}};
        report.effects={{"0",actual}};report.info_reads={{std::string(z::told),false}};
        CHECK(sd::valid(report));auto offered=s.begin(report,now);CHECK(offered);
        auto reply=s.choose(report,offered->token,"0",now);
        CHECK(reply&&reply->quest&&reply->resume&&reply->resume->terminal&&reply->npc_reply.empty()&&!reply->next&&!s.active());
        auto after=report;after.effects.clear();after.resumed_gives={std::string(z::told)};after.info_reads[std::string(z::told)]=true;
        CHECK(sd::valid(after)&&!s.begin(after,now));
        auto changed=after;changed.eligible={"0","1"};changed.reviewed={{"1",{{"stock_zulus_count:2",true}}},{"2",{{"stock_zulus_count:2",false}}}};
        CHECK(sd::valid(changed)&&!s.finish_terminal(report,changed,*reply->resume));
        CHECK(s.finish_terminal(report,after,*reply->resume)=="Complete");
        auto forged=report;forged.graph.nodes[2].info="jup_b218_gather_squad_complete";CHECK(!sd::valid(forged));
        report.eligible={"0","1"};report.reviewed=changed.reviewed;offered=s.begin(report,now);CHECK(offered);
        reply=s.choose(report,offered->token,"0",now);CHECK(reply&&reply->resume&&s.finish_terminal(report,changed,*reply->resume)=="Partial");
        // The script-registered original Zulus owner reads actor-zero
        // saved count and consumes the exact authored post-commit reply.
        for(unsigned count=0;count<=3;++count){
            auto named=report;named.scope.script=script_dialogue::Person::registered;named.scope.registry_identity=48;named.scope.story=UINT32_MAX;
            named.registry_source="gameplay\\dialogs_jupiter.xml";named.graph.caption.clear();
            named.info_reads={{"jup_b218_pripyat_group_gathering",true},{std::string(z::told),false},{"jup_b218_gather_squad_complete",false}};
            const auto stamp="stock_zulus_count:"+std::to_string(named.scope.npc)+":"+std::to_string(count);
            named.reviewed={{"1",{{stamp,count!=3}}},{"2",{{stamp,count==3}}}};
            named.eligible={"0",count==3?"2":"1"};
            named.effects.at("0").passive_roots=std::vector<tq::PassiveRoot>{};
            CHECK(sd::registry_source_frame(named)&&sd::valid(named));
            sd::Session joined;auto offered=joined.begin_topics({named},now);CHECK(offered);
            auto speech=joined.choose(named,offered->token,named.graph.id,now);
            CHECK(speech&&speech->quest&&speech->resume&&speech->resume->terminal&&speech->npc_reply.empty());
            auto same=named;same.effects.clear();same.resumed_gives={std::string(z::told)};same.info_reads[std::string(z::told)]=true;
            auto mixed=same;mixed.reviewed["1"][0].shape="stock_zulus_count:"+std::to_string(named.scope.npc)+":"+std::to_string((count+1)%4);
            CHECK(!sd::valid(mixed)&&!joined.finish_terminal(named,mixed,*speech->resume));
            auto wrong=named;wrong.reviewed["2"][0].shape="stock_zulus_count:999:"+std::to_string(count);CHECK(!sd::valid(wrong));
            auto out_of_range=named;out_of_range.reviewed["2"][0].shape="stock_zulus_count:"+std::to_string(named.scope.npc)+":4";CHECK(!sd::valid(out_of_range));
            CHECK(joined.finish_terminal(named,same,*speech->resume)==(count==3?"Complete":"Partial"));
            CHECK(!joined.finish_terminal(named,same,*speech->resume)); // no repeated terminal presentation
        }
    }
    // Actual original Jupiter and Zaton conditional terminal responses. Test both
    // canonical Boolean values for each topic; no response is announced
    // before native proof of the one committed original info portion.
    for(const auto& r:sd::flag_closing_rules)for(bool present:{false,true}){
        auto report=narrative_frame;report.scope.managed=tq::ManagedVisit{1,2,3,&body};
        report.graph.id=std::string(r.topic);report.graph.caption.clear();
        report.graph.have={std::string(r.required)};
        if(!r.additional_required.empty())report.graph.have.emplace_back(r.additional_required);
        report.graph.lacks={std::string(r.give),std::string(r.other_lack)};
        if(r.reverse_lacks)std::reverse(report.graph.lacks.begin(),report.graph.lacks.end());
        report.graph.nodes={{"0",report.graph.id+"_0","Ask",{},{},{},std::string(r.give),{"1","2"},false}};
        for(const std::string id:{"1","2"}){
            sd::Node n{id,report.graph.id+"_"+id,id};
            ((id=="1")==r.positive_first?n.have:n.lacks).emplace_back(r.branch);
            report.graph.nodes.push_back(std::move(n));
        }
        const std::string response=present==r.positive_first?"1":"2";
        report.eligible={"0",response};report.info_reads.clear();
        for(const auto& id:report.graph.have)report.info_reads[id]=true;
        for(const auto& id:report.graph.lacks)report.info_reads[id]=false;
        report.info_reads[std::string(r.branch)]=present;report.reviewed.clear();
        auto actual=flag;actual.dialogue=report.graph.id;actual.phrase="0";actual.give_info=std::string(r.give);actual.label="Ask";
        actual.source_identity={"fixture","fixture","pure_original_info",actual.give_info,"0"};
        actual.story_info=tq::StoryInfo{&narrative_index,&narrative_data,{}};
        report.effects={{"0",actual}};
        CHECK(sd::flag_closing_profile(r,r.profile)&&!sd::flag_closing_profile(r,"unknown"));
        CHECK(sd::flag_closing_contact(r,r.level,r.profile,"stalker"));
        CHECK(!sd::flag_closing_contact(r,r.level=="zaton"?"jupiter":"zaton",r.profile,"stalker"));
        CHECK(!sd::flag_closing_contact(r,r.level,r.profile,"bandit"));
        CHECK(!sd::flag_closing_contact(r,r.level,"unknown","stalker"));
        CHECK(sd::valid(report));auto offered=s.begin(report,now);CHECK(offered);
        const auto token=offered->token;auto reply=s.choose(report,token,"0",now);
        CHECK(reply&&reply->quest&&reply->quest->give_info==r.give&&reply->resume&&reply->resume->terminal&&
            reply->npc_reply.empty()&&!reply->next&&!s.active());
        CHECK(!s.choose(report,token,"0",now));
        auto after=report;after.effects.clear();after.resumed_gives={std::string(r.give)};
        after.info_reads[std::string(r.give)]=true;CHECK(sd::valid(after)&&!s.begin(after,now));
        auto changed=after;changed.info_reads[std::string(r.branch)]=!present;
        changed.eligible={"0",response=="1"?"2":"1"};
        CHECK(sd::valid(changed)&&!s.finish_terminal(report,changed,*reply->resume));
        CHECK(s.finish_terminal(report,after,*reply->resume)==response);
        // Every one of these original registered contact reports can
        // choose only its real authored terminal after the shared flag.
        auto registry=report;registry.scope.story=UINT32_MAX;registry.scope.script=script_dialogue::Person::registered;
        registry.scope.registry_identity=49;registry.registry_source="gameplay\\dialogs_"+std::string(r.level)+".xml";
        registry.effects.at("0").passive_roots=std::vector<tq::PassiveRoot>{};
        CHECK(sd::registry_source_frame(registry)&&sd::valid(registry));
        sd::Session named;auto named_offer=named.begin_topics({registry},now);CHECK(named_offer);
        auto named_choice=named.choose(registry,named_offer->token,registry.graph.id,now);
        CHECK(named_choice&&named_choice->resume&&named_choice->resume->terminal&&named_choice->npc_reply.empty());
        auto registry_after=registry;registry_after.effects.clear();registry_after.resumed_gives={std::string(r.give)};
        registry_after.info_reads[std::string(r.give)]=true;
        auto bad_source=registry_after;bad_source.registry_source=r.level=="zaton"?"gameplay\\dialogs_jupiter.xml":"gameplay\\dialogs_zaton.xml";
        CHECK(!sd::valid(bad_source)&&!named.finish_terminal(registry,bad_source,*named_choice->resume));
        auto altered=registry_after;altered.info_reads[std::string(r.branch)]=!present;
        altered.eligible={"0",response=="1"?"2":"1"};
        CHECK(sd::valid(altered)&&!named.finish_terminal(registry,altered,*named_choice->resume));
        CHECK(named.finish_terminal(registry,registry_after,*named_choice->resume)==response);
        CHECK(!named.finish_terminal(registry,registry_after,*named_choice->resume));
        auto forged=report;forged.graph.nodes[1].info="other_reward";CHECK(!sd::valid(forged));
        forged=report;forged.graph.nodes[2].action="mod.fake";CHECK(!sd::valid(forged));
        forged=report;forged.eligible.insert(response=="1"?"2":"1");CHECK(!sd::valid(forged));
        forged=report;forged.scope.managed.reset();CHECK(!sd::valid(forged));
        forged=report;forged.info_reads[std::string(r.give)]=true;CHECK(!sd::valid(forged));
    }
    auto later=f;later.graph.id="later_topic";later.graph.have={"narrative_ready"};later.effects.at("4").dialogue=later.graph.id;
    later.info_reads=after_unlock;
    CHECK(sd::valid(later));offer=s.begin(later,now);CHECK(offer);s.clear();
    auto story_changed=narrative_frame;story_changed.effects.at("4").story_info->data=&body;
    offer=s.begin(narrative_frame,now);CHECK(offer);
    CHECK(!s.choose(story_changed,offer->token,"0",now)&&!s.active());
    {
        // Actual original Jupiter A12 dialogue structure: its first member
        // phrase gives the choice flag, disabling the initial topic; the
        // original unconditional reply continues to its stock close line.
        auto staged=narrative_frame;staged.scope.managed=tq::ManagedVisit{1,2,3,&body};
        staged.graph.id="jup_a12_stalkers_choose_actor_self_dialog";
        staged.graph.have={"jup_a12_stalker_assaulter_told_story"};staged.graph.lacks={"jup_a12_actor_choose_self"};
        staged.graph.nodes={
            {"0","Choose","Choose",{},{},{},"jup_a12_actor_choose_self",{"1"},false},
            {"1","Reply","Reply",{},{},{},"",{"11"},false},
            {"11","Leave","Leave",{},{},{},"",{},true,"dialogs.break_dialog"}};
        staged.eligible={"0","1","11"};staged.passive_closes={{"11",true}};
        auto choice=flag;choice.dialogue=staged.graph.id;choice.phrase="0";choice.give_info="jup_a12_actor_choose_self";choice.label="Choose";
        choice.story_info=tq::StoryInfo{&narrative_index,&narrative_data,{}};
        choice.source_identity={"fixture","fixture","pure_original_info",choice.give_info,"0"};staged.effects={{"0",choice}};
        staged.info_reads={{"jup_a12_actor_choose_self",false},{"jup_a12_stalker_assaulter_told_story",true}};
        CHECK(sd::valid(staged));auto opened=s.begin(staged,now);CHECK(opened);
        auto chosen=s.choose(staged,opened->token,"0",now);
        CHECK(chosen&&chosen->quest&&chosen->resume&&!chosen->next&&!s.active()&&chosen->npc_reply=="Reply");
        auto after=staged;after.effects.clear();after.resumed_gives={"jup_a12_actor_choose_self"};after.info_reads["jup_a12_actor_choose_self"]=true;
        CHECK(!s.begin(after,now)); // a resumed frame cannot become a new topic
        auto old=after;old.info_reads["jup_a12_actor_choose_self"]=false;CHECK(!sd::valid(old)&&!s.resume(staged,old,*chosen->resume,now));
        auto forged=*chosen->resume;forged.successors={"0"};CHECK(!s.resume(staged,after,forged,now));
        auto onward=s.resume(staged,after,*chosen->resume,now);CHECK(onward&&onward->token!=opened->token&&onward->options.size()==1&&onward->options[0].id=="11");
        CHECK(!s.choose(after,opened->token,"0",now));
        // The real stock task edition may change between phrases. An
        // unchanged current supported original option remains selectable.
        auto fresh=after;fresh.bags.host.money+=1;CHECK(sd::valid(fresh)&&s.current(fresh,now));
        auto final=s.choose(fresh,onward->token,"11",now);CHECK(final&&final->passive_close==true&&!final->quest&&!s.active());
        CHECK(!s.resume(staged,after,*chosen->resume,now)); // old continuation ordinal cannot be reused
        auto bad=staged;bad.graph.nodes[1].have={"conditional_reply"};CHECK(!sd::valid(bad));
        bad=staged;bad.graph.nodes[0].action="unknown_effect";CHECK(!sd::valid(bad));
        bad=staged;bad.scope.managed.reset();CHECK(!sd::valid(bad));
        // A proven shared-world callback still has to be positive after
        // the canonical effect. Unknown/private callbacks cannot be
        // converted into an exception to initial topic admission.
        auto reviewed=staged;reviewed.graph.conditions={"dialogs.is_surge_not_running"};reviewed.reviewed={{"",{{"stock_surge_finished:01",true}}}};
        auto world_ok=s.begin(reviewed,now);CHECK(world_ok);
        auto world_step=s.choose(reviewed,world_ok->token,"0",now);CHECK(world_step&&world_step->resume);
        auto world_after=after;world_after.graph=reviewed.graph;world_after.reviewed=reviewed.reviewed;
        auto world_changed=world_after;world_changed.reviewed.at("").front()={"stock_surge_finished:10",false};
        CHECK(!sd::valid(world_changed)&&!s.resume(reviewed,world_changed,*world_step->resume,now));
        auto reopened=s.resume(reviewed,world_after,*world_step->resume,now);CHECK(reopened);s.clear();
        bad=staged;bad.graph.conditions={"dialogs_zaton.zat_b30_actor_has_1000"};bad.reviewed={{"",{{"money_at_least=1000",true}}}};CHECK(!sd::valid(bad));
    }
    {
        // Actual original Zaton B7 Sultan topic: the first actual NPC
        // answer remembers that he has explained the raid, then the member
        // can accept the actual original raider plan or decline. The stock
        // already-told branch is separate and cannot be randomly substituted.
        int told_index=0,told_data=0,plan_index=0,plan_data=0;
        auto npc=f;npc.scope.managed=tq::ManagedVisit{1,2,3,&body};
        npc.graph.id="zat_b7_bandit_boss_sultan_b7_give_task_dialog";
        const std::string told="zat_b7_bandit_boss_sultan_b7_give_task_dialog_told",plan="zat_b7_raider_plan";
        npc.graph.lacks={plan,"zat_b7_task_end"};
        npc.graph.nodes={
            {"0","Ask","Ask",{},{},{},"",{"1","2"},false},
            {"1","Explain","Explain",{},{told},{},told,{"11","12"},false},
            {"2","Reminder","Reminder",{told},{},{},"",{"11","12"},false},
            {"11","Accept","Accept",{},{},{},"",{"111"},false},
            {"12","Decline","Decline",{},{},{},"",{"121"},false},
            {"111","Agreed","Agreed",{},{},{},plan,{},false},
            {"121","Leave","Leave",{},{},{},"",{},false}};
        auto explain=flag;explain.dialogue=npc.graph.id;explain.phrase="1";explain.give_info=told;explain.label="Explain";explain.lacks={told};
        explain.story_info=tq::StoryInfo{&told_index,&told_data,{}};explain.source_identity={"fixture","fixture","pure_original_info",told,"0"};
        auto agree=flag;agree.dialogue=npc.graph.id;agree.phrase="111";agree.give_info=plan;agree.label="Agreed";
        agree.story_info=tq::StoryInfo{&plan_index,&plan_data,{}};agree.source_identity={"fixture","fixture","pure_original_info",plan,"0"};
        npc.eligible={"0","1","11","12","111","121"};npc.effects={{"1",explain},{"111",agree}};
        npc.info_reads={{told,false},{plan,false},{"zat_b7_task_end",false}};
        CHECK(sd::valid(npc));auto ambiguous=npc;ambiguous.eligible.insert("2");CHECK(sd::valid(ambiguous)&&!s.begin(ambiguous,now));
        auto initial=s.begin(npc,now);CHECK(initial);
        auto choice=s.choose(npc,initial->token,"0",now);
        CHECK(choice&&choice->quest&&choice->quest->give_info==told&&choice->resume&&choice->resume->effect=="1"&&choice->npc_reply=="Explain"&&!s.active());
        auto after=npc;after.effects.erase("1");after.eligible.erase("1");after.eligible.insert("2");after.resumed_gives={told};after.info_reads[told]=true;
        auto fabricated=*choice->resume;fabricated.effect="111";CHECK(!s.resume(npc,after,fabricated,now));
        auto wrong=after;wrong.scope.peer=6;CHECK(!s.resume(npc,wrong,*choice->resume,now));
        auto follow=s.resume(npc,after,*choice->resume,now);CHECK(follow&&follow->options.size()==2);
        auto task=s.choose(after,follow->token,"11",now);CHECK(task&&task->quest&&task->quest->give_info==plan&&task->npc_reply=="Agreed"&&!s.active());
        CHECK(!s.resume(npc,after,*choice->resume,now));
        auto bad=npc;bad.graph.nodes[1].action="unknown.extra";
        // An unknown action is not the reviewed pure NPC memory.
        CHECK(!s.begin(bad,now));
    }
    {
        // Exact original Vano outfit-money topic. Root 0 remembers the
        // explanation, then the stock NPC reply changes from the cold
        // lacks-flag branch to the warm has-flag branch. The later original
        // payment is a separate member choice against the actual wallet.
        int told_index=0,told_data=0,paid_index=0,paid_data=0,npc_entity=0;
        auto vano=f;vano.scope.managed=tq::ManagedVisit{1,2,3,&body};
        vano.graph.id="jup_a10_stalker_vano_outfit_money_yes";
        const std::string told="jup_a10_stalker_vano_outfit_money_yes_told",paid="jup_a10_stalker_vano_get_money";
        const std::string able="dialogs_jupiter.jup_a10_actor_has_outfit_money",unable="dialogs_jupiter.jup_a10_actor_has_not_outfit_money",fee="dialogs_jupiter.jup_a10_actor_give_outfit_money";
        vano.graph.have={"jup_a10_stalker_vano_need_outfit_told"};vano.graph.lacks={paid};
        vano.graph.nodes={
            {"0","Ask","Ask",{},{},{},told,{"1","2"},false},
            {"1","Cold","Cold",{},{told},{},told,{"11","12","13"},false},
            {"2","Warm","Warm",{told},{},{},"",{"11","12","13"},false},
            {"11","Pay","Pay",{},{},{able},paid,{"111"},false,fee},
            {"111","Thanks","Thanks",{},{},{},"",{},false},
            {"12","Cannot pay","Cannot pay",{},{},{unable},"",{"121"},false},
            {"121","Again","Again",{},{},{},"",{},false},
            {"13","Later","Later",{},{},{able},"",{"131"},false},
            {"131","Fine","Fine",{},{},{},"",{},false}};
        auto remember=flag;remember.dialogue=vano.graph.id;remember.phrase="0";remember.give_info=told;remember.label="Ask";
        remember.story_info=tq::StoryInfo{&told_index,&told_data,{}};remember.source_identity={"fixture","fixture","pure_original_info",told,"0"};
        auto cold=remember;cold.phrase="1";cold.label="Cold";cold.lacks={told};
        auto money=flag;money.dialogue=vano.graph.id;money.phrase="11";money.give_info=paid;money.label="Pay";
        money.story_info=tq::StoryInfo{&paid_index,&paid_data,{}};money.source_identity={"fixture","fixture","pure_original_info",paid,"0"};
        money.reward=tq::MintReward{fee,5000,false,true,true};
        vano.bags.guest.money=6000;vano.bags.guest.custody=personal::State{};vano.bags.guest.custody->money=6000;
        vano.bags.counterparty=tq::NpcBalance{scope.npc,scope.story,scope.agent,scope.contact,&npc_entity,100};
        vano.eligible={"0","1","11","111","121","13","131"};vano.effects={{"0",remember},{"1",cold},{"11",money}};
        vano.info_reads={{told,false},{paid,false},{"jup_a10_stalker_vano_need_outfit_told",true}};
        vano.reviewed={{"11",{{"stock_actor_wallet:positive",true}}},{"12",{{"stock_actor_wallet:negative",false}}},{"13",{{"stock_actor_wallet:positive",true}}}};
        CHECK(sd::valid(vano));auto enter=s.begin(vano,now);CHECK(enter);
        auto explained=s.choose(vano,enter->token,"0",now);CHECK(explained&&explained->quest&&explained->quest->give_info==told&&explained->resume&&explained->resume->reactive&&explained->npc_reply.empty());
        auto after=vano;after.effects.erase("0");after.effects.erase("1");after.eligible.erase("1");after.eligible.insert("2");after.resumed_gives={told};after.info_reads[told]=true;
        auto wrong=after;wrong.eligible.insert("1");CHECK(!s.resume(vano,wrong,*explained->resume,now));
        auto fake=*explained->resume;fake.reply="1";CHECK(!s.resume(vano,after,fake,now));
        auto next=s.resume(vano,after,*explained->resume,now);CHECK(next&&next->options.size()==2&&next->options[0].id=="11");
        auto transfer=s.choose(after,next->token,"11",now);CHECK(transfer&&transfer->quest&&transfer->quest->give_info==paid&&transfer->quest->reward==money.reward&&!s.active());
        // Returning later after the first original flag was already known:
        // stock duplicate receive does not grant again and still says Warm.
        auto returning=after;returning.resumed_gives.clear();auto again=s.begin(returning,now);CHECK(again);
        auto warm=s.choose(returning,again->token,"0",now);CHECK(warm&&warm->npc_reply=="Warm"&&!warm->quest&&warm->next);s.clear();
        // Original script-registered finite NPC outfit payment. Both
        // actual wallet mirrors must conserve the exact stock 5000.
        auto registry=vano;registry.scope.story=UINT32_MAX;registry.scope.script=script_dialogue::Person::vano;
        registry.registry_source="gameplay\\dialogs_jupiter.xml";
        registry.bags.counterparty->story=UINT32_MAX;
        registry.bags.guest.read_only_custody=true;registry.bags.guest.wallet_settlement=true;
        for(auto& [key,def]:registry.effects)def.passive_roots=std::vector<tq::PassiveRoot>{};
        registry.reviewed={{"11",{{"stock_actor_wallet:"+able,true}}},{"12",{{"stock_actor_wallet:"+unable,false}}},{"13",{{"stock_actor_wallet:"+able,true}}}};
        CHECK(sd::registry_source_topic(registry.graph)&&sd::registry_source_frame(registry)&&sd::valid(registry));
        sd::Session joined;auto root_offer=joined.begin_topics({registry},now);CHECK(root_offer);
        auto root_step=joined.choose(registry,root_offer->token,registry.graph.id,now);
        CHECK(root_step&&root_step->resume&&root_step->resume->reactive&&root_step->npc_reply.empty());
        auto hot=registry;hot.effects.erase("0");hot.effects.erase("1");hot.eligible.erase("1");hot.eligible.insert("2");
        hot.resumed_gives={told};hot.info_reads[told]=true;
        auto corrupt_hot=hot;corrupt_hot.info_reads[told]=false;CHECK(!joined.resume(registry,corrupt_hot,*root_step->resume,now));
        auto pay_offer=joined.resume(registry,hot,*root_step->resume,now);CHECK(pay_offer&&pay_offer->options.size()==2);
        auto payment=joined.choose(hot,pay_offer->token,"11",now);
        CHECK(payment&&payment->quest&&tq::registry_cash_payment(*payment->quest)&&payment->npc_reply=="Thanks");
        tq::Gate payments;
        tq::Snapshot actual_payment{hot.scope,*payment->quest,hot.journal,hot.bags};
        const auto debit_offer=payments.publish(actual_payment,now);CHECK(debit_offer);
        const auto receipt=payments.take(debit_offer->token,actual_payment,now);CHECK(receipt);
        const sd::InfoFlags before_flags{told,"jup_a10_stalker_vano_need_outfit_told"};
        auto after_flags=before_flags;after_flags.insert(paid);
        CHECK(!payments.claim_reward(*receipt,hot.scope,hot.journal,hot.bags));
        CHECK(payments.prepare_progress(*receipt,before_flags)&&payments.confirm_progress(*receipt,hot.scope,hot.journal,hot.bags,after_flags));
        CHECK(payments.claim_reward(*receipt,hot.scope,hot.journal,hot.bags)==money.reward);
        CHECK(!payments.claim_reward(*receipt,hot.scope,hot.journal,hot.bags));
        const auto wallets=tq::projected_bags(*payment->quest,hot.scope,hot.bags);CHECK(wallets);
        CHECK(wallets->guest.money==1000&&wallets->counterparty->money==5100&&wallets->host==hot.bags.host);
        CHECK(payments.finish(*receipt,hot.scope,hot.journal,*wallets));
        auto invalid_fee=hot;invalid_fee.bags.counterparty.reset();CHECK(!sd::valid(invalid_fee));
        invalid_fee=hot;invalid_fee.scope.script=script_dialogue::Person::beard;CHECK(!sd::valid(invalid_fee));
        invalid_fee=hot;invalid_fee.effects["11"].reward->amount=4999;CHECK(!sd::valid(invalid_fee));
        invalid_fee=hot;invalid_fee.bags.guest.wallet_settlement=false;CHECK(!sd::valid(invalid_fee));
        // Absence/below-threshold admits only the actual authored no-money
        // response, not a projected debit or a new conversation grant.
        auto broke=hot;broke.bags.guest.money=4999;broke.bags.guest.custody->money=4999;
        broke.effects.erase("11");broke.eligible.erase("11");broke.eligible.erase("13");broke.eligible.insert("12");
        broke.reviewed["11"][0].passed=false;broke.reviewed["13"][0].passed=false;broke.reviewed["12"][0].passed=true;
        broke.resumed_gives.clear();CHECK(sd::valid(broke));
        auto below=joined.begin_topics({broke},now);CHECK(below);
        auto reminder=joined.choose(broke,below->token,broke.graph.id,now);
        CHECK(reminder&&reminder->next&&reminder->next->options.size()==1&&reminder->next->options.front().id=="12");
        CHECK(!joined.choose(broke,reminder->next->token,"11",now));joined.clear();
        auto bad=vano;bad.graph.nodes[1].lacks={"other_flag"};CHECK(!sd::valid(bad));
        bad=vano;bad.graph.nodes[2].action="unreviewed";CHECK(!sd::valid(bad));
    }
    {
        // Actual original Vano debt quest graph: his first explanation
        // remembers the story, then the original NPC gives the task and
        // 5000 credit before the authored final member close. The member
        // close cannot replay that credit and a different wallet cannot
        // continue the already committed original receipt.
        int told_index=0,told_data=0,task_index=0,task_data=0,end_index=0,end_data=0;
        auto vano=f;vano.scope.managed=tq::ManagedVisit{1,2,3,&body};vano.graph.id="jup_a10_vano_give_duty";
        const std::string told="jup_a10_vano_told_story",quest="jup_a10_vano_give_task",ended="jup_a10_vano_give_task_end",bandit_out="jup_a10_bandit_out",credit="dialogs_jupiter.jup_a10_vano_give_money";
        vano.graph.lacks={quest,ended};vano.graph.nodes={
            {"0","Ask","Ask",{},{},{},"",{"1","2"},false},
            {"1","Story","Story",{},{told},{},"",{"11","1112"},false},
            {"2","Reminder","Reminder",{told},{},{},"",{"111111","111113","111112"},false},
            {"11","Hear","Hear",{},{},{},"",{"111"},false},
            {"111","Continue","Continue",{},{},{},"",{"1111","1112"},false},
            {"1111","Ask more","Ask more",{},{},{},"",{"11111"},false},
            {"11111","Explained","Explained",{},{},{},told,{"111111","111113","111112"},false},
            {"1112","Leave now","Leave now",{},{},{},"",{},false},
            {"111111","Accept","Accept",{},{bandit_out},{},"",{"1111111"},false},
            {"1111111","Here","Here",{},{},{},quest,{"11111111"},false,credit},
            {"11111111","Close","Close",{},{},{},"",{},true,"dialogs.break_dialog"},
            {"111113","Already done","Already done",{bandit_out},{},{},"",{"1111131"},false},
            {"1111131","Received","Received",{},{},{},ended,{},false,credit},
            {"111112","Later","Later",{},{},{},"",{},false},
            {"12","","",{},{},{},"",{},false}};
        // Exact original empty isolated XML row 12 is not loaded by stock
        // AddPhrase starting at 0. It is the only row normalization may omit.
        auto edited=vano.graph;edited.nodes.back().action="hidden";sd::strip_dormant_leaves(edited);CHECK(!sd::roles(edited));
        edited=vano.graph;edited.nodes.front().next.push_back("12");sd::strip_dormant_leaves(edited);CHECK(!sd::roles(edited));
        edited=vano.graph;edited.nodes.back().id="0";sd::strip_dormant_leaves(edited);CHECK(!sd::roles(edited));
        sd::strip_dormant_leaves(vano.graph);CHECK(vano.graph.nodes.size()==14&&sd::roles(vano.graph));
        auto explain=flag;explain.dialogue=vano.graph.id;explain.phrase="11111";explain.give_info=told;explain.label="Explained";
        explain.story_info=tq::StoryInfo{&told_index,&told_data,{}};explain.source_identity={"fixture","fixture","pure_original_info",told,"0"};
        auto pay=flag;pay.dialogue=vano.graph.id;pay.phrase="1111111";pay.give_info=quest;pay.label="Here";
        pay.story_info=tq::StoryInfo{&task_index,&task_data,{}};pay.source_identity={"fixture","fixture","pure_original_info",quest,"0"};
        pay.reward=tq::MintReward{credit,5000,false,false,false};
        auto alternative=pay;alternative.phrase="1111131";alternative.give_info=ended;alternative.label="Received";
        alternative.story_info=tq::StoryInfo{&end_index,&end_data,{}};alternative.source_identity={"fixture","fixture","pure_original_info",ended,"0"};
        vano.bags.guest.money=100;vano.bags.guest.custody=personal::State{};vano.bags.guest.custody->money=100;
        vano.eligible={"0","1","11","111","1111","11111","1112","111111","1111111","11111111","1111131","111112"};
        vano.effects={{"11111",explain},{"1111111",pay},{"1111131",alternative}};vano.passive_closes={{"11111111",true}};
        vano.info_reads={{told,false},{quest,false},{ended,false},{bandit_out,false}};
        CHECK(sd::valid(vano));auto enter=s.begin(vano,now);CHECK(enter);
        auto first=s.choose(vano,enter->token,"0",now);CHECK(first&&first->next);
        auto second=s.choose(vano,first->next->token,"11",now);CHECK(second&&second->next);
        auto explanation=s.choose(vano,second->next->token,"1111",now);CHECK(explanation&&explanation->quest&&explanation->resume&&explanation->quest->give_info==told);
        auto after=vano;after.effects.erase("11111");after.eligible.erase("1");after.eligible.insert("2");after.resumed_gives={told};after.info_reads[told]=true;
        auto next=s.resume(vano,after,*explanation->resume,now);CHECK(next&&next->options[0].id=="111111");
        auto received=s.choose(after,next->token,"111111",now);CHECK(received&&received->quest&&received->quest->give_info==quest&&received->quest->reward==pay.reward&&received->resume&&!received->next);
        auto settled=after;settled.effects.erase("1111111");settled.resumed_gives.insert(quest);settled.info_reads[quest]=true;
        CHECK(!s.resume(after,settled,*received->resume,now)); // unchanged wallet is NOT the actual credit
        settled.bags.guest.money+=5000;*settled.bags.guest.custody->money+=5000;
        auto final=s.resume(after,settled,*received->resume,now);CHECK(final&&final->options.size()==1&&final->options[0].id=="11111111");
        auto close=s.choose(settled,final->token,"11111111",now);CHECK(close&&close->passive_close==true&&!close->quest&&!s.active());
        CHECK(!s.resume(after,settled,*received->resume,now));
        // This is the actual same original dialogue when Vano's ALife
        // identity is SCRIPT-registered rather than a numeric story ID.
        auto registered=vano;
        registered.scope.story=UINT32_MAX;registered.scope.script=script_dialogue::Person::vano;
        registered.registry_source="gameplay\\dialogs_jupiter.xml";
        registered.bags.guest.read_only_custody=true;registered.bags.guest.wallet_settlement=true;
        for(auto& [key,definition]:registered.effects)definition.passive_roots=std::vector<tq::PassiveRoot>{};
        CHECK(sd::registry_source_topic(registered.graph)&&sd::registry_source_frame(registered)&&sd::valid(registered));
        sd::Session native_visit;auto active=native_visit.begin_topics({registered},now);CHECK(active);
        auto r1=native_visit.choose(registered,active->token,registered.graph.id,now);CHECK(r1&&r1->next);
        auto r2=native_visit.choose(registered,r1->next->token,"11",now);CHECK(r2&&r2->next);
        auto r3=native_visit.choose(registered,r2->next->token,"1111",now);
        CHECK(r3&&r3->resume&&r3->quest&&r3->quest->give_info==told);
        auto live=registered;live.effects.erase("11111");live.eligible.erase("1");live.eligible.insert("2");
        live.resumed_gives={told};live.info_reads[told]=true;
        auto continued=native_visit.resume(registered,live,*r3->resume,now);CHECK(continued);
        auto r4=native_visit.choose(live,continued->token,"111111",now);
        CHECK(r4&&r4->resume&&r4->quest&&tq::registry_cash_credit(*r4->quest)&&sd::registry_staged_effect(live,*r4->quest));
        auto r5=live;r5.effects.erase("1111111");r5.resumed_gives.insert(quest);r5.info_reads[quest]=true;
        CHECK(!native_visit.resume(live,r5,*r4->resume,now));
        r5.bags.guest.money+=5000;*r5.bags.guest.custody->money+=5000;
        const auto registered_close=native_visit.resume(live,r5,*r4->resume,now);CHECK(registered_close);
        auto r6=native_visit.choose(r5,registered_close->token,"11111111",now);
        CHECK(r6&&r6->passive_close==true&&!r6->quest&&!native_visit.active());
        CHECK(!native_visit.resume(live,r5,*r4->resume,now));
        auto bad=vano;bad.graph.nodes[10].finalizer=false;CHECK(!sd::valid(bad));
        bad=vano;bad.effects.at("1111111").reward->stock_member_first=true;CHECK(!sd::valid(bad));
        bad=vano;bad.passive_closes.clear();CHECK(!sd::valid(bad));
    }
    // Exact direct stock give_info_portion on the guest's own utterance
    // is the same real flag effect, not an added XML give_info.
    auto direct_narrative=narrative_frame;direct_narrative.graph.nodes[4].info.clear();
    direct_narrative.graph.nodes[2].action="tell_original_story";auto direct_flag=flag;direct_flag.phrase="2";direct_flag.label="Yes";
    direct_flag.info_action=tq::InfoAction{"tell_original_story",flag.give_info,false};
    direct_narrative.effects={{"2",direct_flag}};
    CHECK(sd::valid(direct_narrative));offer=s.begin(direct_narrative,now);CHECK(offer);
    first=s.choose(direct_narrative,offer->token,"0",now);CHECK(first&&first->next);
    done=s.choose(direct_narrative,first->next->token,"2",now);
    CHECK(done&&done->quest&&done->quest->kind==tq::Kind::story&&done->quest->info_action);
    // Exact original single XML disable_info or reviewed direct bound
    // action. Neither may silently omit another loaded info effect.
    auto removal=narrative_frame;removal.graph.nodes[4].info.clear();removal.graph.nodes[4].disable=flag.give_info;
    auto remove_flag=flag;remove_flag.kind=tq::Kind::story_disable;remove_flag.source_identity[2]="pure_original_info_disable";
    removal.effects={{"4",remove_flag}};
    CHECK(sd::valid(removal));offer=s.begin(removal,now);CHECK(offer);
    first=s.choose(removal,offer->token,"0",now);CHECK(first&&first->next);
    done=s.choose(removal,first->next->token,"2",now);
    CHECK(done&&done->quest&&done->quest->kind==tq::Kind::story_disable&&done->quest->give_info==flag.give_info);
    auto no_proof=removal;no_proof.effects.clear();offer=s.begin(no_proof,now);CHECK(offer);
    first=s.choose(no_proof,offer->token,"0",now);CHECK(first&&first->next&&first->next->options.size()==1&&first->next->options.front().id=="3");s.clear();
    auto mixed=removal;mixed.graph.nodes[4].info="other_grant";CHECK(!sd::valid(mixed)); // proof covers removal only
    auto mixed_pair=narrative_frame;mixed_pair.graph.nodes[4].disable="old_story";
    int previous_index=0,previous_data=0;
    auto pair=flag;pair.kind=tq::Kind::story_replace;pair.source_identity[2]="pure_original_info_replace";
    pair.replacement=tq::StoryRemoval{"old_story",{&previous_index,&previous_data,{"previous_topic"}}};
    mixed_pair.effects={{"4",pair}};CHECK(sd::valid(mixed_pair));
    offer=s.begin(mixed_pair,now);CHECK(offer);first=s.choose(mixed_pair,offer->token,"0",now);CHECK(first&&first->next);
    done=s.choose(mixed_pair,first->next->token,"2",now);
    CHECK(done&&done->quest&&done->quest->kind==tq::Kind::story_replace&&done->quest->replacement->flag=="old_story");
    auto forged_pair=mixed_pair;forged_pair.graph.nodes[4].disable="another";CHECK(!sd::valid(forged_pair));
    forged_pair=mixed_pair;forged_pair.graph.nodes[4].disable=flag.give_info;CHECK(!sd::valid(forged_pair));
    forged_pair=mixed_pair;forged_pair.graph.nodes[4].action="unknown";CHECK(!sd::valid(forged_pair));
    // A genuine multi-give terminal phrase is not a single-flag receipt.
    auto multi_frame=narrative_frame;multi_frame.graph.nodes[4].more_info={"second_flag","third_flag"};
    auto multi_flag=flag;multi_flag.kind=tq::Kind::story_sequence;multi_flag.source_identity[2]="pure_original_info_sequence";
    int multi_catalogue=0,second_data=0,third_index=0,third_data=0;
    multi_flag.story_additions={{"second_flag",{nullptr,&second_data,{},&multi_catalogue,4}},{"third_flag",{&third_index,&third_data,{}}}};
    multi_frame.effects={{"4",multi_flag}};CHECK(sd::valid(multi_frame));
    offer=s.begin(multi_frame,now);CHECK(offer);first=s.choose(multi_frame,offer->token,"0",now);CHECK(first&&first->next);
    done=s.choose(multi_frame,first->next->token,"2",now);CHECK(done&&done->quest&&done->quest->story_additions==multi_flag.story_additions);
    auto wrong_sequence=multi_frame;std::reverse(wrong_sequence.graph.nodes[4].more_info.begin(),wrong_sequence.graph.nodes[4].more_info.end());CHECK(!sd::valid(wrong_sequence));
    wrong_sequence=multi_frame;wrong_sequence.effects={{"4",flag}};CHECK(!sd::valid(wrong_sequence));
    {
        namespace c=stock_campaign_custody;
        const auto* friends=c::find("dialogs_zaton.zat_b44_actor_has_not_pda_global");CHECK(friends);
        for(unsigned mask=0;mask<4;++mask){
            int reads=0;
            const auto passes=c::evaluate(*friends,[&](std::string_view sec)->std::optional<bool>{++reads;return bool(mask&(sec==friends->sections[0]?1u:2u));});
            CHECK(passes&&*passes==(mask!=3u)&&reads==2);
        }
        CHECK(!c::evaluate(*friends,[&](std::string_view s)->std::optional<bool>{return s==friends->sections[0]?std::optional<bool>(false):std::nullopt;}));
        auto lair=multi_frame;lair.scope.managed=tq::ManagedVisit{1,2,3,&body};
        lair.graph={c::lair,"",0,{"zat_b38_den_of_the_bloodsucker_inform_stalkers_give_task"},
            {c::lair_done,"zat_b57_den_of_the_bloodsucker_tell_stalkers_about_destroy_lair_give"},{},{
                {"0",std::string(c::lair)+"_0","Question",{},{},{},"",{"1"},false},
                {"1",std::string(c::lair)+"_1","Answer",{},{},{},"",{"13","11","12"},false},
                {"12",std::string(c::lair)+"_12","Leave",{},{},{},"",{},false},
                {"11",std::string(c::lair)+"_11","No gas",{},{},{"dialogs_zaton.actor_has_not_gas"},c::lair_done,{},false,"","",{c::gas_task}},
                {"13",std::string(c::lair)+"_13","Have gas",{},{},{"dialogs_zaton.actor_has_gas"},"",{"131"},false},
                {"131",std::string(c::lair)+"_131","Proceed",{},{},{},c::gas_task,{},false,"","",{c::lair_done}}}};
        auto actual=multi_flag;actual.dialogue=c::lair;actual.phrase="11";actual.give_info=c::lair_done;actual.label="No gas";
        actual.source_identity={"fixture","fixture","pure_original_info_sequence",actual.give_info,"0"};
        actual.story_info=tq::StoryInfo{&narrative_index,&narrative_data,{}};
        actual.story_additions={{c::gas_task,{&third_index,&third_data,{}}}};
        auto present=actual;present.phrase="131";present.give_info=c::gas_task;present.label="Proceed";present.source_identity[3]=present.give_info;
        present.story_info=tq::StoryInfo{&third_index,&third_data,{}};present.story_additions={{c::lair_done,{&narrative_index,&narrative_data,{}}}};
        CHECK(tq::valid(actual)&&tq::valid(present));
        for(bool has:{false,true}){
            lair.effects={{"131",present}};
            if(!has)lair.effects.emplace("11",actual);
            const auto read=std::string("stock_campaign_custody:42:")+(has?"24:":"none:");
            lair.reviewed={{"11",{{read,!has}}},{"13",{{read,has}}}};
            lair.eligible={"0","1","12","131"};lair.eligible.insert(has?"13":"11");
            auto registered_lair=lair;registered_lair.scope.story=UINT32_MAX;
            registered_lair.scope.script=script_dialogue::Person::beard;
            registered_lair.registry_source="gameplay\\dialogs_zaton.xml";
            registered_lair.info_reads={{"zat_b38_den_of_the_bloodsucker_inform_stalkers_give_task",true},
                {c::lair_done,false},{c::gas_task,false},{"zat_b57_den_of_the_bloodsucker_tell_stalkers_about_destroy_lair_give",false}};
            const auto proof="stock_campaign_custody:"+std::to_string(registered_lair.scope.npc)+":"+(has?"24:":"none:");
            registered_lair.reviewed={{"11",{{proof,!has}}},{"13",{{proof,has}}}};
            int gas_object=0;if(has)registered_lair.bags.host.items={{24,&gas_object,1.f}};
            for(auto& [key,definition]:registered_lair.effects)definition.passive_roots=std::vector<tq::PassiveRoot>{};
            CHECK(sd::registry_source_frame(registered_lair)&&sd::valid(registered_lair));
            auto wrong_custody=registered_lair;wrong_custody.reviewed["13"].front().shape="stock_campaign_custody:42:none:";
            CHECK(!sd::valid(wrong_custody));
            wrong_custody=registered_lair;wrong_custody.reviewed["11"].front().shape=proof+"none:";CHECK(!sd::valid(wrong_custody));
            if(has){wrong_custody=registered_lair;wrong_custody.bags.host.items.clear();CHECK(!sd::valid(wrong_custody));}
            sd::Session actual_visit;const auto ro=actual_visit.begin_topics({registered_lair},now);
            CHECK(ro);
            const auto rv=actual_visit.choose(registered_lair,ro->token,registered_lair.graph.id,now);
            CHECK(rv&&rv->next&&rv->next->options.size()==2);
            const auto finished=actual_visit.choose(registered_lair,rv->next->token,has?"13":"11",now);
            CHECK(finished&&finished->quest&&finished->quest->give_info==(has?c::gas_task:c::lair_done));
            CHECK(sd::valid(lair));auto op=s.begin(lair,now);CHECK(op);
            auto first=s.choose(lair,op->token,"0",now);CHECK(first&&first->next&&first->next->options.size()==2);
            auto stale=lair;stale.reviewed["13"][0].shape="stock_campaign_custody:42:999:";
            CHECK(!sd::valid(stale)&&!s.choose(stale,first->next->token,has?"13":"11",now));
            s.clear();op=s.begin(lair,now);CHECK(op);first=s.choose(lair,op->token,"0",now);CHECK(first&&first->next);
            auto end=s.choose(lair,first->next->token,has?"13":"11",now);
            CHECK(end&&end->quest&&end->quest->give_info==(has?c::gas_task:c::lair_done)&&
                  end->quest->story_additions.front().flag==(has?c::lair_done:c::gas_task)&&!s.active());
        }
        // The same original object predicate can belong to distinct stock
        // owners/locations. Check the original give speaker and full guards,
        // actual canonical host object identity, and no cross-topic lookup.
        unsigned lead_count=0;int lead_object=0;
        for(const auto& r:c::rules)if(!r.grant.empty()&&!r.terminal_close){
            ++lead_count;const std::string topic(r.topic),give(r.grant),speaker=r.member_gives?"0":"1";
            CHECK(c::find(r.callback,r.topic,"")==&r&&!c::find(r.callback,r.topic,"1"));
            CHECK(!c::find(r.callback)); // this callback has other exact owners
            auto lead=narrative_frame;lead.scope.managed=tq::ManagedVisit{1,2,3,&body};
            lead.scope.story=UINT32_MAX;lead.scope.script=script_dialogue::Person::registered;lead.scope.registry_identity=47;
            lead.registry_source="gameplay\\dialogs_"+std::string(r.level)+".xml";
            std::vector<std::string> have,lacks;
            if(!r.required.empty())have.emplace_back(r.required);
            if(!r.excluded.empty())lacks.emplace_back(r.excluded);
            if(!r.extra_excluded.empty())lacks.emplace_back(r.extra_excluded);
            lacks.push_back(give);
            if(r.profile==script_dialogue::beard_key){lead.scope.script=script_dialogue::Person::beard;lead.scope.registry_identity=0;}
            lead.graph={topic,"",0,have,lacks,{std::string(r.callback)}, {
                {"0",topic+"_0","Question",{},{},{},r.member_gives?give:"",{"1"},false},
                {"1",topic+"_1","Answer",{},{},{},r.member_gives?"":give,{},false}}};
            auto d=flag;d.dialogue=topic;d.phrase=speaker;d.give_info=give;d.label=r.member_gives?"Question":"Answer";
            d.source_identity={"fixture","fixture","pure_original_info",give,"0"};
            d.story_info=tq::StoryInfo{&narrative_index,&narrative_data,{}};d.passive_roots=std::vector<tq::PassiveRoot>{};
            lead.effects={{speaker,d}};lead.bags.host.items={{24,&lead_object,1.f}};
            lead.eligible={"0","1"};lead.info_reads={{give,false}};
            if(!r.required.empty())lead.info_reads[std::string(r.required)]=true;
            if(!r.excluded.empty())lead.info_reads[std::string(r.excluded)]=false;
            if(!r.extra_excluded.empty())lead.info_reads[std::string(r.extra_excluded)]=false;
            lead.reviewed={{"",{{"stock_campaign_custody:"+std::to_string(lead.scope.npc)+":24:",true}}}};
            CHECK(sd::registry_source_topic(lead.graph)&&sd::registry_source_frame(lead)&&sd::valid(lead));
            sd::Session visit;const auto initial=visit.begin_topics({lead},now);CHECK(initial);
            const auto sealed=visit.choose(lead,initial->token,topic,now);
            CHECK(sealed&&sealed->quest&&sealed->quest->give_info==give&&sealed->quest->phrase==speaker&&!sealed->next&&!visit.active());
            CHECK(!visit.choose(lead,initial->token,topic,now));
            auto bad=lead;bad.bags.host.items.clear();CHECK(!sd::valid(bad));
            bad=lead;bad.reviewed[""][0].shape="stock_campaign_custody:42:none:";CHECK(!sd::valid(bad));
            bad=lead;bad.info_reads[give]=true;CHECK(!sd::valid(bad));
            bad=lead;bad.registry_source=r.level=="zaton"?"gameplay\\dialogs_jupiter.xml":"gameplay\\dialogs_zaton.xml";CHECK(!sd::valid(bad));
            bad=lead;std::swap(bad.graph.nodes[0].info,bad.graph.nodes[1].info);CHECK(!sd::roles(bad.graph));
            if(!r.excluded.empty()){bad=lead;bad.info_reads[std::string(r.excluded)]=true;CHECK(!sd::valid(bad));}
            if(!r.extra_excluded.empty()){bad=lead;bad.info_reads[std::string(r.extra_excluded)]=true;CHECK(!sd::valid(bad));}
            if(!r.required.empty()){bad=lead;bad.info_reads[std::string(r.required)]=false;CHECK(!sd::valid(bad));}
        }
        CHECK(lead_count==11);
        // Cardan's exact original Product 62 display is a story flag on
        // the final MEMBER phrase and a stock close; no hand-in or reward.
        const auto* show=c::lead("zat_b3_stalker_tech_produce_62_show");CHECK(show&&show->shared_speaker&&show->terminal_close);
        auto show_frame=narrative_frame;show_frame.scope.managed=tq::ManagedVisit{1,2,3,&body};
        show_frame.scope.story=UINT32_MAX;show_frame.scope.script=script_dialogue::Person::registered;show_frame.scope.registry_identity=47;
        show_frame.registry_source="gameplay\\dialogs_zaton.xml";
        const std::string topic(show->topic),give(show->grant);
        show_frame.graph={topic,"",0,{},{give},{std::string(show->callback)}, {
            {"0",topic+"_0","Show",{},{},{},"",{"1"},false},
            {"1",topic+"_1","Reply",{},{},{},"",{"2"},false},
            {"2",topic+"_2","Finish",{},{},{},give,{},true,"dialogs.break_dialog"}}};
        auto close=flag;close.dialogue=topic;close.phrase="2";close.give_info=give;close.label="Finish";
        close.source_identity={topic+"_2",topic+"_2","pure_original_info",give,"0"};
        close.story_info=tq::StoryInfo{&narrative_index,&narrative_data,{}};close.passive_roots=std::vector<tq::PassiveRoot>{};close.close_member_first=true;
        show_frame.effects={{"2",close}};show_frame.bags.host.items={{24,&lead_object,1.f}};
        show_frame.eligible={"0","1","2"};show_frame.info_reads={{give,false}};
        show_frame.reviewed={{"",{{"stock_campaign_custody:"+std::to_string(show_frame.scope.npc)+":24:",true}}}};
        CHECK(sd::registry_source_topic(show_frame.graph)&&sd::registry_source_frame(show_frame)&&sd::valid(show_frame));
        sd::Session show_visit;auto menu=show_visit.begin_topics({show_frame},now);CHECK(menu);
        auto answer=show_visit.choose(show_frame,menu->token,topic,now);CHECK(answer&&answer->next&&!answer->quest);
        auto final=show_visit.choose(show_frame,answer->next->token,"2",now);
        CHECK(final&&final->quest&&final->quest->give_info==give&&final->quest->close_member_first==true&&!show_visit.active());
        auto wrong=show_frame;wrong.bags.host.items.clear();CHECK(!sd::valid(wrong));
        wrong=show_frame;wrong.graph.nodes.back().action="dialogs_zaton.give_actor_zat_a23_access_card";CHECK(!sd::registry_source_topic(wrong.graph));
        wrong=show_frame;wrong.info_reads[give]=true;CHECK(!sd::valid(wrong));
        auto bad=lair;bad.graph.nodes.back().action="mod.fake";CHECK(!sd::roles(bad.graph));
        bad=lair;bad.graph.nodes[3].info=c::gas_task;CHECK(!sd::roles(bad.graph));
    }
    {
        namespace ps=stock_pripyat_start;
        const auto line=[](std::string topic,std::string id,std::vector<std::string> next,std::string info={},
            std::vector<std::string> have={},std::vector<std::string> lacks={},std::string action={},std::vector<std::string> more={}){
            return sd::Node{id,topic+"_"+id,id,std::move(have),std::move(lacks),{},std::move(info),std::move(next),false,std::move(action),"",std::move(more)};
        };
        auto task=multi_frame;task.scope.managed=tq::ManagedVisit{1,2,3,&body};
        task.graph={ps::mission,"",0,{},{ps::mission_done},{},{
            line(ps::mission,"0",{"1"}),line(ps::mission,"1",{"11"}),line(ps::mission,"11",{"111"}),
            line(ps::mission,"111",{"1111"}),line(ps::mission,"1111",{"11111"}),line(ps::mission,"11111",{"111111"}),
            line(ps::mission,"111111",{},"pri_a17_give_task_get_gauss_rifle",{},{},{},{ps::mission_done})}};
        auto actual=multi_flag;actual.dialogue=ps::mission;actual.phrase="111111";actual.give_info="pri_a17_give_task_get_gauss_rifle";actual.label="111111";
        actual.source_identity={"fixture","fixture","pure_original_info_sequence",actual.give_info,"0"};
        actual.story_info=tq::StoryInfo{&narrative_index,&narrative_data,{}};
        actual.story_additions={{ps::mission_done,{&third_index,&third_data,{}}}};
        CHECK(tq::valid(actual));
        task.effects={{"111111",actual}};task.info_reads={{ps::mission_done,false},{actual.give_info,false}};task.eligible.clear();
        for(const auto& row:task.graph.nodes)task.eligible.insert(row.id);
        // Earlier fixtures only exercised anonymous numeric contacts and
        // therefore missed the actual source-derived script identity gate.
        const auto registered_kovalsky=[](sd::Frame frame){
            frame.scope.story=UINT32_MAX;frame.scope.script=script_dialogue::Person::kovalsky;
            frame.registry_source="gameplay\\dialogs_pripyat.xml";frame.bags.counterparty.reset();
            for(auto& row:frame.effects)row.second.passive_roots=std::vector<tq::PassiveRoot>{};
            return frame;
        };
        auto real_task=registered_kovalsky(task);
        CHECK(sd::registry_source_topic(real_task.graph)&&sd::registry_source_frame(real_task)&&sd::valid(real_task));
        auto wrong_owner=real_task;wrong_owner.scope.script=script_dialogue::Person::beard;
        CHECK(!sd::registry_source_frame(wrong_owner)&&!sd::valid(wrong_owner));
        wrong_owner=real_task;wrong_owner.registry_source="gameplay\\dialogs_zaton.xml";
        CHECK(!sd::registry_source_frame(wrong_owner)&&!sd::valid(wrong_owner));
        wrong_owner=real_task;wrong_owner.graph.nodes.back().info="foreign_grant";
        CHECK(!sd::registry_source_topic(wrong_owner.graph));
        wrong_owner=real_task;wrong_owner.graph.generic_npc_opening=true;
        CHECK(!sd::registry_source_topic(wrong_owner.graph));
        CHECK(sd::valid(task)&&!sd::roles(task.graph)->at("0")&&sd::roles(task.graph)->at("1"));
        CHECK(sd::opening_text_key(task)==std::optional<std::string>(std::string(ps::mission)+"_0"));
        auto op=s.begin(task,now);CHECK(op&&op->options.size()==1&&op->options.front().id=="1");
        CHECK(!s.choose(task,op->token,"0",now)); // NPC instruction is never a member choice
        auto answer=s.choose(task,op->token,"1",now);CHECK(answer&&answer->next&&answer->npc_reply=="11");
        answer=s.choose(task,answer->next->token,"111",now);CHECK(answer&&answer->next&&answer->npc_reply=="1111");
        answer=s.choose(task,answer->next->token,"11111",now);
        CHECK(answer&&answer->quest&&answer->quest->give_info==actual.give_info&&answer->quest->story_additions.front().flag==ps::mission_done&&!s.active());
        auto tampered=task;tampered.info_reads[ps::mission_done]=true;CHECK(!sd::valid(tampered));
        auto gauss=task;const char* has="pri_a17_actor_has_gauss_rifle";const char* dead="pri_a17_recon_squad_dead";const char* injuries="pri_a17_reacon_squad_casualties";
        gauss.graph={ps::gauss,"",0,{},{},{},{
            line(ps::gauss,"0",{"1","2","3","4","5"}),
            line(ps::gauss,"1",{"11"},ps::told,{has},{ps::told,dead,injuries}),line(ps::gauss,"2",{"21"},ps::told,{has,injuries},{dead,ps::told}),
            line(ps::gauss,"3",{"31"},ps::told,{has,dead},{ps::told}),
            line(ps::gauss,"11",{"4","5"}),line(ps::gauss,"21",{"4","5"}),line(ps::gauss,"31",{"4","5"}),
            line(ps::gauss,"4",{"41"},{},{has,ps::told}),line(ps::gauss,"41",{"411"}),line(ps::gauss,"411",{"4111"},ps::got_gauss),line(ps::gauss,"4111",{}),
            line(ps::gauss,"5",{"51"},{},{},{has}),line(ps::gauss,"51",{"511"}),line(ps::gauss,"511",{},{},{},{},"dialogs.break_dialog")}};
        gauss.passive_closes={{"511",true}};gauss.info_reads={{ps::mission_done,true},{ps::recon_done,true},{ps::got_gauss,false},{has,true},{ps::told,false},{dead,false},{injuries,false}};
        const auto recheck=[](sd::Frame& f){
            f.eligible.clear();for(const auto& n:f.graph.nodes){
                bool ok=true;for(const auto& k:n.have)ok&=f.info_reads.at(k);for(const auto& k:n.lacks)ok&=!f.info_reads.at(k);
                if(ok)f.eligible.insert(n.id);
            }
        };
        const auto effect=[&](const char* id,const char* grant){
            auto d=flag;d.dialogue=ps::gauss;d.phrase=id;d.label=id;d.give_info=grant;d.source_identity={"fixture","fixture","pure_original_info",grant,"0"};
            d.story_info=tq::StoryInfo{&narrative_index,&narrative_data,{}};
            const auto* node=gauss.graph.get(id);d.have=node->have;d.lacks=node->lacks;return d;
        };
        gauss.effects={{"1",effect("1",ps::told)},{"411",effect("411",ps::got_gauss)}};
        CHECK(tq::valid(gauss.effects.at("1"))&&tq::valid(gauss.effects.at("411")));recheck(gauss);
        auto real_gauss=registered_kovalsky(gauss);
        CHECK(sd::registry_source_topic(real_gauss.graph)&&sd::registry_source_frame(real_gauss)&&sd::valid(real_gauss));
        CHECK(sd::valid(gauss)&&sd::opening_text_key(gauss)==std::optional<std::string>(std::string(ps::gauss)+"_0"));op=s.begin(gauss,now);CHECK(op&&op->options.size()==1&&op->options.front().id=="1");
        answer=s.choose(gauss,op->token,"1",now);CHECK(answer&&answer->quest&&answer->resume&&answer->quest->give_info==ps::told&&answer->npc_reply=="11");
        auto fresh=gauss;fresh.info_reads[ps::told]=true;fresh.resumed_gives={ps::told};fresh.effects.erase("1");recheck(fresh);
        auto next=s.resume(gauss,fresh,*answer->resume,now);CHECK(next&&next->options.size()==1&&next->options.front().id=="4");
        answer=s.choose(fresh,next->token,"4",now);CHECK(answer&&answer->next&&answer->npc_reply=="41");
        answer=s.choose(fresh,answer->next->token,"411",now);CHECK(answer&&answer->quest&&answer->quest->give_info==ps::got_gauss&&!s.active());
        tampered=gauss;tampered.info_reads[ps::recon_done]=false;CHECK(!sd::valid(tampered));
        tampered=gauss;tampered.graph.nodes[2].action="mod.fake";CHECK(!sd::roles(tampered.graph));
        auto evac=task;
        const auto dummy=[](std::string id,std::vector<std::string> next,std::vector<std::string> have={},std::vector<std::string> lacks={},std::string give={}){
            return sd::Node{id,"","",std::move(have),std::move(lacks),{},std::move(give),std::move(next),false};
        };
        evac.graph={ps::evacuation,"",0,{},{},{},{
            dummy("0",{"1","2"}),dummy("1",{"11","12"},{ps::instructions}),dummy("2",{"21"},{},{ps::instructions}),
            line(ps::evacuation,"21",{}),line(ps::evacuation,"12",{},{},{ps::ready}),
            line(ps::evacuation,"11",{"111","101"},{},{},{ps::ready}),
            line(ps::evacuation,"111",{"1111"},{},{},{ps::supplies}),line(ps::evacuation,"1111",{"11111"}),
            dummy("101",{"1011"},{ps::supplies}),dummy("1011",{},{},{},ps::ready),
            line(ps::evacuation,"11111",{},ps::ready,{},{}, "dialogs.break_dialog")}};
        evac.graph.nodes.back().finalizer=true;
        auto supplied=flag;supplied.dialogue=ps::evacuation;supplied.phrase="1011";supplied.give_info=ps::ready;supplied.label="11";
        supplied.source_identity={"",std::string(ps::evacuation)+"_11","pure_original_info",ps::ready,"0"};
        supplied.story_info=tq::StoryInfo{&narrative_index,&narrative_data,{}};
        auto unsupplied=supplied;unsupplied.phrase="11111";unsupplied.label="11111";
        unsupplied.source_identity[0]=unsupplied.source_identity[1]=std::string(ps::evacuation)+"_11111";unsupplied.close_member_first=true;
        CHECK(tq::valid(supplied)&&tq::valid(unsupplied));
        evac.effects={{"1011",supplied},{"11111",unsupplied}};
        for(bool supplied_now:{false,true}){
            evac.info_reads={{ps::instructions,true},{ps::ready,false},{ps::supplies,supplied_now}};recheck(evac);
            auto real_evac=registered_kovalsky(evac);
            CHECK(sd::registry_source_topic(real_evac.graph)&&sd::registry_source_frame(real_evac)&&sd::valid(real_evac));
            CHECK(bool(sd::automatic_evacuation(real_evac))==supplied_now);
            CHECK(sd::valid(evac)&&sd::opening_text_key(evac)==std::optional<std::string>(std::string(ps::evacuation)+"_11"));op=s.begin(evac,now);
            if(supplied_now){const auto* automatic=sd::automatic_evacuation(evac);
                CHECK(!op&&!s.active()&&automatic&&automatic->phrase=="1011"&&automatic->give_info==ps::ready&&!automatic->close_member_first);
            }else{
                CHECK(!sd::automatic_evacuation(evac)&&op&&op->options.size()==1&&op->options.front().id=="111");
                CHECK(!s.choose(evac,op->token,"1",now)); // no dummy selection
                answer=s.choose(evac,op->token,"111",now);CHECK(answer&&answer->next&&answer->npc_reply=="1111");
                answer=s.choose(evac,answer->next->token,"11111",now);
                CHECK(answer&&answer->quest&&answer->quest->give_info==ps::ready&&!s.active()&&answer->quest->phrase=="11111"&&answer->quest->close_member_first==true);
            }
        }
        tampered=evac;tampered.info_reads[ps::instructions]=false;CHECK(!sd::valid(tampered));
        tampered=evac;tampered.graph.nodes[1].info="mod.fake";CHECK(!sd::roles(tampered.graph));
        tampered=evac;tampered.effects["1011"].label="fake greeting";CHECK(!sd::valid(tampered));
        auto ready=task;ready.graph={ps::evacuation_ready,"",0,{ps::ready},{ps::cover},{},{
            line(ps::evacuation_ready,"0",{"1"}),line(ps::evacuation_ready,"1",{"11"}),line(ps::evacuation_ready,"11",{},ps::cover,{},{}, "dialogs.break_dialog")}};
        ready.graph.nodes.back().finalizer=true;
        auto call=unsupplied;call.dialogue=ps::evacuation_ready;call.phrase="11";call.label="11";call.give_info=ps::cover;
        call.source_identity={std::string(ps::evacuation_ready)+"_11",std::string(ps::evacuation_ready)+"_11","pure_original_info",ps::cover,"0"};
        ready.effects={{"11",call}};ready.info_reads={{ps::instructions,true},{ps::ready,true},{ps::cover,false}};recheck(ready);
        const auto real_ready=registered_kovalsky(ready);
        CHECK(sd::registry_source_topic(real_ready.graph)&&sd::registry_source_frame(real_ready)&&sd::valid(real_ready));
        CHECK(sd::valid(ready)&&!sd::opening_text_key(ready));op=s.begin(ready,now);CHECK(op&&op->options.front().id=="0");
        answer=s.choose(ready,op->token,"0",now);CHECK(answer&&answer->next);
        answer=s.choose(ready,answer->next->token,"11",now);CHECK(answer&&answer->quest&&answer->quest->give_info==ps::cover&&!s.active());
    }
    // The original exact graph may give several distinct flags, then
    // disable one already-held pure source. All entries remain obligatory.
    auto mixed_sequence_frame=multi_frame;mixed_sequence_frame.graph.nodes[4].disable="old_story";
    auto mixed_sequence_flag=multi_flag;mixed_sequence_flag.kind=tq::Kind::story_replace;
    mixed_sequence_flag.source_identity[2]="pure_original_info_replace";mixed_sequence_flag.replacement=pair.replacement;
    mixed_sequence_frame.effects={{"4",mixed_sequence_flag}};CHECK(sd::valid(mixed_sequence_frame));
    offer=s.begin(mixed_sequence_frame,now);CHECK(offer);first=s.choose(mixed_sequence_frame,offer->token,"0",now);CHECK(first&&first->next);
    done=s.choose(mixed_sequence_frame,first->next->token,"2",now);
    CHECK(done&&done->quest&&done->quest->story_additions==mixed_sequence_flag.story_additions&&
          done->quest->replacement->flag=="old_story");
    auto wrong_mixed_sequence=mixed_sequence_frame;wrong_mixed_sequence.graph.nodes[4].disable="second_flag";CHECK(!sd::valid(wrong_mixed_sequence));
    wrong_mixed_sequence=mixed_sequence_frame;wrong_mixed_sequence.effects={{"4",multi_flag}};CHECK(!sd::valid(wrong_mixed_sequence));
    wrong_mixed_sequence=mixed_sequence_frame;wrong_mixed_sequence.effects={{"4",pair}};CHECK(!sd::valid(wrong_mixed_sequence));
    wrong_mixed_sequence=mixed_sequence_frame;std::reverse(wrong_mixed_sequence.graph.nodes[4].more_info.begin(),wrong_mixed_sequence.graph.nodes[4].more_info.end());CHECK(!sd::valid(wrong_mixed_sequence));
    wrong_mixed_sequence=mixed_sequence_frame;wrong_mixed_sequence.graph.nodes[4].action="unknown";CHECK(!sd::valid(wrong_mixed_sequence));
    // The same exact original multi-give list can address one existing
    // native AND root, never silently settle two separate tasks.
    auto compound_gives=multi_frame;
    int group_root=0,group_index=0,group_data=0;
    const JournalKey group_key{journal_capture::content(grant.task.c_str()),42,0};
    compound_gives.journal.roots.emplace(group_key,&group_root);
    compound_gives.journal.book.rows.push_back({group_key,0,QuestPhase::active,true,"Task","Objective"});
    compound_gives.graph.nodes[4].info=grant.complete_info;compound_gives.graph.nodes[4].more_info={"second_flag"};
    auto group_finish=grant;group_finish.kind=tq::Kind::finish;group_finish.give_info=grant.complete_info;group_finish.root=group_key;
    group_finish.completion.additional={"second_flag"};
    group_finish.conjunction_source=tq::StoryInfo{&group_index,&group_data,{}};
    group_finish.story_additions={multi_flag.story_additions.front()};
    compound_gives.effects={{"4",group_finish}};
    CHECK(sd::valid(compound_gives));offer=s.begin(compound_gives,now);CHECK(offer);
    first=s.choose(compound_gives,offer->token,"0",now);CHECK(first&&first->next);
    done=s.choose(compound_gives,first->next->token,"2",now);
    CHECK(done&&done->quest&&done->quest->kind==tq::Kind::finish&&done->quest->conjunction_source&&done->quest->root&&*done->quest->root==group_key);
    auto unproved_group=compound_gives;unproved_group.effects.at("4").story_additions.clear();CHECK(!sd::valid(unproved_group));
    unproved_group=compound_gives;unproved_group.graph.nodes[4].more_info={"unrelated"};CHECK(!sd::valid(unproved_group));
    {
        // Original stock close after the entire ordered give list or
        // give/remove pair; no extra/reordered/payout effect is discounted.
        for(const auto* source:{&multi_frame,&mixed_pair,&mixed_sequence_frame,&compound_gives}){
            auto close_group=*source;close_group.scope.managed=tq::ManagedVisit{1,2,3,&body};
            close_group.graph.nodes[4].action="dialogs.break_dialog";
            close_group.effects.at("4").close_member_first=false;
            CHECK(sd::valid(close_group));auto op=s.begin(close_group,now);CHECK(op);
            auto mid=s.choose(close_group,op->token,"0",now);CHECK(mid&&mid->next);
            auto end=s.choose(close_group,mid->next->token,"2",now);
            CHECK(end&&end->quest&&end->quest->close_member_first==false&&
                  end->quest->story_additions==close_group.effects.at("4").story_additions&&
                  end->quest->replacement==close_group.effects.at("4").replacement&&!s.active());
            auto bad=close_group;bad.graph.nodes[4].more_info.push_back("extra_flag");CHECK(!sd::valid(bad));
            bad=close_group;bad.graph.nodes[4].disable="different_removal";CHECK(!sd::valid(bad));
            bad=close_group;bad.effects.at("4").close_member_first=true;CHECK(!sd::valid(bad));
            bad=close_group;bad.effects.at("4").reward=tq::MintReward{"dialogs.break_dialog",100,false};CHECK(!sd::valid(bad));
        }
    }
    auto direct_removal=direct_narrative;direct_removal.graph.nodes[2].action="forget_story";
    auto direct_remove=remove_flag;direct_remove.phrase="2";direct_remove.label="Yes";direct_remove.info_action=tq::InfoAction{"forget_story",flag.give_info,false,true};
    direct_removal.effects={{"2",direct_remove}};
    CHECK(sd::valid(direct_removal));offer=s.begin(direct_removal,now);CHECK(offer);
    first=s.choose(direct_removal,offer->token,"0",now);CHECK(first&&first->next);
    done=s.choose(direct_removal,first->next->token,"2",now);
    CHECK(done&&done->quest&&done->quest->kind==tq::Kind::story_disable&&done->quest->info_action->disable);
    auto wrong_direction=direct_removal;wrong_direction.effects.at("2").info_action->disable=false;CHECK(!sd::valid(wrong_direction));
    offer=s.begin(f,now);CHECK(offer);first=s.choose(f,offer->token,"0",now);CHECK(first&&first->next);
    done=s.choose(f,first->next->token,"3",now);CHECK(done&&!done->quest&&!done->next&&done->selected=="No");
    auto with_condition=f;with_condition.graph.nodes[2].conditions={"check_supply"};with_condition.reviewed={{"2",{{"medkit",true}}}};
    offer=s.begin(with_condition,now);CHECK(offer);auto rebound=with_condition;rebound.reviewed["2"]={{"bread",true}};
    CHECK(!s.choose(rebound,offer->token,"0",now)&&!s.active()); // same predicate name and boolean, different exact loaded body
    offer=s.begin(f,now);CHECK(offer);auto changed=f;changed.graph.nodes[1].text="Changed";
    CHECK(!s.choose(changed,offer->token,"0",now)&&!s.active());
    offer=s.begin(f,now);CHECK(offer);CHECK(!s.choose(f,offer->token,"0",now+std::chrono::seconds(30)));
    auto ambiguous=f;ambiguous.graph.nodes[0].next.push_back("5");ambiguous.graph.nodes.push_back({"5","Other","Other",{}, {}, {}, "",{},false});ambiguous.eligible.insert("5");
    CHECK(sd::valid(ambiguous)&&!s.begin(ambiguous,now)); // divergent original variants cannot be guessed
    // Pure original NPC reply alternatives with the SAME original next
    // choice IDs may share one authoritative host-selected utterance.
    auto equivalent=ambiguous;equivalent.graph.nodes.back().next={"2","3"};
    CHECK(sd::valid(equivalent));offer=s.begin(equivalent,now);CHECK(offer);
    first=s.choose(equivalent,offer->token,"0",now);
    CHECK(first&&first->npc_reply=="Can you help?"&&first->next&&first->next->options.size()==2);
    done=s.choose(equivalent,first->next->token,"2",now);
    CHECK(done&&done->quest&&done->quest->give_info==grant.give_info&&!s.active());
    CHECK(!s.choose(equivalent,first->next->token,"2",now));
    auto other_order=equivalent;std::reverse(other_order.graph.nodes.front().next.begin(),other_order.graph.nodes.front().next.end());
    offer=s.begin(other_order,now);CHECK(offer);first=s.choose(other_order,offer->token,"0",now);
    CHECK(first&&first->npc_reply=="Other"&&first->next);s.clear();
    auto side_effect=equivalent;side_effect.graph.nodes.back().action="unknown_payment";
    CHECK(sd::valid(side_effect)&&!s.begin(side_effect,now));
    auto unequal=equivalent;unequal.graph.nodes.back().next={"2"};CHECK(!s.begin(unequal,now));
    auto variant_edited=equivalent;offer=s.begin(variant_edited,now);CHECK(offer);variant_edited.graph.nodes.back().label="New reply";
    CHECK(!s.choose(variant_edited,offer->token,"0",now)&&!s.active());
    auto loop=f;loop.graph.nodes[4].next={"0"};CHECK(!sd::valid(loop));
    auto nonterminal=f;nonterminal.graph.nodes[2].info="would_mutate";CHECK(!sd::valid(nonterminal));
    auto final_speech=f;final_speech.graph.nodes[2].info="accept_info";final_speech.graph.nodes[4].info.clear();
    auto spoken_grant=grant;spoken_grant.phrase="2";final_speech.effects={{"2",spoken_grant}};
    CHECK(sd::valid(final_speech));offer=s.begin(final_speech,now);CHECK(offer);first=s.choose(final_speech,offer->token,"0",now);
    CHECK(first&&first->next);done=s.choose(final_speech,first->next->token,"2",now);
    CHECK(done&&done->quest&&done->quest->phrase=="2"&&done->npc_reply=="Thank you");
    auto closes=final_speech;closes.graph.nodes[2].next.push_back("5");
    closes.graph.nodes.push_back({"5","Good luck","Good luck",{}, {}, {}, "",{},false});closes.eligible.insert("5");
    CHECK(sd::valid(closes));offer=s.begin(closes,now);CHECK(offer);first=s.choose(closes,offer->token,"0",now);CHECK(first&&first->next);
    done=s.choose(closes,first->next->token,"2",now);CHECK(done&&done->quest&&done->npc_reply=="Thank you"&&done->quest->phrase=="2");
    auto close_effect=closes;close_effect.graph.nodes.back().action="second_reward";CHECK(!sd::valid(close_effect));
    auto close_predicate=closes;close_predicate.graph.nodes.back().lacks={"accept_info"};CHECK(!sd::valid(close_predicate));
    auto depends=final_speech;depends.graph.nodes[4].have={"accept_info"};CHECK(!sd::valid(depends));
    auto unavailable=f;unavailable.effects.clear();offer=s.begin(unavailable,now);CHECK(offer);
    first=s.choose(unavailable,offer->token,"0",now);CHECK(first&&first->next&&first->next->options.size()==1&&first->next->options.front().id=="3");
    auto direct=f;direct.graph.nodes.resize(1);auto& root=direct.graph.nodes.front();
    root.next.clear();root.info="accept_info";auto direct_grant=grant;direct_grant.phrase="0";
    direct.eligible={"0"};direct.effects={{"0",direct_grant}};
    sd::Session quick;offer=quick.begin(direct,now);CHECK(offer&&offer->options.size()==1);
    done=quick.choose(direct,offer->token,"0",now);
    CHECK(done&&done->quest&&done->npc_reply.empty()&&!done->next&&!quick.choose(direct,offer->token,"0",now));
    auto chatter=direct;chatter.graph.nodes.front().info.clear();chatter.effects.clear();CHECK(!sd::valid(chatter));
    auto second=direct;second.graph.id="second_job";second.graph.nodes.front().label="Other job";
    second.effects["0"].dialogue=second.graph.id;second.effects["0"].label="Other job";second.graph.priority=2;
    sd::Session menu;auto topics=menu.begin_topics({direct,second},now);
    CHECK(topics&&topics->options.size()==2&&topics->options[0].id=="second_job"&&menu.selecting_topic());
    CHECK(!menu.choose(direct,topics->token,"not_a_topic",now)&&menu.selecting_topic());
    auto picked=menu.choose(second,topics->token,"second_job",now);CHECK(picked&&picked->quest&&picked->quest->dialogue=="second_job"&&picked->selected=="Other job"&&!menu.active());
    CHECK(!menu.choose(second,topics->token,"second_job",now));
    {
        // Effects read on an eligible descendant are not menu entries when
        // the original mandatory NPC reply cannot be reached from root 0.
        auto blocked=f;blocked.eligible.erase("1");CHECK(sd::valid(blocked)&&!blocked.effects.empty());
        CHECK(!sd::Session::reachable_topic_root(blocked));
        std::vector<sd::Frame> catalogue;
        for(int i=0;i<8;++i){
            auto row=direct;row.graph.id="quest_"+std::to_string(i);row.graph.nodes.front().label="Job "+std::to_string(i);
            row.effects.at("0").dialogue=row.graph.id;row.effects.at("0").label=row.graph.nodes.front().label;
            catalogue.push_back(std::move(row));
        }
        catalogue.push_back(blocked);
        auto available=menu.begin_topics(catalogue,now);CHECK(available&&available->options.size()==8);
        CHECK(!menu.choose(blocked,available->token,blocked.graph.id,now)&&menu.selecting_topic());
        auto last=menu.choose(catalogue[7],available->token,"quest_7",now);
        CHECK(last&&last->quest&&last->quest->dialogue=="quest_7"&&!menu.active());
        catalogue.push_back(second);
        CHECK(!menu.begin_topics(catalogue,now)&&!menu.active()); // nine genuinely reachable jobs: never truncate
        catalogue.pop_back();catalogue.back().scope.peer++;
        CHECK(!menu.begin_topics(catalogue,now)&&!menu.active()); // even a nonviable foreign frame fails
    }
    topics=menu.begin_topics({second,direct},now);CHECK(topics);
    auto edited=second;edited.graph.nodes.front().text="changed";CHECK(!menu.choose(edited,topics->token,"second_job",now)&&!menu.active());
    auto wrong_owner=second;wrong_owner.scope.peer++;CHECK(!menu.begin_topics({direct,wrong_owner},now)&&!menu.active());
    auto same_label=second;same_label.graph.nodes.front().label=direct.graph.nodes.front().label;CHECK(!menu.begin_topics({direct,same_label},now));
    topics=menu.begin_topics({f,second},now);CHECK(topics);
    auto branch=menu.choose(f,topics->token,f.graph.id,now);CHECK(branch&&branch->selected=="Ask"&&branch->npc_reply=="Can you help?"&&branch->next&&branch->next->token!=topics->token&&!menu.selecting_topic());
    // A paid sister answer does not hide a different original quest answer.
    // Unknown functionality is withheld, not silently treated as a no-op.
    auto paid_branch=f;paid_branch.graph.nodes[3].action="take_member_fee";
    sd::Session pay;offer=pay.begin(paid_branch,now);CHECK(offer);first=pay.choose(paid_branch,offer->token,"0",now);
    CHECK(first&&first->next&&first->next->options.size()==1&&first->next->options.front().id=="2");
    CHECK(!pay.choose(paid_branch,first->next->token,"3",now));
    done=pay.choose(paid_branch,first->next->token,"2",now);CHECK(done&&done->quest);
    auto required_fee=f;required_fee.graph.nodes[1].action="require_fee";CHECK(!pay.begin(required_fee,now));
    auto random_fee=ambiguous;random_fee.graph.nodes.back().action="require_fee";CHECK(!pay.begin(random_fee,now));
    auto paid_info=f;paid_info.graph.nodes.back().action="issue_reward";CHECK(!sd::valid(paid_info)); // cannot claim an unpaid effect
    auto reward=f;
    reward.scope.managed=tq::ManagedVisit{1,2,3,&body};
    reward.bags.guest.custody=personal::State{};reward.bags.guest.custody->money=100;
    reward.graph.nodes.pop_back();reward.eligible.erase("4");
    auto& turn_in=reward.graph.nodes[2];turn_in.next.clear();turn_in.info="done_info";turn_in.action="stock_reward";
    const JournalKey task_key{journal_capture::content("stock_task"),100,0};
    reward.journal.roots.emplace(task_key,&story);reward.journal.book.rows.push_back({task_key,0,QuestPhase::active,true,"Task",""});
    auto rewarded=grant;rewarded.kind=tq::Kind::finish;rewarded.root=task_key;rewarded.give_info="done_info";rewarded.phrase="2";rewarded.label="Yes";rewarded.reward=tq::MintReward{"stock_reward",100};
    reward.effects={{"2",rewarded}};CHECK(sd::valid(reward));offer=pay.begin(reward,now);CHECK(offer);
    first=pay.choose(reward,offer->token,"0",now);CHECK(first&&first->next&&first->next->options.size()==2);
    done=pay.choose(reward,first->next->token,"2",now);CHECK(done&&done->quest&&done->quest->reward==rewarded.reward);
    // Two actual owner frames have the same living guest, exact assets,
    // wallet and original graph, but stock wound/metabolic/psyche clocks
    // advance while the real player is reading the dialogue. Keep the
    // offered choice, and accept its fresh owner-frame definition only.
    auto conditioned=reward;auto& initial_condition=*conditioned.bags.guest.custody;
    initial_condition.wounds=managed_wound::Snapshot{};
    initial_condition.metabolism=managed_metabolism::capture(.9f,.01f,.75f,.9f);
    initial_condition.psy_health_bits=managed_metabolism::capture_psy(.8f);
    auto ticked=conditioned;auto& later_condition=*ticked.bags.guest.custody;
    later_condition.health=934;
    managed_wound::Row visit_wound{};visit_wound.bone=2;visit_wound.size_bits[7]=managed_wound::bits(.001f);
    later_condition.wounds=managed_wound::Snapshot{{visit_wound},true};
    later_condition.metabolism=managed_metabolism::capture(.89f,.02f,.7f,.9f);
    later_condition.psy_health_bits=managed_metabolism::capture_psy(.72f);
    CHECK(sd::valid(conditioned)&&sd::valid(ticked)&&sd::same(conditioned,ticked));
    CHECK(!(conditioned.bags==ticked.bags)); // deliberately NOT the same-frame custody identity
    offer=pay.begin(conditioned,now);CHECK(offer);first=pay.choose(ticked,offer->token,"0",now+std::chrono::seconds(1));
    CHECK(first&&first->next&&pay.frame()&&pay.frame()->bags==ticked.bags);
    auto after_clock=ticked;after_clock.bags.guest.custody->metabolism=managed_metabolism::capture(.88f,.03f,.7f,.9f);
    done=pay.choose(after_clock,first->next->token,"2",now+std::chrono::seconds(2));
    CHECK(done&&done->quest&&done->quest->reward==rewarded.reward&&!pay.active());
    const tq::Snapshot old_owner_frame{conditioned.scope,rewarded,conditioned.journal,conditioned.bags};
    const tq::Snapshot new_owner_frame{ticked.scope,rewarded,ticked.journal,ticked.bags};
    CHECK(tq::valid(old_owner_frame)&&tq::valid(new_owner_frame)&&!tq::same_snapshot(old_owner_frame,new_owner_frame));
    auto changed_visit=ticked;changed_visit.bags.guest.custody->psy_health_bits.reset();
    CHECK(sd::valid(changed_visit)&&!sd::same(conditioned,changed_visit)); // known psyche cannot disappear
    changed_visit=ticked;changed_visit.bags.guest.custody->health=0;
    CHECK(!sd::valid(changed_visit)&&!sd::same(conditioned,changed_visit));
    changed_visit=ticked;++changed_visit.bags.guest.money;++*changed_visit.bags.guest.custody->money;
    CHECK(sd::valid(changed_visit)&&!sd::same(conditioned,changed_visit)); // no wallet drift
    int new_visit_item=0;changed_visit=ticked;
    changed_visit.bags.guest.custody->items={{3,personal::Kind::medkit,1,1000,0}};
    changed_visit.bags.guest.items={{21,&new_visit_item,1.f}};
    CHECK(sd::valid(changed_visit)&&!sd::same(conditioned,changed_visit)); // no asset drift
    offer=pay.begin(conditioned,now);CHECK(offer);
    CHECK(!pay.choose(changed_visit,offer->token,"0",now)&&!pay.active());
    changed_visit=ticked;++changed_visit.bags.guest.modify_frame;
    CHECK(sd::valid(changed_visit)&&!sd::same(conditioned,changed_visit)); // no inventory revision drift
    changed_visit=ticked;changed_visit.effects.at("2").reward->amount=137;
    CHECK(sd::valid(changed_visit)&&!sd::same(conditioned,changed_visit)); // no source/direction/amount drift
    // Original member terminal phrase has two ordered XML flags then
    // one exact reviewed native credit. An unmatched action or extra
    // continuation cannot inherit the group proof.
    auto credit_group_frame=reward;
    credit_group_frame.graph.nodes[2].more_info={"second_flag"};
    credit_group_frame.effects.at("2").completion.additional={"second_flag"};
    credit_group_frame.effects.at("2").conjunction_source=tq::StoryInfo{&group_index,&group_data,{}};
    credit_group_frame.effects.at("2").story_additions={multi_flag.story_additions.front()};
    CHECK(sd::valid(credit_group_frame));offer=pay.begin(credit_group_frame,now);CHECK(offer);
    first=pay.choose(credit_group_frame,offer->token,"0",now);CHECK(first&&first->next);
    done=pay.choose(credit_group_frame,first->next->token,"2",now);CHECK(done&&done->quest&&done->quest->conjunction_source&&done->quest->reward==rewarded.reward);
    auto wrong_group_credit=credit_group_frame;wrong_group_credit.graph.nodes[2].action="unknown_action";CHECK(!sd::valid(wrong_group_credit));
    wrong_group_credit=credit_group_frame;wrong_group_credit.effects.at("2").reward.reset();CHECK(!sd::valid(wrong_group_credit));
    wrong_group_credit=credit_group_frame;wrong_group_credit.graph.nodes[2].next={"4"};
    wrong_group_credit.graph.nodes.push_back({"4","Thanks","Thanks",{}, {}, {}, "",{},false});wrong_group_credit.eligible.insert("4");
    CHECK(!sd::valid(wrong_group_credit));
    offer=pay.begin(credit_group_frame,now);CHECK(offer);first=pay.choose(credit_group_frame,offer->token,"0",now);CHECK(first&&first->next);
    wrong_group_credit=credit_group_frame;++wrong_group_credit.effects.at("2").reward->amount;
    CHECK(sd::valid(wrong_group_credit)&&!pay.choose(wrong_group_credit,first->next->token,"2",now)&&!pay.active());
    // Script-only original terminal completion, no XML give_info. Its
    // exact local callback may contain the same one subsequent credit.
    auto direct_paid=reward;direct_paid.graph.nodes[2].info.clear();
    direct_paid.effects["2"].info_action=tq::InfoAction{"stock_reward","done_info",false};
    CHECK(sd::valid(direct_paid));offer=pay.begin(direct_paid,now);CHECK(offer);
    first=pay.choose(direct_paid,offer->token,"0",now);CHECK(first&&first->next);
    done=pay.choose(direct_paid,first->next->token,"2",now);
    CHECK(done&&done->quest&&done->quest->info_action&&done->quest->reward==rewarded.reward&&!pay.active());
    CHECK(!pay.choose(direct_paid,first->next->token,"2",now));
    auto duplicate_paid_info=direct_paid;duplicate_paid_info.graph.nodes[2].info="done_info";CHECK(!sd::valid(duplicate_paid_info));
    auto rebound_paid_action=direct_paid;rebound_paid_action.effects["2"].reward->action="other_action";CHECK(!sd::valid(rebound_paid_action));
    auto returned_paid_info=direct_paid;returned_paid_info.effects["2"].info_action->returned=true;CHECK(!sd::valid(returned_paid_info));
    auto continued_paid=direct_paid;continued_paid.graph.nodes[2].next={"4"};
    continued_paid.graph.nodes.push_back({"4","Thanks","Thanks",{}, {}, {}, "",{},false});continued_paid.eligible.insert("4");
    CHECK(!sd::valid(continued_paid)); // no extra utterance can be skipped
    offer=pay.begin(direct_paid,now);CHECK(offer);first=pay.choose(direct_paid,offer->token,"0",now);CHECK(first&&first->next);
    auto reward_changed=direct_paid;reward_changed.effects["2"].reward->amount=200;
    CHECK(sd::valid(reward_changed)&&!pay.choose(reward_changed,first->next->token,"2",now)&&!pay.active());
    auto wrong_action=reward;wrong_action.graph.nodes[2].action="unknown_action";CHECK(!sd::valid(wrong_action));
    auto wrong_scope=reward;wrong_scope.scope.managed.reset();CHECK(!sd::valid(wrong_scope));
    auto transfer=reward;transfer.effects["2"].reward->from_contact=true;
    CHECK(!sd::valid(transfer)); // missing finite original NPC counterparty
    int entity=0;transfer.bags.counterparty=tq::NpcBalance{transfer.scope.npc,transfer.scope.story,transfer.scope.agent,transfer.scope.contact,&entity,100};
    CHECK(sd::valid(transfer));offer=pay.begin(transfer,now);CHECK(offer);first=pay.choose(transfer,offer->token,"0",now);
    CHECK(first&&first->next);done=pay.choose(transfer,first->next->token,"2",now);CHECK(done&&done->quest&&done->quest->reward->from_contact);
    auto cash_changed=transfer;--cash_changed.bags.counterparty->money;CHECK(!sd::valid(cash_changed));
    auto charged=reward;
    charged.journal=journal;charged.graph.nodes[2].info="accept_info";charged.graph.nodes[2].action="buy_quest";
    auto paid_job=grant;paid_job.phrase="2";paid_job.label="Yes";paid_job.reward=tq::MintReward{"buy_quest",100,false,true};
    charged.effects={{"2",paid_job}};
    CHECK(!sd::valid(charged)); // exact finite NPC receiver required, not just guest money
    charged.bags.counterparty=tq::NpcBalance{charged.scope.npc,charged.scope.story,charged.scope.agent,charged.scope.contact,&entity,500};
    CHECK(sd::valid(charged));offer=pay.begin(charged,now);CHECK(offer);first=pay.choose(charged,offer->token,"0",now);
    CHECK(first&&first->next);done=pay.choose(charged,first->next->token,"2",now);
    CHECK(done&&done->quest&&done->quest->kind==tq::Kind::grant&&done->quest->reward->to_contact);
    auto direct_charge=charged;direct_charge.graph.nodes[2].info.clear();
    direct_charge.effects["2"].info_action=tq::InfoAction{"buy_quest","accept_info",false};
    CHECK(sd::valid(direct_charge));offer=pay.begin(direct_charge,now);CHECK(offer);first=pay.choose(direct_charge,offer->token,"0",now);
    CHECK(first&&first->next);done=pay.choose(direct_charge,first->next->token,"2",now);
    CHECK(done&&done->quest&&done->quest->info_action&&done->quest->kind==tq::Kind::grant&&done->quest->reward->to_contact);
    auto no_receiver=direct_charge;no_receiver.bags.counterparty.reset();CHECK(!sd::valid(no_receiver));
    auto broke=charged;broke.bags.guest.money=99;broke.bags.guest.custody->money=99;CHECK(!sd::valid(broke));
    // Both wallet snapshots satisfy the inclusive original predicate, yet a
    // previously offered paid choice must not survive the custody change.
    auto money_checked=charged;money_checked.graph.nodes[2].conditions={"check_cash"};
    money_checked.reviewed={{"2",{{"money_at_least=100",true}}}};
    CHECK(sd::valid(money_checked));offer=pay.begin(money_checked,now);CHECK(offer);
    first=pay.choose(money_checked,offer->token,"0",now);CHECK(first&&first->next);
    auto wallet_changed=money_checked;wallet_changed.bags.guest.money=200;wallet_changed.bags.guest.custody->money=200;
    CHECK(sd::valid(wallet_changed)&&!pay.choose(wallet_changed,first->next->token,"2",now)&&!pay.active());
    offer=pay.begin(money_checked,now);CHECK(offer);
    auto threshold_changed=money_checked;threshold_changed.reviewed["2"]={{"money_at_least=200",true}};
    CHECK(!pay.choose(threshold_changed,offer->token,"0",now)&&!pay.active());

    // Actual original global actor wallet comparisons use ONLY the exact
    // requesting member's finite private native bag. No fee or reward is
    // inferred from a positive/negative read on either speaker's phrase.
    namespace sw=stock_actor_wallet_condition;
    const auto* original_wallet_boundary=sw::find("dialogs_zaton.zat_b30_actor_has_200");
    const auto* inverse_wallet=sw::find("dialogs_jupiter.jup_a10_actor_has_not_outfit_money");
    CHECK(original_wallet_boundary&&inverse_wallet&&original_wallet_boundary->threshold==200&&inverse_wallet->threshold==5000);
    auto npc_wallet=f;npc_wallet.scope.managed=tq::ManagedVisit{1,2,3,&body};
    npc_wallet.bags.guest.custody=personal::State{};
    auto read_wallet=[&](const sw::Rule& r,std::optional<std::uint32_t> sample){
        return sw::evaluate(r,[&](std::uint32_t threshold){
            return tq::verified_money_at_least(npc_wallet.bags.guest,sample,threshold);
        });
    };
    auto set_wallet=[&](std::uint32_t value){
        npc_wallet.bags.guest.money=value;npc_wallet.bags.guest.custody->money=value;
    };
    set_wallet(199);
    CHECK(read_wallet(*original_wallet_boundary,199)==false);
    CHECK(!read_wallet(*original_wallet_boundary,500)); // actual host balance is not this member's purse
    set_wallet(200);CHECK(read_wallet(*original_wallet_boundary,200)==true);
    set_wallet(4999);CHECK(read_wallet(*inverse_wallet,4999)==true);
    set_wallet(5000);CHECK(read_wallet(*inverse_wallet,5000)==false);
    CHECK(!read_wallet(*inverse_wallet,std::nullopt)); // missing wallet cannot unlock negative path
    set_wallet(200);
    npc_wallet.graph.nodes[1].conditions={std::string(original_wallet_boundary->callback)};
    npc_wallet.reviewed={{"1",{{"stock_actor_wallet:"+std::string(original_wallet_boundary->callback),true}}}};
    CHECK(sd::valid(npc_wallet));offer=pay.begin(npc_wallet,now);CHECK(offer);
    auto original_wallet_recheck=npc_wallet;original_wallet_recheck.bags.guest.money=300;
    original_wallet_recheck.bags.guest.custody->money=300;
    CHECK(sd::valid(original_wallet_recheck)&&!pay.choose(original_wallet_recheck,offer->token,"0",now)&&!pay.active());
    auto unknown_wallet_fee=npc_wallet;unknown_wallet_fee.graph.nodes[1].action="unknown_stock_fee";
    // The full structural frame retains unsupported original actions; it
    // must not erase them or invent a balance effect. Reachability refuses
    // the entire route when the only eligible NPC response carries a fee.
    CHECK(sd::valid(unknown_wallet_fee)&&!sd::Session::reachable_topic_root(unknown_wallet_fee));
    CHECK(!pay.begin(unknown_wallet_fee,now)&&!pay.active());
    CHECK(!pay.begin_topics({unknown_wallet_fee},now)&&!pay.active());
    // Refuse the changed NPC action against an already offered exact view
    // as well, even with the original wallet predicate still satisfied.
    offer=pay.begin(npc_wallet,now);CHECK(offer);
    CHECK(!pay.choose(unknown_wallet_fee,offer->token,"0",now)&&!pay.active());
    auto arbitrary_npc_wallet=npc_wallet;arbitrary_npc_wallet.graph.nodes[1].conditions.push_back("unknown_npc_private");
    CHECK(!sd::valid(arbitrary_npc_wallet));
    CHECK(!sw::find("dialogs_zaton.unknown"));

    // Canonical stock flags are read from one immutable host snapshot. No
    // missing provider may impersonate a known absent infoportion.
    const sd::InfoFlags story_flags{"world_ready","prior_job_done"};
    sd::InfoReads witness;
    CHECK(sd::info_predicate(story_flags,witness,"prior_job_done",true)==true);
    CHECK(sd::info_predicate(story_flags,witness,"not_received",false)==true);
    CHECK(sd::info_predicate(story_flags,witness,"world_ready",false)==false);
    CHECK(!sd::info_predicate(story_flags,witness,"",false));
    auto story_checked=f;story_checked.graph.nodes[2].conditions={"check_story"};
    story_checked.reviewed={{"2",{{"story_has=prior_job_done",true}}}};
    story_checked.info_reads={{"prior_job_done",true}};
    offer=pay.begin(story_checked,now);CHECK(offer);first=pay.choose(story_checked,offer->token,"0",now);
    CHECK(first&&first->next);done=pay.choose(story_checked,first->next->token,"2",now);
    CHECK(done&&done->quest&&done->quest->give_info==grant.give_info&&!pay.active());
    offer=pay.begin(story_checked,now);CHECK(offer);
    auto stale_flags=story_checked;stale_flags.info_reads["prior_job_done"]=false;stale_flags.reviewed["2"].front().passed=false;stale_flags.eligible.erase("2");
    CHECK(!pay.choose(stale_flags,offer->token,"0",now)&&!pay.active());
    auto masked=story_checked;masked.graph.nodes[3].conditions={"check_story_other"};masked.graph.nodes[3].have={"not_received"};
    masked.reviewed["3"]={{"story_has=world_ready",true}};masked.info_reads["world_ready"]=true;
    masked.info_reads["not_received"]=false;masked.eligible.erase("3");
    offer=pay.begin(masked,now);CHECK(offer);
    auto hidden_change=masked;hidden_change.info_reads["world_ready"]=false;hidden_change.reviewed["3"].front().passed=false;
    // XML keeps that sibling ineligible both before and after the canonical
    // predicate changed. The unchanged combined eligibility is insufficient.
    CHECK(!pay.choose(hidden_change,offer->token,"0",now)&&!pay.active());
    offer=pay.begin(story_checked,now);CHECK(offer);
    auto rebound_flag=story_checked;rebound_flag.reviewed["2"]={{"story_has=world_ready",true}};
    rebound_flag.info_reads={{"world_ready",true}};
    CHECK(!pay.choose(rebound_flag,offer->token,"0",now)&&!pay.active());

    // Every exact independent predicate is captured even when the previous
    // one is false. Unsupported trailing code is not hidden by short circuit.
    const std::vector<std::string> conjunction{"has_item","has_money","has_story"};
    const std::vector<bool> results{false,true,true};
    sd::PredicateReads captured;std::size_t visited=0;
    auto conjunction_result=sd::callback_conjunction(conjunction,true,captured,[&](const std::string& callback,std::string& shape)->std::optional<bool>{
        if(callback!=conjunction.at(visited))return {};shape=callback;return results.at(visited++);
    });
    CHECK(conjunction_result==false&&visited==3&&captured.size()==3&&!captured[0].passed&&captured[1].passed&&captured[2].passed);
    sd::PredicateReads rejected;visited=0;
    CHECK(!sd::callback_conjunction(conjunction,false,rejected,[&](const std::string& callback,std::string& shape)->std::optional<bool>{
        shape=callback;if(++visited==2)return {};return false;
    })&&visited==2&&rejected.empty());
    CHECK(!sd::condition_names({"duplicate","duplicate"}));
    auto multi=f;multi.graph.conditions={"ready","has_wallet"};
    multi.reviewed[""]={{"story_has=world_ready",true},{"money_at_least=100",true}};
    multi.graph.nodes[2].conditions={"has_item","has_flag"};
    multi.reviewed["2"]={{"medkit",true},{"story_has=prior_job_done",true}};
    multi.info_reads={{"world_ready",true},{"prior_job_done",true}};
    CHECK(sd::valid(multi));offer=pay.begin(multi,now);CHECK(offer);first=pay.choose(multi,offer->token,"0",now);CHECK(first&&first->next);
    done=pay.choose(multi,first->next->token,"2",now);CHECK(done&&done->quest&&done->quest->give_info==grant.give_info);
    auto missing_review=multi;missing_review.reviewed["2"].pop_back();CHECK(!sd::valid(missing_review));
    auto wrong_eligibility=multi;wrong_eligibility.reviewed["2"].front().passed=false;CHECK(!sd::valid(wrong_eligibility));
    auto blocked_topic=multi;blocked_topic.reviewed[""].front().passed=false;CHECK(!sd::valid(blocked_topic));
    offer=pay.begin(multi,now);CHECK(offer);auto reordered=multi;std::reverse(reordered.graph.nodes[2].conditions.begin(),reordered.graph.nodes[2].conditions.end());
    std::reverse(reordered.reviewed["2"].begin(),reordered.reviewed["2"].end());CHECK(!pay.choose(reordered,offer->token,"0",now)&&!pay.active());
    auto blocked_answer=multi;blocked_answer.reviewed["2"].front().passed=false;blocked_answer.eligible.erase("2");
    CHECK(sd::valid(blocked_answer));offer=pay.begin(blocked_answer,now);CHECK(offer);
    auto masked_second=blocked_answer;masked_second.reviewed["2"].back().passed=false;masked_second.info_reads["prior_job_done"]=false;
    CHECK(sd::valid(masked_second)&&!pay.choose(masked_second,offer->token,"0",now)&&!pay.active());

    // Faction comparison uses the actual member value, never a default.
    // In particular a different known non-target faction may yield the same
    // boolean while invalidating a previously offered exact original choice.
    namespace predicates=oxrmp::stock_script_shape;
    const predicates::CommunityTest equal{"stalker",true},different{"dolg",false};
    CHECK(!predicates::community_read(equal,std::nullopt)&&!predicates::community_read(equal,std::string("")));
    const auto first_faction=predicates::community_read(equal,std::string("stalker"));
    const auto denied_faction=predicates::community_read(equal,std::string("dolg"));
    CHECK(first_faction&&first_faction->passed&&denied_faction&&!denied_faction->passed);
    const auto old_faction=predicates::community_read(different,std::string("stalker"));
    const auto new_faction=predicates::community_read(different,std::string("bandit"));
    CHECK(old_faction&&new_faction&&old_faction->passed&&new_faction->passed&&old_faction->identity!=new_faction->identity);
    CHECK(!predicates::valid_community_id(std::string(49,'x'))&&!predicates::valid_community_id("bad;actual=stalker"));
    auto faction_dialog=f;faction_dialog.graph.nodes[2].conditions={"check_faction"};
    faction_dialog.reviewed["2"]={{old_faction->identity,old_faction->passed}};
    CHECK(sd::valid(faction_dialog));offer=pay.begin(faction_dialog,now);CHECK(offer);
    auto changed_faction=faction_dialog;changed_faction.reviewed["2"]={{new_faction->identity,new_faction->passed}};
    CHECK(sd::valid(changed_faction)&&!pay.choose(changed_faction,offer->token,"0",now)&&!pay.active());

    // Actual action-only info source: the loaded XML has no give_info
    // element, only the exactly reviewed first-speaker Lua action.
    auto direct_script=direct;direct_script.graph.nodes.front().info.clear();direct_script.graph.nodes.front().action="grant_story";
    direct_script.effects["0"].info_action=tq::InfoAction{"grant_story",grant.give_info,false};
    CHECK(sd::valid(direct_script));offer=pay.begin(direct_script,now);CHECK(offer);
    done=pay.choose(direct_script,offer->token,"0",now);
    CHECK(done&&done->quest&&done->quest->give_info==grant.give_info&&!pay.active());
    CHECK(!pay.choose(direct_script,offer->token,"0",now));
    auto unknown_script=direct_script;unknown_script.effects.clear();CHECK(sd::valid(unknown_script)&&!pay.begin(unknown_script,now));
    auto duplicate_flag=direct_script;duplicate_flag.graph.nodes.front().info=grant.give_info;CHECK(!sd::valid(duplicate_flag));
    auto wrong_literal=direct_script;wrong_literal.effects["0"].info_action->info="other_flag";CHECK(!sd::valid(wrong_literal));

    offer=pay.begin(direct_script,now);CHECK(offer);
    auto rebound_script=direct_script;rebound_script.effects["0"].info_action->returned=true;
    CHECK(!pay.choose(rebound_script,offer->token,"0",now)&&!pay.active());
    // A real member's direct flag may finish before a purely decorative
    // original NPC reply, never before another script/predicate/effect.
    auto closing_script=final_speech;closing_script.graph.nodes[2].info.clear();closing_script.graph.nodes[2].action="grant_story";
    closing_script.effects["2"].info_action=tq::InfoAction{"grant_story",grant.give_info,false};
    CHECK(sd::valid(closing_script));offer=pay.begin(closing_script,now);CHECK(offer);
    first=pay.choose(closing_script,offer->token,"0",now);CHECK(first&&first->next);
    done=pay.choose(closing_script,first->next->token,"2",now);
    CHECK(done&&done->quest&&done->quest->info_action&&done->npc_reply=="Thank you");
    auto delayed_script=closing_script;delayed_script.graph.nodes[4].have={"accept_info"};CHECK(!sd::valid(delayed_script));
    auto npc_script=f;npc_script.graph.nodes[4].info.clear();npc_script.graph.nodes[4].action="grant_story";
    npc_script.effects["4"].info_action=tq::InfoAction{"grant_story",grant.give_info,false};CHECK(!sd::valid(npc_script));
    lease.retire();CHECK(!s.current(unavailable,now));
    std::cout<<"STOCK_DIALOGUE_GRAPH_OK exact alternating source graph, one terminal effect, replay/ambiguity/expiry rejected\n";
}
