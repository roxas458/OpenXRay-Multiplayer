// Actual pinned stock XML parser, loaded stock CPhrase graph, CInfoPortion
// data and native CGameTask::Load. Fixture XML is original minimal data for
// source verification, not extracted retail CoP assets or a playable quest.
#include "StdAfx.h"
#include "GametaskManager.h"
#include "typed_stock_metadata.hpp"
#include "managed_relation_native.hpp"
#include <algorithm>
#include <cstdio>
#include <string>
namespace m=oxrmp::typed_stock_quest::metadata;
#define CHECK(x) do{if(!(x)){std::printf("typed stock metadata %d: %s\n",__LINE__,#x);return 1;}}while(false)
namespace {
struct Builder : CPhraseDialog {
    void add(CUIXml& xml){auto node=xml.NavigateToNode(xml.GetRoot(),"phrase_list",0);xml.SetLocalRoot(node);AddPhrase(&xml,xml.NavigateToNode(node,"phrase",0),"0","");}
};
int run(){
    {
        namespace rel=oxrmp::managed_relation;
        CUIXml fixed,random,dup,details;
        CHECK(fixed.Set("<character id='guest'><specific_character>guest_base</specific_character></character>",false));
        CHECK(std::string_view(rel::fixed(fixed,fixed.GetRoot(),"guest"))=="guest_base"&&!rel::fixed(fixed,fixed.GetRoot(),"other"));
        CHECK(random.Set("<character id='guest'><class>stalker</class></character>",false)&&!rel::fixed(random,random.GetRoot(),"guest"));
        CHECK(dup.Set("<character id='guest'><specific_character>a</specific_character><specific_character>b</specific_character></character>",false)&&!rel::fixed(dup,dup.GetRoot(),"guest"));
        CHECK(details.Set("<row><rank>0</rank><reputation>-12</reputation><overflow>999999999999</overflow><bad>5oops</bad><amb>1</amb><amb>2</amb></row>",false));
        CHECK(rel::value(details,details.GetRoot(),"rank",NO_RANK)==0&&rel::value(details,details.GetRoot(),"reputation",NO_REPUTATION)==-12);
        CHECK(!rel::value(details,details.GetRoot(),"overflow",NO_RANK)&&!rel::value(details,details.GetRoot(),"bad",NO_RANK)&&!rel::value(details,details.GetRoot(),"amb",NO_RANK));
    }
    const char* text="<dialog id='typed_fixture'><has_info>world_ready</has_info><phrase_list><phrase id='0'><text>Take mission</text><dont_has_info>accepted_info</dont_has_info><give_info>accepted_info</give_info></phrase></phrase_list></dialog>";
    CUIXml xml;CHECK(xml.Set(text,false));const auto shape=m::dialogue_xml(xml,xml.GetRoot(),"typed_fixture");CHECK(shape&&shape->info=="accepted_info"&&shape->have==std::vector<std::string>{"world_ready"}&&shape->lacks==std::vector<std::string>{"accepted_info"});
    {
        Builder builder;CHECK(builder.start_load_shared("typed_fixture"));builder.get_sd()->m_ScriptDialogHelper.Load(&xml,xml.GetRoot());builder.add(xml);builder.finish_load_shared();
        CPhraseDialog actual;actual.Load("typed_fixture");CHECK(m::loaded_dialogue(actual,*shape));
        actual.GetPhrase("0")->GetScriptHelper()->AddAction("must_not_run");CHECK(!m::loaded_dialogue(actual,*shape));
    }
    CPhraseDialog::DeleteSharedData();
    for(auto invalid:{"<dialog id='typed_fixture'><init_func>never_call</init_func></dialog>",
        "<dialog id='typed_fixture'><phrase_list><phrase id='0'><text>no</text><give_info>accepted_info</give_info><script_text>never_call</script_text></phrase></phrase_list></dialog>",
        "<dialog id='typed_fixture'><phrase_list><phrase id='0'><text>no</text><give_info>accepted_info</give_info><next>1</next></phrase><phrase id='1'><text>reply</text></phrase></phrase_list></dialog>",
        "<dialog id='typed_fixture'><phrase_list><phrase id='0'><text>no</text><give_info>accepted_info</give_info><action>pay_host</action></phrase></phrase_list></dialog>"}){
        CUIXml bad;CHECK(bad.Set(invalid,false)&&!m::dialogue_xml(bad,bad.GetRoot(),"typed_fixture"));}
    {
        CUIXml scripted;CHECK(scripted.Set("<dialog id='typed_script_fixture'><precondition>stock_fixture.has_supply</precondition><phrase_list><phrase id='0'><text>Turn in</text><give_info>done_info</give_info><action>stock_fixture.exchange</action></phrase></phrase_list></dialog>",false));
        CHECK(!m::dialogue_xml(scripted,scripted.GetRoot(),"typed_script_fixture"));
        const auto candidate=m::dialogue_xml(scripted,scripted.GetRoot(),"typed_script_fixture",true);
        CHECK(candidate&&candidate->condition=="stock_fixture.has_supply"&&candidate->action=="stock_fixture.exchange");
        {
            Builder builder;CHECK(builder.start_load_shared("typed_script_fixture"));
            builder.get_sd()->m_ScriptDialogHelper.Load(&scripted,scripted.GetRoot());builder.add(scripted);builder.finish_load_shared();
            CPhraseDialog actual;actual.Load("typed_script_fixture");CHECK(m::loaded_dialogue(actual,*candidate));
            actual.GetPhrase("0")->GetScriptHelper()->AddAction("another_effect");
            CHECK(!m::loaded_dialogue(actual,*candidate)); // XML/original loaded metadata must agree exactly
        }
        CPhraseDialog::DeleteSharedData();
        CUIXml invalid;CHECK(invalid.Set("<dialog id='typed_script_fixture'><phrase_list><phrase id='0'><text>No</text><give_info>done_info</give_info><precondition>root_check</precondition></phrase></phrase_list></dialog>",false));
        CHECK(!m::dialogue_xml(invalid,invalid.GetRoot(),"typed_script_fixture",true));
    }
    {
        CUIXml single;CHECK(single.Set("<dialog id='one_topic'><phrase_list><phrase id='0'><text>Take job</text><give_info>accept_info</give_info></phrase></phrase_list></dialog>",false));
        const auto shape=m::dialogue_graph_xml(single,single.GetRoot(),"one_topic");CHECK(shape&&shape->nodes.size()==1);
        {
            Builder builder;CHECK(builder.start_load_shared("one_topic"));builder.get_sd()->m_ScriptDialogHelper.Load(&single,single.GetRoot());builder.add(single);builder.finish_load_shared();
            CPhraseDialog actual;actual.Load("one_topic");CHECK(m::loaded_graph(actual,*shape));
        }
        CPhraseDialog::DeleteSharedData();
    }
    {
        CUIXml graph;CHECK(graph.Set("<dialog id='typed_graph'><caption>Talk</caption><phrase_list><phrase id='0'><text>Ask</text><next>1</next><next>5</next></phrase><phrase id='1'><text>Can you help?</text><next>2</next><next>3</next></phrase><phrase id='2'><text>Yes</text><give_info>accept_info</give_info><next>4</next><next>6</next></phrase><phrase id='3'><text>No</text></phrase><phrase id='4'><text>Thank you</text></phrase><phrase id='5'><text>Need a hand?</text><next>2</next><next>3</next></phrase><phrase id='6'><text>Good luck</text></phrase></phrase_list></dialog>",false));
        const auto shape=m::dialogue_graph_xml(graph,graph.GetRoot(),"typed_graph");CHECK(shape&&shape->nodes.size()==7);
        {
            Builder builder;CHECK(builder.start_load_shared("typed_graph"));builder.SetCaption("Talk");builder.get_sd()->m_ScriptDialogHelper.Load(&graph,graph.GetRoot());builder.add(graph);builder.finish_load_shared();
            CPhraseDialog actual;actual.Load("typed_graph");CHECK(m::loaded_graph(actual,*shape));
            const auto* a=shape->get("1");const auto* b=shape->get("5");
            const auto* c=shape->get("4");const auto* d=shape->get("6");
            CHECK(a&&b&&c&&d&&oxrmp::stock_dialogue::equivalent_npc_reply(*a,*b)&&oxrmp::stock_dialogue::equivalent_npc_reply(*c,*d));
            actual.GetPhrase("4")->GetScriptHelper()->AddAction("unknown");
            CHECK(!m::loaded_graph(actual,*shape));
        }
        CPhraseDialog::DeleteSharedData();
        CUIXml gated;CHECK(gated.Set("<dialog id='paid_branch'><phrase_list><phrase id='0'><text>Ask</text><next>1</next></phrase><phrase id='1'><text>Reply</text><next>2</next><next>3</next></phrase><phrase id='2'><text>Take job</text><give_info>accept</give_info></phrase><phrase id='3'><text>Pay</text><action>take_fee</action></phrase></phrase_list></dialog>",false));
        const auto guarded=m::dialogue_graph_xml(gated,gated.GetRoot(),"paid_branch");CHECK(guarded&&guarded->get("3")->action=="take_fee");
        {
            Builder builder;CHECK(builder.start_load_shared("paid_branch"));builder.get_sd()->m_ScriptDialogHelper.Load(&gated,gated.GetRoot());builder.add(gated);builder.finish_load_shared();
            CPhraseDialog actual;actual.Load("paid_branch");CHECK(m::loaded_graph(actual,*guarded));
            auto altered=*guarded;for(auto& n:altered.nodes)if(n.id=="3")n.action.clear();
            CHECK(!m::loaded_graph(actual,altered));
        }
        CPhraseDialog::DeleteSharedData();
        CUIXml conjunction;CHECK(conjunction.Set("<dialog id='compound_gate'><precondition>stock_fixture.has_story</precondition><precondition>stock_fixture.cash_condition</precondition><phrase_list><phrase id='0'><text>Ask</text><next>1</next></phrase><phrase id='1'><text>Answer</text><next>2</next></phrase><phrase id='2'><text>Accept</text><precondition>stock_fixture.has_supply</precondition><precondition>stock_fixture.dont_has_story</precondition><give_info>accept</give_info></phrase></phrase_list></dialog>",false));
        const auto compound=m::dialogue_graph_xml(conjunction,conjunction.GetRoot(),"compound_gate");
        const std::vector<std::string> topic_checks{"stock_fixture.has_story","stock_fixture.cash_condition"};
        const std::vector<std::string> phrase_checks{"stock_fixture.has_supply","stock_fixture.dont_has_story"};
        CHECK(compound&&compound->conditions==topic_checks&&compound->get("2")->conditions==phrase_checks);
        {
            Builder builder;CHECK(builder.start_load_shared("compound_gate"));
            builder.get_sd()->m_ScriptDialogHelper.Load(&conjunction,conjunction.GetRoot());builder.add(conjunction);builder.finish_load_shared();
            CPhraseDialog actual;actual.Load("compound_gate");CHECK(m::loaded_graph(actual,*compound));
            auto reordered=*compound;std::reverse(reordered.conditions.begin(),reordered.conditions.end());CHECK(!m::loaded_graph(actual,reordered));
            auto missing=*compound;for(auto& n:missing.nodes)if(n.id=="2")n.conditions.pop_back();CHECK(!m::loaded_graph(actual,missing));
            auto duplicate=*compound;duplicate.conditions.push_back(duplicate.conditions.front());CHECK(!m::loaded_graph(actual,duplicate));
            auto npc_predicate=*compound;npc_predicate.nodes[1].conditions={"stock_fixture.has_supply"};CHECK(!m::loaded_graph(actual,npc_predicate));
        }
        CPhraseDialog::DeleteSharedData();
        CUIXml action_only;CHECK(action_only.Set("<dialog id='direct_info'><phrase_list><phrase id='0'><text>Take job</text><action>stock_fixture.grant_story</action></phrase></phrase_list></dialog>",false));
        const auto direct=m::dialogue_graph_xml(action_only,action_only.GetRoot(),"direct_info");
        CHECK(direct&&direct->nodes.size()==1&&direct->nodes.front().info.empty()&&direct->nodes.front().action=="stock_fixture.grant_story");
        {
            Builder builder;CHECK(builder.start_load_shared("direct_info"));builder.get_sd()->m_ScriptDialogHelper.Load(&action_only,action_only.GetRoot());builder.add(action_only);builder.finish_load_shared();
            CPhraseDialog actual;actual.Load("direct_info");CHECK(m::loaded_graph(actual,*direct));
        }
        CPhraseDialog::DeleteSharedData();
        CUIXml cyclic;CHECK(cyclic.Set("<dialog id='typed_graph'><phrase_list><phrase id='0'><text>Ask</text><next>1</next></phrase><phrase id='1'><text>No</text><next>0</next></phrase></phrase_list></dialog>",false));
        CHECK(!m::dialogue_graph_xml(cyclic,cyclic.GetRoot(),"typed_graph"));
    }
    {
        CInfoPortion portion;CHECK(portion.start_load_shared("typed_info_fixture"));auto* data=portion.get_sd();data->m_GameTasks.emplace_back("typed_fixture_task");portion.finish_load_shared();
        const auto tasks=m::info(portion);CHECK(tasks&&tasks->size()==1&&tasks->front()=="typed_fixture_task");
        CUIXml unlock;CHECK(unlock.Set("<info_portion id='typed_info_fixture'><dialog>ask_about_job</dialog><action>must_not_run_twice</action></info_portion>",false));
        data->m_DialogNames.emplace_back("ask_about_job");
        const auto source=m::unlock_names(unlock,unlock.GetRoot(),"typed_info_fixture");CHECK(source&&m::loaded_unlocks(portion,*source));
        CHECK(!m::unlock_names(unlock,unlock.GetRoot(),"different_info"));
        auto changed=*source;changed.front()="other_topic";CHECK(!m::loaded_unlocks(portion,changed));
        // Actor 0's actual INFO_DATA rows supply unlocks, not an NPC's own knowledge or the guest's rows.
        KNOWN_INFO_VECTOR campaign;campaign.emplace_back("typed_info_fixture",42);KNOWN_INFO_VECTOR other;
        const auto flags=m::campaign_info_flags(&campaign,&campaign);
        CHECK(flags&&flags->count("typed_info_fixture")&&!flags->count("not_received"));
        CHECK(!m::campaign_info_flags(&campaign,&other));
        const auto empty=m::campaign_info_flags<KNOWN_INFO_VECTOR>(nullptr,nullptr);
        CHECK(empty&&empty->empty());
        auto duplicated=campaign;duplicated.push_back(campaign.front());
        CHECK(!m::campaign_info_flags(&duplicated,&duplicated));
        DIALOG_ID_VECTOR npc;npc.emplace_back("local_topic");npc.emplace_back("ask_about_job");
        unsigned reads=0;auto read=[&](const shared_str& key)->std::optional<std::vector<std::string>>{
            ++reads;return key=="typed_info_fixture"?source:std::nullopt;
        };
        auto catalogue=m::campaign_topics(&campaign,&campaign,npc,read);
        CHECK(catalogue&&catalogue->size()==2&&catalogue->at(0)=="ask_about_job"&&catalogue->at(1)=="local_topic"&&reads==1);
        CHECK(!m::campaign_topics(&campaign,&other,npc,read)&&reads==1);
        campaign.clear();catalogue=m::campaign_topics(&campaign,&campaign,npc,read);CHECK(catalogue&&catalogue->size()==2&&catalogue->at(0)=="local_topic"&&reads==1);
        npc.clear();catalogue=m::campaign_topics(&campaign,&campaign,npc,read);CHECK(catalogue&&catalogue->empty());
        data->m_InfoScriptHelper.AddAction("do_not_pay");CHECK(!m::info(portion));
    }
    CInfoPortion::DeleteSharedData();
    auto& task_xml=CGameTaskManager::m_gameTaskXml;
    CHECK(task_xml.Set("<game_tasks><game_task id='typed_fixture_task' prio='1'><title>Fixture title</title><objective><text>Fixture objective</text><infoportion_complete>finish_info</infoportion_complete></objective></game_task></game_tasks>",false));
    const auto tx=m::task_xml(task_xml,"typed_fixture_task");CHECK(tx&&tx->complete_info=="finish_info");
    CGameTask task("typed_fixture_task");CHECK(m::loaded_task(task,*tx));
    const auto dormant=m::dormant_info(task,[](const std::string&){return false;});CHECK(dormant&&dormant->complete_info=="finish_info"&&dormant->fail_info.empty());
    CHECK(!m::dormant_info(task,[](const std::string& f){return f=="finish_info";}));
    ++task.m_timer_finish;CHECK(!m::dormant_info(task,[](const std::string&){return false;}));--task.m_timer_finish;
    ++task.m_priority;CHECK(!m::loaded_task(task,*tx));--task.m_priority;CHECK(m::loaded_task(task,*tx));
    task.AddOnCompleteFunc_script("must_not_run");CHECK(!m::loaded_task(task,*tx)&&!m::dormant_info(task,[](const std::string&){return false;}));
    CUIXml bad_task;CHECK(bad_task.Set("<game_tasks><game_task id='typed_fixture_task'><title>Fixture title</title><objective><text>Fixture objective</text><infoportion_complete>finish_info</infoportion_complete><function_call_complete>reward_db_actor</function_call_complete></objective></game_task></game_tasks>",false)&&!m::task_xml(bad_task,"typed_fixture_task"));
    task_xml.ClearInternal();
    CHECK(task_xml.Set("<game_tasks><game_task id='typed_fail_fixture' prio='2'><title>Fixture title</title><objective><text>Fixture objective</text><infoportion_complete>finish_info</infoportion_complete><infoportion_fail>cancel_info</infoportion_fail></objective></game_task></game_tasks>",false));
    const auto fail_xml=m::task_xml(task_xml,"typed_fail_fixture");
    CHECK(fail_xml&&fail_xml->complete_info=="finish_info"&&fail_xml->fail_info=="cancel_info");
    CGameTask fail_task("typed_fail_fixture");CHECK(m::loaded_task(fail_task,*fail_xml));
    const auto dormant_fail=m::dormant_info(fail_task,[](const std::string&){return false;});
    CHECK(dormant_fail&&dormant_fail->complete_info=="finish_info"&&dormant_fail->fail_info=="cancel_info");
    CHECK(!m::dormant_info(fail_task,[](const std::string& f){return f=="cancel_info";}));
    auto wrong_fail=*fail_xml;wrong_fail.fail_info="other_info";CHECK(!m::loaded_task(fail_task,wrong_fail));
    fail_task.AddFailInfo_script("second_flag");
    CHECK(!m::loaded_task(fail_task,*fail_xml)&&!m::dormant_info(fail_task,[](const std::string&){return false;}));
    CUIXml ambiguous;CHECK(ambiguous.Set("<game_tasks><game_task id='typed_fail_fixture'><title>Fixture title</title><objective><text>Fixture objective</text><infoportion_complete>same_flag</infoportion_complete><infoportion_fail>same_flag</infoportion_fail></objective></game_task></game_tasks>",false)&&!m::task_xml(ambiguous,"typed_fail_fixture"));
    task_xml.ClearInternal();
    CHECK(task_xml.Set("<game_tasks><game_task id='typed_compound_fixture' prio='3'><title>Fixture title</title><objective><text>Fixture objective</text><infoportion_complete>first_flag</infoportion_complete><infoportion_complete>last_flag</infoportion_complete><infoportion_fail>cancel_info</infoportion_fail></objective></game_task></game_tasks>",false));
    const auto compound=m::task_xml(task_xml,"typed_compound_fixture");
    CHECK(compound&&compound->complete_info=="first_flag"&&compound->complete_additional==std::vector<std::string>{"last_flag"});
    CGameTask combined("typed_compound_fixture");CHECK(m::loaded_task(combined,*compound));
    const auto partial=m::dormant_info(combined,[](const std::string& f){return f=="first_flag";});
    CHECK(partial&&partial->completion.additional==std::vector<std::string>{"last_flag"}&&partial->completion.held==std::vector<std::string>{"first_flag"});
    CHECK(!m::dormant_info(combined,[](const std::string& f){return f=="first_flag"||f=="last_flag";}));
    CHECK(!m::dormant_info(combined,[](const std::string& f){return f=="cancel_info";}));
    auto wrong_compound=*compound;wrong_compound.complete_additional.clear();CHECK(!m::loaded_task(combined,wrong_compound));
    combined.AddCompleteInfo_script("first_flag");CHECK(!m::loaded_task(combined,*compound)&&!m::dormant_info(combined,[](const std::string&){return false;}));
    task_xml.ClearInternal();return 0;
}
}
int main(){Memory._initialize();static char params[]="";Core.Params=params;GEnv.isDedicatedServer=true;const int rc=run();Memory._destroy();if(!rc)std::puts("TYPED_STOCK_METADATA_NATIVE_OK actual XML parser, stock loaded CPhrase/CInfoPortion/CGameTask; no live owner or stock commit");return rc;}
