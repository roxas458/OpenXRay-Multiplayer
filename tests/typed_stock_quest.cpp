#include "typed_stock_quest.hpp"
#include "stock_registered_contact.hpp"
#include "stock_dialogue_graph.hpp"
#include "stock_task_marker.hpp"
#include "stock_task_marker_lookup.hpp"
#include "managed_pm_reload.hpp"
#include "managed_pm_hand.hpp"
#include <array>
#include <iostream>
using namespace oxrmp;namespace tq=typed_stock_quest;
#define CHECK(x) do{if(!(x)){std::cerr<<"typed stock quest "<<__LINE__<<": " #x "\n";return 1;}}while(false)
const party_profile::World world{{11,12},{13,14}};
const stock_quest::Context ctx{world,2,7,1,reinterpret_cast<void*>(1),reinterpret_cast<void*>(2)};
const JournalKey old_key{91,100,0},new_key{journal_capture::content("test_stock_task"),102,0};
const void* old_root=reinterpret_cast<void*>(3);const void* new_root=reinterpret_cast<void*>(4);
stock_quest::View before(){stock_quest::View v{ctx,{},{}};v.roots.emplace(old_key,old_root);v.book.rows.push_back({old_key,0,QuestPhase::completed,true,"Old task",""});return v;}
stock_quest::View granted(){auto v=before();v.book.rows[0].selected=false;v.roots.emplace(new_key,new_root);v.book.rows.push_back({new_key,0,QuestPhase::active,true,"Actual task","Objective"});return v;}
int main(){
    tq::Definition grant{tq::Kind::grant,"actual_loaded_dialog","0","canonical_info","test_stock_task","finish_info","title",{"world_ready"},{"old_info"},{},{"phrase","caption","title","objective","1"}};
    CHECK(tq::valid(grant)&&tq::compatible(grant,before()));auto finish=grant;finish.kind=tq::Kind::finish;finish.give_info="finish_info";finish.root=new_key;
    CHECK(tq::valid(finish)&&tq::compatible(finish,granted())&&!tq::compatible(grant,granted()));
    // Actual task-bearing InfoPortion must be the LAST original give.
    // One to three earlier pure flags neither create another job nor
    // affect existing/dormant or the new task's objective predicates.
    int grant_prefix_index=0,grant_prefix_data=0,grant_prefix_catalogue=0,grant_prefix_symbolic=0,grant_prefix_third_index=0,grant_prefix_third_data=0;
    auto prefixed_grant=grant;
    prefixed_grant.grant_prefix={{"narrative_first",{&grant_prefix_index,&grant_prefix_data,{"earlier_topic"}}},
        {"narrative_second",{nullptr,&grant_prefix_symbolic,{},&grant_prefix_catalogue,4}},
        {"narrative_third",{&grant_prefix_third_index,&grant_prefix_third_data,{}}}};
    const std::set<std::string> grant_prefix_before{"world_ready","unrelated"};
    auto grant_prefix_only=grant_prefix_before;grant_prefix_only.insert({"narrative_first","narrative_second","narrative_third"});
    auto grant_prefix_after=grant_prefix_only;grant_prefix_after.insert(grant.give_info);
    CHECK(tq::valid(prefixed_grant)&&tq::info_receipt_required(prefixed_grant)&&tq::compatible(prefixed_grant,before()));
    CHECK(tq::transition(prefixed_grant,before(),granted())&&tq::progress_before(prefixed_grant,grant_prefix_before));
    CHECK(tq::progress_delta(prefixed_grant,grant_prefix_before,grant_prefix_after));
    CHECK(!tq::progress_delta(prefixed_grant,grant_prefix_before,grant_prefix_only)); // no actual final grant
    auto partial_grant_prefix=grant_prefix_after;partial_grant_prefix.erase("narrative_second");
    CHECK(!tq::progress_delta(prefixed_grant,grant_prefix_before,partial_grant_prefix));
    auto held_grant_prefix=grant_prefix_before;held_grant_prefix.insert("narrative_first");CHECK(!tq::progress_before(prefixed_grant,held_grant_prefix));
    auto grant_prefix_bad=prefixed_grant;grant_prefix_bad.complete_info="narrative_first";CHECK(!tq::valid(grant_prefix_bad));
    grant_prefix_bad=prefixed_grant;grant_prefix_bad.fail_info="narrative_second";CHECK(!tq::valid(grant_prefix_bad));
    grant_prefix_bad=prefixed_grant;grant_prefix_bad.signals.complete="narrative_third";CHECK(!tq::valid(grant_prefix_bad));
    grant_prefix_bad=prefixed_grant;grant_prefix_bad.siblings={{old_key,"narrative_first"}};CHECK(!tq::valid(grant_prefix_bad));
    grant_prefix_bad=prefixed_grant;grant_prefix_bad.siblings={{old_key,"other_complete"}};grant_prefix_bad.siblings.front().signals.complete="narrative_second";CHECK(!tq::valid(grant_prefix_bad));
    grant_prefix_bad=prefixed_grant;grant_prefix_bad.grant_prefix[1].source.data=&grant_prefix_data;CHECK(!tq::valid(grant_prefix_bad));
    grant_prefix_bad=prefixed_grant;grant_prefix_bad.grant_prefix[1].flag=grant.give_info;CHECK(!tq::valid(grant_prefix_bad));
    grant_prefix_bad=prefixed_grant;grant_prefix_bad.grant_prefix[1].flag="sleep_active";CHECK(!tq::valid(grant_prefix_bad));
    grant_prefix_bad=prefixed_grant;grant_prefix_bad.reward=tq::MintReward{"unreviewed_fee",100,false,true};CHECK(!tq::valid(grant_prefix_bad));
    grant_prefix_bad=prefixed_grant;std::swap(grant_prefix_bad.grant_prefix[0],grant_prefix_bad.grant_prefix[1]);
    CHECK(tq::valid(grant_prefix_bad)&&!tq::same_definition(prefixed_grant,grant_prefix_bad)); // exact source order, not a set
    CHECK(!tq::compatible(prefixed_grant,granted())); // actual native root already exists; no second grant
    // Original narrative choices may affect the actual story info registry
    // without granting or advancing a native task. No fictional root.
    int story_index=0,story_data=0;
    tq::Definition narrative{tq::Kind::story,"actual_narrative","0","story_ready",{},{}, "Tell the truth",{}, {"story_ready"},{},
        {"phrase","caption","pure_original_info","story_ready","0","later_topic"}};
    narrative.story_info=tq::StoryInfo{&story_index,&story_data,{"later_topic"}};
    CHECK(tq::valid(narrative)&&tq::compatible(narrative,before())&&tq::transition(narrative,before(),before()));
    // Real scripted/timed sibling remains entirely passive. No typed root
    // claim, task reward, host task callback or arbitrary script inference.
    const auto scripted_view=granted();auto passive=narrative;
    tq::PassiveObjective native_objective{new_root,0,1,1,{102,0,103,103}};
    native_objective.source[4]={"task_manager.task_complete"};native_objective.counts[0]=1;native_objective.storage[0]=old_root;
    tq::PassiveRoot native_task{new_key,new_root,"test_stock_task",1,0,false,{native_objective}};
    passive.passive_roots=std::vector<tq::PassiveRoot>{native_task};
    CHECK(tq::valid(passive)&&tq::compatible(passive,scripted_view)&&tq::transition(passive,scripted_view,scripted_view));
    auto later_native=scripted_view;later_native.book.rows.back().phase=QuestPhase::completed;
    CHECK(!tq::transition(passive,scripted_view,later_native)); // later stock completion isn't this choice's receipt
    CHECK(!tq::compatible(passive,before()));
    auto changed=passive;changed.passive_roots->front().objectives[0].source[4]={"other_callback"};
    CHECK(tq::valid(changed)&&!tq::same_definition(passive,changed));
    changed=passive;changed.passive_roots->front().task=old_root;CHECK(!tq::compatible(changed,scripted_view));
    changed=passive;changed.siblings={{old_key,"other_complete"}};CHECK(!tq::valid(changed));
    changed=passive;changed.reward=tq::MintReward{"unreviewed_double_reward",100};CHECK(!tq::valid(changed));
    changed=grant;changed.passive_roots=passive.passive_roots;CHECK(!tq::valid(changed));

    // Independent canonical sleep observation. The actual tutorial flag
    // may remain forever; only the two transient flags close this gate.
    namespace sleep_story=oxrmp::managed_sleep_story;
    struct SleepRow{std::string info_id;std::uint64_t receive_time;};
    std::vector<SleepRow> sleep_flags{{"tutorial_sleep",10}};
    const auto tutorial=sleep_story::read(&sleep_flags,&sleep_flags);CHECK(tutorial&&tutorial->idle()&&tutorial->tutorial);
    sleep_flags.push_back({"sleep_active",20});
    auto active=sleep_story::read(&sleep_flags,&sleep_flags);CHECK(active&&active->active&&!active->sleeping&&!active->idle()&&active->tutorial);
    sleep_flags.push_back({"actor_is_sleeping",21});
    auto asleep=sleep_story::read(&sleep_flags,&sleep_flags);CHECK(asleep&&asleep->active&&asleep->sleeping&&!asleep->idle());
    sleep_flags.back().receive_time=19;CHECK(!sleep_story::read(&sleep_flags,&sleep_flags));sleep_flags.back().receive_time=21;
    auto wrong_owner=sleep_flags;CHECK(!sleep_story::read(&sleep_flags,&wrong_owner));
    sleep_flags.push_back({"sleep_active",22});CHECK(!sleep_story::read(&sleep_flags,&sleep_flags));sleep_flags.pop_back();
    sleep_flags.erase(sleep_flags.begin()+1);auto orphan=sleep_story::read(&sleep_flags,&sleep_flags);CHECK(orphan&&!orphan->active&&orphan->sleeping&&!orphan->idle());
    sleep_flags.pop_back();CHECK(sleep_story::read(&sleep_flags,&sleep_flags)==tutorial);
    sleep_flags.push_back({"bad id",25});CHECK(!sleep_story::read(&sleep_flags,&sleep_flags));sleep_flags.pop_back();
    auto reserved_story=narrative;reserved_story.give_info="sleep_active";reserved_story.source_identity[3]="sleep_active";
    CHECK(!tq::valid(reserved_story));reserved_story.give_info="actor_is_sleeping";reserved_story.source_identity[3]="actor_is_sleeping";CHECK(!tq::valid(reserved_story));
    reserved_story.give_info="tutorial_sleep";reserved_story.source_identity[3]="tutorial_sleep";CHECK(!tq::valid(reserved_story));
    auto tutorial_read=narrative;tutorial_read.have={"tutorial_sleep"};CHECK(tq::valid(tutorial_read)); // original predicate read is allowed

    auto fake_story=narrative;fake_story.task="fake_task";CHECK(!tq::valid(fake_story));
    fake_story=narrative;fake_story.reward=tq::MintReward{"unreviewed_double_reward",100};CHECK(!tq::valid(fake_story));
    fake_story=narrative;fake_story.story_info->unlocks={"unexpected_topic"};CHECK(!tq::valid(fake_story));
    fake_story=narrative;fake_story.story_info->indexed=&story_data;CHECK(!tq::valid(fake_story));
    const std::set<std::string> narrative_before{"old_story","world_ready"};
    auto narrative_after=narrative_before;narrative_after.insert("story_ready");
    CHECK(tq::progress_delta(narrative,narrative_before,narrative_after));
    CHECK(!tq::progress_before(narrative,narrative_after));
    auto forget=narrative;forget.kind=tq::Kind::story_disable;forget.have={forget.give_info};forget.lacks.clear();
    forget.source_identity[2]="pure_original_info_disable";
    CHECK(tq::valid(forget)&&tq::compatible(forget,before())&&tq::transition(forget,before(),before()));
    CHECK(tq::progress_before(forget,narrative_after)&&!tq::progress_before(forget,narrative_before));
    CHECK(tq::progress_delta(forget,narrative_after,narrative_before));
    auto lost_other_flag=narrative_before;lost_other_flag.erase("old_story");CHECK(!tq::progress_delta(forget,narrative_after,lost_other_flag));
    auto inserted_other_flag=narrative_before;inserted_other_flag.insert("unreviewed_flag");CHECK(!tq::progress_delta(forget,narrative_after,inserted_other_flag));
    auto missing_source=forget;missing_source.source_identity[2]="pure_original_info";CHECK(!tq::valid(missing_source));
    auto wrong_action=forget;wrong_action.info_action=tq::InfoAction{"forget_story",forget.give_info,false};CHECK(!tq::valid(wrong_action));
    wrong_action.info_action->disable=true;CHECK(tq::valid(wrong_action));
    auto sibling_removal=forget;sibling_removal.siblings={{new_key,forget.give_info}};CHECK(!tq::valid(sibling_removal));
    sibling_removal=forget;sibling_removal.siblings={{new_key,"other_complete",forget.give_info}};CHECK(!tq::valid(sibling_removal));
    // Distinct pure original give+disable is one exact ordered story change.
    int old_story_index=0,old_story_data=0;
    auto replacement=narrative;replacement.kind=tq::Kind::story_replace;
    replacement.source_identity[2]="pure_original_info_replace";
    replacement.replacement=tq::StoryRemoval{"old_story",{&old_story_index,&old_story_data,{"old_topic"}}};
    auto replacement_after=narrative_after;replacement_after.erase("old_story");
    CHECK(tq::valid(replacement)&&tq::progress_before(replacement,narrative_before)&&tq::progress_delta(replacement,narrative_before,replacement_after));
    auto sleep_replacement=replacement;sleep_replacement.replacement->flag="actor_is_sleeping";CHECK(!tq::valid(sleep_replacement));
    auto sleep_removal=forget;sleep_removal.give_info="sleep_active";sleep_removal.source_identity[3]=sleep_removal.give_info;sleep_removal.have={sleep_removal.give_info};CHECK(!tq::valid(sleep_removal));
    CHECK(!tq::progress_delta(replacement,narrative_before,narrative_after)); // only first operation
    CHECK(!tq::progress_before(replacement,replacement_after)); // must not replay
    auto absent_old=narrative_before;absent_old.erase("old_story");CHECK(!tq::progress_before(replacement,absent_old));
    auto wrong_pair=replacement;wrong_pair.replacement->flag=replacement.give_info;CHECK(!tq::valid(wrong_pair));
    wrong_pair=replacement;wrong_pair.lacks.push_back("old_story");CHECK(!tq::valid(wrong_pair));
    wrong_pair=replacement;wrong_pair.replacement->source.indexed=replacement.story_info->indexed;CHECK(!tq::valid(wrong_pair));
    wrong_pair=replacement;wrong_pair.siblings={{new_key,"other_complete","old_story"}};CHECK(!tq::valid(wrong_pair));
    wrong_pair=replacement;wrong_pair.replacement->source.unlocks={"different_topic"};CHECK(!tq::same_definition(replacement,wrong_pair));
    auto wrong_delta=replacement_after;wrong_delta.erase("world_ready");wrong_delta.insert("unexpected");CHECK(!tq::progress_delta(replacement,narrative_before,wrong_delta));
    // Complete ordered list of actual pure sources, including symbolic.
    int multi_catalogue=0,multi_second_data=0,multi_third_index=0,multi_third_data=0,multi_fourth_data=0;
    auto multi=narrative;multi.kind=tq::Kind::story_sequence;multi.source_identity[2]="pure_original_info_sequence";
    multi.story_additions={{"second_flag",{nullptr,&multi_second_data,{},&multi_catalogue,4}},
                           {"third_flag",{&multi_third_index,&multi_third_data,{"later_again"}}},
                           {"fourth_flag",{nullptr,&multi_fourth_data,{},&multi_catalogue,4}}};
    auto multi_after=narrative_after;for(const auto& add:multi.story_additions)multi_after.insert(add.flag);
    CHECK(tq::valid(multi)&&tq::progress_before(multi,narrative_before)&&tq::progress_delta(multi,narrative_before,multi_after));
    auto sleep_multi=multi;sleep_multi.story_additions.front().flag="tutorial_sleep";CHECK(!tq::valid(sleep_multi));
    CHECK(!tq::progress_before(multi,multi_after)&&!tq::progress_delta(multi,narrative_before,narrative_after));
    auto multi_partial=multi_after;multi_partial.erase("third_flag");CHECK(!tq::progress_delta(multi,narrative_before,multi_partial));
    auto prior_gift=narrative_before;prior_gift.insert("third_flag");CHECK(!tq::progress_before(multi,prior_gift));
    auto incorrect_multi=multi;incorrect_multi.story_additions.front().flag=multi.give_info;CHECK(!tq::valid(incorrect_multi));
    incorrect_multi=multi;incorrect_multi.story_additions.front().source.data=multi.story_info->data;CHECK(!tq::valid(incorrect_multi));
    incorrect_multi=multi;incorrect_multi.story_additions.push_back({"fifth_flag",{nullptr,&multi_catalogue,{},&multi_fourth_data,4}});CHECK(!tq::valid(incorrect_multi));
    incorrect_multi=multi;incorrect_multi.siblings={{new_key,"third_flag"}};CHECK(!tq::valid(incorrect_multi));
    incorrect_multi=multi;incorrect_multi.have.push_back("fourth_flag");CHECK(!tq::valid(incorrect_multi));
    incorrect_multi=multi;std::reverse(incorrect_multi.story_additions.begin(),incorrect_multi.story_additions.end());CHECK(!tq::same_definition(multi,incorrect_multi));
    // The original helper may first grant several pure infos and then
    // remove one distinct existing flag. No partial grant is successful.
    auto mixed_sequence=multi;mixed_sequence.kind=tq::Kind::story_replace;
    mixed_sequence.source_identity[2]="pure_original_info_replace";
    mixed_sequence.replacement=replacement.replacement;
    auto mixed_sequence_after=multi_after;mixed_sequence_after.erase("old_story");
    CHECK(tq::valid(mixed_sequence)&&tq::progress_before(mixed_sequence,narrative_before)&&
          tq::progress_delta(mixed_sequence,narrative_before,mixed_sequence_after));
    CHECK(!tq::progress_delta(mixed_sequence,narrative_before,multi_after)); // all gives but missing removal
    CHECK(!tq::progress_delta(mixed_sequence,narrative_before,replacement_after)); // omitted actual gives
    CHECK(!tq::progress_delta(mixed_sequence,narrative_before,multi_partial)); // incomplete list
    CHECK(!tq::progress_before(mixed_sequence,mixed_sequence_after)); // replay
    CHECK(!tq::progress_before(mixed_sequence,absent_old)&&!tq::progress_before(mixed_sequence,prior_gift));
    auto invalid_mixed=mixed_sequence;invalid_mixed.story_additions.front().flag="old_story";CHECK(!tq::valid(invalid_mixed));
    invalid_mixed=mixed_sequence;invalid_mixed.story_additions.front().source.data=&old_story_data;CHECK(!tq::valid(invalid_mixed));
    invalid_mixed=mixed_sequence;invalid_mixed.story_additions[1].source.indexed=&old_story_index;CHECK(!tq::valid(invalid_mixed));
    invalid_mixed=mixed_sequence;invalid_mixed.siblings={{new_key,"other_complete","third_flag"}};CHECK(!tq::valid(invalid_mixed));
    invalid_mixed=mixed_sequence;invalid_mixed.reward=tq::MintReward{"unreviewed_double_reward",100};CHECK(!tq::valid(invalid_mixed));
    invalid_mixed=mixed_sequence;std::reverse(invalid_mixed.story_additions.begin(),invalid_mixed.story_additions.end());
    CHECK(tq::valid(invalid_mixed)&&!tq::same_definition(mixed_sequence,invalid_mixed));
    CHECK(!tq::transition(narrative,before(),granted()));
    auto narrative_sibling=narrative;narrative_sibling.siblings={{new_key,"finish_info"}};
    CHECK(tq::compatible(narrative_sibling,granted())&&tq::transition(narrative_sibling,granted(),granted()));
    auto colliding_story=narrative_sibling;colliding_story.siblings.front().complete_info=narrative.give_info;CHECK(!tq::valid(colliding_story));
    colliding_story=narrative_sibling;colliding_story.siblings.front().fail_info=narrative.give_info;CHECK(!tq::valid(colliding_story));
    auto wrong=grant;wrong.give_info="";CHECK(!tq::valid(wrong));
    auto empty=grant;empty.complete_info="";CHECK(!tq::valid(empty));
    auto contradictory=grant;contradictory.lacks.push_back("world_ready");CHECK(!tq::valid(contradictory));
    auto unrelated=granted();unrelated.book.rows[0].description="changed";CHECK(!tq::transition(grant,before(),unrelated));
    CHECK(tq::transition(grant,before(),granted()));
    auto done=granted();done.book.rows.back().phase=QuestPhase::completed;done.book.rows.back().selected=false;
    int symbolic_catalogue=0,symbolic_data=0,symbolic_old_data=0;
    auto symbolic_finish=finish;symbolic_finish.symbolic_effect=tq::StoryInfo{nullptr,&symbolic_data,{},&symbolic_catalogue,5};
    CHECK(tq::valid(symbolic_finish)&&tq::transition(symbolic_finish,granted(),done));
    auto symbolic_changed=symbolic_finish;symbolic_changed.symbolic_effect->catalogue_count=6;CHECK(tq::valid(symbolic_changed)&&!tq::same_definition(symbolic_finish,symbolic_changed));
    symbolic_changed=symbolic_finish;symbolic_changed.symbolic_effect->unlocks={"unexpected"};CHECK(!tq::valid(symbolic_changed));
    symbolic_changed=symbolic_finish;symbolic_changed.symbolic_effect->catalogue=nullptr;CHECK(!tq::valid(symbolic_changed));
    auto symbolic_grant=grant;symbolic_grant.symbolic_effect=symbolic_finish.symbolic_effect;CHECK(!tq::valid(symbolic_grant));
    auto symbolic_story=narrative;symbolic_story.story_info=symbolic_finish.symbolic_effect;symbolic_story.source_identity.resize(5);
    CHECK(tq::valid(symbolic_story)&&tq::progress_delta(symbolic_story,narrative_before,narrative_after));
    auto symbolic_pair=replacement;symbolic_pair.story_info=symbolic_story.story_info;symbolic_pair.source_identity.resize(5);
    symbolic_pair.replacement->source={nullptr,&symbolic_old_data,{},&symbolic_catalogue,5};
    CHECK(tq::valid(symbolic_pair)&&tq::progress_delta(symbolic_pair,narrative_before,replacement_after));
    symbolic_pair.replacement->source.data=&symbolic_data;CHECK(!tq::valid(symbolic_pair));
    CHECK(tq::transition(finish,granted(),done));auto replaced=done;replaced.roots[new_key]=old_root;CHECK(!tq::transition(finish,granted(),replaced));
    auto extra=done;extra.book.rows.front().phase=QuestPhase::active;CHECK(!tq::transition(finish,granted(),extra));
    // A real repeatable native task may have historical instances with
    // the same symbolic ID but different receive keys and native roots.
    // Only the single actual currently active one can be turned in.
    const JournalKey past_done{new_key.task,89,0},past_fail{new_key.task,94,0};
    int past_done_root=0,past_fail_root=0;
    auto repeat_before=granted(),repeat_after=done;
    for(auto* v:{&repeat_before,&repeat_after}){
        v->roots.emplace(past_done,&past_done_root);v->roots.emplace(past_fail,&past_fail_root);
        v->book.rows.push_back({past_done,0,QuestPhase::completed,false,"Previous run","Old objective"});
        v->book.rows.push_back({past_fail,0,QuestPhase::failed,false,"Previous run","Failed objective"});
    }
    CHECK(tq::compatible(finish,repeat_before)&&tq::transition(finish,repeat_before,repeat_after));
    CHECK(!tq::compatible(grant,repeat_after)&&!tq::compatible(finish,repeat_after));
    auto previous_choice=finish;previous_choice.root=past_done;
    CHECK(!tq::compatible(previous_choice,repeat_before)); // prior instance never eligible
    auto competing=repeat_before;competing.book.rows.back().phase=QuestPhase::active;
    CHECK(!tq::compatible(finish,competing)); // ambiguous concurrent same-ID instance
    auto old_changed=repeat_after;old_changed.book.rows.back().selected=true;
    CHECK(!tq::transition(finish,repeat_before,old_changed));
    old_changed=repeat_after;old_changed.book.rows.back().description="Changed older objective";
    CHECK(!tq::transition(finish,repeat_before,old_changed));
    auto old_replaced=repeat_after;old_replaced.roots[past_done]=&past_fail_root;
    CHECK(!tq::transition(finish,repeat_before,old_replaced));
    auto same_tick=repeat_before;auto duplicate_key=new_key;duplicate_key.occurrence=1;
    same_tick.roots.emplace(duplicate_key,&past_done_root);
    same_tick.book.rows.push_back({duplicate_key,0,QuestPhase::completed,false,"Ambiguous run",""});
    CHECK(!tq::compatible(finish,same_tick)); // still reject ambiguous same-tick grant identity

    // A stock task with one genuine failure flag is still a valid dormant
    // quest. Its cancel/failure transition is canonical and cannot masquerade
    // as completion or execute an unrelated personal reward.
    auto cancel=finish;cancel.kind=tq::Kind::fail;cancel.fail_info="abandoned_info";cancel.give_info=cancel.fail_info;
    auto cancelled=granted();cancelled.book.rows.back().phase=QuestPhase::failed;cancelled.book.rows.back().selected=false;
    CHECK(tq::valid(cancel)&&tq::compatible(cancel,granted())&&tq::transition(cancel,granted(),cancelled));
    CHECK(!tq::transition(cancel,granted(),done)&&!tq::compatible(cancel,cancelled));
    auto stale_cancel=cancel;stale_cancel.fail_info="different_failure";CHECK(!tq::same_definition(cancel,stale_cancel)&&!tq::valid(stale_cancel));
    auto full_grant=grant;full_grant.fail_info=cancel.fail_info;CHECK(tq::valid(full_grant)&&tq::transition(full_grant,before(),granted()));
    auto full_finish=finish;full_finish.fail_info=cancel.fail_info;CHECK(tq::valid(full_finish)&&tq::transition(full_finish,granted(),done));
    auto duplicate_fail=cancel;duplicate_fail.fail_info=duplicate_fail.complete_info;CHECK(!tq::valid(duplicate_fail));
    auto wrong_cancel=cancel;wrong_cancel.reward=tq::MintReward{"unreviewed_cancel_money",100,false,true};CHECK(!tq::valid(wrong_cancel));
    // One actual selected stock terminal consequence follows the primary
    // original condition; failure has its own output, never a success flag.
    int outcome_index=0,outcome_data=0,fail_outcome_data=0;
    auto outcome_finish=finish;outcome_finish.signals={"next_story","failed_story"};
    outcome_finish.outcome_source=tq::StoryInfo{&outcome_index,&outcome_data,{"next_topic"}};
    const std::set<std::string> outcome_before{"world_ready","canonical_info","unrelated"};
    auto primary_only=outcome_before;primary_only.insert(outcome_finish.give_info);
    auto outcome_after=primary_only;outcome_after.insert("next_story");
    CHECK(tq::valid(outcome_finish)&&tq::transition(outcome_finish,granted(),done)&&tq::progress_before(outcome_finish,outcome_before));
    auto sleep_outcome=outcome_finish;sleep_outcome.signals.complete="actor_is_sleeping";CHECK(!tq::valid(sleep_outcome));
    CHECK(tq::terminal_info_readback(outcome_finish,[&](const std::string& f){return bool(primary_only.count(f));},false));
    CHECK(!tq::terminal_info_readback(outcome_finish,[&](const std::string& f){return bool(primary_only.count(f));}));
    CHECK(tq::progress_delta(outcome_finish,outcome_before,outcome_after)&&!tq::progress_delta(outcome_finish,outcome_before,primary_only));
    auto wrong_outcome=outcome_finish;wrong_outcome.outcome_source.reset();CHECK(!tq::valid(wrong_outcome));
    wrong_outcome=outcome_finish;wrong_outcome.signals.complete=finish.give_info;CHECK(!tq::valid(wrong_outcome));
    wrong_outcome=outcome_finish;wrong_outcome.siblings={{old_key,"next_story"}};CHECK(!tq::valid(wrong_outcome));
    auto previous_outcome=outcome_before;previous_outcome.insert("next_story");CHECK(!tq::progress_before(outcome_finish,previous_outcome));
    auto spurious=outcome_after;spurious.insert("failed_story");CHECK(!tq::progress_delta(outcome_finish,outcome_before,spurious));
    auto outcome_fail=cancel;outcome_fail.signals=outcome_finish.signals;
    outcome_fail.outcome_source=tq::StoryInfo{nullptr,&fail_outcome_data,{},&symbolic_catalogue,5};
    auto failed_after=outcome_before;failed_after.insert(cancel.give_info);failed_after.insert("failed_story");
    CHECK(tq::valid(outcome_fail)&&tq::transition(outcome_fail,granted(),cancelled)&&tq::progress_delta(outcome_fail,outcome_before,failed_after));
    CHECK(!tq::progress_delta(outcome_fail,outcome_before,outcome_after));
    auto future_grant=grant;future_grant.signals=outcome_finish.signals;CHECK(tq::valid(future_grant)&&!tq::info_receipt_required(future_grant));

    // A real original terminal branch may append a complete ordered list
    // (up to 4 pure output flags), not a guessed reward or another job.
    int after_index=0,after_data=0,third_output_data=0,fourth_output_index=0,fourth_output_data=0,failure_extra_data=0;
    auto multi_output_finish=outcome_finish;
    multi_output_finish.signals.complete_additional={"next_one","next_two","next_three"};
    multi_output_finish.signals.fail_additional={"failed_next"};
    multi_output_finish.outcome_additions={{"next_one",{&after_index,&after_data,{}}},
        {"next_two",{nullptr,&third_output_data,{},&symbolic_catalogue,5}},
        {"next_three",{&fourth_output_index,&fourth_output_data,{}}}};
    auto multi_output_after=outcome_after;multi_output_after.insert({"next_one","next_two","next_three"});
    CHECK(tq::valid(multi_output_finish)&&tq::outcome_count(multi_output_finish)==4&&tq::progress_delta(multi_output_finish,outcome_before,multi_output_after));
    CHECK(tq::terminal_info_readback(multi_output_finish,[&](const std::string& f){return bool(primary_only.count(f));},false));
    auto premature=primary_only;premature.insert("next_two");
    CHECK(!tq::terminal_info_readback(multi_output_finish,[&](const std::string& f){return bool(premature.count(f));},false));
    auto partial_output=multi_output_after;partial_output.erase("next_two");
    CHECK(!tq::progress_delta(multi_output_finish,outcome_before,partial_output));
    auto already_output=outcome_before;already_output.insert("next_two");CHECK(!tq::progress_before(multi_output_finish,already_output));
    auto extra_output=multi_output_after;extra_output.insert("failed_next");CHECK(!tq::progress_delta(multi_output_finish,outcome_before,extra_output));
    auto bad_multi_output=multi_output_finish;std::swap(bad_multi_output.outcome_additions[0],bad_multi_output.outcome_additions[1]);
    CHECK(!tq::valid(bad_multi_output)&&!tq::same_definition(multi_output_finish,bad_multi_output));
    bad_multi_output=multi_output_finish;bad_multi_output.signals.complete_additional[0]="next_story";
    bad_multi_output.outcome_additions[0].flag="next_story";CHECK(!tq::valid(bad_multi_output));
    bad_multi_output=multi_output_finish;bad_multi_output.signals.complete_additional[0]="actor_is_sleeping";
    bad_multi_output.outcome_additions[0].flag="actor_is_sleeping";CHECK(!tq::valid(bad_multi_output));
    bad_multi_output=multi_output_finish;bad_multi_output.outcome_additions[1].source.data=&after_data;CHECK(!tq::valid(bad_multi_output));
    bad_multi_output=multi_output_finish;bad_multi_output.siblings={{old_key,"next_two"}};CHECK(!tq::valid(bad_multi_output));
    bad_multi_output=multi_output_finish;bad_multi_output.signals.complete_additional[1]=finish.complete_info;
    bad_multi_output.outcome_additions[1].flag=finish.complete_info;CHECK(!tq::valid(bad_multi_output));
    auto multi_output_fail=outcome_fail;multi_output_fail.signals=multi_output_finish.signals;
    multi_output_fail.outcome_additions={{"failed_next",{nullptr,&failure_extra_data,{},&symbolic_catalogue,5}}};
    auto multi_output_failed=failed_after;multi_output_failed.insert("failed_next");
    CHECK(tq::valid(multi_output_fail)&&tq::transition(multi_output_fail,granted(),cancelled)&&tq::progress_delta(multi_output_fail,outcome_before,multi_output_failed));
    CHECK(!tq::progress_delta(multi_output_fail,outcome_before,failed_after)&&!tq::progress_delta(multi_output_fail,outcome_before,multi_output_after));
    auto multi_output_grant=future_grant;multi_output_grant.signals=multi_output_finish.signals;
    CHECK(tq::valid(multi_output_grant)&&!tq::info_receipt_required(multi_output_grant)); // dormant lists never applied during grant

    // Several original XML gives can jointly satisfy one native AND;
    // no intermediate terminal or opposite predicate is permitted.
    int group_index=0,group_data=0,group_other_data=0;
    auto group_finish=finish;group_finish.completion.additional={"group_other"};
    group_finish.conjunction_source=tq::StoryInfo{&group_index,&group_data,{}};
    group_finish.story_additions={{"group_other",{nullptr,&group_other_data,{},&symbolic_catalogue,5}}};
    const std::set<std::string> group_before{"world_ready","canonical_info","unrelated"};
    auto group_first=group_before;group_first.insert(group_finish.give_info);
    auto group_after=group_first;group_after.insert("group_other");
    CHECK(tq::valid(group_finish)&&tq::group_result(group_finish)==tq::Kind::finish&&tq::transition(group_finish,granted(),done));
    CHECK(tq::progress_before(group_finish,group_before)&&tq::progress_delta(group_finish,group_before,group_after));
    CHECK(!tq::progress_delta(group_finish,group_before,group_first)&&!tq::progress_before(group_finish,group_after));
    auto group_progress=group_finish;group_progress.kind=tq::Kind::progress;group_progress.completion.additional.push_back("not_yet");
    CHECK(tq::valid(group_progress)&&tq::group_result(group_progress)==tq::Kind::progress&&tq::transition(group_progress,granted(),granted()));
    CHECK(tq::terminal_info_readback(group_progress,[&](const std::string& f){return bool(group_after.count(f));})&&tq::progress_delta(group_progress,group_before,group_after));
    CHECK(!tq::transition(group_progress,granted(),done));
    auto grouped_fail=cancel;grouped_fail.failure.additional={"group_other"};
    grouped_fail.conjunction_source=group_finish.conjunction_source;grouped_fail.story_additions=group_finish.story_additions;
    auto grouped_fail_after=group_before;grouped_fail_after.insert(cancel.give_info);grouped_fail_after.insert("group_other");
    CHECK(tq::valid(grouped_fail)&&tq::group_result(grouped_fail)==tq::Kind::fail&&tq::progress_delta(grouped_fail,group_before,grouped_fail_after));
    CHECK(tq::transition(grouped_fail,granted(),cancelled)&&!tq::transition(grouped_fail,granted(),done));
    auto grouped_output=group_finish;grouped_output.signals=outcome_finish.signals;grouped_output.outcome_source=outcome_finish.outcome_source;
    auto grouped_output_after=group_after;grouped_output_after.insert("next_story");
    CHECK(tq::valid(grouped_output)&&tq::progress_delta(grouped_output,group_before,grouped_output_after));
    CHECK(!tq::progress_delta(grouped_output,group_before,group_after));
    auto grouped_multi_output=group_finish;grouped_multi_output.signals=multi_output_finish.signals;
    grouped_multi_output.outcome_source=multi_output_finish.outcome_source;grouped_multi_output.outcome_additions=multi_output_finish.outcome_additions;
    auto grouped_multi_after=grouped_output_after;grouped_multi_after.insert({"next_one","next_two","next_three"});
    CHECK(tq::valid(grouped_multi_output)&&tq::progress_delta(grouped_multi_output,group_before,grouped_multi_after));
    CHECK(!tq::progress_delta(grouped_multi_output,group_before,grouped_output_after));
    auto wrong_group=group_finish;wrong_group.completion.held={"group_other"};CHECK(!tq::valid(wrong_group));
    wrong_group=group_finish;wrong_group.fail_info="unrelated_cancel";wrong_group.story_additions.front().flag="unrelated_cancel";CHECK(!tq::valid(wrong_group));
    wrong_group=group_finish;wrong_group.kind=tq::Kind::progress;CHECK(!tq::valid(wrong_group));
    wrong_group=group_finish;wrong_group.siblings={{old_key,"group_other"}};CHECK(!tq::valid(wrong_group));
    wrong_group=group_finish;wrong_group.reward=tq::MintReward{"unreviewed_fee",100,false,true};CHECK(!tq::valid(wrong_group));
    wrong_group=group_finish;wrong_group.conjunction_source->data=&group_other_data;CHECK(!tq::same_definition(group_finish,wrong_group));
    // Original stock failure is itself an AND, with priority over success.
    // A prior held cancellation flag is not an already-failed task.
    auto cancel_all=cancel;cancel_all.failure.additional={"cancel_last"};
    CHECK(!tq::valid(cancel_all)); // the first flag alone cannot fail the task
    auto cancel_prior=cancel_all;cancel_prior.kind=tq::Kind::progress;
    CHECK(tq::valid(cancel_prior)&&tq::transition(cancel_prior,granted(),granted()));
    CHECK(!tq::transition(cancel_prior,granted(),cancelled));
    cancel_all.give_info="cancel_last";cancel_all.failure.held={cancel.fail_info};
    CHECK(tq::valid(cancel_all)&&tq::transition(cancel_all,granted(),cancelled));
    CHECK(tq::terminal_info_readback(cancel_all,[&](const std::string& f){return f==cancel.fail_info||f=="cancel_last";}));
    CHECK(!tq::terminal_info_readback(cancel_all,[](const std::string& f){return f=="cancel_last";}));
    auto cancel_reverse=cancel_all;cancel_reverse.give_info=cancel.fail_info;cancel_reverse.failure.held={"cancel_last"};
    CHECK(tq::valid(cancel_reverse)&&!tq::same_definition(cancel_all,cancel_reverse));
    auto terminal_cancel=cancel_all;terminal_cancel.failure.held.push_back("cancel_last");CHECK(!tq::valid(terminal_cancel));
    auto bad_cancel=cancel_all;bad_cancel.failure.additional={cancel.fail_info};CHECK(!tq::valid(bad_cancel));
    bad_cancel=cancel_all;bad_cancel.failure.additional={cancel.complete_info};CHECK(!tq::valid(bad_cancel));
    bad_cancel=cancel_all;bad_cancel.fail_info.clear();CHECK(!tq::valid(bad_cancel));
    auto failure_with_grant=grant;failure_with_grant.fail_info=cancel.fail_info;failure_with_grant.failure=cancel_all.failure;
    CHECK(tq::valid(failure_with_grant)&&tq::transition(failure_with_grant,before(),granted()));
    CHECK(tq::terminal_info_readback(failure_with_grant,[&](const std::string& f){return f==grant.give_info||f==cancel.fail_info;}));
    // Stock CheckInfo is a conjunction. Only the exact final missing flag
    // is a terminal effect, and all prior held flags form the stale witness.
    auto compound_grant=grant;compound_grant.completion.additional={"other_needed"};
    CHECK(tq::valid(compound_grant)&&tq::transition(compound_grant,before(),granted()));
    auto compound_finish=finish;compound_finish.completion.additional={"other_needed"};
    CHECK(!tq::valid(compound_finish)); // more than one missing
    compound_finish.completion.held={"other_needed"};
    CHECK(tq::valid(compound_finish)&&tq::transition(compound_finish,granted(),done));
    // A real earlier original AND-condition is now an independently
    // receipted progress step, not completion and not a fake journal row.
    auto partial=compound_finish;partial.kind=tq::Kind::progress;partial.give_info="other_needed";partial.completion.held.clear();
    CHECK(tq::valid(partial)&&tq::transition(partial,granted(),granted()));
    CHECK(!tq::transition(partial,granted(),done));
    auto held_progress=partial;held_progress.completion.held={"other_needed"};CHECK(!tq::valid(held_progress));
    auto last_progress=partial;last_progress.completion.held={"finish_info"};CHECK(!tq::valid(last_progress));
    auto paid_progress=partial;paid_progress.reward=tq::MintReward{"unreviewed_progress_money",100,false,true};CHECK(!tq::valid(paid_progress));
    const std::set<std::string> flags_before{"world_ready","canonical_info","unrelated_held"};
    auto flags_after=flags_before;flags_after.insert("other_needed");
    CHECK(tq::progress_before(partial,flags_before)&&tq::progress_delta(partial,flags_before,flags_after));
    CHECK(!tq::progress_before(partial,flags_after)&&!tq::progress_delta(partial,flags_before,flags_before));
    auto lost_other=flags_after;lost_other.erase("unrelated_held");CHECK(!tq::progress_delta(partial,flags_before,lost_other));
    auto extra_flag=flags_after;extra_flag.insert("unreviewed_info");CHECK(!tq::progress_delta(partial,flags_before,extra_flag));
    auto wrong_flag=flags_before;wrong_flag.insert("finish_info");CHECK(!tq::progress_delta(partial,flags_before,wrong_flag));
    CHECK(tq::terminal_info_readback(partial,[&](const std::string& f){return bool(flags_after.count(f));}));
    CHECK(!tq::terminal_info_readback(partial,[&](const std::string& f){return bool(flags_before.count(f));}));
    CHECK(tq::terminal_info_readback(compound_finish,[](const std::string& f){return f=="finish_info"||f=="other_needed";}));
    CHECK(!tq::terminal_info_readback(compound_finish,[](const std::string& f){return f=="finish_info";})); // lost prerequisite

    auto alternative_last=compound_finish;alternative_last.give_info="other_needed";alternative_last.completion.held={"finish_info"};
    CHECK(tq::valid(alternative_last)&&tq::transition(alternative_last,granted(),done));
    auto invalid_held=compound_finish;invalid_held.completion.held={"not_a_condition"};CHECK(!tq::valid(invalid_held));
    auto all_held=compound_finish;all_held.completion.held={"finish_info","other_needed"};CHECK(!tq::valid(all_held));
    auto duplicate_required=compound_finish;duplicate_required.completion.additional.push_back("finish_info");CHECK(!tq::valid(duplicate_required));
    auto unauthorized_grant=compound_grant;unauthorized_grant.give_info="other_needed";CHECK(!tq::valid(unauthorized_grant));
    auto stale_compound=compound_finish;stale_compound.completion.held.clear();CHECK(!tq::same_definition(compound_finish,stale_compound));
    auto compound_fail=cancel;compound_fail.completion.additional={"other_needed"};compound_fail.completion.held={"finish_info"};
    CHECK(tq::valid(compound_fail)&&tq::transition(compound_fail,granted(),cancelled));
    auto alias_fail=compound_fail;alias_fail.fail_info="other_needed";alias_fail.give_info=alias_fail.fail_info;CHECK(!tq::valid(alias_fail));
    // A second original mission may remain open throughout grant and turn-in.
    // Its exact, independently dormant completion predicate must be known.
    auto concurrent_before=before(), concurrent_grant=granted(), concurrent_done=done;
    for(auto* v:{&concurrent_before,&concurrent_grant,&concurrent_done})v->book.rows.front().phase=QuestPhase::active;
    CHECK(!tq::compatible(grant,concurrent_before)); // no reviewed sibling proof
    auto g2=grant, f2=finish;
    g2.siblings={{old_key,"unrelated_flag"}};f2.siblings=g2.siblings;
    CHECK(tq::compatible(g2,concurrent_before)&&tq::transition(g2,concurrent_before,concurrent_grant));
    CHECK(tq::compatible(f2,concurrent_grant)&&tq::transition(f2,concurrent_grant,concurrent_done));
    auto ambiguous=f2;ambiguous.siblings.front().complete_info="finish_info";CHECK(!tq::compatible(ambiguous,concurrent_grant));
    auto indirect=g2;indirect.siblings.front().complete_info="canonical_info";CHECK(!tq::compatible(indirect,concurrent_before));
    auto reserved=g2;reserved.siblings.front().complete_info="finish_info";CHECK(!tq::compatible(reserved,concurrent_before));
    auto stale_key=f2;stale_key.siblings.front().key.received++;CHECK(!tq::compatible(stale_key,concurrent_grant));
    // Both independent failure and completion conditions must be dormant.
    auto cancel_with_sibling=cancel;cancel_with_sibling.siblings={{old_key,"unrelated_flag","unrelated_fail"}};
    auto concurrent_cancelled=cancelled;concurrent_cancelled.book.rows.front().phase=QuestPhase::active;
    CHECK(tq::compatible(cancel_with_sibling,concurrent_grant)&&tq::transition(cancel_with_sibling,concurrent_grant,concurrent_cancelled));
    auto conjunction_sibling=cancel_with_sibling;conjunction_sibling.siblings.front().completion.additional={"another_unrelated_flag"};
    conjunction_sibling.siblings.front().completion.held={"unrelated_flag"};
    CHECK(tq::compatible(conjunction_sibling,concurrent_grant)&&tq::transition(conjunction_sibling,concurrent_grant,concurrent_cancelled));
    CHECK(tq::terminal_info_readback(conjunction_sibling,[](const std::string& f){return f=="abandoned_info"||f=="unrelated_flag";}));
    CHECK(!tq::terminal_info_readback(conjunction_sibling,[](const std::string& f){return f=="abandoned_info"||f=="unrelated_flag"||f=="another_unrelated_flag";}));
    auto partial_failure_sibling=conjunction_sibling;
    partial_failure_sibling.siblings.front().failure.additional={"unrelated_fail_last"};
    partial_failure_sibling.siblings.front().failure.held={"unrelated_fail"};
    CHECK(tq::valid(partial_failure_sibling)&&tq::transition(partial_failure_sibling,concurrent_grant,concurrent_cancelled));
    CHECK(tq::terminal_info_readback(partial_failure_sibling,[](const std::string& f){return f=="abandoned_info"||f=="unrelated_flag"||f=="unrelated_fail";}));
    CHECK(!tq::terminal_info_readback(partial_failure_sibling,[](const std::string& f){return f=="abandoned_info"||f=="unrelated_flag";}));
    auto collision_fail=partial_failure_sibling;collision_fail.siblings.front().failure.additional={cancel.fail_info};
    CHECK(!tq::valid(collision_fail));

    auto extra_overlap=conjunction_sibling;extra_overlap.siblings.front().completion.additional={cancel.fail_info};CHECK(!tq::valid(extra_overlap));
    auto target_overlap=conjunction_sibling;target_overlap.completion.additional={"another_unrelated_flag"};CHECK(!tq::valid(target_overlap));
    auto sibling_failure=cancel_with_sibling;sibling_failure.siblings.front().fail_info=cancel.fail_info;CHECK(!tq::valid(sibling_failure));
    auto sibling_completion=cancel_with_sibling;sibling_completion.siblings.front().complete_info=cancel.fail_info;CHECK(!tq::valid(sibling_completion));
    auto extra_failure=concurrent_cancelled;extra_failure.book.rows.front().phase=QuestPhase::failed;
    CHECK(!tq::transition(cancel_with_sibling,concurrent_grant,extra_failure));
    auto changed_concurrent=concurrent_done;changed_concurrent.book.rows.front().phase=QuestPhase::completed;
    CHECK(!tq::transition(f2,concurrent_grant,changed_concurrent));
    auto different=f2;different.siblings.front().complete_info="changed_flag";CHECK(!tq::same_definition(f2,different));
    // Same exact owner-frame token, one shot before native action, no partial
    // commit acknowledgement or replay when metadata, scope or journal changed.
    lifetime::Owner lease,guest,scene,owner;int contact=0,actor_object=0,native_owner=0;
    tq::Scope scope{ctx,3,71,42,19,21,99,{23,24},lease.mark(),guest.mark(),scene.mark(),owner.mark(),&contact,&actor_object,&native_owner};
    namespace registry=stock_registered_contact;
    const auto read=registry::scan("[npc_a]:base\r\ncharacter_profile = profile_a ; comment\r\nstory_id=alias_a\r\n[npc_b]\r\n", "npc_a");
    CHECK(read&&read->section&&read->authored&&read->authored->alias=="alias_a"&&read->authored->profile=="profile_a");
    const auto no_direct=registry::scan("[npc_a]:base\ncharacter_profile=profile_a\n", "npc_a");
    CHECK(no_direct&&no_direct->section&&!no_direct->authored);
    CHECK(!registry::scan("[npc_a]\nstory_id=alias_a\nstory_id=alias_a\ncharacter_profile=profile_a\n", "npc_a"));
    CHECK(!registry::scan("[npc_a]\nstory_id=alias_a\n[npc_a]\ncharacter_profile=profile_a\n", "npc_a"));
    CHECK(!registry::scan("[npc_a]\nstory_id=\"alias_a\"\ncharacter_profile=profile_a\n", "npc_a"));
    const auto identity=registry::stamp("npc_a","alias_a","profile_a","specific_a");
    CHECK(identity&&identity!=registry::stamp("npc_a","alias_b","profile_a","specific_a")&&
        identity!=registry::stamp("npc_a","alias_a","profile_a","specific_b")&&!registry::stamp("","a","b","c"));
    auto registered=scope;registered.script=script_dialogue::Person::registered;registered.story=UINT32_MAX;
    CHECK(!tq::valid(registered));registered.managed=tq::ManagedVisit{1,2,3,&actor_object};CHECK(!tq::valid(registered));
    registered.registry_identity=identity;CHECK(tq::valid(registered)&&tq::same_scope(registered,registered));
    auto remapped=registered;remapped.registry_identity=registry::stamp("npc_a","alias_b","profile_a","specific_a");
    CHECK(tq::valid(remapped)&&!tq::same_scope(registered,remapped));
    remapped.story=1;CHECK(!tq::valid(remapped));
    tq::BagStamp bags{{reinterpret_cast<void*>(11),71,200,7,{}},{reinterpret_cast<void*>(12),0,100,5,{}}};
    auto mapped=bags.guest;CHECK(!tq::verified_supply_bag(mapped)); // unknown, not zero
    mapped.custody=personal::State{};mapped.custody->money=200;CHECK(tq::verified_supply_bag(mapped));
    // A verified empty physical managed ruck is a known absence; the
    // absence of the native provider or a mismatched child count is not.
    const auto empty_supplies=tq::verified_supply_kinds(mapped);
    CHECK(empty_supplies&&empty_supplies->empty()&&!tq::verified_supply_kinds(bags.guest));
    mapped.custody->items={{3,personal::Kind::bandage,2,1000,0}};CHECK(!tq::verified_supply_bag(mapped));
    CHECK(!tq::verified_supply_kinds(mapped)); // claimed rows not actually all carried
    mapped.items={{40,&contact,1.f},{41,&owner,1.f}};CHECK(tq::verified_supply_bag(mapped));
    const auto bandages=tq::verified_supply_kinds(mapped);CHECK(bandages&&bandages->count(personal::Kind::bandage)&&!bandages->count(personal::Kind::medkit));
    auto previous=mapped;mapped.custody->items.front().kind=personal::Kind::bread;CHECK(!(previous==mapped));
    mapped.custody->money=199;CHECK(!tq::verified_supply_bag(mapped));
    // Verified passive PM and one actual ammo box are part of the complete
    // personal bag proof, but never become consumable/script selectors.
    int passive_pm=0,passive_ammo=0,bandage_a=0,bandage_b=0;
    auto armed=bags.guest;armed.custody=personal::State{};armed.custody->money=200;
    armed.custody->items={{1,personal::Kind::pm,1,730,6},{2,personal::Kind::ammo9x18,48,1000,0},{3,personal::Kind::bandage,2,1000,0}};
    armed.items={{40,&passive_pm,.73f},{41,&passive_ammo,1.f},{42,&bandage_a,1.f},{43,&bandage_b,1.f}};
    CHECK(tq::verified_supply_bag(armed)); // 4 physical rows, not 51 cartridges+objects
    const auto supplies=tq::verified_supply_kinds(armed);
    CHECK(supplies&&supplies->size()==1&&supplies->count(personal::Kind::bandage)&&!supplies->count(personal::Kind::pm)&&!supplies->count(personal::Kind::ammo9x18));
    CHECK(tq::verified_money_at_least(armed,200,200)==true);
    auto missing_box=armed;missing_box.items.erase(missing_box.items.begin()+1);CHECK(!tq::verified_supply_bag(missing_box)&&!tq::verified_supply_kinds(missing_box));
    auto dishonest_box=armed;dishonest_box.custody->items[1].count=65;CHECK(!tq::verified_supply_bag(dishonest_box));
    auto equipped=armed;equipped.custody->hand=1;
    CHECK(tq::verified_supply_bag(equipped)&&tq::verified_supply_kinds(equipped)==supplies&&!(equipped==armed));
    CHECK(tq::verified_money_at_least(equipped,200,200)==true);
    // Actual V9 provenance is a read-only owner-local bag marker. The
    // pure fixture exercises the value rules without pretending to wear.
    int jacket_native=0;
    auto worn=equipped;worn.custody->items.push_back({6,personal::Kind::jacket,1,1000,0});
    CHECK(personal::exact_jacket_condition(worn.custody->items.back(),.9f));
    worn.items.push_back({44,&jacket_native,.9f});worn.custody->outfit=6;
    worn.custody->wounds=managed_wound::Snapshot{};
    worn.custody->metabolism=managed_metabolism::capture(.9f,.01f,.75f,.9f);
    worn.custody->psy_health_bits=managed_metabolism::capture_psy(.8f);
    worn.custody->native_worn=personal::NativeWornOutfit{6,*worn.custody->items.back().condition_bits,11,22,33,44,55};
    CHECK(pending_inventory::managed_checkpoint_state(*worn.custody)&&!tq::verified_supply_bag(worn));
    worn.read_only_custody=true;
    CHECK(tq::verified_supply_bag(worn)&&tq::verified_supply_kinds(worn)==supplies);
    CHECK(tq::verified_money_at_least(worn,200,200)==true);
    auto worn_ticked=worn;worn_ticked.custody->health=997;
    CHECK(tq::same_visit_assets(*worn.custody,*worn_ticked.custody,true));
    CHECK(!tq::same_visit_assets(*worn.custody,*worn_ticked.custody));
    ++worn_ticked.custody->native_worn->skin_rig;
    CHECK(!tq::same_visit_assets(*worn.custody,*worn_ticked.custody,true));

    auto non_pm=equipped;non_pm.custody->hand=3;CHECK(!tq::verified_supply_bag(non_pm));
    auto missing_pm=equipped;missing_pm.custody->items.erase(missing_pm.custody->items.begin());CHECK(!tq::verified_supply_bag(missing_pm));
    auto doubled=armed;doubled.custody->items.push_back({4,personal::Kind::pm,1,1000,0});CHECK(!tq::verified_supply_bag(doubled));
    auto stale_round=armed;--stale_round.custody->items.front().rounds;CHECK(tq::verified_supply_bag(stale_round)&&!(armed==stale_round));
    auto stale_ammo=armed;--stale_ammo.custody->items[1].count;CHECK(tq::verified_supply_bag(stale_ammo)&&!(armed==stale_ammo));

    {
        tq::Gate symbolic_gate;const auto time=tq::Clock::now();
        tq::Snapshot exact{scope,symbolic_finish,granted(),bags};
        auto token=symbolic_gate.publish(exact,time);CHECK(token);
        auto stale=exact;++stale.definition.symbolic_effect->catalogue_count;
        CHECK(!symbolic_gate.take(token->token,stale,time)); // real lookup/source changed
        token=symbolic_gate.publish(exact,time);CHECK(token);
        auto receipt=symbolic_gate.take(token->token,exact,time);CHECK(receipt);
        CHECK(symbolic_gate.finish(*receipt,scope,done,bags)&&!symbolic_gate.take(token->token,exact,time));
    }
    tq::Snapshot s{scope,grant,before(),bags};tq::Gate gate;auto now=tq::Clock::now();auto offer=gate.publish(s,now);CHECK(offer&&offer->kind==tq::Kind::grant);
    auto tampered=s;tampered.definition.source_identity.back()="different priority";CHECK(!gate.take(offer->token,tampered,now));CHECK(!gate.take(offer->token,s,now));
    offer=gate.publish(s,now);CHECK(offer);auto receipt=gate.take(offer->token,s,now);CHECK(receipt&&!gate.take(offer->token,s,now));
    CHECK(gate.finish(*receipt,scope,granted(),bags)&&!gate.poisoned());
    // Actual original graph has three pure flags then the last grant
    // flag, not a synthetic task selected by the first displayed word.
    const stock_dialogue::Graph grant_prefix_graph{prefixed_grant.dialogue,"",0,{}, {}, {},{
        {prefixed_grant.phrase,"Original job",prefixed_grant.label,prefixed_grant.have,prefixed_grant.lacks,{},"narrative_first",{},false,"","",
         {"narrative_second","narrative_third",grant.give_info}}}};
    const stock_dialogue::Frame grant_prefix_frame{scope,grant_prefix_graph,before(),bags,{"0"},{{"0",prefixed_grant}}, {},"Guide",{{"world_ready",true},{"old_info",false}}};
    CHECK(stock_dialogue::valid(grant_prefix_frame));stock_dialogue::Session grant_prefix_session;
    const auto grant_prefix_choice=grant_prefix_session.begin(grant_prefix_frame,now);CHECK(grant_prefix_choice);
    const auto grant_prefix_step=grant_prefix_session.choose(grant_prefix_frame,grant_prefix_choice->token,"0",now);
    CHECK(grant_prefix_step&&grant_prefix_step->quest&&tq::same_definition(*grant_prefix_step->quest,prefixed_grant));
    auto wrong_prefix_graph=grant_prefix_frame;std::swap(wrong_prefix_graph.graph.nodes.front().more_info[0],wrong_prefix_graph.graph.nodes.front().more_info[2]);
    CHECK(!stock_dialogue::valid(wrong_prefix_graph)); // grant not last
    wrong_prefix_graph=grant_prefix_frame;wrong_prefix_graph.graph.nodes.front().action="unreviewed_effect";CHECK(!stock_dialogue::valid(wrong_prefix_graph));
    {
        auto close_prefix=grant_prefix_frame;close_prefix.scope.managed=tq::ManagedVisit{1,2,3,&actor_object};
        close_prefix.graph.nodes.front().action="dialogs.break_dialog";
        auto& terminal=close_prefix.effects.at("0");terminal.close_member_first=true;
        CHECK(stock_dialogue::valid(close_prefix)&&tq::info_receipt_required(terminal));
        stock_dialogue::Session close_visit;auto op=close_visit.begin(close_prefix,now);CHECK(op);
        auto step=close_visit.choose(close_prefix,op->token,"0",now);
        CHECK(step&&step->quest&&step->quest->close_member_first==true&&tq::same_definition(*step->quest,terminal));
        auto wrong=close_prefix;std::swap(wrong.graph.nodes.front().more_info[0],wrong.graph.nodes.front().more_info[2]);
        CHECK(!stock_dialogue::valid(wrong));
        tq::Gate close_gate;const tq::Snapshot exact{close_prefix.scope,terminal,before(),bags};
        auto pending=close_gate.publish(exact,now);CHECK(pending);
        auto once=close_gate.take(pending->token,exact,now);CHECK(once&&close_gate.prepare_progress(*once,grant_prefix_before));
        CHECK(close_gate.confirm_progress(*once,close_prefix.scope,granted(),bags,grant_prefix_after));
        CHECK(!close_gate.claim_reward(*once,close_prefix.scope,granted(),bags));
        CHECK(close_gate.finish(*once,close_prefix.scope,granted(),bags)&&!close_gate.take(pending->token,exact,now));
    }
    const tq::Snapshot grant_prefix_visit{scope,prefixed_grant,before(),bags};tq::Gate grant_prefix_gate;
    auto grant_prefix_offer=grant_prefix_gate.publish(grant_prefix_visit,now);CHECK(grant_prefix_offer);
    auto grant_prefix_receipt=grant_prefix_gate.take(grant_prefix_offer->token,grant_prefix_visit,now);CHECK(grant_prefix_receipt);
    CHECK(grant_prefix_gate.prepare_progress(*grant_prefix_receipt,grant_prefix_before));
    CHECK(grant_prefix_gate.confirm_progress(*grant_prefix_receipt,scope,granted(),bags,grant_prefix_after));
    CHECK(!grant_prefix_gate.claim_reward(*grant_prefix_receipt,scope,granted(),bags));
    CHECK(grant_prefix_gate.finish(*grant_prefix_receipt,scope,granted(),bags)&&!grant_prefix_gate.take(grant_prefix_offer->token,grant_prefix_visit,now));
    tq::Gate grant_prefix_partial;grant_prefix_offer=grant_prefix_partial.publish(grant_prefix_visit,now);CHECK(grant_prefix_offer);
    grant_prefix_receipt=grant_prefix_partial.take(grant_prefix_offer->token,grant_prefix_visit,now);CHECK(grant_prefix_receipt&&grant_prefix_partial.prepare_progress(*grant_prefix_receipt,grant_prefix_before));
    CHECK(!grant_prefix_partial.confirm_progress(*grant_prefix_receipt,scope,granted(),bags,partial_grant_prefix)&&grant_prefix_partial.poisoned());
    tq::Gate grant_prefix_no_task;grant_prefix_offer=grant_prefix_no_task.publish(grant_prefix_visit,now);CHECK(grant_prefix_offer);
    grant_prefix_receipt=grant_prefix_no_task.take(grant_prefix_offer->token,grant_prefix_visit,now);CHECK(grant_prefix_receipt&&grant_prefix_no_task.prepare_progress(*grant_prefix_receipt,grant_prefix_before));
    CHECK(!grant_prefix_no_task.confirm_progress(*grant_prefix_receipt,scope,before(),bags,grant_prefix_only)&&grant_prefix_no_task.poisoned());
    // Real native flag receipt can unlock the subsequent original topic
    // with an unchanged empty journal; replay or unrelated registry edits
    // cannot produce a second accepted choice.
    const stock_quest::View absent_task_vector{ctx,{},{}};
    // The persistent tutorial flag alone does not inhibit a normal
    // unrelated canonical story receipt; it is still conserved exactly.
    tq::Snapshot tutorial_visit{scope,tutorial_read,absent_task_vector,bags};
    tq::Gate sleep_story_gate;const auto sleep_story_offer=sleep_story_gate.publish(tutorial_visit,now);CHECK(sleep_story_offer);
    const auto sleep_story_receipt=sleep_story_gate.take(sleep_story_offer->token,tutorial_visit,now);CHECK(sleep_story_receipt);
    const std::set<std::string> tutorial_before{"tutorial_sleep"};auto tutorial_after=tutorial_before;tutorial_after.insert(narrative.give_info);
    CHECK(sleep_story_gate.prepare_progress(*sleep_story_receipt,tutorial_before));
    CHECK(sleep_story_gate.confirm_progress(*sleep_story_receipt,scope,absent_task_vector,bags,tutorial_after));
    CHECK(sleep_story_gate.finish(*sleep_story_receipt,scope,absent_task_vector,bags));
    tq::Snapshot narrative_visit{scope,narrative,absent_task_vector,bags};
    tq::Gate narrative_gate;auto story_offer=narrative_gate.publish(narrative_visit,now);CHECK(story_offer&&story_offer->kind==tq::Kind::story);
    auto story_receipt=narrative_gate.take(story_offer->token,narrative_visit,now);CHECK(story_receipt);
    CHECK(narrative_gate.prepare_progress(*story_receipt,narrative_before));
    CHECK(narrative_gate.confirm_progress(*story_receipt,scope,absent_task_vector,bags,narrative_after));
    CHECK(!narrative_gate.claim_reward(*story_receipt,scope,absent_task_vector,bags));
    CHECK(narrative_gate.finish(*story_receipt,scope,absent_task_vector,bags));
    CHECK(!narrative_gate.take(story_offer->token,narrative_visit,now));
    story_offer=narrative_gate.publish(narrative_visit,now);CHECK(story_offer);
    story_receipt=narrative_gate.take(story_offer->token,narrative_visit,now);CHECK(story_receipt);
    CHECK(!narrative_gate.prepare_progress(*story_receipt,narrative_after)); // actual host already holds it
    narrative_gate.deny_unstarted(*story_receipt);
    // Real host registry removal, then a later original re-grant. No task,
    // inventory or reward changes, and no replayed removal receipt.
    tq::Snapshot removal_visit{scope,forget,absent_task_vector,bags};
    auto removal_offer=narrative_gate.publish(removal_visit,now);CHECK(removal_offer&&removal_offer->kind==tq::Kind::story_disable);
    auto removal_receipt=narrative_gate.take(removal_offer->token,removal_visit,now);CHECK(removal_receipt);
    CHECK(narrative_gate.prepare_progress(*removal_receipt,narrative_after));
    CHECK(narrative_gate.confirm_progress(*removal_receipt,scope,absent_task_vector,bags,narrative_before));
    CHECK(!narrative_gate.claim_reward(*removal_receipt,scope,absent_task_vector,bags));
    CHECK(narrative_gate.finish(*removal_receipt,scope,absent_task_vector,bags)&&!narrative_gate.take(removal_offer->token,removal_visit,now));
    auto regrant_offer=narrative_gate.publish(narrative_visit,now);CHECK(regrant_offer);
    auto regrant_receipt=narrative_gate.take(regrant_offer->token,narrative_visit,now);CHECK(regrant_receipt);
    CHECK(narrative_gate.prepare_progress(*regrant_receipt,narrative_before));
    CHECK(narrative_gate.confirm_progress(*regrant_receipt,scope,absent_task_vector,bags,narrative_after));
    CHECK(narrative_gate.finish(*regrant_receipt,scope,absent_task_vector,bags));
    const tq::Snapshot replacement_visit{scope,replacement,absent_task_vector,bags};
    const auto replacement_offer=narrative_gate.publish(replacement_visit,now);CHECK(replacement_offer&&replacement_offer->kind==tq::Kind::story_replace);
    const auto replacement_receipt=narrative_gate.take(replacement_offer->token,replacement_visit,now);CHECK(replacement_receipt);
    CHECK(narrative_gate.prepare_progress(*replacement_receipt,narrative_before));
    CHECK(narrative_gate.confirm_progress(*replacement_receipt,scope,absent_task_vector,bags,replacement_after));
    CHECK(!narrative_gate.claim_reward(*replacement_receipt,scope,absent_task_vector,bags));
    CHECK(narrative_gate.finish(*replacement_receipt,scope,absent_task_vector,bags)&&!narrative_gate.take(replacement_offer->token,replacement_visit,now));
    tq::Gate partial_pair;const auto pair_offer=partial_pair.publish(replacement_visit,now);CHECK(pair_offer);
    const auto pair_receipt=partial_pair.take(pair_offer->token,replacement_visit,now);CHECK(pair_receipt&&partial_pair.prepare_progress(*pair_receipt,narrative_before));
    CHECK(!partial_pair.confirm_progress(*pair_receipt,scope,absent_task_vector,bags,narrative_after)&&partial_pair.poisoned());
    const tq::Snapshot multi_visit{scope,multi,absent_task_vector,bags};
    tq::Gate multi_gate;auto multi_offer=multi_gate.publish(multi_visit,now);CHECK(multi_offer&&multi_offer->kind==tq::Kind::story_sequence);
    auto multi_receipt=multi_gate.take(multi_offer->token,multi_visit,now);CHECK(multi_receipt&&multi_gate.prepare_progress(*multi_receipt,narrative_before));
    CHECK(multi_gate.confirm_progress(*multi_receipt,scope,absent_task_vector,bags,multi_after));
    CHECK(multi_gate.finish(*multi_receipt,scope,absent_task_vector,bags)&&!multi_gate.take(multi_offer->token,multi_visit,now));
    tq::Gate incomplete_multi;multi_offer=incomplete_multi.publish(multi_visit,now);CHECK(multi_offer);
    multi_receipt=incomplete_multi.take(multi_offer->token,multi_visit,now);CHECK(multi_receipt&&incomplete_multi.prepare_progress(*multi_receipt,narrative_before));
    CHECK(!incomplete_multi.confirm_progress(*multi_receipt,scope,absent_task_vector,bags,multi_partial)&&incomplete_multi.poisoned());
    const tq::Snapshot mixed_sequence_visit{scope,mixed_sequence,absent_task_vector,bags};
    tq::Gate mixed_sequence_gate;auto mixed_sequence_offer=mixed_sequence_gate.publish(mixed_sequence_visit,now);
    CHECK(mixed_sequence_offer&&mixed_sequence_offer->kind==tq::Kind::story_replace);
    auto mixed_sequence_receipt=mixed_sequence_gate.take(mixed_sequence_offer->token,mixed_sequence_visit,now);
    CHECK(mixed_sequence_receipt&&mixed_sequence_gate.prepare_progress(*mixed_sequence_receipt,narrative_before));
    CHECK(mixed_sequence_gate.confirm_progress(*mixed_sequence_receipt,scope,absent_task_vector,bags,mixed_sequence_after));
    CHECK(!mixed_sequence_gate.claim_reward(*mixed_sequence_receipt,scope,absent_task_vector,bags));
    CHECK(mixed_sequence_gate.finish(*mixed_sequence_receipt,scope,absent_task_vector,bags)&&
          !mixed_sequence_gate.take(mixed_sequence_offer->token,mixed_sequence_visit,now));
    tq::Gate incomplete_mixed_sequence;mixed_sequence_offer=incomplete_mixed_sequence.publish(mixed_sequence_visit,now);CHECK(mixed_sequence_offer);
    mixed_sequence_receipt=incomplete_mixed_sequence.take(mixed_sequence_offer->token,mixed_sequence_visit,now);
    CHECK(mixed_sequence_receipt&&incomplete_mixed_sequence.prepare_progress(*mixed_sequence_receipt,narrative_before));
    CHECK(!incomplete_mixed_sequence.confirm_progress(*mixed_sequence_receipt,scope,absent_task_vector,bags,multi_after)&&incomplete_mixed_sequence.poisoned());
    // The full multi-condition receipt is mandatory even for a terminal
    // stock task with no extra output. A partial write poisons the gate.
    const tq::Snapshot grouped_visit{scope,group_finish,granted(),bags};
    tq::Gate compound_gate;auto compound_offer=compound_gate.publish(grouped_visit,now);CHECK(compound_offer);
    auto compound_receipt=compound_gate.take(compound_offer->token,grouped_visit,now);CHECK(compound_receipt&&compound_gate.prepare_progress(*compound_receipt,group_before));
    CHECK(compound_gate.confirm_progress(*compound_receipt,scope,done,bags,group_after));
    CHECK(compound_gate.finish(*compound_receipt,scope,done,bags)&&!compound_gate.take(compound_offer->token,grouped_visit,now));
    tq::Gate incomplete_group;compound_offer=incomplete_group.publish(grouped_visit,now);CHECK(compound_offer);
    compound_receipt=incomplete_group.take(compound_offer->token,grouped_visit,now);CHECK(compound_receipt&&incomplete_group.prepare_progress(*compound_receipt,group_before));
    CHECK(!incomplete_group.confirm_progress(*compound_receipt,scope,done,bags,group_first)&&incomplete_group.poisoned());
    const tq::Snapshot grouped_output_visit{scope,grouped_output,granted(),bags};
    tq::Gate output_group_gate;compound_offer=output_group_gate.publish(grouped_output_visit,now);CHECK(compound_offer);
    compound_receipt=output_group_gate.take(compound_offer->token,grouped_output_visit,now);CHECK(compound_receipt&&output_group_gate.prepare_progress(*compound_receipt,group_before));
    CHECK(output_group_gate.confirm_progress(*compound_receipt,scope,done,bags,grouped_output_after)&&output_group_gate.finish(*compound_receipt,scope,done,bags));
    const tq::Snapshot grouped_failure_visit{scope,grouped_fail,granted(),bags};
    tq::Gate grouped_failure_gate;compound_offer=grouped_failure_gate.publish(grouped_failure_visit,now);CHECK(compound_offer);
    compound_receipt=grouped_failure_gate.take(compound_offer->token,grouped_failure_visit,now);CHECK(compound_receipt&&grouped_failure_gate.prepare_progress(*compound_receipt,group_before));
    CHECK(grouped_failure_gate.confirm_progress(*compound_receipt,scope,cancelled,bags,grouped_fail_after));
    CHECK(!grouped_failure_gate.claim_reward(*compound_receipt,scope,cancelled,bags)&&grouped_failure_gate.finish(*compound_receipt,scope,cancelled,bags));
    const tq::Snapshot grouped_step{scope,group_progress,granted(),bags};
    tq::Gate grouped_progress_gate;compound_offer=grouped_progress_gate.publish(grouped_step,now);CHECK(compound_offer);
    compound_receipt=grouped_progress_gate.take(compound_offer->token,grouped_step,now);CHECK(compound_receipt&&grouped_progress_gate.prepare_progress(*compound_receipt,group_before));
    CHECK(grouped_progress_gate.confirm_progress(*compound_receipt,scope,granted(),bags,group_after)&&grouped_progress_gate.finish(*compound_receipt,scope,granted(),bags));
    tq::Snapshot step{scope,partial,granted(),bags};
    // An unchanged task journal alone is not a successful step.
    tq::Gate no_info;auto no_info_offer=no_info.publish(step,now);CHECK(no_info_offer);
    auto no_info_receipt=no_info.take(no_info_offer->token,step,now);CHECK(no_info_receipt);
    CHECK(!no_info.finish(*no_info_receipt,scope,granted(),bags)&&no_info.poisoned());
    tq::Gate altered_flag;auto bad_progress_offer=altered_flag.publish(step,now);CHECK(bad_progress_offer);
    auto bad_progress_receipt=altered_flag.take(bad_progress_offer->token,step,now);CHECK(bad_progress_receipt);
    CHECK(altered_flag.prepare_progress(*bad_progress_receipt,flags_before));
    CHECK(!altered_flag.confirm_progress(*bad_progress_receipt,scope,granted(),bags,extra_flag)&&altered_flag.poisoned());
    CHECK(!altered_flag.confirm_progress(*bad_progress_receipt,scope,granted(),bags,flags_after));
    tq::Gate real_progress;auto progress_offer=real_progress.publish(step,now);CHECK(progress_offer&&progress_offer->kind==tq::Kind::progress);
    auto progress_receipt=real_progress.take(progress_offer->token,step,now);CHECK(progress_receipt);
    CHECK(real_progress.prepare_progress(*progress_receipt,flags_before)&&!real_progress.prepare_progress(*progress_receipt,flags_before));
    CHECK(!real_progress.claim_reward(*progress_receipt,scope,granted(),bags));
    CHECK(real_progress.confirm_progress(*progress_receipt,scope,granted(),bags,flags_after));
    CHECK(!real_progress.confirm_progress(*progress_receipt,scope,granted(),bags,flags_after));
    CHECK(real_progress.finish(*progress_receipt,scope,granted(),bags)&&!real_progress.take(progress_offer->token,step,now));
    // Another verified player can finish the same root from the held flag;
    // the previous guest's wallet and the host inventory remain separate.
    lifetime::Owner other_lease,other_actor,other_scene,other_owner;int second_actor=0,second_native=0,second_bag=0;
    auto second_scope=scope;second_scope.peer=4;second_scope.actor=72;second_scope.client=43;second_scope.member={25,26};
    second_scope.lease=other_lease.mark();second_scope.actor_life=other_actor.mark();second_scope.scene_life=other_scene.mark();second_scope.owner_life=other_owner.mark();
    second_scope.actor_object=&second_actor;second_scope.native_owner=&second_native;
    auto second_bags=bags;second_bags.guest.inventory=&second_bag;second_bags.guest.actor=72;second_bags.guest.money=90;
    tq::Snapshot final_step{second_scope,compound_finish,granted(),second_bags};
    auto final_offer=real_progress.publish(final_step,now);CHECK(final_offer&&final_offer->kind==tq::Kind::finish);
    auto final_receipt=real_progress.take(final_offer->token,final_step,now);CHECK(final_receipt);
    auto all_flags=flags_after;all_flags.insert("finish_info");
    CHECK(tq::terminal_info_readback(compound_finish,[&](const std::string& f){return bool(all_flags.count(f));}));
    CHECK(real_progress.finish(*final_receipt,second_scope,done,second_bags));
    // A separate active job may similarly accumulate original failure flags;
    // no earlier failure step executes a reward or a recreated task.
    tq::Snapshot cancel_prior_snapshot{scope,cancel_prior,granted(),bags};
    tq::Gate cooperative_cancel;auto prior_cancel_offer=cooperative_cancel.publish(cancel_prior_snapshot,now);CHECK(prior_cancel_offer);
    auto prior_cancel_receipt=cooperative_cancel.take(prior_cancel_offer->token,cancel_prior_snapshot,now);CHECK(prior_cancel_receipt);
    CHECK(cooperative_cancel.prepare_progress(*prior_cancel_receipt,flags_before));
    auto known_cancel=flags_before;known_cancel.insert(cancel.fail_info);
    CHECK(cooperative_cancel.confirm_progress(*prior_cancel_receipt,scope,granted(),bags,known_cancel));
    CHECK(cooperative_cancel.finish(*prior_cancel_receipt,scope,granted(),bags));
    tq::Snapshot final_cancel_snapshot{second_scope,cancel_all,granted(),second_bags};
    auto final_cancel_offer=cooperative_cancel.publish(final_cancel_snapshot,now);CHECK(final_cancel_offer&&final_cancel_offer->kind==tq::Kind::fail);
    auto final_cancel_receipt=cooperative_cancel.take(final_cancel_offer->token,final_cancel_snapshot,now);CHECK(final_cancel_receipt);
    known_cancel.insert("cancel_last");
    CHECK(tq::terminal_info_readback(cancel_all,[&](const std::string& f){return bool(known_cancel.count(f));}));
    CHECK(!cooperative_cancel.claim_reward(*final_cancel_receipt,second_scope,cancelled,second_bags));
    CHECK(cooperative_cancel.finish(*final_cancel_receipt,second_scope,cancelled,second_bags));


    auto marked=s;marked.definition.icon=tq::TaskIcon{"quest_icon_lookup","ui/task_atlas",{8.f,16.f,32.f,48.f}};
    CHECK(tq::valid(marked)&&!tq::same_definition(marked.definition,s.definition));
    tq::Gate icon_gate;auto icon_offer=icon_gate.publish(marked,now);CHECK(icon_offer);
    auto edited_icon=marked;edited_icon.definition.icon->rect[2]+=1.f;
    CHECK(tq::valid(edited_icon)&&!icon_gate.take(icon_offer->token,edited_icon,now));
    icon_offer=icon_gate.publish(marked,now);CHECK(icon_offer);
    edited_icon=marked;edited_icon.definition.icon->source="other_alias";CHECK(tq::valid(edited_icon)&&!icon_gate.take(icon_offer->token,edited_icon,now));
    edited_icon=marked;edited_icon.definition.icon->rect[2]=0.f;CHECK(!tq::valid(edited_icon));
    edited_icon=marked;edited_icon.definition.icon->texture="";CHECK(!tq::valid(edited_icon));
    icon_offer=icon_gate.publish(marked,now);CHECK(icon_offer);
    auto icon_receipt=icon_gate.take(icon_offer->token,marked,now);CHECK(icon_receipt&&icon_gate.finish(*icon_receipt,scope,granted(),bags));
    tq::Snapshot cancel_snapshot{scope,cancel,granted(),bags};
    tq::Gate cancel_gate;auto cancel_offer=cancel_gate.publish(cancel_snapshot,now);CHECK(cancel_offer&&cancel_offer->kind==tq::Kind::fail);
    auto cancel_receipt=cancel_gate.take(cancel_offer->token,cancel_snapshot,now);CHECK(cancel_receipt);
    CHECK(!cancel_gate.claim_reward(*cancel_receipt,scope,cancelled,bags));
    CHECK(cancel_gate.finish(*cancel_receipt,scope,cancelled,bags)&&!cancel_gate.take(cancel_offer->token,cancel_snapshot,now));
    cancel_snapshot.journal=cancelled;CHECK(!cancel_gate.publish(cancel_snapshot,now));

    tq::Snapshot turn{scope,finish,granted(),bags};offer=gate.publish(turn,now);CHECK(offer);receipt=gate.take(offer->token,turn,now);CHECK(receipt);auto changed_bags=bags;++changed_bags.guest.money;
    CHECK(!gate.finish(*receipt,scope,done,changed_bags)&&gate.poisoned()&&!gate.publish(turn,now));
    // A real owner-frame proof must identify the already-created stock
    // task's one marker, not a local replacement chosen by the guest.
    int map_entity=0,map_marker=0,map_manager=0,map_rows=0,other_marker=0,pending_marker=0;
    tq::TaskMap map{{"original_task_spot","original_story_target","fixture_hint",true},81,12,&map_entity,&map_marker,&map_manager,&map_rows};
    auto mapped_turn=turn;mapped_turn.definition.map=map;CHECK(tq::valid(mapped_turn));
    auto not_a_grant=s;not_a_grant.definition.map=map;CHECK(!tq::valid(not_a_grant));
    namespace marker=tq::marker;
    marker::Roster before_map{&map_manager,&map_rows,{{&map_marker,12,map.source.type,mapped_turn.definition.task,true,true,false},
                                                   {&other_marker,12,map.source.type,"another_task",true,true,false}}, {&pending_marker}};
    CHECK(marker::selected_marker(map,mapped_turn.definition.task,before_map)); // same type/id elsewhere is legal; owner pointer matters
    auto after_map=before_map;after_map.rows.erase(after_map.rows.begin());after_map.deferred.push_back(&map_marker);
    CHECK(marker::exact_marker_removed(map,mapped_turn.definition.task,before_map,after_map));
    auto wrong_after=after_map;wrong_after.deferred.pop_back();CHECK(!marker::exact_marker_removed(map,mapped_turn.definition.task,before_map,wrong_after));
    wrong_after=after_map;wrong_after.rows.clear();CHECK(!marker::exact_marker_removed(map,mapped_turn.definition.task,before_map,wrong_after));
    wrong_after=after_map;wrong_after.deferred.back()=&other_marker;CHECK(!marker::exact_marker_removed(map,mapped_turn.definition.task,before_map,wrong_after));
    auto ambiguous_map=before_map;ambiguous_map.rows[1].owner=mapped_turn.definition.task;CHECK(!marker::selected_marker(map,mapped_turn.definition.task,ambiguous_map));
    ambiguous_map=before_map;ambiguous_map.rows[0].serializable=false;CHECK(!marker::selected_marker(map,mapped_turn.definition.task,ambiguous_map));
    ambiguous_map=before_map;ambiguous_map.rows[0].user_defined=true;CHECK(!marker::selected_marker(map,mapped_turn.definition.task,ambiguous_map));
    tq::Gate map_gate;auto map_offer=map_gate.publish(mapped_turn,now);CHECK(map_offer);
    auto switched_map=mapped_turn;switched_map.definition.map->marker=&other_marker;CHECK(!map_gate.take(map_offer->token,switched_map,now));
    map_offer=map_gate.publish(mapped_turn,now);CHECK(map_offer);
    auto map_receipt=map_gate.take(map_offer->token,mapped_turn,now);CHECK(map_receipt&&map_gate.finish(*map_receipt,scope,done,bags));
    CHECK(!map_gate.take(map_offer->token,mapped_turn,now));
    // Separate actual new-map stock factory: no preexisting mark of that
    // quest. The original constructor may resolve its exact enum once;
    // native caller must then witness a genuinely new exact roster row.
    int factory_entity=0,spot_xml=0,spot_node=0,factory_node=0,enum_vm=0,enum_class=0,enum_meta=0,enum_index=0,ref_node=0,border_node=0,widget=0;
    tq::TaskMapGrant map_grant{};map_grant.source=map.source;map_grant.story=map.story;map_grant.object=map.object;
    map_grant.entity=map.entity;map_grant.factory=&other_marker;map_grant.factory_entity=&factory_entity;
    map_grant.manager=map.manager;map_grant.rows=map.rows;map_grant.spot_xml=&spot_xml;map_grant.spot_node=&spot_node;
    map_grant.enum_vm=&enum_vm;map_grant.enum_class=&enum_class;map_grant.enum_meta=&enum_meta;map_grant.enum_index=&enum_index;
    map_grant.groups=1;map_grant.visuals=1;map_grant.references[0]="stock_template";map_grant.reference_nodes[0]=&ref_node;
    map_grant.references[2]="level_map_spot_border";map_grant.reference_nodes[2]=&border_node;
    map_grant.factory_type=map.source.type;map_grant.factory_spot_node=&spot_node;map_grant.factory_object=12;map_grant.factory_parts[0]=&widget;
    map_grant.source_hint="task hint";map_grant.factory_hint="task hint";
    auto mapped_grant=s;mapped_grant.definition.map_grant=map_grant;CHECK(tq::valid(mapped_grant));
    auto wrong_grant=mapped_grant;wrong_grant.definition.map_grant->reference_nodes[0]=nullptr;CHECK(!tq::valid(wrong_grant));
    wrong_grant=mapped_turn;wrong_grant.definition.map_grant=map_grant;CHECK(!tq::valid(wrong_grant));
    marker::Roster factory_before{&map_manager,&map_rows,{{&other_marker,12,map.source.type,"another_task",true,true,false}},{&pending_marker}};
    CHECK(marker::grant_factory(map_grant,mapped_grant.definition.task,factory_before));
    auto factory_after=factory_before;factory_after.rows.push_back({&map_marker,12,map.source.type,mapped_grant.definition.task,true,true,false});
    CHECK(marker::exact_marker_added(map_grant,map,mapped_grant.definition.task,factory_before,factory_after));
    // Distinct actual factory type with the same exact live constructor
    // layout. The *new* stock row must retain the original task source type,
    // not inherit the factory's label or be a copied widget.
    auto alias_grant=map_grant;alias_grant.factory_type="other_original_spot";alias_grant.factory_spot_node=&factory_node;alias_grant.factory_hint="different factory hint";
    alias_grant.factory_store=true;
    CHECK(tq::valid(alias_grant));
    auto alias_before=factory_before;alias_before.rows.front().type=alias_grant.factory_type;
    CHECK(!marker::grant_factory(alias_grant,mapped_grant.definition.task,factory_before));
    CHECK(marker::grant_factory(alias_grant,mapped_grant.definition.task,alias_before));
    auto alias_after=alias_before;alias_after.rows.push_back({&map_marker,12,map.source.type,mapped_grant.definition.task,true,true,false});
    CHECK(marker::exact_marker_added(alias_grant,map,mapped_grant.definition.task,alias_before,alias_after));
    auto copied_type=alias_after;copied_type.rows.back().type=alias_grant.factory_type;
    CHECK(!marker::exact_marker_added(alias_grant,map,mapped_grant.definition.task,alias_before,copied_type));
    auto inconsistent_alias=alias_grant;inconsistent_alias.factory_spot_node=&spot_node;CHECK(!tq::valid(inconsistent_alias));
    inconsistent_alias=alias_grant;inconsistent_alias.factory_parts[0]=nullptr;CHECK(!tq::valid(inconsistent_alias));
    inconsistent_alias=alias_grant;inconsistent_alias.references[2].clear();inconsistent_alias.reference_nodes[2]=nullptr;CHECK(!tq::valid(inconsistent_alias));
    auto alias_snapshot=mapped_grant;alias_snapshot.definition.map_grant=alias_grant;
    tq::Gate alias_gate;auto alias_offer=alias_gate.publish(alias_snapshot,now);CHECK(alias_offer);
    auto replaced_layout=alias_snapshot;replaced_layout.definition.map_grant->factory_hint="changed source";
    CHECK(tq::valid(replaced_layout)&&!alias_gate.take(alias_offer->token,replaced_layout,now));
    alias_offer=alias_gate.publish(alias_snapshot,now);CHECK(alias_offer);
    auto alias_receipt=alias_gate.take(alias_offer->token,alias_snapshot,now);CHECK(alias_receipt&&alias_gate.finish(*alias_receipt,scope,granted(),bags));
    auto changed_factory=factory_before;changed_factory.rows.front().owner=mapped_grant.definition.task;
    CHECK(!marker::grant_factory(map_grant,mapped_grant.definition.task,changed_factory));
    auto false_add=factory_after;false_add.rows.front().actual=false;CHECK(!marker::exact_marker_added(map_grant,map,mapped_grant.definition.task,factory_before,false_add));
    false_add=factory_after;false_add.deferred.clear();CHECK(!marker::exact_marker_added(map_grant,map,mapped_grant.definition.task,factory_before,false_add));
    false_add=factory_after;false_add.rows.back().marker=&other_marker;CHECK(!marker::exact_marker_added(map_grant,map,mapped_grant.definition.task,factory_before,false_add));
    CHECK(!marker::GrantLookup::resolve("test_stock_task","original_story_target")); // normal stock lookup unchanged
    {
        marker::GrantLookup once("test_stock_task","original_story_target",81);
        CHECK(once.entered()&&!once.accepted());
        CHECK(marker::GrantLookup::resolve("test_stock_task","original_story_target")==81u&&once.accepted());
        CHECK(marker::GrantLookup::resolve("test_stock_task","original_story_target")==UINT32_MAX&&!once.accepted());
    }
    {
        marker::GrantLookup wrong("test_stock_task","original_story_target",81);
        CHECK(marker::GrantLookup::resolve("other_task","original_story_target")==UINT32_MAX&&!wrong.accepted());
    }
    {
        marker::GrantLookup outer("test_stock_task","original_story_target",81);
        marker::GrantLookup nested("test_stock_task","original_story_target",81);
        CHECK(!nested.entered()&&!outer.entered()&&marker::GrantLookup::resolve("test_stock_task","original_story_target")==UINT32_MAX);
    }
    CHECK(!marker::GrantLookup::resolve("test_stock_task","original_story_target"));
    tq::Gate grant_map_gate;auto grant_map_offer=grant_map_gate.publish(mapped_grant,now);CHECK(grant_map_offer);
    auto rebound_factory=mapped_grant;rebound_factory.definition.map_grant->enum_index=&pending_marker;
    CHECK(tq::valid(rebound_factory)&&!grant_map_gate.take(grant_map_offer->token,rebound_factory,now));
    grant_map_offer=grant_map_gate.publish(mapped_grant,now);CHECK(grant_map_offer);
    auto grant_map_receipt=grant_map_gate.take(grant_map_offer->token,mapped_grant,now);
    CHECK(grant_map_receipt&&grant_map_gate.finish(*grant_map_receipt,scope,granted(),bags));
    CHECK(!grant_map_gate.take(grant_map_offer->token,mapped_grant,now));
    auto mapped_prefix_grant=mapped_grant;mapped_prefix_grant.definition.grant_prefix=prefixed_grant.grant_prefix;
    CHECK(tq::valid(mapped_prefix_grant));tq::Gate mapped_prefix_gate;
    auto mapped_prefix_offer=mapped_prefix_gate.publish(mapped_prefix_grant,now);CHECK(mapped_prefix_offer);
    auto mapped_prefix_receipt=mapped_prefix_gate.take(mapped_prefix_offer->token,mapped_prefix_grant,now);CHECK(mapped_prefix_receipt&&mapped_prefix_gate.prepare_progress(*mapped_prefix_receipt,grant_prefix_before));
    CHECK(marker::exact_marker_added(map_grant,map,mapped_prefix_grant.definition.task,factory_before,factory_after));
    CHECK(mapped_prefix_gate.confirm_progress(*mapped_prefix_receipt,scope,granted(),bags,grant_prefix_after)&&mapped_prefix_gate.finish(*mapped_prefix_receipt,scope,granted(),bags));
    tq::Gate parallel;auto multis=s;multis.definition=g2;multis.journal=concurrent_before;
    offer=parallel.publish(multis,now);CHECK(offer);receipt=parallel.take(offer->token,multis,now);
    CHECK(receipt&&parallel.finish(*receipt,scope,concurrent_grant,bags)&&!parallel.take(offer->token,multis,now));
    auto other_member=scope;other_member.peer=5;other_member.member={25,26};
    auto multiturn=turn;multiturn.scope=other_member;multiturn.definition=f2;multiturn.journal=concurrent_grant;
    offer=parallel.publish(multiturn,now);CHECK(offer);receipt=parallel.take(offer->token,multiturn,now);
    CHECK(receipt&&parallel.finish(*receipt,other_member,concurrent_done,bags)&&!parallel.poisoned());
    auto rewarded=turn;rewarded.scope.managed=tq::ManagedVisit{1,2,3,&actor_object};
    rewarded.bags.guest.custody=personal::State{};rewarded.bags.guest.custody->money=200;
    // The *actual* explicit managed-first-armed recipe, followed by the
    // same closed portable projections used by the real R/T/Y providers.
    // The initial ammo is one physical box despite its eight cartridges.
    std::array<int,6> first_objects{};
    auto fresh_armed=s;fresh_armed.scope=rewarded.scope;fresh_armed.bags.guest.money=0;
    fresh_armed.bags.guest.custody=personal::managed_armed_starter();
    for(std::size_t n=0;n<first_objects.size();++n)fresh_armed.bags.guest.items.push_back({static_cast<std::uint16_t>(50+n),&first_objects[n],1.f});
    CHECK(tq::valid(fresh_armed)&&tq::verified_supply_bag(fresh_armed.bags.guest));
    const auto starter_supply=tq::verified_supply_kinds(fresh_armed.bags.guest);
    CHECK(starter_supply&&starter_supply->size()==3&&starter_supply->count(personal::Kind::medkit)&&starter_supply->count(personal::Kind::bandage)&&starter_supply->count(personal::Kind::bread));
    CHECK(tq::verified_money_at_least(fresh_armed.bags.guest,0,1)==false); // finite known zero, not host wallet
    tq::Gate first_quest;auto first_offer=first_quest.publish(fresh_armed,now);CHECK(first_offer);
    const auto reload_plan=managed_supply::reload::project(*fresh_armed.bags.guest.custody);CHECK(reload_plan&&reload_plan->moved==8);
    auto reloaded=fresh_armed;reloaded.bags.guest.custody=reload_plan->after;
    reloaded.bags.guest.items.erase(reloaded.bags.guest.items.begin()+1);++reloaded.bags.guest.modify_frame;
    CHECK(tq::valid(reloaded)&&tq::verified_supply_kinds(reloaded.bags.guest)==starter_supply&&!first_quest.take(first_offer->token,reloaded,now));
    first_offer=first_quest.publish(reloaded,now);CHECK(first_offer);
    const auto equipped_state=managed_supply::hand::project(*reloaded.bags.guest.custody,true);CHECK(equipped_state);
    auto first_equipped=reloaded;first_equipped.bags.guest.custody=*equipped_state;++first_equipped.bags.guest.modify_frame;
    CHECK(tq::valid(first_equipped)&&tq::verified_supply_kinds(first_equipped.bags.guest)==starter_supply&&!first_quest.take(first_offer->token,first_equipped,now));
    CHECK(!tq::unique_handoff_supply(*first_equipped.bags.guest.custody,personal::Kind::medkit));
    first_offer=first_quest.publish(first_equipped,now);CHECK(first_offer);
    const auto holstered_state=managed_supply::hand::project(*first_equipped.bags.guest.custody,false);CHECK(holstered_state);
    auto first_holstered=first_equipped;first_holstered.bags.guest.custody=*holstered_state;++first_holstered.bags.guest.modify_frame;
    CHECK(tq::valid(first_holstered)&&tq::unique_handoff_supply(*first_holstered.bags.guest.custody,personal::Kind::medkit));
    CHECK(!first_quest.take(first_offer->token,first_holstered,now));
    first_offer=first_quest.publish(first_holstered,now);CHECK(first_offer);
    auto first_receipt=first_quest.take(first_offer->token,first_holstered,now);CHECK(first_receipt&&first_quest.finish(*first_receipt,first_holstered.scope,granted(),first_holstered.bags));

    const auto& known=rewarded.bags.guest;
    CHECK(!tq::verified_money_at_least(bags.guest,200,100)); // unknown personal custody
    CHECK(!tq::verified_money_at_least(known,std::nullopt,100)); // unknown finite native wallet
    CHECK(!tq::verified_money_at_least(known,199,100)); // stale mirror
    const auto at_threshold=tq::verified_money_at_least(known,200,200);
    CHECK(at_threshold&&*at_threshold); // inclusive threshold, not strict greater
    const auto not_enough=tq::verified_money_at_least(known,200,201);
    CHECK(!tq::verified_money_at_least(known,200,20001)); // bounded typed literal contract
    CHECK(not_enough&&!*not_enough); // known insufficient, not missing evidence
    auto empty_wallet=known;empty_wallet.money=0;empty_wallet.custody->money=0;
    const auto empty_answer=tq::verified_money_at_least(empty_wallet,0,100);CHECK(empty_answer&&!*empty_answer);

    rewarded.definition.reward=tq::MintReward{"original_turn_in.reward",500};
    const auto expected=tq::projected_bags(rewarded.definition,rewarded.scope,rewarded.bags);
    CHECK(expected&&expected->guest.money==700&&expected->guest.custody->money==700&&expected->host==bags.host);
    // Actual original relocation helper bound to a pure authored shared
    // flag, not a fictional terminal task. No payment before full flag
    // receipt; exactly one real private wallet change, actor zero unchanged.
    auto helper_reward=rewarded;helper_reward.definition=narrative;helper_reward.journal=before();
    helper_reward.definition.reward=tq::MintReward{"dialogs_zaton.zat_b14_bar_transfer_money",1000,false,false,true};
    CHECK(tq::valid(helper_reward)&&tq::story_money_helper(helper_reward.definition));
    const auto helper_paid=tq::projected_bags(helper_reward.definition,helper_reward.scope,helper_reward.bags);
    CHECK(helper_paid&&helper_paid->guest.money==1200&&helper_paid->host==helper_reward.bags.host);
    auto invalid_helper=helper_reward;invalid_helper.definition.reward->amount=1001;CHECK(!tq::valid(invalid_helper));
    invalid_helper=helper_reward;invalid_helper.definition.reward->stock_member_first.reset();CHECK(!tq::valid(invalid_helper));
    invalid_helper=helper_reward;invalid_helper.definition.reward->to_contact=true;CHECK(!tq::valid(invalid_helper));
    tq::Gate helper_gate;const auto helper_offer=helper_gate.publish(helper_reward,now);CHECK(helper_offer);
    const auto helper_receipt=helper_gate.take(helper_offer->token,helper_reward,now);CHECK(helper_receipt);
    CHECK(!helper_gate.claim_reward(*helper_receipt,helper_reward.scope,helper_reward.journal,helper_reward.bags));
    CHECK(helper_gate.prepare_progress(*helper_receipt,narrative_before));
    CHECK(!helper_gate.claim_reward(*helper_receipt,helper_reward.scope,helper_reward.journal,helper_reward.bags));
    CHECK(helper_gate.confirm_progress(*helper_receipt,helper_reward.scope,helper_reward.journal,helper_reward.bags,narrative_after));
    CHECK(helper_gate.claim_reward(*helper_receipt,helper_reward.scope,helper_reward.journal,helper_reward.bags));
    CHECK(!helper_gate.claim_reward(*helper_receipt,helper_reward.scope,helper_reward.journal,helper_reward.bags));
    CHECK(helper_gate.finish(*helper_receipt,helper_reward.scope,helper_reward.journal,*helper_paid));

    auto armed_reward=rewarded;armed_reward.bags.guest=armed;
    const auto armed_after=tq::projected_bags(armed_reward.definition,armed_reward.scope,armed_reward.bags);
    CHECK(armed_after&&armed_after->guest.money==700&&armed_after->guest.items==armed.items&&armed_after->guest.custody->items==armed.custody->items);
    tq::Gate armed_gate;auto armed_offer=armed_gate.publish(armed_reward,now);CHECK(armed_offer);
    auto changed_ammo=armed_reward;changed_ammo.bags.guest=stale_ammo;CHECK(!armed_gate.take(armed_offer->token,changed_ammo,now));
    armed_offer=armed_gate.publish(armed_reward,now);CHECK(armed_offer);auto armed_receipt=armed_gate.take(armed_offer->token,armed_reward,now);CHECK(armed_receipt);
    CHECK(armed_gate.claim_reward(*armed_receipt,armed_reward.scope,done,armed_reward.bags));
    CHECK(armed_gate.finish(*armed_receipt,armed_reward.scope,done,*armed_after));
    // Active PM is an exact native slot witness, not a reason to block all
    // original information or finite-money transitions. Equip/holster changes
    // during an already offered choice still invalidate the whole snapshot.
    tq::Gate stale_equip;auto equip_offer=stale_equip.publish(armed_reward,now);CHECK(equip_offer);
    auto equipped_reward=armed_reward;equipped_reward.bags.guest=equipped;
    CHECK(!stale_equip.take(equip_offer->token,equipped_reward,now));
    const auto equipped_after=tq::projected_bags(equipped_reward.definition,equipped_reward.scope,equipped_reward.bags);
    CHECK(equipped_after&&equipped_after->guest.money==700&&equipped_after->guest.custody->hand==1&&
          equipped_after->guest.items==equipped.items&&equipped_after->guest.custody->items==equipped.custody->items);
    tq::Gate equipped_gate;equip_offer=equipped_gate.publish(equipped_reward,now);CHECK(equip_offer);
    auto equip_receipt=equipped_gate.take(equip_offer->token,equipped_reward,now);CHECK(equip_receipt);
    CHECK(equipped_gate.claim_reward(*equip_receipt,equipped_reward.scope,done,equipped_reward.bags));
    CHECK(equipped_gate.finish(*equip_receipt,equipped_reward.scope,done,*equipped_after));
    auto equipped_info=s;equipped_info.scope=rewarded.scope;equipped_info.bags.guest=equipped;
    tq::Gate equipped_info_gate;auto equipped_info_offer=equipped_info_gate.publish(equipped_info,now);CHECK(equipped_info_offer);
    auto equipped_info_receipt=equipped_info_gate.take(equipped_info_offer->token,equipped_info,now);CHECK(equipped_info_receipt);
    CHECK(equipped_info_gate.finish(*equipped_info_receipt,equipped_info.scope,granted(),equipped_info.bags));


    auto bad_reward=rewarded;bad_reward.scope.managed.reset();CHECK(!tq::valid(bad_reward));
    bad_reward=rewarded;bad_reward.bags.guest.custody.reset();CHECK(!tq::valid(bad_reward));
    bad_reward=rewarded;bad_reward.bags.guest.money=UINT32_MAX-1;bad_reward.bags.guest.custody->money=UINT32_MAX-1;CHECK(!tq::valid(bad_reward));
    bad_reward=rewarded;bad_reward.definition=grant;bad_reward.definition.reward=rewarded.definition.reward;bad_reward.journal=before();CHECK(!tq::valid(bad_reward));
    tq::Gate rejected;auto rejected_offer=rejected.publish(rewarded,now);CHECK(rejected_offer);
    auto rebound_reward=rewarded;rebound_reward.definition.reward->amount++;
    CHECK(!rejected.take(rejected_offer->token,rebound_reward,now));
    rejected_offer=rejected.publish(rewarded,now);CHECK(rejected_offer);auto unclaimed=rejected.take(rejected_offer->token,rewarded,now);CHECK(unclaimed);
    CHECK(!rejected.finish(*unclaimed,rewarded.scope,done,*expected)&&rejected.poisoned()); // no forged successful reward
    tq::Gate reward_gate;auto reward_offer=reward_gate.publish(rewarded,now);CHECK(reward_offer);auto reward_receipt=reward_gate.take(reward_offer->token,rewarded,now);CHECK(reward_receipt);
    CHECK(!reward_gate.claim_reward(*reward_receipt,rewarded.scope,granted(),rewarded.bags)); // cannot mint until actual canonical completion
    auto another=rewarded.scope;another.peer++;
    CHECK(!reward_gate.claim_reward(*reward_receipt,another,done,rewarded.bags));
    const auto credit=reward_gate.claim_reward(*reward_receipt,rewarded.scope,done,rewarded.bags);
    CHECK(credit&&credit->amount==500&&!reward_gate.claim_reward(*reward_receipt,rewarded.scope,done,rewarded.bags));
    CHECK(reward_gate.finish(*reward_receipt,rewarded.scope,done,*expected)&&!reward_gate.poisoned());
    CHECK(!reward_gate.claim_reward(*reward_receipt,rewarded.scope,done,rewarded.bags)&&!reward_gate.take(reward_offer->token,rewarded,now));
    // A newly active repeat instance gets only its own original reward.
    // One finite native wallet credit for the complete original AND
    // list. A true terminal journal alone is still not payment authority.
    auto group_credit=rewarded;group_credit.definition=group_finish;group_credit.definition.reward=rewarded.definition.reward;
    const auto group_paid=tq::projected_bags(group_credit.definition,group_credit.scope,group_credit.bags);
    CHECK(tq::valid(group_credit)&&group_paid&&*group_paid==*expected);
    auto fee_group=group_credit;fee_group.definition.reward->to_contact=true;CHECK(!tq::valid(fee_group));
    auto another_branch=group_credit;another_branch.definition=group_progress;another_branch.definition.reward=group_credit.definition.reward;
    CHECK(!tq::valid(another_branch));
    tq::Gate group_credit_gate;auto group_credit_offer=group_credit_gate.publish(group_credit,now);CHECK(group_credit_offer);
    auto group_credit_receipt=group_credit_gate.take(group_credit_offer->token,group_credit,now);CHECK(group_credit_receipt);
    CHECK(!group_credit_gate.claim_reward(*group_credit_receipt,group_credit.scope,done,group_credit.bags));
    CHECK(group_credit_gate.prepare_progress(*group_credit_receipt,group_before));
    CHECK(!group_credit_gate.claim_reward(*group_credit_receipt,group_credit.scope,done,group_credit.bags));
    CHECK(group_credit_gate.confirm_progress(*group_credit_receipt,group_credit.scope,done,group_credit.bags,group_after));
    CHECK(group_credit_gate.claim_reward(*group_credit_receipt,group_credit.scope,done,group_credit.bags));
    CHECK(!group_credit_gate.claim_reward(*group_credit_receipt,group_credit.scope,done,group_credit.bags));
    CHECK(group_credit_gate.finish(*group_credit_receipt,group_credit.scope,done,*group_paid)&&!group_credit_gate.take(group_credit_offer->token,group_credit,now));
    tq::Gate group_missing_credit;group_credit_offer=group_missing_credit.publish(group_credit,now);CHECK(group_credit_offer);
    group_credit_receipt=group_missing_credit.take(group_credit_offer->token,group_credit,now);CHECK(group_credit_receipt&&group_missing_credit.prepare_progress(*group_credit_receipt,group_before));
    CHECK(!group_missing_credit.confirm_progress(*group_credit_receipt,group_credit.scope,done,group_credit.bags,group_first)&&group_missing_credit.poisoned());
    CHECK(!group_missing_credit.claim_reward(*group_credit_receipt,group_credit.scope,done,group_credit.bags));
    // With an original stock terminal consequence, the second receipt
    // includes that output too, never just the two dialogue conditions.
    auto group_outcome_credit=group_credit;group_outcome_credit.definition=grouped_output;group_outcome_credit.definition.reward=group_credit.definition.reward;
    tq::Gate group_output_pay;group_credit_offer=group_output_pay.publish(group_outcome_credit,now);CHECK(group_credit_offer);
    group_credit_receipt=group_output_pay.take(group_credit_offer->token,group_outcome_credit,now);CHECK(group_credit_receipt&&group_output_pay.prepare_progress(*group_credit_receipt,group_before));
    CHECK(!group_output_pay.claim_reward(*group_credit_receipt,group_outcome_credit.scope,done,group_outcome_credit.bags));
    CHECK(group_output_pay.confirm_progress(*group_credit_receipt,group_outcome_credit.scope,done,group_outcome_credit.bags,grouped_output_after));
    CHECK(group_output_pay.claim_reward(*group_credit_receipt,group_outcome_credit.scope,done,group_outcome_credit.bags)&&group_output_pay.finish(*group_credit_receipt,group_outcome_credit.scope,done,*group_paid));
    // A real terminal info consequence seals before its already-supported
    // original personal money credit, and neither can be repeated.
    auto outcome_reward=rewarded;outcome_reward.definition=outcome_finish;outcome_reward.definition.reward=rewarded.definition.reward;
    CHECK(tq::valid(outcome_reward));
    tq::Gate outcome_gate;auto outcome_offer=outcome_gate.publish(outcome_reward,now);CHECK(outcome_offer);
    auto outcome_receipt=outcome_gate.take(outcome_offer->token,outcome_reward,now);CHECK(outcome_receipt);
    CHECK(outcome_gate.prepare_progress(*outcome_receipt,outcome_before));
    CHECK(!outcome_gate.claim_reward(*outcome_receipt,outcome_reward.scope,done,outcome_reward.bags));
    CHECK(outcome_gate.confirm_progress(*outcome_receipt,outcome_reward.scope,done,outcome_reward.bags,outcome_after));
    CHECK(outcome_gate.claim_reward(*outcome_receipt,outcome_reward.scope,done,outcome_reward.bags));
    CHECK(!outcome_gate.claim_reward(*outcome_receipt,outcome_reward.scope,done,outcome_reward.bags));
    CHECK(outcome_gate.finish(*outcome_receipt,outcome_reward.scope,done,*expected)&&!outcome_gate.take(outcome_offer->token,outcome_reward,now));
    tq::Gate incomplete_outcome;outcome_offer=incomplete_outcome.publish(outcome_reward,now);CHECK(outcome_offer);
    outcome_receipt=incomplete_outcome.take(outcome_offer->token,outcome_reward,now);CHECK(outcome_receipt&&incomplete_outcome.prepare_progress(*outcome_receipt,outcome_before));
    CHECK(!incomplete_outcome.confirm_progress(*outcome_receipt,outcome_reward.scope,done,outcome_reward.bags,primary_only)&&incomplete_outcome.poisoned());
    CHECK(!incomplete_outcome.claim_reward(*outcome_receipt,outcome_reward.scope,done,outcome_reward.bags));
    auto multi_output_reward=rewarded;multi_output_reward.definition=multi_output_finish;multi_output_reward.definition.reward=rewarded.definition.reward;
    CHECK(tq::valid(multi_output_reward));tq::Gate multi_output_gate;
    auto multi_output_offer=multi_output_gate.publish(multi_output_reward,now);CHECK(multi_output_offer);
    auto multi_output_receipt=multi_output_gate.take(multi_output_offer->token,multi_output_reward,now);CHECK(multi_output_receipt&&multi_output_gate.prepare_progress(*multi_output_receipt,outcome_before));
    CHECK(!multi_output_gate.claim_reward(*multi_output_receipt,multi_output_reward.scope,done,multi_output_reward.bags));
    CHECK(multi_output_gate.confirm_progress(*multi_output_receipt,multi_output_reward.scope,done,multi_output_reward.bags,multi_output_after));
    CHECK(multi_output_gate.claim_reward(*multi_output_receipt,multi_output_reward.scope,done,multi_output_reward.bags));
    CHECK(!multi_output_gate.claim_reward(*multi_output_receipt,multi_output_reward.scope,done,multi_output_reward.bags));
    CHECK(multi_output_gate.finish(*multi_output_receipt,multi_output_reward.scope,done,*expected)&&!multi_output_gate.take(multi_output_offer->token,multi_output_reward,now));
    tq::Gate partial_output_gate;multi_output_offer=partial_output_gate.publish(multi_output_reward,now);CHECK(multi_output_offer);
    multi_output_receipt=partial_output_gate.take(multi_output_offer->token,multi_output_reward,now);CHECK(multi_output_receipt&&partial_output_gate.prepare_progress(*multi_output_receipt,outcome_before));
    CHECK(!partial_output_gate.confirm_progress(*multi_output_receipt,multi_output_reward.scope,done,multi_output_reward.bags,partial_output)&&partial_output_gate.poisoned());
    CHECK(!partial_output_gate.claim_reward(*multi_output_receipt,multi_output_reward.scope,done,multi_output_reward.bags));
    // Actual failure emits the original ordered failure list only, no
    // reward. A multi-give success plus multi-output can still pay one
    // native currency receipt after all original flags were observed.
    const tq::Snapshot multi_failure_visit{scope,multi_output_fail,granted(),bags};tq::Gate multi_failure_gate;
    auto multi_failure_offer=multi_failure_gate.publish(multi_failure_visit,now);CHECK(multi_failure_offer);
    auto multi_failure_receipt=multi_failure_gate.take(multi_failure_offer->token,multi_failure_visit,now);CHECK(multi_failure_receipt&&multi_failure_gate.prepare_progress(*multi_failure_receipt,outcome_before));
    CHECK(multi_failure_gate.confirm_progress(*multi_failure_receipt,scope,cancelled,bags,multi_output_failed));
    CHECK(!multi_failure_gate.claim_reward(*multi_failure_receipt,scope,cancelled,bags)&&multi_failure_gate.finish(*multi_failure_receipt,scope,cancelled,bags));
    auto grouped_multi_reward=rewarded;grouped_multi_reward.definition=grouped_multi_output;grouped_multi_reward.definition.reward=rewarded.definition.reward;
    CHECK(tq::valid(grouped_multi_reward));tq::Gate grouped_multi_gate;
    auto grouped_multi_offer=grouped_multi_gate.publish(grouped_multi_reward,now);CHECK(grouped_multi_offer);
    auto grouped_multi_receipt=grouped_multi_gate.take(grouped_multi_offer->token,grouped_multi_reward,now);CHECK(grouped_multi_receipt&&grouped_multi_gate.prepare_progress(*grouped_multi_receipt,group_before));
    CHECK(!grouped_multi_gate.claim_reward(*grouped_multi_receipt,grouped_multi_reward.scope,done,grouped_multi_reward.bags));
    CHECK(grouped_multi_gate.confirm_progress(*grouped_multi_receipt,grouped_multi_reward.scope,done,grouped_multi_reward.bags,grouped_multi_after));
    CHECK(grouped_multi_gate.claim_reward(*grouped_multi_receipt,grouped_multi_reward.scope,done,grouped_multi_reward.bags)&&!grouped_multi_gate.claim_reward(*grouped_multi_receipt,grouped_multi_reward.scope,done,grouped_multi_reward.bags));
    CHECK(grouped_multi_gate.finish(*grouped_multi_receipt,grouped_multi_reward.scope,done,*expected));
    // Preserved old completed/failed runs cannot produce another payout.
    auto repeat_reward=rewarded;repeat_reward.journal=repeat_before;
    tq::Gate repeated;auto repeated_offer=repeated.publish(repeat_reward,now);CHECK(repeated_offer);
    auto previous_instance=repeat_reward;previous_instance.definition.root=past_done;
    CHECK(!repeated.take(repeated_offer->token,previous_instance,now));
    repeated_offer=repeated.publish(repeat_reward,now);CHECK(repeated_offer);
    auto repeated_receipt=repeated.take(repeated_offer->token,repeat_reward,now);CHECK(repeated_receipt);
    CHECK(!repeated.claim_reward(*repeated_receipt,repeat_reward.scope,repeat_before,repeat_reward.bags));
    CHECK(!repeated.claim_reward(*repeated_receipt,repeat_reward.scope,old_changed,repeat_reward.bags));
    const auto repeat_credit=repeated.claim_reward(*repeated_receipt,repeat_reward.scope,repeat_after,repeat_reward.bags);
    CHECK(repeat_credit&&repeat_credit->amount==500&&!repeated.claim_reward(*repeated_receipt,repeat_reward.scope,repeat_after,repeat_reward.bags));
    CHECK(repeated.finish(*repeated_receipt,repeat_reward.scope,repeat_after,*expected));
    repeat_reward.journal=repeat_after;CHECK(!repeated.publish(repeat_reward,now));

    // The exact script-only info call and its one same-callback credit use
    // the existing actual canonical task proof and real personal wallet.
    auto script_credit=rewarded;script_credit.definition.info_action=tq::InfoAction{rewarded.definition.reward->action,rewarded.definition.give_info,false};
    CHECK(tq::valid(script_credit)&&tq::projected_bags(script_credit.definition,script_credit.scope,script_credit.bags)==expected);
    auto incorrect_action=script_credit;incorrect_action.definition.info_action->action="other_script";CHECK(!tq::valid(incorrect_action));
    incorrect_action=script_credit;incorrect_action.definition.info_action->info="other_flag";CHECK(!tq::valid(incorrect_action));
    incorrect_action=script_credit;incorrect_action.definition.info_action->returned=true;CHECK(!tq::valid(incorrect_action));
    incorrect_action=script_credit;incorrect_action.definition.reward->to_contact=true;CHECK(!tq::valid(incorrect_action));
    incorrect_action=script_credit;incorrect_action.definition=grant;incorrect_action.definition.info_action=tq::InfoAction{"rewarded_script",grant.give_info,false};
    incorrect_action.definition.reward=tq::MintReward{"rewarded_script",500};incorrect_action.journal=before();CHECK(!tq::valid(incorrect_action));
    tq::Gate script_gate;auto script_offer=script_gate.publish(script_credit,now);CHECK(script_offer);
    auto script_receipt=script_gate.take(script_offer->token,script_credit,now);CHECK(script_receipt);
    CHECK(!script_gate.claim_reward(*script_receipt,script_credit.scope,granted(),script_credit.bags));
    CHECK(script_gate.claim_reward(*script_receipt,script_credit.scope,done,script_credit.bags));
    CHECK(!script_gate.claim_reward(*script_receipt,script_credit.scope,done,script_credit.bags));
    CHECK(script_gate.finish(*script_receipt,script_credit.scope,done,*expected)&&!script_gate.poisoned());
    script_credit.journal=done;CHECK(!script_gate.publish(script_credit,now)&&!script_gate.take(script_offer->token,script_credit,now));
    rewarded.journal=done;CHECK(!reward_gate.publish(rewarded,now)); // completed story root irrevocably removes offer
    // Actual source is a conserved NPC-to-member transfer, NOT minted
    // currency. Both native balances and the exact contact birth must agree.
    auto transfer=turn;transfer.scope=rewarded.scope;transfer.bags=rewarded.bags;
    transfer.definition.reward=tq::MintReward{"stock.pay",500,true};
    CHECK(!tq::valid(transfer)); // missing NPC source: zero is not proof
    int entity_cookie=0;transfer.bags.counterparty=tq::NpcBalance{transfer.scope.npc,transfer.scope.story,transfer.scope.agent,transfer.scope.contact,&entity_cookie,600};
    CHECK(tq::valid(transfer));
    const auto paid=tq::projected_bags(transfer.definition,transfer.scope,transfer.bags);
    CHECK(paid&&paid->guest.money==700&&paid->counterparty->money==100&&paid->host==bags.host);
    auto group_transfer=transfer;group_transfer.definition=group_finish;group_transfer.definition.reward=transfer.definition.reward;
    CHECK(tq::valid(group_transfer)&&tq::projected_bags(group_transfer.definition,group_transfer.scope,group_transfer.bags)==paid);
    tq::Gate group_transfer_gate;const auto group_transfer_offer=group_transfer_gate.publish(group_transfer,now);CHECK(group_transfer_offer);
    const auto group_transfer_receipt=group_transfer_gate.take(group_transfer_offer->token,group_transfer,now);CHECK(group_transfer_receipt);
    CHECK(!group_transfer_gate.claim_reward(*group_transfer_receipt,group_transfer.scope,done,group_transfer.bags));
    CHECK(group_transfer_gate.prepare_progress(*group_transfer_receipt,group_before)&&group_transfer_gate.confirm_progress(*group_transfer_receipt,group_transfer.scope,done,group_transfer.bags,group_after));
    CHECK(group_transfer_gate.claim_reward(*group_transfer_receipt,group_transfer.scope,done,group_transfer.bags));
    CHECK(group_transfer_gate.finish(*group_transfer_receipt,group_transfer.scope,done,*paid)&&!group_transfer_gate.claim_reward(*group_transfer_receipt,group_transfer.scope,done,group_transfer.bags));
    auto insufficient_group=group_transfer;insufficient_group.bags.counterparty->money=499;CHECK(!tq::valid(insufficient_group));
    auto active_transfer=transfer;active_transfer.bags.guest=equipped;
    const auto active_paid=tq::projected_bags(active_transfer.definition,active_transfer.scope,active_transfer.bags);
    CHECK(active_paid&&active_paid->guest.custody->hand==1&&active_paid->guest.custody->items==equipped.custody->items&&
          active_paid->guest.items==equipped.items&&active_paid->guest.money==700&&active_paid->counterparty->money==100);

    auto poor=transfer;poor.bags.counterparty->money=499;CHECK(!tq::valid(poor));
    auto wrong_npc=transfer;wrong_npc.bags.counterparty->native_id++;CHECK(!tq::valid(wrong_npc));
    tq::Gate transfer_gate;auto pay_offer=transfer_gate.publish(transfer,now);CHECK(pay_offer);
    auto pay_receipt=transfer_gate.take(pay_offer->token,transfer,now);CHECK(pay_receipt);
    CHECK(!transfer_gate.claim_reward(*pay_receipt,transfer.scope,done,poor.bags));
    const auto pay=transfer_gate.claim_reward(*pay_receipt,transfer.scope,done,transfer.bags);CHECK(pay&&pay->from_contact);
    auto forged=*paid;forged.counterparty->money=600;
    CHECK(!transfer_gate.finish(*pay_receipt,transfer.scope,done,forged)&&transfer_gate.poisoned()); // no fabricated minted fallback
    tq::Gate exact_transfer;pay_offer=exact_transfer.publish(transfer,now);CHECK(pay_offer);
    pay_receipt=exact_transfer.take(pay_offer->token,transfer,now);CHECK(pay_receipt&&exact_transfer.claim_reward(*pay_receipt,transfer.scope,done,transfer.bags));
    CHECK(exact_transfer.finish(*pay_receipt,transfer.scope,done,*paid)&&!exact_transfer.claim_reward(*pay_receipt,transfer.scope,done,transfer.bags));
    // Direct script-only info then finite NPC money has precisely the same
    // native source/destination proof; insufficient balance is no-effect.
    auto script_pay=transfer;script_pay.definition.info_action=tq::InfoAction{transfer.definition.reward->action,transfer.definition.give_info,false};
    CHECK(tq::valid(script_pay));
    auto script_poor=script_pay;script_poor.bags.counterparty->money=499;CHECK(!tq::valid(script_poor));
    tq::Gate script_transfer;auto script_pay_offer=script_transfer.publish(script_pay,now);CHECK(script_pay_offer);
    auto script_pay_receipt=script_transfer.take(script_pay_offer->token,script_pay,now);CHECK(script_pay_receipt);
    CHECK(!script_transfer.claim_reward(*script_pay_receipt,script_pay.scope,granted(),script_pay.bags));
    const auto script_paid=script_transfer.claim_reward(*script_pay_receipt,script_pay.scope,done,script_pay.bags);
    CHECK(script_paid&&script_paid->from_contact&&!script_transfer.claim_reward(*script_pay_receipt,script_pay.scope,done,script_pay.bags));
    CHECK(script_transfer.finish(*script_pay_receipt,script_pay.scope,done,*paid)&&!script_transfer.poisoned());
    // Original member→NPC payment is a different direction, conserved
    // and never substituted for item debit or a minted quest reward.
    auto purchase=transfer;purchase.definition=grant;purchase.journal=before();
    purchase.definition.reward=tq::MintReward{"stock.buy_quest",100,false,true};
    const auto paid_grant=tq::projected_bags(purchase.definition,purchase.scope,purchase.bags);
    CHECK(tq::valid(purchase)&&paid_grant&&paid_grant->guest.money==100&&paid_grant->guest.custody->money==100&&paid_grant->counterparty->money==700);
    auto cannot_pay=purchase;cannot_pay.bags.guest.money=99;cannot_pay.bags.guest.custody->money=99;CHECK(!tq::valid(cannot_pay));
    cannot_pay=purchase;cannot_pay.bags.counterparty->money=UINT32_MAX-99;CHECK(!tq::valid(cannot_pay));
    cannot_pay=purchase;cannot_pay.definition.reward->from_contact=true;CHECK(!tq::valid(cannot_pay));
    cannot_pay=purchase;cannot_pay.bags.counterparty.reset();CHECK(!tq::valid(cannot_pay));
    tq::Gate payment;auto cost_offer=payment.publish(purchase,now);CHECK(cost_offer);
    auto cost_receipt=payment.take(cost_offer->token,purchase,now);CHECK(cost_receipt);
    CHECK(!payment.claim_reward(*cost_receipt,purchase.scope,before(),purchase.bags)); // no canonical task
    auto cost=payment.claim_reward(*cost_receipt,purchase.scope,granted(),purchase.bags);CHECK(cost&&cost->to_contact&&!cost->from_contact);
    CHECK(payment.finish(*cost_receipt,purchase.scope,granted(),*paid_grant)&&!payment.claim_reward(*cost_receipt,purchase.scope,granted(),purchase.bags));
    // Original action-only flag followed by a finite fee, including a
    // non-legacy literal amount. The canonical grant and both exact native
    // balances must settle once; no host money or payment before task grant.
    auto script_purchase=purchase;script_purchase.definition.info_action=tq::InfoAction{purchase.definition.reward->action,purchase.definition.give_info,false};
    script_purchase.definition.reward->amount=137;
    const auto script_cost=tq::projected_bags(script_purchase.definition,script_purchase.scope,script_purchase.bags);
    CHECK(tq::valid(script_purchase)&&script_cost&&script_cost->guest.money==63&&script_cost->counterparty->money==737);
    auto bad_script_purchase=script_purchase;bad_script_purchase.bags.guest.money=136;bad_script_purchase.bags.guest.custody->money=136;CHECK(!tq::valid(bad_script_purchase));
    bad_script_purchase=script_purchase;bad_script_purchase.bags.counterparty.reset();CHECK(!tq::valid(bad_script_purchase));
    bad_script_purchase=script_purchase;bad_script_purchase.definition.reward->amount=20001;CHECK(!tq::valid(bad_script_purchase));
    bad_script_purchase=script_purchase;bad_script_purchase.definition.info_action->returned=true;CHECK(!tq::valid(bad_script_purchase));
    tq::Gate script_payment;auto script_cost_offer=script_payment.publish(script_purchase,now);CHECK(script_cost_offer);
    auto script_cost_receipt=script_payment.take(script_cost_offer->token,script_purchase,now);CHECK(script_cost_receipt);
    CHECK(!script_payment.claim_reward(*script_cost_receipt,script_purchase.scope,before(),script_purchase.bags));
    const auto exact_script_cost=script_payment.claim_reward(*script_cost_receipt,script_purchase.scope,granted(),script_purchase.bags);
    CHECK(exact_script_cost&&exact_script_cost->amount==137&&exact_script_cost->to_contact&&!exact_script_cost->from_contact);
    CHECK(!script_payment.claim_reward(*script_cost_receipt,script_purchase.scope,granted(),script_purchase.bags));
    CHECK(script_payment.finish(*script_cost_receipt,script_purchase.scope,granted(),*script_cost)&&!script_payment.poisoned());
    script_purchase.journal=granted();CHECK(!script_payment.publish(script_purchase,now));
    auto purchase_finish=transfer;purchase_finish.definition.reward=purchase.definition.reward;
    const auto paid_finish=tq::projected_bags(purchase_finish.definition,purchase_finish.scope,purchase_finish.bags);CHECK(paid_finish&&paid_finish->guest.money==100);
    tq::Gate turn_in_cost;cost_offer=turn_in_cost.publish(purchase_finish,now);CHECK(cost_offer);
    auto swapped=purchase_finish;swapped.definition.reward->to_contact=false;swapped.definition.reward->from_contact=true;
    CHECK(!turn_in_cost.take(cost_offer->token,swapped,now)); // rebound callback direction never reuses prior offer
    // Exact original single-medkit transfer to an ordinary NPC. The
    // portable controller consumes the real native-owner child witness once;
    // a debited bag on its own cannot advance the canonical task.
    namespace lifecycle=native_guest_lifecycle;namespace debit=managed_supply::debit;
    lifecycle::Gate items;int server_cookie{},base_cookie{},level_cookie{},host_cookie{},story_cookie{},item_entity{},item_object{},npc_entity{};
    lifetime::Owner book_life,client_life,row_life,bag_life,item_life,wrong_birth;
    CHECK(items.install({&server_cookie,&base_cookie,&level_cookie,&host_cookie,&story_cookie,0},book_life.mark(),&actor_object,[](void*,lifecycle::Boundary){return false;}));
    const auto candidate=items.track_candidate(book_life.mark(),&native_owner,client_life.mark());CHECK(candidate);
    const auto native_row=items.track_row(book_life.mark(),*candidate,scope.actor,&actor_object,row_life.mark());CHECK(native_row);
    const auto child=items.track_child(book_life.mark(),*native_row,21,&item_entity,item_life.mark());CHECK(child);
    auto for_item=s;for_item.scope=rewarded.scope;
    for_item.bags.guest.custody=personal::State{};for_item.bags.guest.custody->money=for_item.bags.guest.money;
    for_item.bags.guest.custody->items={{3,personal::Kind::medkit,1,1000,0}};
    for_item.bags.guest.items={{21,&item_object,1.f}};
    const auto before_item=*for_item.bags.guest.custody;
    const auto after_item=debit::project(before_item,personal::Kind::medkit,1);CHECK(after_item);
    debit::Plan plan{personal::Kind::medkit,1,before_item,*after_item,{{3,21,&item_object,&item_entity,item_life.mark(),*child}},bag_life.mark()};
    for_item.definition.item_payment=tq::ItemPayment{"original_item_payment",plan,&npc_entity};
    // A native slot-aware ordinary supply debit projection is not yet a
    // proved original NPC handoff with an active gun. Deny this entire recipe
    // before claiming a token, even with one unambiguous exact unit.
    auto active_handoff=for_item;active_handoff.bags.guest.custody->hand=1;
    active_handoff.bags.guest.custody->items.insert(active_handoff.bags.guest.custody->items.begin(),{1,personal::Kind::pm,1,730,6});
    active_handoff.bags.guest.items.insert(active_handoff.bags.guest.items.begin(),{20,&passive_pm,.73f});
    auto active_plan=plan;active_plan.before=*active_handoff.bags.guest.custody;
    const auto active_after=debit::project(active_plan.before,personal::Kind::medkit,1);CHECK(active_after&&active_after->hand==1);
    active_plan.after=*active_after;CHECK(debit::valid(active_plan)&&!tq::unique_handoff_supply(active_plan.before,personal::Kind::medkit));
    active_handoff.definition.item_payment=tq::ItemPayment{"original_item_payment",active_plan,&npc_entity};
    CHECK(tq::verified_supply_bag(active_handoff.bags.guest)&&!tq::valid(active_handoff)&&!tq::projected_bags(active_handoff.definition,active_handoff.scope,active_handoff.bags));
    tq::Gate forbidden_handoff;CHECK(!forbidden_handoff.publish(active_handoff,now));

    CHECK(tq::valid(for_item));
    auto settled=tq::projected_bags(for_item.definition,for_item.scope,for_item.bags);CHECK(settled&&settled->guest.items.empty());
    settled->guest.modify_frame++;settled->guest.custody->health=997;
    tq::Delivery delivered{21,for_item.scope.npc,&item_entity,for_item.scope.contact,&npc_entity,item_life.mark(),bag_life.mark(),7};
    CHECK(!tq::matches_delivery(*active_handoff.definition.item_payment,active_handoff.scope,delivered));
    auto wrong_delivery=delivered;wrong_delivery.npc_entity=&story_cookie;
    auto wrong_unit=delivered;wrong_unit.birth=wrong_birth.mark();
    auto wrong_money=*settled;++wrong_money.guest.money;wrong_money.guest.custody->money=wrong_money.guest.money;
    tq::Gate unsafe;auto handoff_offer=unsafe.publish(for_item,now);CHECK(handoff_offer);
    auto handoff_receipt=unsafe.take(handoff_offer->token,for_item,now);CHECK(handoff_receipt&&unsafe.begin_handoff(*handoff_receipt,for_item,now));
    CHECK(!unsafe.finish(*handoff_receipt,for_item.scope,granted(),*settled)&&unsafe.poisoned()); // no NPC receipt
    tq::Gate exact_handoff;handoff_offer=exact_handoff.publish(for_item,now);CHECK(handoff_offer);
    handoff_receipt=exact_handoff.take(handoff_offer->token,for_item,now);CHECK(handoff_receipt);
    CHECK(exact_handoff.begin_handoff(*handoff_receipt,for_item,now)&&!exact_handoff.begin_handoff(*handoff_receipt,for_item,now));
    exact_handoff.deny_unstarted(*handoff_receipt);CHECK(!exact_handoff.publish(for_item,now)); // irreversible stage cannot be abandoned by normal deny
    CHECK(!exact_handoff.claim_handoff(*handoff_receipt,for_item.scope,before(),for_item.bags,delivered,now)); // no actual debit
    CHECK(!exact_handoff.claim_handoff(*handoff_receipt,for_item.scope,granted(),*settled,delivered,now)); // canonical already changed
    CHECK(!exact_handoff.claim_handoff(*handoff_receipt,for_item.scope,before(),*settled,wrong_delivery,now));
    CHECK(!exact_handoff.claim_handoff(*handoff_receipt,for_item.scope,before(),*settled,wrong_unit,now));
    CHECK(!exact_handoff.claim_handoff(*handoff_receipt,for_item.scope,before(),wrong_money,delivered,now));
    CHECK(!exact_handoff.claim_handoff(*handoff_receipt,for_item.scope,before(),*settled,delivered,now+tq::handoff_timeout));
    CHECK(exact_handoff.claim_handoff(*handoff_receipt,for_item.scope,before(),*settled,delivered,now+std::chrono::seconds(2)));
    CHECK(exact_handoff.handoff_ready(*handoff_receipt)&&!exact_handoff.claim_handoff(*handoff_receipt,for_item.scope,before(),*settled,delivered,now));
    CHECK(exact_handoff.finish(*handoff_receipt,for_item.scope,granted(),*settled)&&!exact_handoff.handoff_ready(*handoff_receipt));
    CHECK(!exact_handoff.finish(*handoff_receipt,for_item.scope,granted(),*settled)); // one canonical transition, no duplicate
    // One original medkit handoff followed by finite same-NPC money reward
    // is a single terminal quest, not an item-delete and a synthetic mint.
    auto compound=for_item;compound.definition=finish;compound.journal=granted();
    compound.definition.item_payment=for_item.definition.item_payment;
    compound.definition.reward=tq::MintReward{compound.definition.item_payment->action,500,true};
    compound.bags.counterparty=tq::NpcBalance{compound.scope.npc,compound.scope.story,compound.scope.agent,compound.scope.contact,&npc_entity,600};
    // The real member condition owner advances while actual stock A-Life
    // promotes and the destination NPC takes this exact inventory item.
    auto& observed_before=*compound.bags.guest.custody;
    observed_before.wounds=managed_wound::Snapshot{};
    observed_before.metabolism=managed_metabolism::capture(.9f,.01f,.75f,.9f);
    observed_before.psy_health_bits=managed_metabolism::capture_psy(.8f);
    auto& compound_plan=compound.definition.item_payment->plan;
    compound_plan.before=observed_before;
    const auto compound_debit=debit::project(compound_plan.before,compound_plan.kind,1);CHECK(compound_debit);
    compound_plan.after=*compound_debit;CHECK(tq::valid(compound));
    auto read_only=compound.bags;read_only.guest.read_only_custody=true;
    CHECK(tq::valid(read_only,compound.scope)&&!tq::projected_item_delivery(compound.definition,compound.scope,read_only));
    CHECK(!tq::projected_reward(*compound.definition.reward,compound.scope,read_only));
    CHECK(!tq::same_visit_bags(read_only,compound.bags,compound.scope));
    auto wallet_only=read_only;wallet_only.guest.wallet_settlement=true;
    CHECK(tq::valid(wallet_only,compound.scope)&&!tq::same_visit_bags(read_only,wallet_only,compound.scope));
    CHECK(!tq::projected_item_delivery(compound.definition,compound.scope,wallet_only));
    CHECK(!tq::projected_bags(compound.definition,compound.scope,wallet_only)); // no combined item+money shortcut
    const auto wallet_credit=tq::projected_reward(*compound.definition.reward,compound.scope,wallet_only);
    CHECK(wallet_credit&&wallet_credit->guest.money==700&&wallet_credit->guest.custody->money==700&&
          wallet_credit->counterparty->money==100&&wallet_credit->guest.items==wallet_only.guest.items&&
          wallet_credit->guest.custody->items==wallet_only.guest.custody->items&&wallet_credit->host==wallet_only.host);
    auto mint_only=*compound.definition.reward;mint_only.from_contact=false;
    const auto wallet_mint=tq::projected_reward(mint_only,compound.scope,wallet_only);
    CHECK(wallet_mint&&wallet_mint->guest.money==700&&wallet_mint->counterparty==wallet_only.counterparty);
    auto wallet_cost=mint_only;wallet_cost.to_contact=true;wallet_cost.amount=100;
    const auto wallet_payment=tq::projected_reward(wallet_cost,compound.scope,wallet_only);
    CHECK(wallet_payment&&wallet_payment->guest.money==100&&wallet_payment->counterparty->money==700);
    wallet_cost.amount=201;CHECK(!tq::projected_reward(wallet_cost,compound.scope,wallet_only));
    auto stale_wallet=wallet_only;stale_wallet.counterparty->money=499;
    CHECK(!tq::projected_reward(*compound.definition.reward,compound.scope,stale_wallet));
    auto malformed_wallet=wallet_only;malformed_wallet.guest.read_only_custody=false;
    CHECK(!tq::valid(malformed_wallet,compound.scope)); // no wallet proof borrowed from legacy lane
    auto wallet_quest=compound;wallet_quest.definition.item_payment.reset();wallet_quest.bags=wallet_only;
    CHECK(tq::valid(wallet_quest));
    tq::Gate wallet_gate;const auto wallet_offer=wallet_gate.publish(wallet_quest,now);
    CHECK(wallet_offer);const auto one_wallet=wallet_gate.take(wallet_offer->token,wallet_quest,now);CHECK(one_wallet);
    CHECK(wallet_gate.claim_reward(*one_wallet,wallet_quest.scope,done,wallet_only));
    CHECK(!wallet_gate.claim_reward(*one_wallet,wallet_quest.scope,done,wallet_only));
    CHECK(wallet_gate.finish(*one_wallet,wallet_quest.scope,done,*wallet_credit));
    CHECK(!wallet_gate.finish(*one_wallet,wallet_quest.scope,done,*wallet_credit));
    // The distinct actual deferred provider may project the original one
    // exact unit only. Its value tag cannot replace the stock receiver
    // receipt or claim a reward before that exact delivery+canonical state.
    auto remote_delivery=compound;remote_delivery.bags=wallet_only;remote_delivery.bags.guest.handoff_settlement=true;
    CHECK(tq::valid(remote_delivery)&&!tq::same_visit_bags(wallet_only,remote_delivery.bags,remote_delivery.scope));
    const auto remote_after_item=tq::projected_item_delivery(remote_delivery.definition,remote_delivery.scope,remote_delivery.bags);
    const auto remote_after_paid=tq::projected_bags(remote_delivery.definition,remote_delivery.scope,remote_delivery.bags);
    CHECK(remote_after_item&&remote_after_paid&&remote_after_item->guest.items.empty()&&remote_after_item->guest.money==200&&remote_after_paid->guest.money==700);
    tq::Gate native_remote;const auto remote_offer=native_remote.publish(remote_delivery,now);CHECK(remote_offer);
    const auto remote_claim=native_remote.take(remote_offer->token,remote_delivery,now);CHECK(remote_claim);
    CHECK(native_remote.begin_handoff(*remote_claim,remote_delivery,now));
    CHECK(!native_remote.claim_reward(*remote_claim,remote_delivery.scope,done,remote_delivery.bags));
    CHECK(!native_remote.claim_handoff(*remote_claim,remote_delivery.scope,granted(),*remote_after_item,wrong_unit,now));
    CHECK(native_remote.claim_handoff(*remote_claim,remote_delivery.scope,granted(),*remote_after_item,delivered,now));
    CHECK(!native_remote.claim_handoff(*remote_claim,remote_delivery.scope,granted(),*remote_after_item,delivered,now));
    CHECK(native_remote.claim_reward(*remote_claim,remote_delivery.scope,done,*remote_after_item));
    CHECK(!native_remote.claim_reward(*remote_claim,remote_delivery.scope,done,*remote_after_item));
    CHECK(native_remote.finish(*remote_claim,remote_delivery.scope,done,*remote_after_paid));
    CHECK(!native_remote.finish(*remote_claim,remote_delivery.scope,done,*remote_after_paid));




    // A displayed original handoff definition may be re-read after native
    // health/condition evolution; the actual one-shot plan remains fresh
    // and exact. No unit identity, source or amount is allowed to change.
    auto later_visit=compound;auto& later_visit_state=*later_visit.bags.guest.custody;
    later_visit_state.health=985;later_visit_state.metabolism=managed_metabolism::capture(.89f,.02f,.7f,.9f);
    later_visit_state.psy_health_bits=managed_metabolism::capture_psy(.79f);
    auto& later_visit_plan=later_visit.definition.item_payment->plan;
    later_visit_plan.before=later_visit_state;
    const auto later_visit_debit=debit::project(later_visit_plan.before,later_visit_plan.kind,1);CHECK(later_visit_debit);
    later_visit_plan.after=*later_visit_debit;
    CHECK(tq::valid(later_visit)&&tq::same_visit_definition(compound.definition,later_visit.definition));
    CHECK(tq::same_visit_bags(compound.bags,later_visit.bags,compound.scope)&&!tq::same_snapshot(compound,later_visit));
    auto different_visit=later_visit;different_visit.definition.item_payment->plan.units.front().birth=wrong_birth.mark();
    CHECK(tq::valid(different_visit)&&!tq::same_visit_definition(compound.definition,different_visit.definition));
    different_visit=later_visit;++different_visit.definition.reward->amount;
    CHECK(tq::valid(different_visit)&&!tq::same_visit_definition(compound.definition,different_visit.definition));
    const auto compound_project=tq::projected_bags(compound.definition,compound.scope,compound.bags);
    auto delivered_only=tq::projected_item_delivery(compound.definition,compound.scope,compound.bags);
    CHECK(compound_project&&delivered_only&&delivered_only->guest.items.empty()&&delivered_only->guest.money==200&&delivered_only->counterparty->money==600);
    CHECK(compound_project->guest.items.empty()&&compound_project->guest.money==700&&compound_project->guest.custody->money==700&&compound_project->counterparty->money==100);
    delivered_only->guest.modify_frame++;delivered_only->guest.custody->health=997;
    managed_wound::Row during_delivery{};during_delivery.bone=2;during_delivery.size_bits[7]=managed_wound::bits(.001f);
    delivered_only->guest.custody->wounds=managed_wound::Snapshot{{during_delivery},true};
    delivered_only->guest.custody->metabolism=managed_metabolism::capture(.88f,.03f,.65f,.9f);
    delivered_only->guest.custody->psy_health_bits=managed_metabolism::capture_psy(.7f);
    CHECK(tq::delivered_bags(compound.definition,compound.scope,compound.bags,*delivered_only));
    auto lost_condition=*delivered_only;lost_condition.guest.custody->psy_health_bits.reset();
    CHECK(tq::valid(lost_condition,compound.scope)&&!tq::delivered_bags(compound.definition,compound.scope,compound.bags,lost_condition));
    auto changed_asset=*delivered_only;
    changed_asset.guest.custody->items={{4,personal::Kind::bread,1,1000,0}};
    changed_asset.guest.items={{22,&item_object,1.f}};
    CHECK(tq::valid(changed_asset,compound.scope)&&!tq::delivered_bags(compound.definition,compound.scope,compound.bags,changed_asset));
    const auto final_paid=tq::projected_reward(*compound.definition.reward,compound.scope,*delivered_only);
    CHECK(final_paid&&final_paid->guest.custody->health==997&&final_paid->guest.modify_frame==delivered_only->guest.modify_frame&&final_paid->host==compound.bags.host);
    auto wrong_payee=compound;wrong_payee.bags.counterparty->entity=&story_cookie;CHECK(!tq::valid(wrong_payee));
    auto insufficient_reward=compound;insufficient_reward.bags.counterparty->money=499;CHECK(!tq::valid(insufficient_reward));
    auto wrong_recipe=compound;wrong_recipe.definition.reward->action="other_action";CHECK(!tq::valid(wrong_recipe));
    wrong_recipe=compound;wrong_recipe.definition.reward->from_contact=false;wrong_recipe.definition.reward->to_contact=true;CHECK(!tq::valid(wrong_recipe));
    auto mint_handoff=compound;mint_handoff.definition.reward->from_contact=false;mint_handoff.bags.counterparty.reset();
    const auto mint_handoff_final=tq::projected_bags(mint_handoff.definition,mint_handoff.scope,mint_handoff.bags);
    CHECK(tq::valid(mint_handoff)&&mint_handoff_final&&mint_handoff_final->guest.money==700&&mint_handoff_final->guest.items.empty());

    tq::Gate paid_handoff;auto combined_offer=paid_handoff.publish(compound,now);CHECK(combined_offer);
    auto combined_receipt=paid_handoff.take(combined_offer->token,compound,now);CHECK(combined_receipt);
    CHECK(!paid_handoff.claim_reward(*combined_receipt,compound.scope,done,compound.bags)); // real NPC delivery required before credit
    CHECK(paid_handoff.begin_handoff(*combined_receipt,compound,now));
    CHECK(!paid_handoff.claim_handoff(*combined_receipt,compound.scope,granted(),*final_paid,delivered,now)); // reward must not precede custody receipt
    CHECK(paid_handoff.claim_handoff(*combined_receipt,compound.scope,granted(),*delivered_only,delivered,now));
    CHECK(paid_handoff.handoff_snapshot(*combined_receipt)==delivered_only);
    CHECK(!paid_handoff.claim_reward(*combined_receipt,compound.scope,granted(),*delivered_only)); // no canonical completion yet
    CHECK(!paid_handoff.claim_reward(*combined_receipt,compound.scope,done,compound.bags)); // old bag cannot claim reward
    auto later_credit_bag=*delivered_only;later_credit_bag.guest.custody->health=996;
    CHECK(!paid_handoff.claim_reward(*combined_receipt,compound.scope,done,later_credit_bag)); // exact SAME-frame receipt still necessary
    const auto combined_pay=paid_handoff.claim_reward(*combined_receipt,compound.scope,done,*delivered_only);
    CHECK(combined_pay&&combined_pay->amount==500&&combined_pay->from_contact&&!paid_handoff.claim_reward(*combined_receipt,compound.scope,done,*delivered_only));
    CHECK(paid_handoff.finish(*combined_receipt,compound.scope,done,*final_paid)&&!paid_handoff.poisoned());
    CHECK(!paid_handoff.handoff_snapshot(*combined_receipt)&&!paid_handoff.finish(*combined_receipt,compound.scope,done,*final_paid));
    tq::Gate partial_handoff;combined_offer=partial_handoff.publish(compound,now);CHECK(combined_offer);
    combined_receipt=partial_handoff.take(combined_offer->token,compound,now);CHECK(combined_receipt&&partial_handoff.begin_handoff(*combined_receipt,compound,now));
    CHECK(partial_handoff.claim_handoff(*combined_receipt,compound.scope,granted(),*delivered_only,delivered,now));
    CHECK(partial_handoff.claim_reward(*combined_receipt,compound.scope,done,*delivered_only));
    auto false_credit=*final_paid;false_credit.counterparty->money=600; // guest minted instead of debiting actual NPC
    CHECK(!partial_handoff.finish(*combined_receipt,compound.scope,done,false_credit)&&partial_handoff.poisoned());

    // Actual original delivered medkit plus the native stock terminal
    // output list and optional one finite reward. No stock flag can be
    // prepared from the world-drop appearance, a mere debit, or an
    // unverified pending NPC take. The actual delivered bag becomes the
    // exact current custody witness before the original outputs/reward.
    auto handoff_outputs_paid=compound;
    handoff_outputs_paid.definition.signals=multi_output_finish.signals;
    handoff_outputs_paid.definition.outcome_source=multi_output_finish.outcome_source;
    handoff_outputs_paid.definition.outcome_additions=multi_output_finish.outcome_additions;
    const auto handoff_outputs_before=outcome_before;
    const auto handoff_outputs_final=multi_output_after;
    CHECK(tq::valid(handoff_outputs_paid)&&tq::info_receipt_required(handoff_outputs_paid.definition));
    tq::Gate handoff_outputs_gate;auto handoff_outputs_offer=handoff_outputs_gate.publish(handoff_outputs_paid,now);CHECK(handoff_outputs_offer);
    auto handoff_outputs_receipt=handoff_outputs_gate.take(handoff_outputs_offer->token,handoff_outputs_paid,now);CHECK(handoff_outputs_receipt);
    CHECK(!handoff_outputs_gate.prepare_progress(*handoff_outputs_receipt,handoff_outputs_before));
    CHECK(handoff_outputs_gate.begin_handoff(*handoff_outputs_receipt,handoff_outputs_paid,now));
    CHECK(!handoff_outputs_gate.prepare_progress(*handoff_outputs_receipt,handoff_outputs_before));
    CHECK(!handoff_outputs_gate.claim_handoff(*handoff_outputs_receipt,handoff_outputs_paid.scope,granted(),*delivered_only,wrong_delivery,now));
    CHECK(!handoff_outputs_gate.prepare_progress(*handoff_outputs_receipt,handoff_outputs_before));
    CHECK(handoff_outputs_gate.claim_handoff(*handoff_outputs_receipt,handoff_outputs_paid.scope,granted(),*delivered_only,delivered,now));
    CHECK(!handoff_outputs_gate.prepare_progress(*handoff_outputs_receipt,already_output));
    CHECK(handoff_outputs_gate.prepare_progress(*handoff_outputs_receipt,handoff_outputs_before));
    CHECK(!handoff_outputs_gate.claim_reward(*handoff_outputs_receipt,handoff_outputs_paid.scope,done,*delivered_only));
    CHECK(handoff_outputs_gate.confirm_progress(*handoff_outputs_receipt,handoff_outputs_paid.scope,done,*delivered_only,handoff_outputs_final));
    const auto output_handoff_reward=handoff_outputs_gate.claim_reward(*handoff_outputs_receipt,handoff_outputs_paid.scope,done,*delivered_only);
    CHECK(output_handoff_reward&&output_handoff_reward->from_contact&&output_handoff_reward->amount==500);
    CHECK(!handoff_outputs_gate.claim_reward(*handoff_outputs_receipt,handoff_outputs_paid.scope,done,*delivered_only));
    CHECK(handoff_outputs_gate.finish(*handoff_outputs_receipt,handoff_outputs_paid.scope,done,*final_paid)&&!handoff_outputs_gate.take(handoff_outputs_offer->token,handoff_outputs_paid,now));
    tq::Gate handoff_outputs_partial;handoff_outputs_offer=handoff_outputs_partial.publish(handoff_outputs_paid,now);CHECK(handoff_outputs_offer);
    handoff_outputs_receipt=handoff_outputs_partial.take(handoff_outputs_offer->token,handoff_outputs_paid,now);CHECK(handoff_outputs_receipt&&handoff_outputs_partial.begin_handoff(*handoff_outputs_receipt,handoff_outputs_paid,now));
    CHECK(handoff_outputs_partial.claim_handoff(*handoff_outputs_receipt,handoff_outputs_paid.scope,granted(),*delivered_only,delivered,now));
    CHECK(handoff_outputs_partial.prepare_progress(*handoff_outputs_receipt,handoff_outputs_before));
    CHECK(!handoff_outputs_partial.confirm_progress(*handoff_outputs_receipt,handoff_outputs_paid.scope,done,*delivered_only,partial_output)&&handoff_outputs_partial.poisoned());
    CHECK(!handoff_outputs_partial.claim_reward(*handoff_outputs_receipt,handoff_outputs_paid.scope,done,*delivered_only));
    tq::Gate handoff_outputs_wrong_bag;handoff_outputs_offer=handoff_outputs_wrong_bag.publish(handoff_outputs_paid,now);CHECK(handoff_outputs_offer);
    handoff_outputs_receipt=handoff_outputs_wrong_bag.take(handoff_outputs_offer->token,handoff_outputs_paid,now);CHECK(handoff_outputs_receipt&&handoff_outputs_wrong_bag.begin_handoff(*handoff_outputs_receipt,handoff_outputs_paid,now));
    CHECK(handoff_outputs_wrong_bag.claim_handoff(*handoff_outputs_receipt,handoff_outputs_paid.scope,granted(),*delivered_only,delivered,now));
    CHECK(handoff_outputs_wrong_bag.prepare_progress(*handoff_outputs_receipt,handoff_outputs_before));
    CHECK(!handoff_outputs_wrong_bag.confirm_progress(*handoff_outputs_receipt,handoff_outputs_paid.scope,done,handoff_outputs_paid.bags,handoff_outputs_final)&&handoff_outputs_wrong_bag.poisoned());
    auto handoff_outputs_unpaid=handoff_outputs_paid;handoff_outputs_unpaid.definition.reward.reset();
    CHECK(tq::valid(handoff_outputs_unpaid));tq::Gate handoff_no_credit;
    handoff_outputs_offer=handoff_no_credit.publish(handoff_outputs_unpaid,now);CHECK(handoff_outputs_offer);
    handoff_outputs_receipt=handoff_no_credit.take(handoff_outputs_offer->token,handoff_outputs_unpaid,now);CHECK(handoff_outputs_receipt&&handoff_no_credit.begin_handoff(*handoff_outputs_receipt,handoff_outputs_unpaid,now));
    CHECK(handoff_no_credit.claim_handoff(*handoff_outputs_receipt,handoff_outputs_unpaid.scope,granted(),*delivered_only,delivered,now));
    CHECK(handoff_no_credit.prepare_progress(*handoff_outputs_receipt,handoff_outputs_before));
    CHECK(handoff_no_credit.confirm_progress(*handoff_outputs_receipt,handoff_outputs_unpaid.scope,done,*delivered_only,handoff_outputs_final));
    CHECK(!handoff_no_credit.claim_reward(*handoff_outputs_receipt,handoff_outputs_unpaid.scope,done,*delivered_only)&&handoff_no_credit.finish(*handoff_outputs_receipt,handoff_outputs_unpaid.scope,done,*delivered_only));
    auto handoff_failed_outputs=handoff_outputs_unpaid;handoff_failed_outputs.definition=multi_output_fail;handoff_failed_outputs.definition.item_payment=handoff_outputs_unpaid.definition.item_payment;
    CHECK(!tq::valid(handoff_failed_outputs)); // no item debit for a failure branch

    // Actual original compound same-root turn-in: the exact terminal
    // member phrase supplies every missing AND flag, hands one real item
    // to the ordinary NPC, emits the selected original stock outputs and
    // may carry the existing one exact finite currency credit.
    namespace sd=stock_dialogue;
    auto group_handoff_paid=compound;group_handoff_paid.definition=grouped_multi_output;
    group_handoff_paid.definition.item_payment=compound.definition.item_payment;group_handoff_paid.definition.reward=compound.definition.reward;
    CHECK(tq::valid(group_handoff_paid)&&tq::info_receipt_required(group_handoff_paid.definition));
    const auto& group_handoff_d=group_handoff_paid.definition;
    const sd::Graph group_handoff_graph{group_handoff_d.dialogue,"",0,{}, {}, {},{
        {group_handoff_d.phrase,"Original turn in",group_handoff_d.label,group_handoff_d.have,group_handoff_d.lacks,{},group_handoff_d.give_info,{},false,
         group_handoff_d.item_payment->action,"",{"group_other"}}}};
    const sd::Frame group_handoff_frame{group_handoff_paid.scope,group_handoff_graph,group_handoff_paid.journal,group_handoff_paid.bags,{"0"},
        {{"0",group_handoff_d}}, {},"Guide",{{"world_ready",true},{"old_info",false}}};
    CHECK(sd::valid(group_handoff_frame));sd::Session group_handoff_session;
    auto group_handoff_choice=group_handoff_session.begin(group_handoff_frame,now);CHECK(group_handoff_choice);
    const auto group_handoff_step=group_handoff_session.choose(group_handoff_frame,group_handoff_choice->token,"0",now);
    CHECK(group_handoff_step&&group_handoff_step->quest&&tq::same_definition(*group_handoff_step->quest,group_handoff_d)&&!group_handoff_session.active());
    auto group_handoff_changed=group_handoff_frame;group_handoff_changed.graph.nodes.front().more_info={"different"};
    CHECK(!sd::valid(group_handoff_changed));
    group_handoff_changed=group_handoff_frame;group_handoff_changed.graph.nodes.front().action="unreviewed_transfer";CHECK(!sd::valid(group_handoff_changed));
    auto group_handoff_progress=group_handoff_paid;group_handoff_progress.definition.kind=tq::Kind::progress;
    group_handoff_progress.definition.completion.additional.push_back("later_required");group_handoff_progress.definition.reward.reset();
    group_handoff_progress.definition.outcome_source.reset();group_handoff_progress.definition.outcome_additions.clear();
    CHECK(tq::group_result(group_handoff_progress.definition)==tq::Kind::progress&&!tq::valid(group_handoff_progress)); // never pay or transfer for partial AND
    tq::Gate group_handoff_gate;auto group_handoff_offer=group_handoff_gate.publish(group_handoff_paid,now);CHECK(group_handoff_offer);
    auto group_handoff_receipt=group_handoff_gate.take(group_handoff_offer->token,group_handoff_paid,now);CHECK(group_handoff_receipt);
    CHECK(!group_handoff_gate.prepare_progress(*group_handoff_receipt,group_before));
    CHECK(group_handoff_gate.begin_handoff(*group_handoff_receipt,group_handoff_paid,now));
    CHECK(!group_handoff_gate.prepare_progress(*group_handoff_receipt,group_before));
    CHECK(!group_handoff_gate.claim_handoff(*group_handoff_receipt,group_handoff_paid.scope,granted(),*delivered_only,wrong_delivery,now));
    CHECK(group_handoff_gate.claim_handoff(*group_handoff_receipt,group_handoff_paid.scope,granted(),*delivered_only,delivered,now));
    CHECK(group_handoff_gate.prepare_progress(*group_handoff_receipt,group_before)&&!group_handoff_gate.claim_reward(*group_handoff_receipt,group_handoff_paid.scope,done,*delivered_only));
    CHECK(group_handoff_gate.confirm_progress(*group_handoff_receipt,group_handoff_paid.scope,done,*delivered_only,grouped_multi_after));
    const auto group_handoff_reward=group_handoff_gate.claim_reward(*group_handoff_receipt,group_handoff_paid.scope,done,*delivered_only);
    CHECK(group_handoff_reward&&group_handoff_reward->from_contact&&group_handoff_reward->amount==500);
    CHECK(!group_handoff_gate.claim_reward(*group_handoff_receipt,group_handoff_paid.scope,done,*delivered_only));
    CHECK(group_handoff_gate.finish(*group_handoff_receipt,group_handoff_paid.scope,done,*final_paid)&&!group_handoff_gate.take(group_handoff_offer->token,group_handoff_paid,now));
    tq::Gate group_handoff_partial;group_handoff_offer=group_handoff_partial.publish(group_handoff_paid,now);CHECK(group_handoff_offer);
    group_handoff_receipt=group_handoff_partial.take(group_handoff_offer->token,group_handoff_paid,now);CHECK(group_handoff_receipt&&group_handoff_partial.begin_handoff(*group_handoff_receipt,group_handoff_paid,now));
    CHECK(group_handoff_partial.claim_handoff(*group_handoff_receipt,group_handoff_paid.scope,granted(),*delivered_only,delivered,now));
    CHECK(group_handoff_partial.prepare_progress(*group_handoff_receipt,group_before));
    CHECK(!group_handoff_partial.confirm_progress(*group_handoff_receipt,group_handoff_paid.scope,done,*delivered_only,group_after)&&group_handoff_partial.poisoned()); // no fake outcome after only dialogue flags
    CHECK(!group_handoff_partial.claim_reward(*group_handoff_receipt,group_handoff_paid.scope,done,*delivered_only));
    auto group_handoff_no_credit=compound;group_handoff_no_credit.definition=group_finish;
    group_handoff_no_credit.definition.item_payment=compound.definition.item_payment;CHECK(tq::valid(group_handoff_no_credit)); // no stock output or wallet effect
    auto pure_handoff_frame=group_handoff_frame;pure_handoff_frame.effects.at("0")=group_handoff_no_credit.definition;
    CHECK(sd::valid(pure_handoff_frame));
    tq::Gate group_handoff_unpaid_gate;group_handoff_offer=group_handoff_unpaid_gate.publish(group_handoff_no_credit,now);CHECK(group_handoff_offer);
    group_handoff_receipt=group_handoff_unpaid_gate.take(group_handoff_offer->token,group_handoff_no_credit,now);CHECK(group_handoff_receipt&&group_handoff_unpaid_gate.begin_handoff(*group_handoff_receipt,group_handoff_no_credit,now));
    CHECK(group_handoff_unpaid_gate.claim_handoff(*group_handoff_receipt,group_handoff_no_credit.scope,granted(),*delivered_only,delivered,now));
    CHECK(group_handoff_unpaid_gate.prepare_progress(*group_handoff_receipt,group_before));
    CHECK(group_handoff_unpaid_gate.confirm_progress(*group_handoff_receipt,group_handoff_no_credit.scope,done,*delivered_only,group_after));
    CHECK(!group_handoff_unpaid_gate.claim_reward(*group_handoff_receipt,group_handoff_no_credit.scope,done,*delivered_only)&&group_handoff_unpaid_gate.finish(*group_handoff_receipt,group_handoff_no_credit.scope,done,*delivered_only));

    // The second reviewed kind has its own exact receipt; a medkit receipt
    // must not satisfy a bandage objective, even at the same native ID/birth.
    auto for_bandage=for_item;
    for_bandage.bags.guest.custody->items.front().kind=personal::Kind::bandage;
    auto bandage_plan=plan;bandage_plan.kind=personal::Kind::bandage;bandage_plan.before=*for_bandage.bags.guest.custody;
    const auto after_bandage=debit::project(bandage_plan.before,personal::Kind::bandage,1);CHECK(after_bandage);
    bandage_plan.after=*after_bandage;
    for_bandage.definition.item_payment=tq::ItemPayment{"original_bandage_payment",bandage_plan,&npc_entity};
    CHECK(tq::valid(for_bandage));
    auto bandage_settled=tq::projected_bags(for_bandage.definition,for_bandage.scope,for_bandage.bags);CHECK(bandage_settled);
    tq::Gate bandage;auto bandage_offer=bandage.publish(for_bandage,now);CHECK(bandage_offer);
    auto bandage_receipt=bandage.take(bandage_offer->token,for_bandage,now);CHECK(bandage_receipt&&bandage.begin_handoff(*bandage_receipt,for_bandage,now));
    CHECK(!bandage.claim_handoff(*bandage_receipt,for_bandage.scope,before(),*bandage_settled,delivered,now));
    auto bandage_delivery=delivered;bandage_delivery.kind=personal::Kind::bandage;
    CHECK(bandage.claim_handoff(*bandage_receipt,for_bandage.scope,before(),*bandage_settled,bandage_delivery,now));
    CHECK(bandage.finish(*bandage_receipt,for_bandage.scope,granted(),*bandage_settled));
    auto ambiguous_bandage=bandage_plan.before;ambiguous_bandage.items.front().count=2;
    CHECK(!tq::unique_handoff_supply(ambiguous_bandage,personal::Kind::bandage));
    for(const auto kind:{personal::Kind::antirad,personal::Kind::bread,personal::Kind::sausage,personal::Kind::tin}){
        auto food_state=for_item;
        food_state.bags.guest.custody->items.front().kind=kind;
        auto food_plan=plan;food_plan.kind=kind;food_plan.before=*food_state.bags.guest.custody;
        const auto after_food=debit::project(food_plan.before,kind,1);CHECK(after_food);
        food_plan.after=*after_food;
        food_state.definition.item_payment=tq::ItemPayment{"original_supply_payment",food_plan,&npc_entity};
        CHECK(tq::valid(food_state)&&tq::unique_handoff_supply(food_plan.before,kind));
        auto food_settled=tq::projected_bags(food_state.definition,food_state.scope,food_state.bags);CHECK(food_settled);
        tq::Gate food_gate;auto food_offer=food_gate.publish(food_state,now);CHECK(food_offer);
        auto food_receipt=food_gate.take(food_offer->token,food_state,now);
        CHECK(food_receipt&&food_gate.begin_handoff(*food_receipt,food_state,now));
        CHECK(!food_gate.claim_handoff(*food_receipt,food_state.scope,before(),*food_settled,delivered,now));
        auto food_delivery=delivered;food_delivery.kind=kind;
        CHECK(food_gate.claim_handoff(*food_receipt,food_state.scope,before(),*food_settled,food_delivery,now));
        CHECK(food_gate.finish(*food_receipt,food_state.scope,granted(),*food_settled));
        CHECK(!food_gate.finish(*food_receipt,food_state.scope,granted(),*food_settled));
        auto ambiguous_food=food_plan.before;ambiguous_food.items.front().count=2;
        CHECK(!tq::unique_handoff_supply(ambiguous_food,kind));

        // The same exact ordinary native item handoff can finish a real
        // existing task and produce one finite conserved reward, not a
        // credit for a mere debit or public item appearance.
        auto paid_food=compound;
        paid_food.bags.guest.custody->items.front().kind=kind;
        auto& paid_food_plan=paid_food.definition.item_payment->plan;
        paid_food_plan.kind=kind;paid_food_plan.before=*paid_food.bags.guest.custody;
        const auto paid_food_after=debit::project(paid_food_plan.before,kind,1);CHECK(paid_food_after);
        paid_food_plan.after=*paid_food_after;CHECK(tq::valid(paid_food));
        const auto delivered_food=tq::projected_item_delivery(paid_food.definition,paid_food.scope,paid_food.bags);
        const auto final_food=tq::projected_bags(paid_food.definition,paid_food.scope,paid_food.bags);
        CHECK(delivered_food&&final_food);
        tq::Gate paid_food_gate;const auto offer_food=paid_food_gate.publish(paid_food,now);CHECK(offer_food);
        const auto receipt_food=paid_food_gate.take(offer_food->token,paid_food,now);
        CHECK(receipt_food&&paid_food_gate.begin_handoff(*receipt_food,paid_food,now));
        CHECK(!paid_food_gate.claim_reward(*receipt_food,paid_food.scope,done,*delivered_food));
        CHECK(!paid_food_gate.claim_handoff(*receipt_food,paid_food.scope,granted(),*delivered_food,delivered,now));
        CHECK(paid_food_gate.claim_handoff(*receipt_food,paid_food.scope,granted(),*delivered_food,food_delivery,now));
        CHECK(!paid_food_gate.claim_reward(*receipt_food,paid_food.scope,granted(),*delivered_food));
        const auto food_reward=paid_food_gate.claim_reward(*receipt_food,paid_food.scope,done,*delivered_food);
        CHECK(food_reward&&food_reward->amount==500&&food_reward->from_contact);
        CHECK(!paid_food_gate.claim_reward(*receipt_food,paid_food.scope,done,*delivered_food));
        CHECK(paid_food_gate.finish(*receipt_food,paid_food.scope,done,*final_food));
        CHECK(!paid_food_gate.finish(*receipt_food,paid_food.scope,done,*final_food));
    }
    CHECK(!tq::handoff_supply(personal::Kind::pm)&&!tq::handoff_supply(personal::Kind::ammo9x18)&&
          !tq::handoff_supply(personal::Kind::jacket)&&!tq::handoff_supply(personal::Kind::echo));
    CHECK(items.untrack_child(book_life.mark(),*child)&&items.untrack_row(book_life.mark(),*native_row)&&items.untrack_candidate(book_life.mark(),*candidate)&&items.close(book_life.mark()));
    tq::Gate stale;offer=stale.publish(s,now);CHECK(offer);CHECK(!stale.take(offer->token,s,now+std::chrono::seconds(9)));
    offer=stale.publish(s,now);CHECK(offer);lease.retire();CHECK(!stale.take(offer->token,s,now));
    std::cout<<"TYPED_STOCK_QUEST_CONTRACT_OK native-derived one transition, exact one-time private mint or conserved NPC transfer\n";
}
