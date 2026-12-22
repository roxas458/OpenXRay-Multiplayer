#pragma once
#include "dialogue_transport.hpp"
#include "dialogue_hud.hpp"
#include "campaign_native.hpp"
#include "UIGameSP.h"
#include "InventoryOwner.h"
namespace oxrmp::runtime {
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
  auto* o=smart_cast<CGameObject*>(objects.o_get_by_iterator(i));if(o&&!o->getDestroy()&&o->getReady()&&o->cast_stalker()&&o->story_id()==npc->story_id()&&o->cNameSect()==npc->cNameSect())++matches;
 }
 return matches==1?npc:nullptr;
}
bool guest_invite_talk(CActor* actor){
 if(!native::talk_enabled()||native::is_host())return false;
 auto* npc=invite_target(actor);if(!npc)return false;
 const auto level=native::campaign_level(),section=section_id(npc->cNameSect().c_str());std::uint64_t token=0;
 for(const auto& a:native::agent_snapshots())if(a.level==level&&a.kind==AgentKind::stalker&&a.life==AgentLife::alive&&a.story==npc->story_id()&&a.section==section){
  if(token) return false;
  token=a.id;
 }
 if(!token)return false;
 auto offer=native::talk_offer();if(offer.npc==token){native::talk_local("This is the party conversation. Hold Left Alt to choose.");return true;}
 if(offer.npc||!native::talk_invite(level,token)){native::talk_local("Party conversation or invitation pending. No local quest started.");return true;}
 native::talk_local("Invitation sent. Host must look at this NPC and press Left Alt + Enter.");return true;
}
bool host_accept_talk(){
 if(!native::talk_enabled()||!native::is_host())return false;
 const auto request=native::talk_invitation();if(!request)return false;
 auto* a=Actor();auto* npc=invite_target(a);if(!npc||request->invite.level!=native::campaign_level()||request->invite.npc!=talk_agent(npc->ID())){
  native::talk_local("Look at the requested NPC from talking distance.");return true;
 }
 if(!native::talk_accept_invite(*request)){native::talk_local("Conversation invitation expired.");return true;}
 a->TryToTalk(); // native CInventoryOwner::OfferTalk validates; no remotely named task/script
 if(!a->IsTalking()||a->GetTalkPartner()!=a->PersonWeLookingAt())native::talk_local("The NPC did not accept the conversation.");
 return true;
}
bool talk_shortcut(unsigned row) {
 if(!native::talk_enabled()||native::is_host())return false;
 const auto o=native::talk_offer();if(!o.npc)return false;
 if(row<o.options.size())native::talk_request(row);
 return true; // do not also switch weapon or fire a second command
}
inline std::pair<std::uint64_t,std::uint32_t>& invite_displayed(){static std::pair<std::uint64_t,std::uint32_t> v{};return v;}
inline void clear_dialogue(){invite_displayed()={};talk_seen_stamp()={};talk_epoch()=0;dialogue_hud::clear();}
inline void update_dialogue(){
 if(!native::talk_enabled()){clear_dialogue();return;}
 if(talk_epoch()!=native::connection_epoch()){clear_dialogue();talk_epoch()=native::connection_epoch();}
 auto o=native::talk_offer();if(native::is_host()&&o.npc&&(TalkClock::now()-talk_seen_stamp())>std::chrono::seconds(1)){
  native::talk_publish({});o={};
 }
 if(native::is_host()){
  const auto i=native::talk_invitation();
  if(i && invite_displayed()!=std::make_pair(i->peer,i->invite.sequence)){
   invite_displayed()={i->peer,i->invite.sequence};
   std::string name="NPC";
   for(const auto& v:campaign_native::state().agents.slots)if(v.second.id==i->invite.npc&&v.second.life==AgentLife::alive){
     auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(v.first));
     auto* owner=smart_cast<CInventoryOwner*>(obj);
     if(obj&&!obj->getDestroy()&&owner&&obj->story_id()==v.second.story&&section_id(obj->cNameSect().c_str())==v.second.section)
        name=dialogue_view::label(owner->Name(),dialogue_hud::russian(),64);
     break;
   }
   dialogue_hud::push("P"+std::to_string(i->peer)+" > "+name+" | Look at this NPC, Left Alt + Enter to talk.");
  }
 }
 for(auto& row:native::talk_spoken())dialogue_hud::say(std::move(row));
 for(auto& text:native::talk_notices())dialogue_hud::push(std::move(text));
 dialogue_hud::update(o,!native::is_host());
}
}
