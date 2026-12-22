#include "../adapters/openxray16/journal_capture.hpp"
#include "../adapters/openxray16/dialogue_view.hpp"
#include <iostream>
using namespace oxrmp;
struct Obj{int state=1;std::string m_Title="title",m_Description="goal";int GetTaskState()const{return state;}};
struct Task{
 std::string m_ID="repeat";std::uint64_t m_ReceiveTime=1;std::vector<Obj> nodes{{},{}};
 unsigned GetObjectivesCount(bool)const{return static_cast<unsigned>(nodes.size()-1);}
 std::uint16_t ActiveObjectiveIdx()const{return 1;}const Obj& Objective(std::uint16_t i)const{return nodes.at(i);}
};
int main(){
 Task old,failed,other,twin,tooBig,unknown;old.nodes[0].state=2;old.m_ReceiveTime=2;failed.nodes[0].state=0;
 tooBig.nodes.resize(journal_rows_max+1);unknown.nodes[1].state=0xffff;twin.nodes[1].m_Title="new title";
 std::vector<const Task*> entries{&old,&failed,&other,&twin,&tooBig,&unknown,nullptr};
 auto run=[&]{return journal_capture::capture(entries,[](const Task* t){return t;},
  [](const std::string& s,std::size_t n){return dialogue_view::label((s=="goal"?"\xCD\xE0\xE9\xF2\xE8":s.c_str()),true,n);},
  [](int val,QuestPhase& phase){if(val>2)return false;phase=val?val==1?QuestPhase::active:QuestPhase::completed:QuestPhase::failed;return true;},
  [&](const Task* t){return t==&other;});};
 auto x=run();if(!valid_journal(x)||x.rows.size()!=8||x.omitted!=3||x.rows[0].phase!=QuestPhase::active||
   x.rows[0].key==x.rows[2].key||x.rows[0].description!="\xD0\x9D\xD0\xB0\xD0\xB9\xD1\x82\xD0\xB8"||
   !x.rows[0].selected||!x.rows[1].selected||x.rows[4].phase!=QuestPhase::completed||x.rows[6].phase!=QuestPhase::failed)return 1;
 other.nodes[1].state=2;auto y=run();if(y.rows[1].key!=x.rows[1].key||y.rows[1].phase!=QuestPhase::completed)return 2;
 // A registry with >128 task instances is not silently truncated to the old campaign HUD limit.
 entries.assign(400,&old);auto big=run();if(big.rows.size()!=800||big.omitted||!valid_journal(big))return 3;
 return 0;
}
