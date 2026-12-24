#include "shared_task_delta.hpp"
#include "shared_task_native_fixture.hpp"
#include "dialogue_pages.hpp"
#include "dialogue_invite_window.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
namespace fs=std::filesystem;
using namespace oxrmp;
// These are display inferences only: never invent a completion for a removed,
// already-complete, ambiguous, or unrelated task in a partially readable save.
void check_delta(){
 using namespace shared_tasks;
 const Key a{"errand",10},later{"errand",11},b{"another",10};
 const Entry live{TaskChange::accepted,"Errand"},done{TaskChange::completed,"Errand"},failed{TaskChange::failed,"Errand"};
 const Book active{{a,live}};
 auto hash=[](const std::string& k){return section_id(k);};
 auto change=[&](const std::optional<Book>& src,const std::optional<Book>& dst){return delta(src,dst,hash).card.change;};
 if(change(active,Book{{a,failed}})!=TaskChange::failed||
    change(Book{{a,done}},Book{{a,done},{later,live}})!=TaskChange::accepted||
    change(active,Book{})!=TaskChange::none||
    change(Book{},Book{{a,done}})!=TaskChange::none||
    change(std::nullopt,active)!=TaskChange::none||
    change(active,Book{{a,done},{b,live}})!=TaskChange::none||
    change(Book{{a,{TaskChange::none,"Ambiguous"}}},Book{{a,done}})!=TaskChange::none)
    throw std::runtime_error("invalid quest outcome classification");
}
int main(int argc,char** argv)try{
 if(argc!=3)return 1;
 check_delta();
 const std::string role=argv[1], nick=role=="host"?"Hare":role=="guest1"?"Fox":"Raven";
 const bool host=role=="host",first=role=="guest1";
 fs::path d=argv[2];
 auto mark=[&](const std::string& k){std::ofstream f(d/k);f<<"ok";};
 auto seen=[&](const std::string& k){return fs::exists(d/k);};
 auto all=[&](const std::string& k){return seen("host."+k)&&seen("guest1."+k)&&seen("guest2."+k);};
 auto need=[&](bool ok,const char* why){if(!ok)throw std::runtime_error(role+": "+why);};
 const float pos[]={0.f,0.f,0.f},look[]={0.f,0.f,1.f}; const party_profile::World world{{11,12},{31,32}};
 CUITalkWnd ui;CurrentGameUI()->top=&ui;
 if(!host){
  // Guest before admission or with no host offer: no stock action may run.
  ui.box.m_ClickedQuestionID="unknown";ui.AskQuestion();need(scripts==0,"pending guest fallback");
 }
 unsigned stage=0,accepted=0,completed=0;std::uint32_t active_edition=0;
 std::uint32_t blocked_generation=0;
 using Clock=std::chrono::steady_clock;
 dialogue_invites::Window prompt;Clock::time_point approach{};unsigned missed=0;
 Clock::time_point retry{},freeze_after{},until=Clock::now()+std::chrono::seconds(15);
 while(Clock::now()<until){
  auto finished_edition=[&](const JournalPtr& b){
   return b&&!b->omitted&&(b->epoch&1u)&&b->revision&&b->rows.size()==(is_chain()?2u:1u)&&
     b->rows.front().phase==QuestPhase::completed&&b->rows.front().key.task==journal_capture::content("test_errand")&&
     b->rows.front().key.received==task.m_ReceiveTime&&b->rows.front().title=="Mechanic's errand"&&
     (!is_chain()||(b->rows.back().phase==QuestPhase::active&&b->rows.back().key.task==journal_capture::content("test_followup")&&
       b->rows.back().key.received==102&&b->rows.back().title=="Next errand"));
  };
  if(role=="late"){
   if(all("done")){ // do not even initiate the fourth connection until after the reward and journal were committed
    native::tick([](const char*){},"zaton",pos,look,0,1,Motion::idle,Direction::forward,false,"actors/stalker",{},1.f,{},world);
    const auto b=native::journal();
    if(native::shared_campaign()&&finished_edition(b)){
     need(!scripts&&!rewards,"late join must not replay old reward");
     mark("late.seen");std::cout<<"BRIDGE_RUNTIME_OK late: confirmed full completed journal; native scripts=0 rewards=0\n";
     native::stop();return 0;
    }
   }
   std::this_thread::sleep_for(std::chrono::milliseconds(3));continue;
  }
  if(all("done")&&(!std::getenv("OXRMP_QUEST_TEST_LATE")||seen("late.seen"))){
   need(accepted==1&&completed==(is_chain()?0u:1u),"only unambiguous single-root outcomes produce a card");
   need(scripts==(host?2u:0u)&&rewards==(host?1u:0u),"native side effects");
   std::cout<<"BRIDGE_RUNTIME_OK "<<role<<": accepted cards="<<accepted<<" completed cards="<<completed<<" chain="<<is_chain()<<" native scripts="<<scripts<<" rewards="<<rewards<<"\n";
   native::stop();return 0;
  }
  native::tick([](const char*){},"zaton",pos,look,0,1,Motion::idle,Direction::forward,false,"actors/stalker",{},1.f,{},world);
  if(!native::shared_campaign()){std::this_thread::sleep_for(std::chrono::milliseconds(3));continue;}
  native::publish_identity({nick,0});
  bool fox=false,raven=false,hare=false;
  for(auto& row:native::peer_identities()){fox|=row.second.nickname=="Fox";raven|=row.second.nickname=="Raven";hare|=row.second.nickname=="Hare";}
  if(fox&&raven&&hare&&!seen(role+".joined"))mark(role+".joined");
  AgentState a;a.id=71;a.level=native::campaign_level();a.section=section_id("stalker_guide");a.story=7;a.health=1000;a.name="Guide";
  if(host){native::observe_agent(a);if(auto i=native::talk_invitation()){
   const auto at=Clock::now();
   auto step=prompt.observe(i->peer,i->invite.sequence,at,true);
   if(step.first)approach=at+std::chrono::milliseconds(400); // host still walking toward NPC
   if(step.attempt && (at<approach || (std::getenv("OXRMP_QUEST_TEST_UNANSWERED")&&!seen("explicit-retry"))))++missed;
   else if(step.attempt){
    need(missed>=1 && i->invite.npc==a.id && native::talk_accept_invite(*i) && !native::talk_accept_invite(*i),"same live lease after approach, accepted only once");actor.talking=true;
   }
  }else prompt.observe(0,0,Clock::now(),true);
   if(actor.talking && (!seen("offered")||all("unlocked"))){
    ui.rows();ui.OXRMP_Update();if(!seen("offered"))mark("offered");
   }
   if(seen("missing")&&!has_item&&task.phase==eTaskStateInProgress)has_item=true;
  }
  if(host&&seen("in-flight")&&!seen("freeze")){
   if(freeze_after==Clock::time_point{})freeze_after=Clock::now()+std::chrono::milliseconds(400);
   if(Clock::now()>=freeze_after)mark("freeze");
  }
  if(seen("freeze")&&!seen(role+".blocked")){
   runtime::fixture_blocked=true;
   // These production CUI paths must neither run the original callback nor
   // consume a pending network choice as a native action. The barrier also
   // drops the invitation lease and sends a new (empty) offer generation.
   ui.box.m_ClickedQuestionID="accept";ui.AskQuestion();ui.OXRMP_ObserveOriginal();
   need(!ui.OXRMP_Commit(true)&&!native::talk_next()&&!scripts,"blocked talk replay");
   if(!host)need(!native::talk_request(0)&&!native::talk_invite(a.level,a.id),"blocked guest request");
   mark(role+".blocked");
  }
  if(all("blocked")&&!seen(role+".unlocked")){
   runtime::fixture_blocked=false;native::talk_barrier(false);
   ui.AskQuestion();ui.OXRMP_ObserveOriginal();need(!scripts,"stale local selection after resume");
   ui.m_oxrmpRestart=false; // stock HideDialog/Show closes old window and a fresh talk opens
   mark(role+".unlocked");
  }
  const auto offer=native::talk_offer();
  // Same page-to-offer mapping as the guest HUD; no script name, object
  // address or loose index is ever accepted from a remote player.
  auto request_quest=[&](){
   dialogue_pages::Page shown;shown.bind(offer);
   if(!shown.turn(true)||!shown.turn(true))return false;
   auto row=shown.row(offer,0);return row&&*row==16&&native::talk_request(*row);
  };
  if(all("joined")&&first&&!stage&&!native::agent_snapshots().empty()){
   need(native::talk_invite(a.level,a.id),"guest invite");stage=1;
  }
  if(first&&stage==1&&offer.npc&&offer.options.size()==17&&offer.options[16].phrase==section_id("accept")){
   blocked_generation=offer.generation;
   need(request_quest(),"queue before campaign barrier");stage=2;mark("in-flight");
  }
  if(first&&stage==2&&all("unlocked")&&offer.npc&&offer.generation>blocked_generation){
   need(request_quest(),"fresh choice after rollback barrier");stage=3;
  }
  const auto current_book=native::journal();
  if(current_book&&current_book->rows.size()==1 && (current_book->epoch&1u) &&
     current_book->rows.front().phase==QuestPhase::active){
      active_edition=current_book->revision;if(!seen(role+".journal-active"))mark(role+".journal-active");
  }
  if(!first&&!host&&accepted&&all("journal-active")&&offer.npc&&offer.options.size()==17&&offer.options[16].phrase==section_id("turn_in")){
   if(!stage){need(request_quest(),"missing-item request");stage=1;}
   else if(stage==2&&Clock::now()>=retry){need(request_quest(),"turn in");stage=3;}
  }
  for(const auto& row:native::talk_notices()){
   if(row=="No shared replies yet. Ask the host to stand within 2 m of the NPC, then interact again."){
    need(std::getenv("OXRMP_QUEST_TEST_UNANSWERED")&&first&&stage==1&&!seen("explicit-retry")&&!scripts&&!rewards,
       "unanswered invite notice belongs only to requester, no script or duplicate");
    mark("explicit-retry");
    // Simulate the player's second Use. The notice itself must never resend an invitation.
    need(native::talk_invite(a.level,a.id),"manual retry");
   }
   if(!first&&!host&&stage==1&&row=="The host game did not confirm this reply. Check the quest conditions in the host game."){
    stage=2;mark("missing");retry=Clock::now()+std::chrono::milliseconds(400);
   }
  }
  for(const auto& [who,c]:native::talk_task_cards()){
   need(c.title=="Mechanic's errand","native journal title");
   if(c.change==TaskChange::accepted){need(who=="Fox"&&++accepted==1,"accept by Fox");}
   else if(c.change==TaskChange::completed){need(who=="Raven"&&++completed==1&&seen("missing"),"turn-in by Raven");}
   else need(false,"wrong journal transition");
  }
  if(accepted&&(is_chain()||completed)&&active_edition&&finished_edition(current_book)&&current_book->revision>active_edition&&
     !seen(role+".done"))mark(role+".done");
  std::this_thread::sleep_for(std::chrono::milliseconds(3));
 }
 std::cerr<<role<<" timed out stage "<<stage<<" cards "<<accepted<<"/"<<completed<<"\n";return 2;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 3;}
