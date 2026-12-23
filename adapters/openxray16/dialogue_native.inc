// Compiled in the pinned CUITalkWnd.cpp. Only this live native UI instance owns
// the approved answer IDs; never resolve a script function or quest ID from the wire.
#include "shared_task_delta.hpp"
namespace {
using OXTasks=std::set<std::pair<std::string,u64>>;
OXTasks ox_tasks(){
 OXTasks result;const auto& list=Level().GameTaskManager().GetGameTasks();if(list.size()>4096)return result;
 for(const auto& it:list){auto*t=it.game_task;if(t&&t->m_ID.size()&&t->GetObjectivesCount(false)&&
  t->ObjectiveState(ROOT_TASK_OBJECTIVE)==eTaskStateInProgress)result.emplace(t->m_ID.c_str(),t->m_ReceiveTime);}
 return result;
}
u64 ox_new_task(const OXTasks& before,const OXTasks& after){
 u64 one=0;for(const auto& p:after)if(!before.count(p)){if(one)return 0;one=oxrmp::section_id(p.first);}return one;
}
bool ox_russian();
std::optional<oxrmp::shared_tasks::Book> ox_party_tasks(){
 using namespace oxrmp;
 if(!g_pGameLevel)return {};
 const auto& list=Level().GameTaskManager().GetGameTasks();if(list.size()>4096)return {};
 shared_tasks::Book book;
 for(const auto& row:list){
  auto* t=row.game_task;
  if(!t||!t->m_ID.size()||row.task_id!=t->m_ID||!t->GetObjectivesCount(false))continue;
  TaskChange phase;
  switch(t->ObjectiveState(ROOT_TASK_OBJECTIVE)){
   case eTaskStateInProgress: phase=TaskChange::accepted;break;
   case eTaskStateCompleted: phase=TaskChange::completed;break;
   case eTaskStateFail: phase=TaskChange::failed;break;
   default:continue;
  }
  const auto& key=t->Objective(ROOT_TASK_OBJECTIVE).m_Title;
  const shared_str name=key.size()?key:t->m_ID; shared_str title;
  if(!StringTable().translate(name,title))title=name;
  shared_tasks::Key identity{t->m_ID.c_str(),t->m_ReceiveTime};
  auto inserted=book.emplace(identity,shared_tasks::Entry{phase,dialogue_view::label(title.c_str(),ox_russian(),dialogue_label_max)});
  if(!inserted.second)inserted.first->second.state=TaskChange::none;
 }
 return book;
}
bool ox_russian(){const auto lang=StringTable().GetCurrentLanguage();return lang.size()&&(lang=="rus"||lang=="ru"||lang=="russian"||lang=="Russian");}
}
bool CUITalkWnd::OXRMP_Blocked(){
 if(oxrmp::runtime::campaign_actions_blocked()){
  oxrmp::native::talk_barrier(true,oxrmp::runtime::campaign_loot_passive_seal());
  m_oxrmpRestart=true;
  return true;
 }
 return m_oxrmpRestart;
}
void CUITalkWnd::OXRMP_Close(){
 // A final answer can synchronously hide its own window from a native action.
 // Defer invalidation until after that action is confirmed, never replay it.
 if(!m_oxrmpBusy && oxrmp::native::is_host() && oxrmp::native::talk_offer().npc)oxrmp::native::talk_publish({});
}
bool CUITalkWnd::OXRMP_Context(){
 if(!oxrmp::native::talk_enabled()||!g_pGameLevel||!m_pActor||m_pActor!=Actor()||!m_pActor->g_Alive()||
  !m_pActor->IsTalking()||m_pActor->GetTalkPartner()!=m_pOthersInvOwner||!m_pOthersInvOwner||
  !m_pOurDialogManager||!m_pOthersDialogManager||!IsShown()||!UITalkDialogWnd->IsShown()||!CurrentGameUI()||
  CurrentGameUI()->TopInputReceiver()!=this||m_bNeedToUpdateQuestions)return false;
 auto* npc=smart_cast<CGameObject*>(m_pOthersInvOwner);auto* alive=npc?npc->cast_entity_alive():nullptr;
 return npc&&npc->getReady()&&!npc->getDestroy()&&alive&&alive->g_Alive()&&
   Level().Objects.net_Find(npc->ID())==npc&&m_pActor->Position().distance_to_sqr(npc->Position())<=16.f;
}
bool CUITalkWnd::OXRMP_Commit(bool remote){
 using namespace oxrmp;if(OXRMP_Blocked())return false;
 auto req=remote?native::talk_next():std::optional<native::TalkRequest>{};
 auto reject=[&](DialogueResult code){if(req)native::talk_finish(*req,code);return false;};
 if(remote&&!req)return false;
 if(!OXRMP_Context()||(native::shared_campaign()&&m_oxrmpRowsOverflow))return reject(DialogueResult::unavailable);
 auto offer=native::talk_offer();
 if(!offer.npc||offer.level!=native::campaign_level()||runtime::talk_agent(m_pOthersInvOwner->object_id())!=offer.npc)
  return reject(DialogueResult::stale);
 const auto ctx=TopicMode()?section_id("oxrmp_topic"):section_id(m_pCurrentDialog->GetDialogID().c_str());
 if(ctx!=offer.dialogue)return reject(DialogueResult::stale);
 auto choice=remote?req->choice:DialogueChoice{0,offer.generation,offer.level,offer.npc,ctx,
    UITalkDialogWnd->m_ClickedQuestionID.size()?section_id(UITalkDialogWnd->m_ClickedQuestionID.c_str()):0};
 if(choice.generation!=offer.generation||choice.level!=offer.level||choice.npc!=offer.npc||choice.dialogue!=ctx)
  return reject(DialogueResult::stale);
 const DialogueOption* approved=nullptr;for(auto& o:offer.options)if(o.phrase==choice.phrase)approved=&o;
 if(!approved)return reject(DialogueResult::unavailable);
 shared_str id;for(const auto& row:m_oxrmpRows){if(section_id(row.first.c_str())!=choice.phrase)continue;
  if(id.size()) return reject(DialogueResult::unavailable);
  id=row.first;
 }
 if(!id.size())return reject(DialogueResult::stale);
 auto* npc=smart_cast<CGameObject*>(m_pOthersInvOwner);
 if(TopicMode()){
  if(!m_pOurDialogManager->HaveAvailableDialog(id))return reject(DialogueResult::stale);
  auto dialog=m_pOurDialogManager->GetDialogByID(id);
  if(!dialog||!dialog->Precondition(m_pActor,npc))return reject(DialogueResult::unavailable);
 }else{
  if(!m_pCurrentDialog->IsInited()||m_pCurrentDialog->IsFinished()||
    !m_pCurrentDialog->IsWeSpeaking(m_pOurDialogManager)||m_pCurrentDialog->OtherSpeaker()!=m_pOthersDialogManager)
   return reject(DialogueResult::stale);
  CPhrase* found=nullptr;for(auto* phrase:m_pCurrentDialog->PhraseList())if(phrase&&phrase->GetID()==id)found=phrase;
  if(!found||found->IsDummy()||!found->GetScriptHelper()->Precondition(m_pActor,npc,m_pCurrentDialog->GetDialogID().c_str(),
    m_pCurrentDialog->GetLastPhraseID().c_str(),id.c_str()))return reject(DialogueResult::unavailable);
 }
 const bool campaign=native::shared_campaign();
 if(req&&campaign&&!runtime::campaign_talk_access(m_pOthersInvOwner->object_id()))return reject(DialogueResult::unavailable);
 if(req&&!native::talk_claim(*req))return false;
 const auto before=campaign?OXTasks{}:ox_tasks();const auto party_before=campaign?ox_party_tasks():std::nullopt;const auto speakerText=approved->label;const auto npcText=offer.npc_label;
 // This is the local, validated, currently offered ID (never an incoming string).
 UITalkDialogWnd->m_ClickedQuestionID=id;m_oxrmpBusy=true;
 try{
  if(!OXRMP_OriginalAskQuestion()){
   m_oxrmpBusy=false;return reject(DialogueResult::stale);
  } // native graph has now executed its own dialogue and scripts
  const auto outcome=campaign?shared_tasks::delta(party_before,ox_party_tasks(),[](const std::string& k){return section_id(k);}):shared_tasks::Result{};
  const auto task=campaign?outcome.task:ox_new_task(before,ox_tasks());
  if(req)native::talk_finish(*req,DialogueResult::accepted,task,outcome.card);
  else native::talk_announce(choice,speakerText,npcText,task,outcome.card);
 }catch(...){if(req)native::talk_finish(*req,DialogueResult::denied);m_oxrmpBusy=false;OXRMP_Close();throw;}
 m_oxrmpBusy=false;OXRMP_Close();return true;
}
void CUITalkWnd::OXRMP_Update(){
 using namespace oxrmp;
 if(OXRMP_Blocked()||m_oxrmpBusy||!native::is_host()||!native::talk_enabled())return;
 if(!OXRMP_Context()){OXRMP_Close();return;}
 runtime::talk_scene_seen();
 DialogueOffer offer{};offer.level=native::campaign_level();offer.npc=runtime::talk_agent(m_pOthersInvOwner->object_id());
 if((native::shared_campaign() && !runtime::campaign_talk_access(m_pOthersInvOwner->object_id(),false))||!offer.npc||(native::shared_campaign()&&m_oxrmpRowsOverflow)||m_oxrmpRows.empty()||(!TopicMode()&&(!m_pCurrentDialog->IsWeSpeaking(m_pOurDialogManager)||m_pCurrentDialog->allIsDummy()))){OXRMP_Close();return;}
 offer.dialogue=TopicMode()?section_id("oxrmp_topic"):section_id(m_pCurrentDialog->GetDialogID().c_str());
 const std::size_t limit=native::shared_campaign()?dialogue_options_max:8;
 std::set<u64> ids;const bool russian=ox_russian();offer.npc_label=dialogue_view::label(m_pOthersInvOwner->Name(),russian,64);
 for(const auto& row:m_oxrmpRows){
  const u64 h=section_id(row.first.c_str());if(!h||!ids.insert(h).second){OXRMP_Close();return;}
  if(offer.options.size()<limit){auto text=dialogue_view::label(row.second.c_str(),russian,96);if(!text.empty())offer.options.push_back({h,std::move(text)});}
 }
 if(offer.options.empty()||!offer.dialogue){OXRMP_Close();return;}
 native::talk_publish(offer);OXRMP_Commit(true);
}
void CUITalkWnd::OXRMP_ObserveOriginal(){
 using namespace oxrmp;
 if(OXRMP_Blocked())return;
 // Only a deliberate native answer interpreted by this specific talk window.
 // Automatic greetings/dummy phrases call SayPhrase directly, never this path.
 if(m_bNeedToUpdateQuestions||!m_pActor||m_pActor!=Actor()||!m_pActor->g_Alive()||!m_pActor->IsTalking()||
    !m_pOthersInvOwner||!m_pOurDialogManager||!UITalkDialogWnd||!UITalkDialogWnd->m_ClickedQuestionID.size()||
    m_pActor->GetTalkPartner()!=m_pOthersInvOwner)return;
 const shared_str selected=UITalkDialogWnd->m_ClickedQuestionID;
 shared_str caption;
 if(TopicMode()){
  if(!m_pOurDialogManager->HaveAvailableDialog(selected))return;
  auto dialog=m_pOurDialogManager->GetDialogByID(selected);if(!dialog)return;
  caption=dialog->DialogCaption();
 }else{
  if(!m_pCurrentDialog->IsWeSpeaking(m_pOurDialogManager))return;
  bool found=false;for(auto* p:m_pCurrentDialog->PhraseList())if(p&&!p->IsDummy()&&p->GetID()==selected){found=true;break;}
  if(!found)return;
  caption=m_pCurrentDialog->GetPhraseText(selected);
 }
 // Resolve visible text before scripts can close or rebuild the original UI;
 // the report itself is produced only after native execution returns success.
 const auto lu=ox_russian();const auto speaker=m_pOthersInvOwner->Name();
 const auto name=speaker&&*speaker?dialogue_view::label(StringTable().translate(speaker).c_str(),lu,64):std::string{};
 const auto line=caption.size()?dialogue_view::label(StringTable().translate(caption).c_str(),lu,dialogue_observed_text_max):std::string{};
 dialogue_feed::after_native(name.empty()?"NPC":name,line,[this]{return OXRMP_OriginalAskQuestion();},
    [](const std::string& npc,const std::string& phrase){native::talk_observe(npc,phrase);});
}
void CUITalkWnd::AskQuestion(){
 using namespace oxrmp;if(OXRMP_Blocked()||m_oxrmpBusy)return;
 if(!native::talk_enabled()){if(!runtime::campaign_guest())OXRMP_OriginalAskQuestion();return;}
 if(native::is_host()){
  if(!OXRMP_Context()||!UITalkDialogWnd->m_ClickedQuestionID.size())return;
  // Original UI remains usable for valid options not shareable (non-stalker,
  // unrepresentable rows, nonstandard identifiers); never fall back following a refusal
  // of a represented option that went stale.
  auto current=native::talk_offer();const auto selected=section_id(UITalkDialogWnd->m_ClickedQuestionID.c_str());
  for(const auto& o:current.options)if(o.phrase==selected){OXRMP_Commit(false);return;}
  OXRMP_ObserveOriginal();OXRMP_Close();return;
 }
 // Guests never execute local quest script side effects from a shared answer.
 // Only bind the local native button for an unambiguous story NPC; ambient
 // NPCs without stable identity are still selectable via the host offer hotkey.
 if(m_pOthersInvOwner&&UITalkDialogWnd&&UITalkDialogWnd->m_ClickedQuestionID.size()){
  auto offer=native::talk_offer();auto* npc=smart_cast<CGameObject*>(m_pOthersInvOwner);
  if(npc&&npc->story_id()!=UINT32_MAX){
   std::uint64_t token=0;unsigned matches=0;const auto level=native::campaign_level();
   for(const auto& a:native::agent_snapshots())if(a.level==level&&a.life==AgentLife::alive&&a.story==npc->story_id()&&a.kind==AgentKind::stalker&&a.section==section_id(npc->cNameSect().c_str())){
    ++matches;token=a.id;}
   if(matches){
    if(matches!=1||!OXRMP_Context()){native::talk_local("Shared conversation changed or is out of range.");return;}
    const u64 ctx=TopicMode()?section_id("oxrmp_topic"):section_id(m_pCurrentDialog->GetDialogID().c_str());
    if(token==offer.npc&&level==offer.level&&offer.dialogue==ctx)for(std::size_t i=0;i<offer.options.size();++i)
     if(offer.options[i].phrase==section_id(UITalkDialogWnd->m_ClickedQuestionID.c_str())){native::talk_request(i);return;}
    native::talk_local("Shared NPC: wait for the host's current options. No local quest started.");return;
   }
  }
 }
 if(runtime::campaign_guest()){native::talk_local("No shared choice available. No local quest started.");return;}
 OXRMP_ObserveOriginal(); // reports spoken text only; cannot confirm a host quest
}
