#include "stock_quest_witness.hpp"
#include <iostream>
using namespace oxrmp; namespace q=stock_quest;
#define C(x) do{if(!(x)){std::cerr<<"stock quest line "<<__LINE__<<'\n';return 1;}}while(false)
int main(){
 int registry=0,actor=0,task=0,other=0; const JournalKey k{27,31,0};
 q::Context c{{{1,2},{3,4}},7,19,3,&actor,&registry};
 q::Caller guest{2,{9,2,19,32,8,7}};q::View empty{c,{},{}},active=empty;
 active.book.rows.push_back({k,0,QuestPhase::active,false,"Find medicine",""});
 active.roots[k]=&task;
 auto done=active;done.book.rows.front().phase=QuestPhase::completed;
 auto failed=active;failed.book.rows.front().phase=QuestPhase::failed;
 auto run=[&](q::View from,q::View to,q::Caller who){q::Pass w(std::move(from),who);return w.finish(std::move(to),who);};
 const auto a=run(empty,active,guest),b=run(active,done,guest),f=run(active,failed,guest);
 C(a&&a->key==k&&a->card.change==TaskChange::accepted&&a->caller.peer==2);
 C(b&&b->card.change==TaskChange::completed&&b->journal.rows==done.book.rows);C(f&&f->card.change==TaskChange::failed);
 q::Pass once(active,guest);C(once.finish(done,guest));C(!once.finish(done,guest));
 C(!run(done,active,guest));C(!run(active,active,guest));C(!run(done,empty,guest));
 auto wrong=done;wrong.context.registry=&other;C(!run(active,wrong,guest));wrong=done;wrong.context.generation+=2;C(!run(active,wrong,guest));
 wrong=done;wrong.roots[k]=&other;C(!run(active,wrong,guest));wrong=done;wrong.book.omitted=1;C(!run(active,wrong,guest));
 wrong=done;wrong.book.rows.push_back({{28,33,0},0,QuestPhase::active,false,"other",""});wrong.roots[{28,33,0}]=&other;
 const auto chain=run(active,wrong,guest);
 C(chain&&chain->journal.rows==wrong.book.rows&&!chain->key.task&&chain->card.change==TaskChange::none);
 // Objective-only changes also update the journal without inventing a root award.
 auto objective=active;objective.book.rows.push_back({k,1,QuestPhase::active,false,"Find the stash",""});
 auto objective_done=objective;objective_done.book.rows.back().phase=QuestPhase::completed;
 const auto step=run(objective,objective_done,guest);
 C(step&&!step->key.task&&step->card.change==TaskChange::none&&step->journal.rows==objective_done.book.rows);
 auto reversed=wrong;reversed.book.rows.back().phase=QuestPhase::completed;
 C(!run(active,reversed,guest)); // unobserved, newly born completed root, not an ordinary hand-in

 {q::Window outer(true);C(outer.clean());{q::Window inner(true);C(!inner.permitted()&&!outer.clean());}C(!outer.clean());}
 q::Pass changed(active,guest);auto caller=guest;caller.choice.sequence++;C(!changed.finish(done,caller));
 caller=guest;caller.choice.sequence=0;C(!run(active,done,caller));caller.peer=1;C(run(active,done,caller));
 std::cout<<"one canonical native actor, stable registry/task, exact complete journal; no guest scripts\n";
}
