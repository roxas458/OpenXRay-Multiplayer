#pragma once
#include "dialogue_transport.hpp"
#include "dialogue_hud.hpp"
#include "dialogue_watch_display.hpp"
#include "dialogue_invite_window.hpp"
#include "pending_observer_quest_api.hpp"
#include "ground_loot_transport.hpp"
#include "campaign_native.hpp"
#include "UIGameSP.h"
#include "HUDManager.h"
#include "InventoryOwner.h"
#include "menu_session.hpp"
#include "peer_identity_transport.hpp"
extern bool g_bDisableAllInput;
namespace oxrmp::runtime {
bool campaign_guest() noexcept {
 // A rejected/bad CLI address leaves effective().role at 'solo'. The
 // requested role, not the parsed transport settings, guards native scripts.
 const char* mode=menu_session::launch_value("OXRMP_MODE");
 return menu_session::wants_campaign() && mode && !std::strcmp(mode,"client");
}
inline bool talk_input(CActor* actor){
 return g_pGameLevel && actor && actor==g_actor && Level().CurrentEntity()==actor && actor->g_Alive() &&
    !actor->Remote() && !actor->Holder() && !actor->input_external_handler_installed() &&
    !g_bDisableAllInput && !Device.dwPrecacheFrame && !Device.Paused() && actor->IsTalkEnabled();
}
using TalkClock=std::chrono::steady_clock;
inline TalkClock::time_point& talk_seen_stamp(){static TalkClock::time_point seen{};return seen;}
inline std::uint64_t& talk_epoch(){static std::uint64_t e=0;return e;}
void talk_scene_seen() noexcept {talk_seen_stamp()=TalkClock::now();}
std::uint64_t talk_agent(std::uint16_t local) noexcept {
 auto& s=campaign_native::state();auto i=s.agents.slots.find(local);
 if(!native::is_host()||i==s.agents.slots.end()||s.epoch!=native::connection_epoch()||s.level!=native::campaign_level()||
   i->second.life!=AgentLife::alive||i->second.kind!=AgentKind::stalker)return 0;
 return i->second.id;
}
inline CGameObject* invite_target(CActor* actor){
 if(!actor||!g_pGameLevel||actor!=Actor()||!actor->g_Alive()||actor->IsTalking()||!CurrentGameUI()||
    CurrentGameUI()->TopInputReceiver()||!smart_cast<CUIGameSP*>(CurrentGameUI()))return nullptr;
 auto* person=actor->PersonWeLookingAt();auto* npc=smart_cast<CGameObject*>(person);
 if(!npc||actor->ObjectWeLookingAt()!=npc||npc->getDestroy()||!npc->getReady()||
    Level().Objects.net_Find(npc->ID())!=npc||!npc->cast_stalker()||!npc->cast_entity_alive()||
    !npc->cast_entity_alive()->g_Alive()||!person->IsTalkEnabled()||person->IsTalking()||
    npc->story_id()==UINT32_MAX||actor->Position().distance_to_sqr(npc->Position())>16.f)return nullptr;
 // Reject ambiguous modded story IDs instead of targeting the wrong character.
 auto& objects=g_pGameLevel->Objects;if(objects.o_count()>8192)return nullptr;
 unsigned matches=0;for(u32 i=0;i<objects.o_count();++i){
  auto* o=smart_cast<CGameObject*>(objects.o_get_by_iterator(i));if(o&&!o->getDestroy()&&o->getReady()&&o->story_id()==npc->story_id()&&
      (native::shared_campaign()||(o->cast_stalker()&&o->cNameSect()==npc->cNameSect())))++matches;
 }
 return matches==1?npc:nullptr;
}
bool campaign_talk_access(std::uint16_t local,bool unique){
 auto* actor=g_actor;
 if(!native::shared_campaign()||!native::is_host()||!talk_input(actor))return false;
 auto* npc=smart_cast<CGameObject*>(Level().Objects.net_Find(local));
 auto* owner=smart_cast<CInventoryOwner*>(npc);
 if(!npc||!owner||npc->getDestroy()||!npc->getReady()||!npc->cast_stalker()||!npc->cast_entity_alive()||
    !npc->cast_entity_alive()->g_Alive()||!owner->IsTalkEnabled()||npc->story_id()==UINT32_MAX||
    !(actor->Position().distance_to_sqr(npc->Position())<=4.f))return false;
 if(unique){
 auto& objects=Level().Objects;
 if(objects.o_count()>8192)return false;
 unsigned matches=0;
 for(u32 j=0;j<objects.o_count();++j){
  auto* o=smart_cast<CGameObject*>(objects.o_get_by_iterator(j));
  if(o&&o->getReady()&&!o->getDestroy()&&o->cast_stalker()&&o->story_id()==npc->story_id())++matches;
 }
 if(matches!=1)return false;
 }
 Fvector eye,dest,dir;actor->Center(eye);npc->Center(dest);dir.sub(dest,eye);
 const float range=dir.magnitude();
 if(!std::isfinite(range)||range<0.001f)return false;
 dir.mul(1.f/range);collide::rq_result blocker{};
 return !Level().ObjectSpace.RayPick(eye,dir,range,collide::rqtBoth,blocker,actor)||blocker.O==npc;
}
bool campaign_guest_use(CActor* actor){
 const bool locked=campaign_actions_blocked();
 if((!locked&&!campaign_guest())||!g_pGameLevel||!actor||actor!=g_actor)return false;
 auto* npc=actor->ObjectWeLookingAt();
 if(!npc||!npc->cast_stalker()||!npc->cast_entity_alive()||!npc->cast_entity_alive()->g_Alive())return false;
 if(locked){native::talk_barrier(true,campaign_loot_passive_seal());return true;}
 if(native::shared_campaign() && talk_input(actor) && guest_invite_talk(actor))return true;
 native::talk_local("Shared NPC unavailable. No local dialogue or quest started.");
 return true;
}
bool guest_invite_talk(CActor* actor){
 if(campaign_actions_blocked()){native::talk_barrier(true,campaign_loot_passive_seal());return true;}
 if(!native::talk_enabled()||native::is_host())return false;
 auto* npc=invite_target(actor);if(!npc)return false;
 if(campaign_guest() && !native::shared_campaign())return false;
 // A partial host replay can temporarily make duplicate story actors look unique.
 // The local look target is re-scanned immediately by invite_target above.
 if(native::shared_campaign()&&(!campaign_native::state().local_scan_complete||!native::agent_scan_verified()))return false;
 const auto level=native::campaign_level(),section=section_id(npc->cNameSect().c_str());std::uint64_t token=0;
 const auto catalogue=native::agent_snapshots();
 if(native::shared_campaign())token=agent_roster::living_story(catalogue,level,npc->story_id(),section,AgentKind::stalker);
 else for(const auto& a:catalogue)if(a.level==level&&a.kind==AgentKind::stalker&&a.life==AgentLife::alive&&a.story==npc->story_id()&&a.section==section){
  if(token) return false;
  token=a.id;
 }
 if(!token)return false;
 auto offer=native::talk_offer();if(offer.npc==token){native::talk_local("This is the party conversation. Hold Left Alt to choose.");return true;}
 if(offer.npc||!native::talk_invite(level,token)){native::talk_local("Party conversation or invitation pending. No local quest started.");return true;}
 native::talk_local(native::shared_campaign()?"Conversation requested. The host must be near this NPC.":"Invitation sent. Host must look at this NPC and press Left Alt + Enter.");return true;
}
inline bool accept_regular_talk(){
 if(campaign_actions_blocked()){native::talk_barrier(true,campaign_loot_passive_seal());return false;}
 if(!native::talk_enabled()||!native::is_host())return false;
 const auto request=native::talk_invitation();if(!request)return false;
 if(native::shared_campaign()){
  if(!talk_input(g_actor)||g_actor->IsTalking()||!CurrentGameUI()||CurrentGameUI()->TopInputReceiver()||
     !smart_cast<CUIGameSP*>(CurrentGameUI())||journal_open()||request->invite.level!=native::campaign_level())return false;
  for(const auto& [id,v]:campaign_native::state().agents.slots){
   if(v.id!=request->invite.npc||v.hostile_to_host||v.story==UINT32_MAX||talk_agent(id)!=v.id||!campaign_talk_access(id))continue;
   auto* npc=smart_cast<CGameObject*>(Level().Objects.net_Find(id));auto* owner=smart_cast<CInventoryOwner*>(npc);
   if(!npc||!owner||owner->IsTalking()||npc->story_id()!=v.story||section_id(npc->cNameSect().c_str())!=v.section)return false;
   if(!native::talk_accept_invite(*request))return false; // revalidates the guest lease and distance
   g_actor->RunTalkDialog(owner,false); // stock OfferTalk; no change to gaze, position, scripts, or inventory
   return g_actor&&g_actor->IsTalking()&&g_actor->GetTalkPartner()==owner;
  }
  return false;
 }
 auto* a=Actor();auto* npc=invite_target(a);if(!npc||request->invite.level!=native::campaign_level()||request->invite.npc!=talk_agent(npc->ID())){
  native::talk_local("Look at the requested NPC from talking distance.");return true;
 }
 if(!native::talk_accept_invite(*request)){native::talk_local("Conversation invitation expired.");return true;}
 a->TryToTalk(); // native CInventoryOwner::OfferTalk validates; no remotely named task/script
 if(!a->IsTalking()||a->GetTalkPartner()!=a->PersonWeLookingAt())native::talk_local("The NPC did not accept the conversation.");
 return true;
}
// Level_input calls this only for the host's deliberate Left Alt+Enter.
// The ordinary admitted-peer poll below must never consume a pending observer.
bool host_accept_talk(){return pending_observer_confirm_talk()||accept_regular_talk();}
void talk_input_blur() noexcept {dialogue_hud::painted().clear();}
bool talk_shortcut(unsigned row) {
 if(campaign_actions_blocked()){native::talk_barrier(true,campaign_loot_passive_seal());return true;}
 if(!native::talk_enabled()||native::is_host())return false;
 const auto o=native::talk_offer();if(!o.npc)return false;
 const bool visible=g_pGameLevel&&Level().pHUD&&HUD().OXRMP_CanDrawReplies()&&
    CurrentGameUI()&&!CurrentGameUI()->TopInputReceiver()&&!journal_open();
 if(!visible)talk_input_blur();
 return dialogue_hud::shortcut(o,row,visible,[](std::size_t which){native::talk_request(which);});
}
inline dialogue_invites::Window& pending_talk(){static dialogue_invites::Window window;return window;}
inline std::uint32_t& talk_world(){static std::uint32_t value=0;return value;}
inline void align_dialogue_hud(){
 const auto current=native::shared_campaign()?native::ground_generation():0;
 if(talk_world()!=current){talk_world()=current;dialogue_hud::discard_world();}
}
inline dialogue_watch_display::View& host_watch(){static dialogue_watch_display::View view;return view;}
inline void update_host_watch(bool blocked){
 auto& view=host_watch();auto* actor=Actor();
 if(!native::is_host()||!actor||!actor->IsTalking())native::talk_watch_end();
 const bool eligible=native::is_host()&&native::shared_campaign()&&!blocked&&talk_input(actor)&&!actor->IsTalking()&&
    pInput&&CurrentGameUI()&&!CurrentGameUI()->TopInputReceiver()&&!journal_open();
 if(!eligible)view.leave();
 const bool prior=view.joined();
 for(auto key:{SDL_SCANCODE_F10,SDL_SCANCODE_PAGEUP,SDL_SCANCODE_PAGEDOWN})
    (void)view.input(key,pInput&&pInput->iGetAsyncKeyState(key),eligible);
 if(view.joined()){
    // Select once on the voluntary key edge. No automatic re-target to
    // another NPC/leader after the original conversation ends.
    if(!prior)view.update(native::talk_watch({}));
    else if(auto key=view.key())view.update(native::talk_watch(key));
 }
}
inline void draw_host_watch(IUIShader& shader){if(!native::is_host())return;auto* font=UI().Font().pFontLetterica18Russian;
 if(host_watch().draw(font,dialogue_hud::russian(),&shader))font->OnRender();}
inline void clear_dialogue(){host_watch().clear();native::talk_watch_end();pending_observer_clear_talk();pending_talk()={};talk_seen_stamp()={};talk_epoch()=0;talk_world()=0;dialogue_hud::clear();}
inline void update_dialogue(){
 if(!native::talk_enabled()){clear_dialogue();return;}
 if(talk_epoch()!=native::connection_epoch()){clear_dialogue();talk_epoch()=native::connection_epoch();}
 const bool blocked=campaign_actions_blocked();native::talk_barrier(blocked,campaign_loot_passive_seal());
 align_dialogue_hud();update_host_watch(blocked);
 auto o=blocked?DialogueOffer{}:native::talk_offer();if(native::is_host()&&o.npc&&(TalkClock::now()-talk_seen_stamp())>std::chrono::seconds(1)){
  native::talk_publish({});o={};
 }
 pending_observer_update_talk();
 if(blocked)pending_talk()={};
 if(!blocked&&native::is_host()){
  const auto i=native::talk_invitation();const bool campaign=native::shared_campaign();
  const auto poll=pending_talk().observe(i?i->peer:0,i?i->invite.sequence:0,TalkClock::now(),campaign);
  // A first unsuccessful proximity/UI check is not a permanent rejection.
  // Try again only while the bridge still holds this exact guest's request.
  const bool opened=poll.attempt&&accept_regular_talk();
  const bool consumed=poll.attempt&&!opened&&!native::talk_invitation();
  if(i && !opened && (poll.first||consumed)){
   std::string name="NPC";
   for(const auto& v:campaign_native::state().agents.slots)if(v.second.id==i->invite.npc&&v.second.life==AgentLife::alive){
     auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(v.first));
     auto* owner=smart_cast<CInventoryOwner*>(obj);
     if(obj&&!obj->getDestroy()&&owner&&obj->story_id()==v.second.story&&section_id(obj->cNameSect().c_str())==v.second.section)
        name=dialogue_view::label(owner->Name(),dialogue_hud::russian(),64);
     break;
   }
   if(campaign){
    const auto ru=dialogue_hud::russian();
    auto tip=consumed?journal_view::tr(ru,"Conversation unavailable; ask the guest to try again.",u8"Диалог недоступен. Пусть напарник повторит запрос."):
      journal_view::tr(ru,"Approach within 2 m while the invitation is active.",u8"Подойдите к NPC на 2 м, пока действует приглашение.");
    dialogue_hud::push(native::peer_name(i->peer)+" > "+name+" | "+tip);
   }else dialogue_hud::push("P"+std::to_string(i->peer)+" > "+name+" | Look at this NPC, Left Alt + Enter to talk.");
  }
 }
 for(auto& row:native::talk_spoken())dialogue_hud::say(std::move(row));
 for(auto& row:native::talk_task_cards()){
  const bool ru=dialogue_hud::russian();
  const auto& c=row.second;
  const auto status=c.change==TaskChange::accepted?journal_view::tr(ru,"Quest accepted",u8"Задание принято"):
     c.change==TaskChange::completed?journal_view::tr(ru,"Quest completed",u8"Задание выполнено"):
     journal_view::tr(ru,"Quest failed",u8"Задание провалено");
  dialogue_hud::push(row.first+" | "+status+": "+c.title,true);
 }
 for(auto& text:native::talk_notices()){
  if(native::shared_campaign()&&dialogue_hud::russian()){
   // The portable network layer has no access to the loaded game language.
   // Translate only our notices; never treat arbitrary player text as a key.
   if(text=="Conversation requested. The host must be near this NPC.")text=journal_view::tr(true,"",u8"Запрос отправлен. Хост должен находиться рядом с этим NPC.");
   else if(text=="No shared replies yet. Ask the host to stand within 2 m of the NPC, then interact again.")text=journal_view::tr(true,"",u8"Ответов пока нет. Пусть хост подойдёт к NPC на 2 м, затем заговорите снова.");
   else if(text=="Request delivered. Waiting for the host game.")text=journal_view::tr(true,"",u8"Запрос доставлен. Ждём диалога на хосте.");
   else if(text=="Shared NPC unavailable. No local dialogue or quest started.")text=journal_view::tr(true,"",u8"Общий диалог недоступен. Локальное задание не запущено.");
   else if(text=="The host game did not confirm this reply. Check the quest conditions in the host game.")text=journal_view::tr(true,"",u8"Хост не подтвердил ответ. Проверьте условия задания в игре хоста.");
   else if(text=="Choice is not available.")text=journal_view::tr(true,"",u8"Этот ответ недоступен. Проверьте условия задания на хосте.");
   else if(text=="That dialogue choice has expired.")text=journal_view::tr(true,"",u8"Диалог изменился. Выберите ответ из нового списка.");
   else if(text=="This is the party conversation. Hold Left Alt to choose.")text=journal_view::tr(true,"",u8"Это общий диалог. Удерживайте левый Alt для выбора ответа.");
   else if(text=="Party conversation or invitation pending. No local quest started.")text=journal_view::tr(true,"",u8"Общий диалог или приглашение уже открыты. Локальное задание не запущено.");
   else if(text=="Move closer to the host's NPC."||text=="Invite refused: move closer to the host's NPC.")text=journal_view::tr(true,"",u8"Подойдите ближе к NPC в мире хоста.");
   else if(text=="Host already has an invitation or a conversation."||text=="Another player is choosing.")text=journal_view::tr(true,"",u8"Другой игрок уже ведёт диалог. Повторите позже.");
   else if(text=="Please wait."||text=="Please wait before inviting again.")text=journal_view::tr(true,"",u8"Подождите немного и повторите.");
  }
  dialogue_hud::push(std::move(text));
 }
 dialogue_hud::update(o,!native::is_host());
}
}
