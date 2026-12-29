// Controlled substitutes for proprietary CoP scene/quest data. The actual
// CUITalkWnd overlay below reads these API-shaped objects. Only the original
// engine action (native graph script) is replaced by a deterministic fixture.
#pragma once
#include "bridge.hpp"
#include "dialogue_transport.hpp"
#include "peer_identity_transport.hpp"
#include "oxrmp/equipment.hpp"
#include <set>
#include <stdexcept>
using u64=std::uint64_t;
struct shared_str : std::string {using std::string::string;};
struct Translations {
 shared_str GetCurrentLanguage(){return "eng";}
 shared_str translate(const shared_str& s){return s;}
 bool translate(const shared_str& s,shared_str& out){out=s;return true;}
};
inline Translations StringTable(){return {};}
enum { ROOT_TASK_OBJECTIVE=0,eTaskStateInProgress=1,eTaskStateCompleted=2,eTaskStateFail=3 };
struct Task {
 shared_str m_ID="test_errand"; u64 m_ReceiveTime=101; int phase=eTaskStateInProgress;
 struct ObjectiveData {shared_str m_Title="Mechanic's errand";} root;
 const auto& Objective(int)const{return root;}
 int ObjectiveState(int)const{return phase;}
 int GetObjectivesCount(bool)const{return 1;}
};
struct Registry {
 struct Key {shared_str task_id;Task* game_task;};
 std::vector<Key> rows;
 const auto& GetGameTasks()const{return rows;}
};
struct Pos {float distance_to_sqr(const Pos&)const{return 1.f;}};
struct CGameObject {
 bool getReady(){return true;} bool getDestroy(){return false;} bool g_Alive(){return true;}
 CGameObject* cast_entity_alive(){return this;} std::uint16_t ID(){return 15;}std::uint16_t object_id(){return 15;}
 unsigned story_id(){return 7;} shared_str cNameSect(){return "stalker_guide";}
 Pos Position(){return {};}const char* Name(){return "Guide";}
};
inline CGameObject npc;
template<class P> P smart_cast(CGameObject* o){return static_cast<P>(o);}
struct CActor {
 bool talking=false;bool g_Alive(){return true;}bool IsTalking(){return talking;}
 CGameObject* GetTalkPartner(){return &npc;}Pos Position(){return {};}
};
inline CActor actor;
inline CActor* Actor(){return &actor;}
struct CLevel {
 struct ObjectsT {CGameObject* net_Find(int){return &npc;}} Objects;
 Registry tasks;Registry& GameTaskManager(){return tasks;}
};
inline CLevel level;
inline CLevel* g_pGameLevel=&level;
inline CLevel& Level(){return level;}
struct UI {void* top=nullptr;void* TopInputReceiver(){return top;}};
inline UI* CurrentGameUI(){static UI u;return &u;}
inline bool has_item=false;
inline unsigned scripts=0,rewards=0,preconditions=0;
inline bool hide_in_precondition=false,deny_quest_contact=false,replace_offer_in_precondition=false;
inline Task task,followup;
inline bool is_chain(){return std::getenv("OXRMP_QUEST_TEST_CHAIN")!=nullptr;}
struct DialogManager;
struct CPhrase {
 shared_str id;
 bool IsDummy(){return false;}shared_str GetID(){return id;}CPhrase* GetScriptHelper(){return this;}
 bool Precondition(CActor*,CGameObject*,const char*,const char*,const char*){
  ++preconditions;if(hide_in_precondition)actor.talking=false;
  if(replace_offer_in_precondition){auto old=oxrmp::native::talk_offer();old.generation=0;
   if(!oxrmp::native::talk_publish({})||!oxrmp::native::talk_publish(old))throw std::runtime_error("fixture offer replacement");}
  return id=="accept"?level.tasks.rows.empty():has_item&&task.phase==eTaskStateInProgress;
 }
};
struct Dialog {
 CPhrase phrase{"accept"};
 DialogManager* other=nullptr;
 bool IsInited(){return true;}bool IsFinished(){return false;}bool IsWeSpeaking(DialogManager*){return true;}
 DialogManager* OtherSpeaker(){return other;}shared_str GetDialogID(){return "quest_dialog";}shared_str GetLastPhraseID(){return "reply";}
 std::vector<CPhrase*> PhraseList(){return {&phrase};}
 bool allIsDummy(){return false;}
 shared_str GetPhraseText(const shared_str& s){return s;}
 bool Precondition(CActor*,CGameObject*){return true;}shared_str DialogCaption(){return "Guide";}
};
struct DialogManager {
 Dialog* dialog;bool HaveAvailableDialog(const shared_str&){return false;}Dialog* GetDialogByID(const shared_str&){return dialog;}
};
struct TalkBox {shared_str m_ClickedQuestionID;bool IsShown(){return true;}};
struct CUITalkWnd {
 CActor* m_pActor=&actor;CGameObject* m_pOthersInvOwner=&npc;
 Dialog dialog{}; DialogManager our{&dialog},other{&dialog}; DialogManager* m_pOurDialogManager=&our,*m_pOthersDialogManager=&other;
 Dialog* m_pCurrentDialog=&dialog;TalkBox box;TalkBox* UITalkDialogWnd=&box;
 bool m_bNeedToUpdateQuestions=false,m_oxrmpBusy=false,m_oxrmpRestart=false,m_oxrmpRowsOverflow=false;
 std::vector<std::pair<shared_str,shared_str>> m_oxrmpRows;
 CUITalkWnd(){dialog.other=&other;}
 bool IsShown(){return actor.talking;}bool TopicMode(){return false;}
 bool OXRMP_OriginalAskQuestion(){
  ++scripts;
  if(box.m_ClickedQuestionID=="accept"&&level.tasks.rows.empty()){level.tasks.rows.push_back({task.m_ID,&task});return true;}
  if(box.m_ClickedQuestionID=="turn_in"&&!level.tasks.rows.empty()&&has_item&&task.phase==eTaskStateInProgress){
   has_item=false;task.phase=eTaskStateCompleted;++rewards;
   if(is_chain()){
    followup.m_ID="test_followup";followup.m_ReceiveTime=102;followup.root.m_Title="Next errand";
    level.tasks.rows.push_back({followup.m_ID,&followup});
   }
   return true;
  }
  throw std::runtime_error("unapproved native script invoked");
 }
 bool OXRMP_Blocked();bool OXRMP_Context();bool OXRMP_Commit(bool);void AskQuestion();void OXRMP_Update();void OXRMP_Close();void OXRMP_ObserveOriginal();
 void rows(){
  const bool active=!level.tasks.rows.empty();
  dialog.phrase.id=active?"turn_in":"accept";
  // Many visible stock replies; the quest is deliberately beyond the first
  // eight. Long labels force ENet fragmentation of the published offer.
  m_oxrmpRows.clear();
  for(unsigned i=0;i<16;++i){
   shared_str id="filler_";id+=std::to_string(i);
   shared_str label="Unrelated topic ";label+=std::to_string(i);label.append(75,'x');
   m_oxrmpRows.emplace_back(id,label);
  }
  m_oxrmpRows.emplace_back(dialog.phrase.id,active?"Turn in the sample":"Accept the errand");
  if(active&&task.phase==eTaskStateCompleted)m_oxrmpRows.clear();
 }
};
namespace oxrmp::runtime{
inline bool fixture_blocked=false;
inline bool campaign_actions_blocked()noexcept{return fixture_blocked;}
inline bool campaign_loot_passive_seal()noexcept{return false;}
inline bool campaign_guest()noexcept{return !native::is_host();}
inline u64 talk_agent(std::uint16_t){return 71;}
inline void talk_scene_seen(){}
inline bool campaign_talk_access(std::uint16_t,bool unique=true){return !unique||!deny_quest_contact;} // LOS is an engine check, not simulated here
}
#include "stock_quest_witness.hpp"
#include "journal_capture.hpp"
#include "ground_loot_transport.hpp"
namespace oxrmp::stock_quest {
inline std::optional<Context> context(const Caller& c)noexcept{
 if(!native::is_host()||!native::session_ready()||!native::shared_campaign()||runtime::campaign_actions_blocked())return {};
 Context result{{{1,2},{3,4}},native::connection_epoch(),c.choice.level,native::ground_generation(),&actor,&level.tasks};
 return result.valid()?std::optional<Context>{result}:std::nullopt;
}
inline std::optional<View> current(const Caller& c)noexcept{
 auto prior=context(c);if(!prior)return {};
 View v{*prior,{},{}};
 for(auto& row:level.tasks.rows){
  auto* t=row.game_task;JournalKey k{journal_capture::content(t->m_ID),t->m_ReceiveTime,0};
  v.roots.emplace(k,t);
  const auto phase=t->phase==eTaskStateCompleted?QuestPhase::completed:t->phase==eTaskStateFail?QuestPhase::failed:QuestPhase::active;
  v.book.rows.push_back({k,0,phase,false,t->root.m_Title,{}});
 }
 return v;
}
inline bool publish(const Proof& p)noexcept{
 native::observe_journal(p.journal);auto b=native::journal();
 return b&&b->epoch==p.context.generation&&b->rows==p.journal.rows;
}
}
#include "dialogue_native.inc"
