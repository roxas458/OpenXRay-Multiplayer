// Compiled in the pinned CUITalkWnd.cpp. Only this live native UI instance owns
// the approved answer IDs; never resolve a script function or quest ID from the wire.
#include "stock_quest_witness.hpp"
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
bool ox_russian(){const auto lang=StringTable().GetCurrentLanguage();return lang.size()&&(lang=="rus"||lang=="ru"||lang=="russian"||lang=="Russian");}
}
bool CUITalkWnd::OXRMP_Blocked(){
 // A recipient-owned headless topic is never a host stock window answer.
 if(oxrmp::native::is_host()&&oxrmp::native::talk_offer_owner())return true;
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
 if(!m_oxrmpBusy && oxrmp::native::is_host() && !oxrmp::native::talk_offer_owner() && oxrmp::native::talk_offer().npc)oxrmp::native::talk_publish({});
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
 stock_quest::Window action(native::is_host()&&native::shared_campaign());if(!action.permitted())return false;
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
 shared_str id,caption;for(const auto& row:m_oxrmpRows){if(section_id(row.first.c_str())!=choice.phrase)continue;
  if(id.size()) return reject(DialogueResult::unavailable);
  id=row.first;caption=row.second;
 }
 if(!id.size())return reject(DialogueResult::stale);
 auto* npc=smart_cast<CGameObject*>(m_pOthersInvOwner);
 const bool campaign=native::shared_campaign();
 const stock_quest::Caller caller{req?req->peer:1,choice};
 // A guest may initiate a canonical HOST-owned stock reply. Claim its exact
 // transport participant and stock world before even invoking a native
 // precondition. This is not a participant inventory or a Lua actor switch.
 const bool guarded=bool(req)&&campaign;
 std::optional<stock_quest::Context> scope;
 if(guarded){
  if(!runtime::campaign_talk_access(m_pOthersInvOwner->object_id()))return reject(DialogueResult::unavailable);
  scope=stock_quest::context(caller);if(!scope)return reject(DialogueResult::unavailable);
  if(!native::talk_claim(*req))return false;
 }
 const auto priorActor=m_pActor;const auto priorOwner=m_pOthersInvOwner;
 const auto priorOur=m_pOurDialogManager;const auto priorOther=m_pOthersDialogManager;
 const auto priorDialog=m_pCurrentDialog;const bool topic=TopicMode();
 shared_str last;
 decltype(m_pCurrentDialog) selectedDialog{};CPhrase* selectedPhrase=nullptr;
 try{
 if(topic){
  if(!m_pOurDialogManager->HaveAvailableDialog(id))return reject(DialogueResult::stale);
  selectedDialog=m_pOurDialogManager->GetDialogByID(id);
  if(!selectedDialog)return reject(DialogueResult::stale);
  if(!selectedDialog->Precondition(m_pActor,npc))return reject(native::shared_campaign()?DialogueResult::denied:DialogueResult::unavailable);
 }else{
  if(!m_pCurrentDialog->IsInited()||m_pCurrentDialog->IsFinished()||
    !m_pCurrentDialog->IsWeSpeaking(m_pOurDialogManager)||m_pCurrentDialog->OtherSpeaker()!=m_pOthersDialogManager)
   return reject(DialogueResult::stale);
  last=m_pCurrentDialog->GetLastPhraseID();
  for(auto* phrase:m_pCurrentDialog->PhraseList())if(phrase&&phrase->GetID()==id){if(selectedPhrase)return reject(DialogueResult::unavailable);selectedPhrase=phrase;}
  if(!selectedPhrase||selectedPhrase->IsDummy())return reject(DialogueResult::unavailable);
  if(!selectedPhrase->GetScriptHelper()->Precondition(m_pActor,npc,m_pCurrentDialog->GetDialogID().c_str(),
    m_pCurrentDialog->GetLastPhraseID().c_str(),id.c_str()))
   return reject(native::shared_campaign()?DialogueResult::denied:DialogueResult::unavailable);
 }
 // The precondition may synchronously end or rebuild the conversation,
 // load a different stock registry, or re-enter native UI code. Re-check the
 // same native graph and the already-claimed participant before the one action.
 if(guarded){
  const auto current=stock_quest::context(caller);
  if(!current||!(*scope==*current)||!action.clean()||OXRMP_Blocked()||!OXRMP_Context()||
     m_pActor!=priorActor||m_pOthersInvOwner!=priorOwner||m_pOurDialogManager!=priorOur||m_pOthersDialogManager!=priorOther||
     m_pCurrentDialog!=priorDialog||TopicMode()!=topic)return reject(DialogueResult::stale);
  if(topic){if(!m_pOurDialogManager->HaveAvailableDialog(id)||m_pOurDialogManager->GetDialogByID(id)!=selectedDialog)return reject(DialogueResult::stale);}
  else{
   if(!m_pCurrentDialog->IsInited()||m_pCurrentDialog->IsFinished()||!m_pCurrentDialog->IsWeSpeaking(m_pOurDialogManager)||
      m_pCurrentDialog->OtherSpeaker()!=m_pOthersDialogManager||m_pCurrentDialog->GetLastPhraseID()!=last||
      section_id(m_pCurrentDialog->GetDialogID().c_str())!=ctx)return reject(DialogueResult::stale);
   unsigned exact=0;for(auto* phrase:m_pCurrentDialog->PhraseList())if(phrase&&!phrase->IsDummy()&&phrase->GetID()==id){if(phrase!=selectedPhrase)return reject(DialogueResult::stale);++exact;}
   if(exact!=1)return reject(DialogueResult::stale);
  }
  unsigned rows=0;for(const auto& row:m_oxrmpRows)if(section_id(row.first.c_str())==choice.phrase){if(row.first!=id||row.second!=caption)return reject(DialogueResult::stale);++rows;}
  if(rows!=1||m_oxrmpRowsOverflow)return reject(DialogueResult::stale);
  if(runtime::talk_agent(m_pOthersInvOwner->object_id())!=choice.npc||
     !runtime::campaign_talk_access(m_pOthersInvOwner->object_id()))return reject(DialogueResult::unavailable);
  if(!native::talk_claim_current(*req))return false;
 }else if(req&&!native::talk_claim(*req))return false;
 const auto before=campaign?OXTasks{}:ox_tasks();
 stock_quest::Pass pass(campaign?stock_quest::current(caller):std::nullopt,caller);
 const auto speakerText=approved->label;const auto npcText=offer.npc_label;
 // Capture only the actual canonical, living original contact before the
 // native action can replace the UI or NPC. After execution the same
 // host offer and roster must still be individually admissible.
 const auto host_speech_contact=!req&&campaign&&npc&&npc->story_id()!=UINT32_MAX&&runtime::talk_agent(npc->ID())==choice.npc?
    std::optional<native_guest_dialogue::Contact>{{npc->ID(),npc->story_id(),choice.npc,npcText}}:std::nullopt;
 // This is the local, validated, currently offered ID (never an incoming string).
 UITalkDialogWnd->m_ClickedQuestionID=id;m_oxrmpBusy=true;
  if(!OXRMP_OriginalAskQuestion()){
   m_oxrmpBusy=false;return reject(DialogueResult::stale);
  } // native graph has now executed its own dialogue and scripts
  auto witness=action.clean()?pass.finish(stock_quest::current(caller),caller):std::nullopt;
  if(witness&&!stock_quest::publish(*witness))witness.reset();
  const auto task=campaign?(witness?witness->key.task:0):ox_new_task(before,ox_tasks());
  const TaskCard card=witness?witness->card:TaskCard{};
  if(req)native::talk_finish(*req,DialogueResult::accepted,task,card);
  else native::talk_announce(choice,speakerText,npcText,task,card,action.clean()?host_speech_contact:std::nullopt);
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
 native::talk_publish(offer);
 // No subset masquerading as the full original stock list. This only
 // stamps a read-only complete set from this actual native owner window.
 if(native::shared_campaign()&&!m_oxrmpRowsOverflow&&offer.options.size()==m_oxrmpRows.size())native::talk_watch_seen(offer);
 else native::talk_watch_end();
 OXRMP_Commit(true);
}
void CUITalkWnd::OXRMP_ObserveOriginal(){
 using namespace oxrmp;
 if(OXRMP_Blocked())return;
 stock_quest::Window action(native::is_host()&&native::shared_campaign());if(!action.permitted())return;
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
 // Even a non-offered original answer may be shown to a managed
 // observer. Capture only the current native canonical contact, prior
 // to stock mutation; no ambient/unknown ID is treated as a quest target.
 auto* contact=smart_cast<CGameObject*>(m_pOthersInvOwner);
 const auto agent=contact?runtime::talk_agent(contact->ID()):0;
 const auto host_speech_contact=native::is_host()&&native::shared_campaign()&&contact&&agent&&
    contact->story_id()!=UINT32_MAX&&!name.empty()?
    std::optional<native_guest_dialogue::Contact>{{contact->ID(),contact->story_id(),agent,name}}:std::nullopt;
 dialogue_feed::after_native(name.empty()?"NPC":name,line,[this]{return OXRMP_OriginalAskQuestion();},
    [&action,&host_speech_contact](const std::string& npc,const std::string& phrase){
        native::talk_observe(npc,phrase,action.clean()?host_speech_contact:std::nullopt);
    });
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
