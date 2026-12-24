// Level.cpp only, after pending_resident_actor.hpp. The observer remains a
// private native body with no stock actor, inventory, task callback or Ready.
#include "pending_observer_quest_api.hpp"
#include "pending_observer_quest_gate.hpp"
#include "oxrmp/observer_action.hpp"
namespace oxrmp::runtime {
namespace pending_quest_native {
using namespace pending_observer_quest;
using Result=observer_action::Result;
Consent consent;
inline Npc key(const resident::NpcContact& c){return {c.native_id,c.agent,c.story,c.section};}
inline std::string label(const CInventoryOwner& owner,bool ru){
    const auto text=dialogue_view::label(owner.Name(),ru,64);return text.empty()?"NPC":text;
}
template<class T> inline void note(const char* en,const T* ru){native::talk_local(journal_view::tr(dialogue_hud::russian(),en,ru));}
// Returned owner is used only in the same synchronous game-thread stack.
// Never save it across a frame, stock dialogue callback, load or offer revocation.
struct HostCheck {Result result=Result::denied;CInventoryOwner* owner=nullptr;};
HostCheck host_access(const Npc& target){
    if(!native::is_host()||!native::shared_campaign()||!g_pGameLevel||campaign_actions_blocked()||!target.valid())return {};
    if(!talk_input(g_actor)||g_actor->IsTalking()||!CurrentGameUI()||CurrentGameUI()->TopInputReceiver()||
       !smart_cast<CUIGameSP*>(CurrentGameUI())||journal_open()||native::talk_invitation()||native::talk_offer().npc)return {Result::busy,nullptr};
    const auto& s=campaign_native::state();auto slot=s.agents.slots.find(target.native_id);
    if(!native::agent_scan_verified()||slot==s.agents.slots.end()||slot->second.hostile_to_host||slot->second.story!=target.story||
       slot->second.section!=target.section||talk_agent(target.native_id)!=target.agent)return {Result::no_target,nullptr};
    auto* npc=smart_cast<CGameObject*>(Level().Objects.net_Find(target.native_id));auto* owner=smart_cast<CInventoryOwner*>(npc);
    if(!npc||!owner||npc->getDestroy()||!npc->getReady()||!npc->cast_stalker()||!npc->cast_entity_alive()||!npc->cast_entity_alive()->g_Alive()||
       npc->story_id()!=target.story||section_id(npc->cNameSect().c_str())!=target.section||!owner->IsTalkEnabled())return {Result::no_target,nullptr};
    if(owner->IsTalking())return {Result::busy,nullptr};
    // Exact story NPC has already been selected by the detached body proof.
    // The real HOST actor still needs stock talking distance + unobstructed ray.
    if(!campaign_talk_access(target.native_id))return {Result::host_too_far,owner};
    return {Result::talk_requested,owner};
}
void refused(HostCheck c){
    if(c.result==Result::host_too_far)note("Observer found an NPC. Host: approach within 2 m with clear sight; ask them to press E again.",
        u8"Наблюдатель нашёл NPC. Хост: подойдите на 2 м без препятствий, пусть он повторит E.");
    else if(c.result==Result::busy)note("Observer dialogue unavailable while the host is busy. Ask them to retry.",u8"Хост занят. Пусть наблюдатель повторит запрос.");
    else if(c.result==Result::no_target)note("Observer dialogue target changed. No conversation started.",u8"Собеседник наблюдателя изменился. Диалог не запущен.");
    else note("Observer dialogue request expired. No conversation started.",u8"Запрос наблюдателя истёк. Диалог не запущен.");
}
}
observer_action::Result pending_observer_talk_request(const observer_control::Lease& lease,const personal::Binding& binding,const resident::NpcContact& contact) noexcept{
 using namespace pending_quest_native;
 bool enqueued=false;
 try{
    if(campaign_actions_blocked()||contact.frame!=Device.dwFrame||!lease.same_lifetime(contact.lease)||
       !native::observer_control_active(lease)||lease.session()!=native::connection_epoch()||lease.world()!=native::ground_generation())return Result::denied;
    const auto bound=native::observer_action_binding(lease);if(!bound||!same_binding(*bound,binding))return Result::denied;
    const auto npc=key(contact);const auto checked=host_access(npc);
    if(checked.result!=Result::talk_requested){refused(checked);return checked.result;}
    const auto queued=consent.submit(lease,binding,npc,Consent::Clock::now());
    if(queued==pending_observer_quest::Admission::busy)return Result::busy;
    if(queued!=pending_observer_quest::Admission::accepted)return Result::denied;
    enqueued=true;
    const bool ru=dialogue_hud::russian();
    const auto name=label(*checked.owner,ru);
    native::talk_local(std::string(journal_view::tr(ru,"Observer: ",u8"Наблюдатель: "))+name+
        journal_view::tr(ru,". Host: Left Alt+Enter (8 s). Choose replies here.",u8". Хост: левый Alt+Enter (8 с). Ответ выбирает хост."));
    return Result::talk_requested;
 }catch(...){if(enqueued)consent.clear();return Result::denied;}
}
void pending_observer_clear_talk()noexcept{pending_quest_native::consent.clear();}
namespace pending_quest_native {
void execute_confirmed(const Prompt& prompt){
 try{
    const auto live=resident::pending_residents().current_lease(prompt.lease.offer().token);
    if(!live||!prompt.lease.same_lifetime(*live)||!native::observer_control_active(*live)){refused({});return;}
    const auto member=native::observer_action_binding(*live);
    const auto contact=resident::pending_residents().nearest_npc(*live);
    if(!member||!contact||contact->frame!=Device.dwFrame||!live->same_lifetime(contact->lease)||
       !prompt.matches(*live,*member,key(*contact))){refused({Result::no_target,nullptr});return;}
    const auto checked=host_access(prompt.npc);
    if(checked.result!=Result::talk_requested){refused(checked);return;}
    auto* host=g_actor;auto* partner=checked.owner;
    // The only actual stock operation. It belongs to the confirmed HOST
    // actor's normal talk window. Never execute a remote choice, pass a guest
    // into CoP Lua, change g_actor, create personal rewards or transfer items.
    host->RunTalkDialog(partner,false);
    if(g_actor==host&&host->IsTalking()&&host->GetTalkPartner()==partner)
        note("Observer dialogue confirmed. Choose the reply in the host game; the observer sees the shared journal.",
            u8"Диалог наблюдателя подтверждён. Выберите ответ в игре хоста; наблюдатель видит общий журнал.");
    else note("The stock NPC did not accept the conversation. Ask the observer to press E again.",u8"NPC не принял диалог. Пусть наблюдатель повторит E.");
 }catch(...){refused({});}
}
}
void pending_observer_update_talk(){
 using namespace pending_quest_native;
 if(!consent.raw())return;
 const auto now=Consent::Clock::now();
 if(consent.confirmed()){
    const auto prompt=consent.dispatch(now); // consumes before every native callback
    if(!prompt||campaign_actions_blocked()||!native::is_host()||!native::shared_campaign()){refused({});return;}
    execute_confirmed(*prompt);return;
 }
 const auto* p=consent.pending(now);
 if(!p||!native::is_host()||!native::shared_campaign()||campaign_actions_blocked()||
    !native::observer_control_active(p->lease)||!g_actor||g_actor->IsTalking()||native::talk_invitation()||native::talk_offer().npc){
    consent.clear();return;
 }
}
bool pending_observer_confirm_talk(){
 using namespace pending_quest_native;
 if(!consent.raw())return false;
 try{
    if(campaign_actions_blocked()||!native::is_host()||!native::shared_campaign()){consent.clear();refused({});return true;}
    if(!consent.confirm(Consent::Clock::now())||!consent.confirmed())refused({});
 }catch(...){consent.clear();}
 return true;
}
}
