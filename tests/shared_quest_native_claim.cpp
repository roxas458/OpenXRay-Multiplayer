#include "shared_task_native_fixture.hpp"
#include "menu_session.hpp"
#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace oxrmp;
using Clock=std::chrono::steady_clock;
#define CHECK(x) do{if(!(x)){std::cerr<<"native claim failure at "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
 const party_profile::World world{{1,2},{3,4}};
 const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"cop-local-test"),wire_version};
 Endpoint guest;std::uint16_t port=38570;while(port<38600&&!guest.listen(port,profile))++port;
 CHECK(port<38600);guest.close();
 menu_session::Settings cfg;CHECK(menu_session::parse(menu_session::Role::host,"127.0.0.1",std::to_string(port).c_str(),cfg)==menu_session::Input::ok);
 cfg.shared_campaign=true;menu_session::select(cfg);
 CUITalkWnd ui;CurrentGameUI()->top=&ui;actor.talking=true;
 unsigned sequence=0;DialogueReply reply;unsigned events=0;
 AgentState a;a.id=71;a.level=campaign_level_id(profile.adapter);a.section=section_id("stalker_guide");a.story=7;a.health=1000;a.name="Guide";
 auto tick=[&]{const float p[]={0.f,0.f,0.f},look[]={0.f,0.f,1.f};native::tick([](const char*){},"zaton",p,look,0,1,Motion::idle,Direction::forward,false,"actors/stalker",{},1.f,{},world);
    if(native::shared_campaign())native::observe_agent(a);
    for(auto& m:guest.poll()){if(m.kind==Kind::welcome)guest.ready();if(m.kind==Kind::dialogue_reply)reply=m.reply;if(m.kind==Kind::dialogue_event)++events;}
    if(guest.is_ready()){Pose pose;pose.sequence=++sequence;pose.look={0,0,1000};guest.publish(pose);}
    std::this_thread::sleep_for(std::chrono::milliseconds(2));};
 auto wait=[&](auto condition){auto end=Clock::now()+std::chrono::seconds(3);while(Clock::now()<end){tick();if(condition())return true;}return false;};
 auto pump=[&](unsigned ms){auto end=Clock::now()+std::chrono::milliseconds(ms);while(Clock::now()<end)tick();};
 tick();CHECK(guest.connect(port,profile));CHECK(wait([&]{return guest.is_ready()&&guest.ground_generation()&&native::peer_identities().size()==2;}));pump(120);
 ui.rows();ui.OXRMP_Update();CHECK(wait([&]{return guest.dialogue_offer().npc!=0;}));
 auto submit=[&](unsigned seq){const auto offer=guest.dialogue_offer();return guest.request_dialogue({seq,offer.generation,offer.level,offer.npc,offer.dialogue,section_id("accept")});};
 // The native host moves out of legal interaction range after building the
 // offer. A network choice must not even call a stock callback in that state.
 CHECK(submit(1));pump(100);deny_quest_contact=true;
 CHECK(!ui.OXRMP_Commit(true));CHECK(wait([&]{return reply.sequence==1;}));
 CHECK(reply.result==DialogueResult::unavailable&&!preconditions&&!scripts&&!events);
 deny_quest_contact=false;pump(300);
 // The stock precondition itself closes the UI. No old CUI may execute the
 // original action after this callback invalidates the native contact.
 CHECK(submit(2));pump(100);hide_in_precondition=true;
 CHECK(!ui.OXRMP_Commit(true));CHECK(wait([&]{return reply.sequence==2;}));
 CHECK(preconditions==1&&!scripts&&!events&&!native::journal());
 hide_in_precondition=false;actor.talking=true;ui.rows();ui.OXRMP_Update();pump(300);
 // The UI can also retain all its pointers while the host invalidates the
 // offer generation. Exact post-callback participant claim must reject it.
 CHECK(submit(3));pump(100);replace_offer_in_precondition=true;
 CHECK(!ui.OXRMP_Commit(true));CHECK(wait([&]{return reply.sequence==3;}));
 CHECK(reply.result==DialogueResult::stale&&preconditions==2&&!scripts&&!events);
 replace_offer_in_precondition=false;pump(300);
 // Deliberate new choice from the still-admitted participant succeeds only once.
 CHECK(submit(4));pump(100);CHECK(ui.OXRMP_Commit(true));CHECK(!ui.OXRMP_Commit(true));
 CHECK(wait([&]{return reply.sequence==4&&guest.journal()&&events==1;}));
 CHECK(reply.result==DialogueResult::accepted&&preconditions==3&&scripts==1&&!rewards&&guest.journal()->rows.size()==1&&guest.journal()->rows.front().phase==QuestPhase::active);
 native::stop();guest.close();std::cout<<"Native guest claim before callbacks; changed native context refuses; explicit retry grants common quest once\n";
}
