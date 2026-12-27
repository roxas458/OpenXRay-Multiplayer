// Actual pinned stock XML parser, loaded stock CPhrase graph, CInfoPortion
// data and native CGameTask::Load. Fixture XML is original minimal data for
// source verification, not extracted retail CoP assets or a playable quest.
#include "StdAfx.h"
#include "GametaskManager.h"
#include "typed_stock_metadata.hpp"
#include "stock_task_marker_enum_native.hpp"
#include "stock_task_spot_recipe.hpp"
#include "managed_relation_native.hpp"
#include <algorithm>
#include <cstdio>
#include <string>
namespace m=oxrmp::typed_stock_quest::metadata;
#define CHECK(x) do{if(!(x)){std::printf("typed stock metadata %d: %s\n",__LINE__,#x);return 1;}}while(false)
namespace {
// Local authored index fixture exercises the exact lookup template. The
// runtime passes the actual installed stock CInfoPortion catalogue.
struct SymbolicCatalogue{
    static inline const ITEM_DATA* rows=nullptr;
    static inline std::size_t count=0;
    static inline bool conflicting_lookup=false;
    static const void* OXRMP_IndexIdentity() noexcept{return rows;}
    static std::size_t OXRMP_IndexCount() noexcept{return count;}
    static const ITEM_DATA* GetByIndex(int i,bool)noexcept{return i>=0&&std::size_t(i)<count?rows+i:nullptr;}
    static const ITEM_DATA* GetById(const shared_str& key,bool)noexcept{
        if(conflicting_lookup)return rows;
        for(std::size_t i=0;i<count;++i)if(rows[i].id==key)return rows+i;
        return nullptr;
    }
};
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
        CUIXml xml;CHECK(xml.Set("<dialog id='passive_choice_hub'><phrase_list>"
            "<phrase id='0'><text>Topic</text><next>a</next></phrase><phrase id='a'><text>Greeting</text><next>b</next></phrase>"
            "<phrase id='b'><text/><next>c</next></phrase><phrase id='c'><text/><next>d</next><next>e</next></phrase>"
            "<phrase id='d'><text>Ask</text><next>f</next></phrase><phrase id='f'><text>Reply</text><next>b</next></phrase>"
            "<phrase id='e'><text>Leave</text></phrase></phrase_list></dialog>",false));
        const auto hub=m::dialogue_graph_xml(xml,xml.GetRoot(),"passive_choice_hub");
        CHECK(hub&&hub->nodes.size()==7&&hub->get("b")->text.empty()&&hub->get("c")->text.empty());
        {
            Builder builder;CHECK(builder.start_load_shared("passive_choice_hub"));
            builder.get_sd()->m_ScriptDialogHelper.Load(&xml,xml.GetRoot());builder.add(xml);builder.finish_load_shared();
            CPhraseDialog actual;actual.Load("passive_choice_hub");
            CHECK(actual.GetPhrase("b")->IsDummy()&&actual.GetPhrase("c")->IsDummy()&&m::loaded_graph(actual,*hub));
            actual.GetPhrase("c")->GetScriptHelper()->AddAction("mutated_after_load");CHECK(!m::loaded_graph(actual,*hub));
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
        // Stock XML builds the ordered give list exactly, including all
        // four original authored fixture flags. Never omit/reorder one.
        CUIXml multi_give;CHECK(multi_give.Set("<dialog id='multi_give'><phrase_list><phrase id='0'><text>Continue</text><give_info>first_flag</give_info><give_info>second_flag</give_info><give_info>third_flag</give_info><give_info>fourth_flag</give_info></phrase></phrase_list></dialog>",false));
        const auto multi=m::dialogue_graph_xml(multi_give,multi_give.GetRoot(),"multi_give");
        const std::vector<std::string> ordered_gives{"second_flag","third_flag","fourth_flag"};
        CHECK(multi&&multi->nodes.size()==1&&multi->nodes.front().info=="first_flag"&&multi->nodes.front().more_info==ordered_gives);
        {
            Builder builder;CHECK(builder.start_load_shared("multi_give"));builder.get_sd()->m_ScriptDialogHelper.Load(&multi_give,multi_give.GetRoot());builder.add(multi_give);builder.finish_load_shared();
            CPhraseDialog actual;actual.Load("multi_give");CHECK(m::loaded_graph(actual,*multi));
            auto wrong=*multi;std::reverse(wrong.nodes.front().more_info.begin(),wrong.nodes.front().more_info.end());CHECK(!m::loaded_graph(actual,wrong));
            wrong=*multi;wrong.nodes.front().more_info.pop_back();CHECK(!m::loaded_graph(actual,wrong));
        }
        CPhraseDialog::DeleteSharedData();
        // Original authored fixture: three pure narrative receives then
        // the one actual task-bearing flag. The native phrase loader keeps
        // every source entry, including the final grant, in exact order.
        CUIXml grant_prefix_xml;CHECK(grant_prefix_xml.Set("<dialog id='grant_prefix'><phrase_list><phrase id='0'><text>Take job</text><give_info>narrative_first</give_info><give_info>narrative_second</give_info><give_info>narrative_third</give_info><give_info>typed_info_fixture</give_info></phrase></phrase_list></dialog>",false));
        const auto native_grant_prefix=m::dialogue_graph_xml(grant_prefix_xml,grant_prefix_xml.GetRoot(),"grant_prefix");
        const std::vector<std::string> native_grant_order={"narrative_second","narrative_third","typed_info_fixture"};
        CHECK(native_grant_prefix&&native_grant_prefix->nodes.front().info=="narrative_first"&&native_grant_prefix->nodes.front().more_info==native_grant_order);
        {
            Builder builder;CHECK(builder.start_load_shared("grant_prefix"));builder.get_sd()->m_ScriptDialogHelper.Load(&grant_prefix_xml,grant_prefix_xml.GetRoot());builder.add(grant_prefix_xml);builder.finish_load_shared();
            CPhraseDialog actual;actual.Load("grant_prefix");CHECK(m::loaded_graph(actual,*native_grant_prefix));
            auto wrong=*native_grant_prefix;std::swap(wrong.nodes.front().more_info[0],wrong.nodes.front().more_info[2]);CHECK(!m::loaded_graph(actual,wrong));
            wrong=*native_grant_prefix;wrong.nodes.front().more_info.pop_back();CHECK(!m::loaded_graph(actual,wrong));
        }
        CPhraseDialog::DeleteSharedData();
        CUIXml duplicate_give;CHECK(duplicate_give.Set("<dialog id='multi_give'><phrase_list><phrase id='0'><text>Invalid</text><give_info>same</give_info><give_info>same</give_info></phrase></phrase_list></dialog>",false));
        CHECK(!m::dialogue_graph_xml(duplicate_give,duplicate_give.GetRoot(),"multi_give"));
        // The native helper stores separate original lists; its stock
        // TransferInfo gives all flags first and then one distinct removal.
        CUIXml mixed_give;CHECK(mixed_give.Set("<dialog id='mixed_give'><phrase_list><phrase id='0'><text>Continue</text><give_info>a</give_info><give_info>b</give_info><give_info>c</give_info><disable_info>d</disable_info></phrase></phrase_list></dialog>",false));
        const auto mixed_sequence=m::dialogue_graph_xml(mixed_give,mixed_give.GetRoot(),"mixed_give");
        const std::vector<std::string> mixed_order{"b","c"};
        CHECK(mixed_sequence&&mixed_sequence->nodes.front().info=="a"&&mixed_sequence->nodes.front().more_info==mixed_order&&mixed_sequence->nodes.front().disable=="d");
        {
            Builder builder;CHECK(builder.start_load_shared("mixed_give"));builder.get_sd()->m_ScriptDialogHelper.Load(&mixed_give,mixed_give.GetRoot());builder.add(mixed_give);builder.finish_load_shared();
            CPhraseDialog actual;actual.Load("mixed_give");CHECK(m::loaded_graph(actual,*mixed_sequence));
            auto wrong=*mixed_sequence;std::reverse(wrong.nodes.front().more_info.begin(),wrong.nodes.front().more_info.end());CHECK(!m::loaded_graph(actual,wrong));
            wrong=*mixed_sequence;wrong.nodes.front().more_info.pop_back();CHECK(!m::loaded_graph(actual,wrong));
            wrong=*mixed_sequence;wrong.nodes.front().disable.clear();CHECK(!m::loaded_graph(actual,wrong));
        }
        CPhraseDialog::DeleteSharedData();
        CUIXml close_mixed_npc;CHECK(close_mixed_npc.Set("<dialog id='close_mixed_npc'><phrase_list><phrase id='0'><text>Continue</text><next>1</next></phrase><phrase id='1'><text>Goodbye</text><give_info>a</give_info><give_info>b</give_info><disable_info>c</disable_info><action>dialogs.break_dialog</action></phrase></phrase_list></dialog>",false));
        const auto close_mixed=m::dialogue_graph_xml(close_mixed_npc,close_mixed_npc.GetRoot(),"close_mixed_npc");
        CHECK(close_mixed&&close_mixed->nodes.back().action=="dialogs.break_dialog"&&close_mixed->nodes.back().disable=="c");
        {
            Builder builder;CHECK(builder.start_load_shared("close_mixed_npc"));builder.get_sd()->m_ScriptDialogHelper.Load(&close_mixed_npc,close_mixed_npc.GetRoot());builder.add(close_mixed_npc);builder.finish_load_shared();
            CPhraseDialog actual;actual.Load("close_mixed_npc");CHECK(m::loaded_graph(actual,*close_mixed));
        }
        CPhraseDialog::DeleteSharedData();
        CUIXml overlapping_give;CHECK(overlapping_give.Set("<dialog id='mixed_give'><phrase_list><phrase id='0'><text>Invalid</text><give_info>a</give_info><give_info>b</give_info><disable_info>b</disable_info></phrase></phrase_list></dialog>",false));
        CHECK(!m::dialogue_graph_xml(overlapping_give,overlapping_give.GetRoot(),"mixed_give"));
        CUIXml mixed_unknown;CHECK(mixed_unknown.Set("<dialog id='mixed_give'><phrase_list><phrase id='0'><text>Invalid</text><give_info>a</give_info><give_info>b</give_info><disable_info>c</disable_info><action>stock_fixture.pay</action></phrase></phrase_list></dialog>",false));
        CHECK(!m::dialogue_graph_xml(mixed_unknown,mixed_unknown.GetRoot(),"mixed_give"));
        // The exact terminal member phrase may contain one original
        // action. Its loaded name is not execution permission; independent
        // full bytecode and native wallet proof are still necessary.
        CUIXml action_give;CHECK(action_give.Set("<dialog id='paid_group'><phrase_list><phrase id='0'><text>Credit</text><give_info>a</give_info><give_info>b</give_info><action>stock_fixture.pay</action></phrase></phrase_list></dialog>",false));
        const auto paid_group=m::dialogue_graph_xml(action_give,action_give.GetRoot(),"paid_group");
        CHECK(paid_group&&paid_group->nodes.front().action=="stock_fixture.pay"&&paid_group->nodes.front().more_info==std::vector<std::string>{"b"});
        {
            Builder builder;CHECK(builder.start_load_shared("paid_group"));builder.get_sd()->m_ScriptDialogHelper.Load(&action_give,action_give.GetRoot());builder.add(action_give);builder.finish_load_shared();
            CPhraseDialog actual;actual.Load("paid_group");CHECK(m::loaded_graph(actual,*paid_group));
            auto wrong=*paid_group;wrong.nodes.front().action="other";CHECK(!m::loaded_graph(actual,wrong));
            wrong=*paid_group;wrong.nodes.front().more_info.clear();CHECK(!m::loaded_graph(actual,wrong));
        }
        CPhraseDialog::DeleteSharedData();
        CUIXml continuing_action_give;CHECK(continuing_action_give.Set("<dialog id='paid_group'><phrase_list><phrase id='0'><text>Credit</text><give_info>a</give_info><give_info>b</give_info><action>stock_fixture.pay</action><next>1</next></phrase><phrase id='1'><text>Reply</text></phrase></phrase_list></dialog>",false));
        CHECK(!m::dialogue_graph_xml(continuing_action_give,continuing_action_give.GetRoot(),"paid_group"));
        CUIXml npc_action_give;CHECK(npc_action_give.Set("<dialog id='paid_group'><phrase_list><phrase id='0'><text>Ask</text><next>1</next></phrase><phrase id='1'><text>Reply</text><give_info>a</give_info><give_info>b</give_info><action>stock_fixture.pay</action></phrase></phrase_list></dialog>",false));
        CHECK(!m::dialogue_graph_xml(npc_action_give,npc_action_give.GetRoot(),"paid_group"));
        // A genuine native static phrase also keeps the entire original
        // group and the exact local handoff callback name. Metadata alone
        // never authorizes invocation; the native item and reviewed LuaJIT
        // transfer recipe must independently be verified by the provider.
        CUIXml compound_handoff_native;CHECK(compound_handoff_native.Set("<dialog id='handoff_group'><phrase_list><phrase id='0'><text>Deliver</text><give_info>one</give_info><give_info>two</give_info><give_info>three</give_info><give_info>four</give_info><action>stock_fixture.handoff_reward</action></phrase></phrase_list></dialog>",false));
        const auto loaded_handoff_group=m::dialogue_graph_xml(compound_handoff_native,compound_handoff_native.GetRoot(),"handoff_group");
        const std::vector<std::string> handoff_group_order={"two","three","four"};
        CHECK(loaded_handoff_group&&loaded_handoff_group->nodes.front().info=="one"&&loaded_handoff_group->nodes.front().more_info==handoff_group_order&&loaded_handoff_group->nodes.front().action=="stock_fixture.handoff_reward");
        {
            Builder builder;CHECK(builder.start_load_shared("handoff_group"));builder.get_sd()->m_ScriptDialogHelper.Load(&compound_handoff_native,compound_handoff_native.GetRoot());builder.add(compound_handoff_native);builder.finish_load_shared();
            CPhraseDialog actual;actual.Load("handoff_group");CHECK(m::loaded_graph(actual,*loaded_handoff_group));
            auto reordered=*loaded_handoff_group;std::swap(reordered.nodes.front().more_info[0],reordered.nodes.front().more_info[1]);
            CHECK(!m::loaded_graph(actual,reordered));
            reordered=*loaded_handoff_group;reordered.nodes.front().action="stock_fixture.handoff_extra_effect";CHECK(!m::loaded_graph(actual,reordered));
        }
        CPhraseDialog::DeleteSharedData();
        // One exact loaded stock disable-info node. The pure source
        // may not omit the other flag, allow a second removal or a script.
        CUIXml disable_xml;CHECK(disable_xml.Set("<dialog id='disable_story'><phrase_list><phrase id='0'><text>Close topic</text><disable_info>old_story_flag</disable_info></phrase></phrase_list></dialog>",false));
        const auto removed=m::dialogue_graph_xml(disable_xml,disable_xml.GetRoot(),"disable_story");
        CHECK(removed&&removed->nodes.size()==1&&removed->nodes.front().disable=="old_story_flag"&&removed->nodes.front().info.empty());
        {
            Builder builder;CHECK(builder.start_load_shared("disable_story"));builder.get_sd()->m_ScriptDialogHelper.Load(&disable_xml,disable_xml.GetRoot());builder.add(disable_xml);builder.finish_load_shared();
            CPhraseDialog actual;actual.Load("disable_story");CHECK(m::loaded_graph(actual,*removed));
            auto wrong=*removed;wrong.nodes.front().disable="other_flag";CHECK(!m::loaded_graph(actual,wrong));
        }
        CPhraseDialog::DeleteSharedData();
        // The real stock loader keeps separate ordered lists. XML tag order
        // does not change stock TransferInfo's give-then-disable semantics.
        CUIXml combined_disable;CHECK(combined_disable.Set("<dialog id='replace_story'><phrase_list><phrase id='0'><text>Change topic</text><disable_info>old_story_flag</disable_info><give_info>new_flag</give_info></phrase></phrase_list></dialog>",false));
        const auto paired=m::dialogue_graph_xml(combined_disable,combined_disable.GetRoot(),"replace_story");
        CHECK(paired&&paired->nodes.front().info=="new_flag"&&paired->nodes.front().disable=="old_story_flag");
        {
            Builder builder;CHECK(builder.start_load_shared("replace_story"));builder.get_sd()->m_ScriptDialogHelper.Load(&combined_disable,combined_disable.GetRoot());builder.add(combined_disable);builder.finish_load_shared();
            CPhraseDialog actual;actual.Load("replace_story");CHECK(m::loaded_graph(actual,*paired));
            auto wrong=*paired;wrong.nodes.front().disable.clear();CHECK(!m::loaded_graph(actual,wrong));
            wrong=*paired;wrong.nodes.front().info="unrelated";CHECK(!m::loaded_graph(actual,wrong));
        }
        CPhraseDialog::DeleteSharedData();
        CUIXml self_pair;CHECK(self_pair.Set("<dialog id='replace_story'><phrase_list><phrase id='0'><text>Invalid</text><give_info>same</give_info><disable_info>same</disable_info></phrase></phrase_list></dialog>",false));
        CHECK(!m::dialogue_graph_xml(self_pair,self_pair.GetRoot(),"replace_story"));
        CUIXml action_pair;CHECK(action_pair.Set("<dialog id='replace_story'><phrase_list><phrase id='0'><text>Invalid</text><give_info>new_flag</give_info><disable_info>old_story_flag</disable_info><action>unknown</action></phrase></phrase_list></dialog>",false));
        CHECK(!m::dialogue_graph_xml(action_pair,action_pair.GetRoot(),"replace_story"));
        CUIXml duplicate_disable;CHECK(duplicate_disable.Set("<dialog id='disable_story'><phrase_list><phrase id='0'><text>Invalid</text><disable_info>old_story_flag</disable_info><disable_info>other_flag</disable_info></phrase></phrase_list></dialog>",false));
        CHECK(!m::dialogue_graph_xml(duplicate_disable,duplicate_disable.GetRoot(),"disable_story"));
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
        KNOWN_INFO_VECTOR removable;removable.emplace_back("untouched",31);removable.emplace_back("removed",42);removable.emplace_back("later",53);
        const auto rows=m::campaign_info_rows(&removable,&removable);CHECK(rows&&rows->size()==3);
        const auto expected=m::remove_info_row(*rows,"removed");
        CHECK(expected&&expected->size()==2&&expected->front().first=="untouched"&&expected->front().second==31&&expected->back().second==53);
        auto appended=*rows;appended.emplace_back("new_flag",62);
        CHECK(m::exact_info_append(*rows,appended,"new_flag",61,63)&&!m::exact_info_append(*rows,appended,"new_flag",63,64));
        // Original stock terminal list has exact append order and all
        // retained INFO_DATA times. Each received timestamp must be inside
        // the one actual native SetTaskState -> SendInfo interval.
        const std::vector<std::string> native_extra_outputs={"next_two","next_three","next_four"};
        auto native_multi_rows=appended;native_multi_rows.emplace_back("next_two",63);
        native_multi_rows.emplace_back("next_three",63);native_multi_rows.emplace_back("next_four",64);
        CHECK(m::exact_info_appends(*rows,native_multi_rows,"new_flag",native_extra_outputs,61,64));
        auto broken_multi_rows=native_multi_rows;std::swap(broken_multi_rows[4],broken_multi_rows[5]);
        CHECK(!m::exact_info_appends(*rows,broken_multi_rows,"new_flag",native_extra_outputs,61,64));
        broken_multi_rows=native_multi_rows;broken_multi_rows[5].second=61;
        CHECK(!m::exact_info_appends(*rows,broken_multi_rows,"new_flag",native_extra_outputs,61,64));
        broken_multi_rows=native_multi_rows;broken_multi_rows.front().second=30;
        CHECK(!m::exact_info_appends(*rows,broken_multi_rows,"new_flag",native_extra_outputs,61,64));
        broken_multi_rows=native_multi_rows;broken_multi_rows.pop_back();
        CHECK(!m::exact_info_appends(*rows,broken_multi_rows,"new_flag",native_extra_outputs,61,64));
        CHECK(!m::exact_info_appends(*rows,native_multi_rows,"new_flag",native_extra_outputs,61,63));
        auto pair_final=m::remove_info_row(appended,"removed");
        CHECK(pair_final&&pair_final->size()==3&&pair_final->back().first=="new_flag"&&pair_final->back().second==62);
        auto changed_timestamp=appended;changed_timestamp.front().second=30;CHECK(!m::exact_info_append(*rows,changed_timestamp,"new_flag",61,63));
        auto reordered=appended;std::swap(reordered[0],reordered[1]);CHECK(!m::exact_info_append(*rows,reordered,"new_flag",61,63));
        CHECK(!m::remove_info_row(*rows,"absent")&&!m::campaign_info_rows(&removable,&other));
        removable.emplace_back("removed",99);CHECK(!m::campaign_info_rows(&removable,&removable));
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
    {
        // Actual loaded stock shared data plus indexed source XML:
        // a pure narrative flag unlocks a real original topic, no task.
        CUIXml narrative;CHECK(narrative.Set("<info_portion id='typed_narrative'><dialog>later_topic</dialog></info_portion>",false));
        const auto names=m::narrative_xml(narrative,narrative.GetRoot(),"typed_narrative");
        CHECK(names&&names->size()==1&&names->front()=="later_topic");
        CInfoPortion portion;CHECK(portion.start_load_shared("typed_narrative"));auto* data=portion.get_sd();data->m_DialogNames.emplace_back("later_topic");portion.finish_load_shared();
        int indexed=0;const auto proof=m::narrative_info(&indexed,portion,*names);
        CHECK(proof&&proof->indexed==&indexed&&proof->data==data&&proof->unlocks==*names);
        auto wrong=*names;wrong.front()="unknown_topic";CHECK(!m::narrative_info(&indexed,portion,wrong));
        CUIXml side_effect;CHECK(side_effect.Set("<info_portion id='typed_narrative'><dialog>later_topic</dialog><disable>other_flag</disable></info_portion>",false));
        CHECK(!m::narrative_xml(side_effect,side_effect.GetRoot(),"typed_narrative"));
        data->m_GameTasks.emplace_back("other_task");CHECK(!m::narrative_info(&indexed,portion,*names));data->m_GameTasks.clear();
        data->m_DisableInfo.emplace_back("other_flag");CHECK(!m::narrative_info(&indexed,portion,*names));data->m_DisableInfo.clear();
        data->m_InfoScriptHelper.AddAction("unknown_callback");CHECK(!m::narrative_info(&indexed,portion,*names));
    }
    CInfoPortion::DeleteSharedData();
    {
        CUIXml xml;CHECK(xml.Set("<info_portion id='already_indexed'/>",false));
        ITEM_DATA rows[2]{};rows[0].id="already_indexed";rows[0].index=0;rows[0].pos_in_file=0;rows[0]._xml=&xml;
        CHECK(!m::info_catalogue<SymbolicCatalogue>("symbolic_finish")); // no installed index
        SymbolicCatalogue::rows=rows;SymbolicCatalogue::count=1;
        const auto missing=m::info_catalogue<SymbolicCatalogue>("symbolic_finish");
        const auto existing=m::info_catalogue<SymbolicCatalogue>("already_indexed");
        CHECK(missing&&missing->row==nullptr&&missing->identity==rows&&missing->count==1&&existing&&existing->row==rows);
        SymbolicCatalogue::conflicting_lookup=true;CHECK(!m::info_catalogue<SymbolicCatalogue>("symbolic_finish"));
        SymbolicCatalogue::conflicting_lookup=false;
        rows[1]=rows[0];rows[1].index=1;SymbolicCatalogue::count=2;CHECK(!m::info_catalogue<SymbolicCatalogue>("already_indexed"));
        rows[1].index=0;CHECK(!m::info_catalogue<SymbolicCatalogue>("symbolic_finish")); // broken index
        SymbolicCatalogue::count=1;
        // Real stock shared data, same zero fields and loaded state as the
        // pinned CoP missing-index return; no installed retail FS fixture.
        CInfoPortion symbolic;CHECK(symbolic.start_load_shared("symbolic_finish"));
        CHECK(!m::symbolic_info(*missing,symbolic));symbolic.finish_load_shared();
        const auto proof=m::symbolic_info(*missing,symbolic);
        CHECK(proof&&proof->symbolic()&&proof->catalogue==rows&&proof->data==symbolic.get_sd()&&proof->unlocks.empty());
        CHECK(!m::symbolic_info(*existing,symbolic));
        auto* data=symbolic.get_sd();data->m_DialogNames.emplace_back("fake_topic");CHECK(!m::symbolic_info(*missing,symbolic));data->m_DialogNames.clear();
        data->m_GameTasks.emplace_back("fake_task");CHECK(!m::symbolic_info(*missing,symbolic));data->m_GameTasks.clear();
        data->m_InfoScriptHelper.AddAction("unknown_callback");CHECK(!m::symbolic_info(*missing,symbolic));
        SymbolicCatalogue::rows=nullptr;SymbolicCatalogue::count=0;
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
    // Modified loaded task is not the selected original XML. A separate
    // sibling may still witness its actual dormant native AND accurately.
    const auto modified_fail=m::dormant_info(fail_task,[](const std::string&){return false;});
    CHECK(!m::loaded_task(fail_task,*fail_xml)&&modified_fail&&modified_fail->failure.additional==std::vector<std::string>{"second_flag"});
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
    task_xml.ClearInternal();
    // Actual stock XML loader reads every failure node in order, not OR.
    CHECK(task_xml.Set("<game_tasks><game_task id='typed_cancel_compound' prio='4'><title>Fixture title</title><objective><text>Fixture objective</text><infoportion_complete>first_flag</infoportion_complete><infoportion_complete>last_flag</infoportion_complete><infoportion_fail>cancel_first</infoportion_fail><infoportion_fail>cancel_last</infoportion_fail></objective></game_task></game_tasks>",false));
    const auto cancel_xml=m::task_xml(task_xml,"typed_cancel_compound");
    CHECK(cancel_xml&&cancel_xml->fail_info=="cancel_first"&&cancel_xml->fail_additional==std::vector<std::string>{"cancel_last"});
    CGameTask cancel_compound("typed_cancel_compound");CHECK(m::loaded_task(cancel_compound,*cancel_xml));
    const auto partial_cancel=m::dormant_info(cancel_compound,[](const std::string& f){return f=="first_flag"||f=="cancel_first";});
    CHECK(partial_cancel&&partial_cancel->completion.held==std::vector<std::string>{"first_flag"}&&partial_cancel->failure.held==std::vector<std::string>{"cancel_first"});
    const auto other_cancel=m::dormant_info(cancel_compound,[](const std::string& f){return f=="cancel_last";});
    CHECK(other_cancel&&other_cancel->failure.held==std::vector<std::string>{"cancel_last"});
    CHECK(!m::dormant_info(cancel_compound,[](const std::string& f){return f=="cancel_first"||f=="cancel_last";}));
    auto reordered_cancel=*cancel_xml;std::swap(reordered_cancel.fail_info,reordered_cancel.fail_additional.front());
    CHECK(!m::loaded_task(cancel_compound,reordered_cancel));
    cancel_compound.AddFailInfo_script("cancel_first");
    CHECK(!m::loaded_task(cancel_compound,*cancel_xml)&&!m::dormant_info(cancel_compound,[](const std::string&){return false;}));
    CUIXml colliding_cancel;CHECK(colliding_cancel.Set("<game_tasks><game_task id='typed_cancel_conflict'><title>Fixture title</title><objective><text>Fixture objective</text><infoportion_complete>first_flag</infoportion_complete><infoportion_complete>last_flag</infoportion_complete><infoportion_fail>cancel_first</infoportion_fail><infoportion_fail>last_flag</infoportion_fail></objective></game_task></game_tasks>",false)&&!m::task_xml(colliding_cancel,"typed_cancel_conflict"));
    task_xml.ClearInternal();
    // Actual root native terminal output lists loaded from the original
    // XML tags. Exact original ordered rows; no stock execution.
    CHECK(task_xml.Set("<game_tasks><game_task id='typed_outcome_fixture'><title>Fixture title</title><objective><text>Fixture objective</text><infoportion_complete>finish_info</infoportion_complete><infoportion_fail>cancel_info</infoportion_fail><infoportion_set_complete>next_story</infoportion_set_complete><infoportion_set_fail>failed_story</infoportion_set_fail></objective></game_task></game_tasks>",false));
    const auto outcome_xml=m::task_xml(task_xml,"typed_outcome_fixture");
    CHECK(outcome_xml&&outcome_xml->signals.complete=="next_story"&&outcome_xml->signals.fail=="failed_story");
    CGameTask outcome_task("typed_outcome_fixture");
    CHECK(m::loaded_task(outcome_task,*outcome_xml));
    const auto dormant_outcome=m::dormant_info(outcome_task,[](const std::string&){return false;});
    CHECK(dormant_outcome&&dormant_outcome->signals==outcome_xml->signals);
    auto other_signal=*outcome_xml;other_signal.signals.complete="different";CHECK(!m::loaded_task(outcome_task,other_signal));
    outcome_task.AddOnCompleteInfo_script("unexpected_second");
    CHECK(!m::loaded_task(outcome_task,*outcome_xml)); // differs from exact original XML
    const auto native_modified_outcome=m::dormant_info(outcome_task,[](const std::string&){return false;});
    const std::vector<std::string> extra_dormant={"unexpected_second"};
    CHECK(native_modified_outcome&&native_modified_outcome->signals.complete_additional==extra_dormant); // may remain dormant sibling only
    outcome_task.AddOnCompleteInfo_script("unexpected_second");
    CHECK(!m::dormant_info(outcome_task,[](const std::string&){return false;})); // duplicated native output refused
    task_xml.ClearInternal();
    CHECK(task_xml.Set("<game_tasks><game_task id='typed_multi_output_fixture'><title>Fixture title</title><objective><text>Fixture objective</text><infoportion_complete>finish_info</infoportion_complete><infoportion_fail>cancel_info</infoportion_fail><infoportion_set_complete>one</infoportion_set_complete><infoportion_set_complete>two</infoportion_set_complete><infoportion_set_complete>three</infoportion_set_complete><infoportion_set_complete>four</infoportion_set_complete><infoportion_set_fail>fail_one</infoportion_set_fail><infoportion_set_fail>fail_two</infoportion_set_fail></objective></game_task></game_tasks>",false));
    const auto native_multi_output=m::task_xml(task_xml,"typed_multi_output_fixture");
    const std::vector<std::string> native_complete_additional={"two","three","four"},native_fail_additional={"fail_two"};
    CHECK(native_multi_output&&native_multi_output->signals.complete=="one"&&native_multi_output->signals.fail=="fail_one"&&
        native_multi_output->signals.complete_additional==native_complete_additional&&native_multi_output->signals.fail_additional==native_fail_additional);
    CGameTask native_multi_task("typed_multi_output_fixture");CHECK(m::loaded_task(native_multi_task,*native_multi_output));
    const auto native_multi_flags=m::dormant_info(native_multi_task,[](const std::string&){return false;});
    CHECK(native_multi_flags&&native_multi_flags->signals==native_multi_output->signals);
    auto reordered_output=*native_multi_output;std::swap(reordered_output.signals.complete_additional[0],reordered_output.signals.complete_additional[1]);
    CHECK(!m::loaded_task(native_multi_task,reordered_output));
    native_multi_task.AddOnCompleteInfo_script("five");CHECK(!m::loaded_task(native_multi_task,*native_multi_output)&&!m::dormant_info(native_multi_task,[](const std::string&){return false;}));
    CUIXml duplicate_outputs;CHECK(duplicate_outputs.Set("<game_tasks><game_task id='typed_outcome_fixture'><title>Fixture title</title><objective><text>Fixture objective</text><infoportion_complete>finish_info</infoportion_complete><infoportion_set_complete>one</infoportion_set_complete><infoportion_set_complete>one</infoportion_set_complete></objective></game_task></game_tasks>",false));
    CHECK(!m::task_xml(duplicate_outputs,"typed_outcome_fixture"));
    CUIXml self_outcome;CHECK(self_outcome.Set("<game_tasks><game_task id='typed_outcome_fixture'><title>Fixture title</title><objective><text>Fixture objective</text><infoportion_complete>finish_info</infoportion_complete><infoportion_set_complete>finish_info</infoportion_set_complete></objective></game_task></game_tasks>",false));
    CHECK(!m::task_xml(self_outcome,"typed_outcome_fixture"));
    task_xml.ClearInternal();
    // Real stock CGameTask::Load presentation fields. Legacy explicit atlas
    // is read directly from stock XML, not an arbitrary renderer resource.
    CHECK(task_xml.Set("<game_tasks><game_task id='typed_icon_fixture'><title>Icon title</title><objective><text>Icon objective</text><icon x='8' y='16' width='32' height='48'>ui\\ui_icons_task</icon><infoportion_complete>finish_info</infoportion_complete></objective></game_task></game_tasks>",false));
    const auto legacy_icon=m::task_xml(task_xml,"typed_icon_fixture");
    const std::array<float,4> legacy_rect{8.f,16.f,32.f,48.f};
    CHECK(legacy_icon&&legacy_icon->icon&&legacy_icon->icon->source=="ui\\ui_icons_task"&&legacy_icon->icon->texture=="ui\\ui_icons_task"&&legacy_icon->icon->rect==legacy_rect);
    CGameTask legacy_task("typed_icon_fixture");CHECK(m::loaded_task(legacy_task,*legacy_icon));
    ++legacy_task.m_icon_rect.x2;CHECK(!m::loaded_task(legacy_task,*legacy_icon));--legacy_task.m_icon_rect.x2;
    CHECK(m::loaded_task(legacy_task,*legacy_icon));
    auto removed_icon=*legacy_icon;removed_icon.icon.reset();CHECK(!m::loaded_task(legacy_task,removed_icon));
    task_xml.ClearInternal();
    // Named icon from the *actual* installed stock UITextureMaster lookup.
    // No renderer creation or game asset files are needed by this fixture.
    CUIXml textures;CHECK(textures.Set("<w><file name='fixture_texture'><texture id='fixture_task_icon' x='11' y='13' width='17' height='19'/></file></w>",false));
    textures.SetLocalRoot(textures.GetRoot());CUITextureMaster::ParseShTexInfo(textures,true);
    CHECK(task_xml.Set("<game_tasks><game_task id='typed_named_icon'><title>Named title</title><objective><text>Named objective</text><icon>fixture_task_icon</icon><infoportion_complete>finish_info</infoportion_complete></objective></game_task></game_tasks>",false));
    const auto named_icon=m::task_xml(task_xml,"typed_named_icon");
    const std::array<float,4> named_rect{11.f,13.f,17.f,19.f};
    CHECK(named_icon&&named_icon->icon&&named_icon->icon->source=="fixture_task_icon"&&named_icon->icon->texture=="fixture_texture"&&named_icon->icon->rect==named_rect);
    CGameTask named_task("typed_named_icon");CHECK(m::loaded_task(named_task,*named_icon));
    auto wrong_texture=*named_icon;wrong_texture.icon->texture="other_texture";CHECK(!m::loaded_task(named_task,wrong_texture));
    CUIXml changed_textures;CHECK(changed_textures.Set("<w><file name='fixture_texture'><texture id='fixture_task_icon' x='11' y='13' width='18' height='19'/></file></w>",false));
    changed_textures.SetLocalRoot(changed_textures.GetRoot());CUITextureMaster::ParseShTexInfo(changed_textures,true);
    const auto changed_icon=m::task_xml(task_xml,"typed_named_icon");CHECK(changed_icon&&changed_icon->icon&&!(*changed_icon->icon==*named_icon->icon)&&!m::loaded_task(named_task,*changed_icon));
    CUITextureMaster::FreeTexInfo();CHECK(!m::task_xml(task_xml,"typed_named_icon")); // no asserting registry fallback
    task_xml.ClearInternal();
    for(auto invalid:{"<icon>missing_fixture_alias</icon>",
        "<icon x='bad' y='1' width='3' height='4'>ui\\ui_icons_task</icon>",
        "<icon x='0' y='1' width='0' height='4'>ui\\ui_icons_task</icon>",
        "<icon x='0' y='1' width='3'>ui\\ui_icons_task</icon>",
        "<icon x='0' y='1' width='3' height='4'>ui\\ui_icons_task</icon><icon>duplicate</icon>",
        "<map_location_type>fixture_spot</map_location_type>",
        "<object_story_id>fixture_story</object_story_id>",
        "<map_location_type>fixture_spot</map_location_type><object_story_id>fixture_story</object_story_id><map_location_hidden>bad</map_location_hidden>",
        "<article>unknown_story_article</article>"}){
        CUIXml bad;const std::string source="<game_tasks><game_task id='bad_icon'><title>Bad</title><objective><text>Bad</text><infoportion_complete>finish_info</infoportion_complete>"+std::string(invalid)+"</objective></game_task></game_tasks>";
        CHECK(bad.Set(source.c_str(),false)&&!m::task_xml(bad,"bad_icon"));
    }
    // Pure stock XML map-source metadata. The cold fixture cannot construct
    // real CMapLocations or execute the stock Luabind story_ids lookup;
    // only test the loaded-object FIELD witness and the separate terminal
    // stock field shape here. Real roster/CSE proof is runtime-only.
    CUIXml mapped;
    CHECK(mapped.Set("<game_tasks><game_task id='typed_icon_fixture'><title>Icon title</title><objective><text>Icon objective</text><icon x='8' y='16' width='32' height='48'>ui\\ui_icons_task</icon><map_location_type hint='fixture_hint'>fixture_spot</map_location_type><object_story_id>fixture_story</object_story_id><map_location_hidden>1</map_location_hidden><infoportion_complete>finish_info</infoportion_complete></objective></game_task></game_tasks>",false));
    const auto mapped_xml=m::task_xml(mapped,"typed_icon_fixture");
    CHECK(mapped_xml&&mapped_xml->map&&mapped_xml->map->type=="fixture_spot"&&mapped_xml->map->story_name=="fixture_story"&&mapped_xml->map->hint=="fixture_hint"&&!mapped_xml->map->default_enabled);
    CHECK(!m::loaded_task(legacy_task,*mapped_xml));  // XML does not create owner proof
    int entity_cookie=0,marker_cookie=0,manager_cookie=0,rows_cookie=0;
    oxrmp::typed_stock_quest::TaskMap map_proof{*mapped_xml->map,7,9,&entity_cookie,&marker_cookie,&manager_cookie,&rows_cookie};
    // Opaque address only, never dereferenced or sent to stock in this fixture.
    legacy_task.m_map_location="fixture_spot";legacy_task.m_map_object_id=9;
    legacy_task.m_map_hint="fixture_hint";legacy_task.m_def_location_enabled=false;
    legacy_task.m_linked_map_location=reinterpret_cast<CMapLocation*>(&marker_cookie);
    CHECK(m::loaded_task(legacy_task,*mapped_xml,map_proof)&&!m::loaded_task(legacy_task,*mapped_xml,map_proof,true));
    auto wrong_map=map_proof;wrong_map.object++;CHECK(!m::loaded_task(legacy_task,*mapped_xml,wrong_map));
    wrong_map=map_proof;wrong_map.source.hint="other_hint";CHECK(!m::loaded_task(legacy_task,*mapped_xml,wrong_map));
    legacy_task.m_map_location=nullptr;legacy_task.m_map_object_id=UINT16_MAX;legacy_task.m_linked_map_location=nullptr;
    CHECK(m::loaded_task(legacy_task,*mapped_xml,map_proof,true)&&!m::loaded_task(legacy_task,*mapped_xml,map_proof));
    // Real pinned Luabind enum/class representation, from independently
    // authored fixture data. No callback or story script executes. Same
    // registration shape as the native ALife script exporter.
    namespace marker_enum=oxrmp::typed_stock_quest::marker_enum;
    struct FixtureStoryEnum{};
    auto* vm=luaL_newstate();CHECK(vm);luaL_openlibs(vm);luabind::open(vm);
    {
        luabind::class_<FixtureStoryEnum> builtin("story_ids");
        builtin.enum_("_story_ids")[luabind::value("fixture_story",81)];
        builtin.enum_("_story_ids")[luabind::value("INVALID_STORY_ID",-1)];
        luabind::module(vm)[builtin];
        marker_enum::capture_registered_story_enum(vm);
    }
    const int top=lua_gettop(vm);
    const auto exact_enum=marker_enum::checked_story_enum(vm,"fixture_story",81,2);
    CHECK(exact_enum&&lua_gettop(vm)==top);
    CHECK(!marker_enum::checked_story_enum(vm,"fixture_story",82,2)&&!marker_enum::checked_story_enum(vm,"missing",81,2)&&!marker_enum::checked_story_enum(vm,"fixture_story",81,3));
    // Even the same class pointer cannot inherit a rebound native lookup.
    lua_getglobal(vm,"story_ids");CHECK(lua_getmetatable(vm,-1));lua_pushliteral(vm,"__index");
    lua_pushcfunction(vm,[](lua_State*)->int{return 0;});lua_rawset(vm,-3);lua_pop(vm,2);
    CHECK(!marker_enum::checked_story_enum(vm,"fixture_story",81,2)&&lua_gettop(vm)==top);
    lua_newtable(vm);lua_pushliteral(vm,"fixture_story");lua_pushinteger(vm,81);lua_rawset(vm,-3);lua_setglobal(vm,"story_ids");
    CHECK(!marker_enum::checked_story_enum(vm,"fixture_story",81,2)); // table replacement is not builtin native enum
    CHECK(lua_gettop(vm)==top);marker_enum::capture_registered_story_enum(nullptr);lua_close(vm);
    // Actual pinned XML parser for two original native map spot type aliases.
    // Same exact constructor template nodes, different original hint/store
    // and no-offline flags. Cold source fixture does not instantiate widgets.
    namespace marker=oxrmp::typed_stock_quest::marker;
    CUIXml spot_xml;
    CHECK(spot_xml.Set("<w><level_template/><pointer_template/><level_map_spot_border/><inactive_border/><other_border/>"
        "<actual_type hint='first' store='1'><level_map spot='level_template' pointer='pointer_template' spot_na='inactive_border'/></actual_type>"
        "<alias_type hint='second' no_offline='1'><level_map spot='level_template' pointer='pointer_template' spot_na='inactive_border'/></alias_type>"
        "<different_border><level_map spot='level_template' pointer='pointer_template' spot_na='other_border'/></different_border>"
        "<different_pointer><level_map spot='level_template' spot_na='inactive_border'/></different_pointer>"
        "<missing_template><level_map spot='not_installed'/></missing_template>"
        "<unknown_timer ttl='1'><level_map spot='level_template'/></unknown_timer>"
        "<pos_actor pos_to_actor='1'><level_map spot='level_template'/></pos_actor></w>",false));
    spot_xml.SetLocalRoot(spot_xml.GetRoot());
    const auto real_layout=marker::map_spot_recipe(spot_xml,"actual_type");
    const auto alias_layout=marker::map_spot_recipe(spot_xml,"alias_type");
    const auto border_layout=marker::map_spot_recipe(spot_xml,"different_border");
    const auto pointer_layout=marker::map_spot_recipe(spot_xml,"different_pointer");
    CHECK(real_layout&&alias_layout&&real_layout->node!=alias_layout->node&&marker::same_spot_layout(*real_layout,*alias_layout));
    CHECK(real_layout->hint=="first"&&alias_layout->hint=="second"&&real_layout->store&&!alias_layout->store&&!real_layout->no_offline&&alias_layout->no_offline);
    CHECK(border_layout&&!marker::same_spot_layout(*real_layout,*border_layout));
    CHECK(pointer_layout&&!marker::same_spot_layout(*real_layout,*pointer_layout));
    CHECK(!marker::map_spot_recipe(spot_xml,"missing_template")&&!marker::map_spot_recipe(spot_xml,"unknown_timer")&&!marker::map_spot_recipe(spot_xml,"pos_actor"));
    return 0;
}
}
int main(){Memory._initialize();static char params[]="";Core.Params=params;GEnv.isDedicatedServer=true;const int rc=run();Memory._destroy();if(!rc)std::puts("TYPED_STOCK_METADATA_NATIVE_OK actual XML parser, stock loaded CPhrase/CInfoPortion/CGameTask; no live owner or stock commit");return rc;}
