#include "shared_task_native_fixture.hpp"
#include "pending_observer_quest_gate.hpp"
#include "pending_resident_book.hpp"
#include "dropin_authority_transport.hpp"
#include "environment_transport.hpp"
#include "ordinary_load.hpp"
#include "menu_session.hpp"
#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <iostream>
#include <thread>
#if __has_include("oxrmp/observer_action.hpp")
#include "oxrmp/observer_action.hpp"
#include "dropin_local_package.hpp"
#include "dropin_member_binding.hpp"
#define OXRMP_TEST_PAIRED_E 1
#endif
using namespace oxrmp;
namespace q=pending_observer_quest;
using Clock=std::chrono::steady_clock;
#define CHECK(x) do{if(!(x)){std::cerr<<"pending observer consent: "<<__LINE__<<" " #x "\n";return 1;}}while(false)
struct Body{};
int main(){
 const party_profile::World world{{1,2},{3,4}};
 personal::Guid campaign{700,414};std::string manifest="cop-local-test";
#ifdef OXRMP_TEST_PAIRED_E
 namespace fs=std::filesystem;
 const auto dir=fs::temp_directory_path()/("oxrmp-pending-contact-"+std::to_string(Clock::now().time_since_epoch().count()));
 CHECK(dropin_local::io::make_private_leaf(dir));
 struct Cleanup{fs::path d;~Cleanup(){native::stop();std::error_code e;fs::remove_all(d,e);}} cleanup{dir};
 const auto transfer=dir/"transfer";const auto lineage=dropin_local::initialize(transfer);
 CHECK(lineage&&dropin_local::claim(transfer,*lineage));campaign=*lineage;
 const std::string session="00000000000000010000000000000002",player="00000000000000050000000000000011";
 const auto member_blob=session+player;const Bytes bytes(member_blob.begin(),member_blob.end());
 CHECK(dropin_local::io::write(dir,"guest.member",bytes));manifest="local-"+session;
 #ifdef _WIN32
 CHECK(!_putenv_s("OXRMP_MANIFEST",manifest.c_str())&&!_putenv_s("OXRMP_LOCAL_DROPIN_DIR",transfer.string().c_str())&&!_putenv_s("OXRMP_HOST_OBSERVER_ACTIONS","1"));
 #else
 CHECK(!setenv("OXRMP_MANIFEST",manifest.c_str(),1)&&!setenv("OXRMP_LOCAL_DROPIN_DIR",transfer.string().c_str(),1)&&!setenv("OXRMP_HOST_OBSERVER_ACTIONS","1",1));
 #endif
#endif
 const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,manifest),wire_version};
 const auto member=personal::bind_guest(profile,campaign,{5,17}),other=personal::bind_guest(profile,campaign,{8,19});CHECK(member&&other);
#ifdef OXRMP_TEST_PAIRED_E
 const auto local=dropin_member::configured_binding(profile,campaign);CHECK(local&&q::same_binding(*local,*member));
#endif
 Endpoint guest;std::uint16_t port=42700;while(port<42750&&!guest.listen(port,profile))++port;
 CHECK(port<42750);guest.close();
 menu_session::Settings cfg;CHECK(menu_session::parse(menu_session::Role::host,"127.0.0.1",std::to_string(port).c_str(),cfg)==menu_session::Input::ok);
 cfg.shared_campaign=true;menu_session::select(cfg);
 CUITalkWnd ui;CurrentGameUI()->top=&ui;
 int server,scene,story;observer_control::Book<Body> book;
 AgentState a;a.id=71;a.level=campaign_level_id(profile.adapter);a.section=section_id("stalker_guide");a.story=7;a.health=1000;a.name="Guide";
 const q::Npc target{15,a.id,a.story,a.section};q::Consent consent;
#ifdef OXRMP_TEST_PAIRED_E
 bool host_near=false;unsigned pulses=0;
#endif
 auto tick=[&]{const float p[]={0.f,0.f,0.f},look[]={0.f,0.f,1.f};native::tick([](const char*){},"zaton",p,look,0,1,Motion::idle,Direction::forward,false,"actors/stalker",{},1.f,{},world);
    if(native::shared_campaign()){native::observe_agent(a);native::publish_agent_scan(true,{{a.id,AgentLife::alive}});
        if(native::canonical_journal_due())if(auto scope=native::canonical_journal_scope())(void)native::observe_canonical_journal(*scope,{});
    }
    guest.poll();if(native::shared_campaign()){
        const auto links=native::observer_control_links();const auto auth=native::companion_authority();observer_control::Scope scope{&server,&scene,&story,auth.session,auth.world,a.level};
        book.sync(scope,links,[](const auto&){return std::make_unique<Body>();});
        for(std::size_t n=0;n<links.size;++n)if(auto l=book.lease(links.members[n].offer.token)){
            native::observer_control(*l);if(native::observer_control_active(*l))native::observer_feedback(*l,{{0,0,0},0,1000},0);
#ifdef OXRMP_TEST_PAIRED_E
            native::handle_observer_action(*l,[&](const personal::Binding& binding,observer_action::Kind kind)->observer_action::Outcome{
                using R=observer_action::Result;
                if(kind!=observer_action::Kind::use_nearby)return R::denied;
                ++pulses;if(!host_near)return R::host_too_far;
                if(actor.talking)return R::busy;
                const auto admitted=consent.submit(*l,binding,target,Clock::now());
                return admitted==q::Admission::accepted?R::talk_requested:admitted==q::Admission::busy?R::busy:R::denied;
            });
#endif
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(2));};
 auto wait=[&](auto condition){auto end=Clock::now()+std::chrono::seconds(4);while(Clock::now()<end){tick();if(condition())return true;}return false;};
 tick();CHECK(native::is_host()&&native::shared_campaign());
 EnvironmentState sky;sky.level=a.level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
 CHECK(native::observe_environment(sky)&&native::observe_journal({}));
 native::stage_dropin_base(profile,campaign,{native::connection_epoch(),a.level,678,1024,1});
#ifdef OXRMP_TEST_PAIRED_E
 CHECK(guest.connect_dropin(port,profile,"127.0.0.1",true,true,true));
#else
 CHECK(guest.connect_dropin(port,profile,"127.0.0.1",true,true));
#endif
 CHECK(wait([&]{return guest.dropin_snapshot_complete();}));const auto exact=*guest.dropin_offer();
 CHECK(guest.request_observer_control(exact));CHECK(wait([&]{return guest.observer_control_view(exact).has_value();}));
 const auto lease=book.lease(exact.token);CHECK(lease&&native::observer_control_active(*lease));
 const auto now=Clock::now();
 // The native contact/binding callback supplies this local tuple; it is not
 // a remote packet with NPC/task ID. The actual E receipt path is validated
 // in the paired observer action transport test. Queueing alone does nothing.
 CHECK(consent.submit(*lease,*member,target,now)==q::Admission::accepted);
 CHECK(consent.submit(*lease,*member,target,now)==q::Admission::busy&&!actor.talking&&!scripts&&!rewards);
 CHECK(consent.pending(now));CHECK(!consent.pending(now+std::chrono::seconds(8)));
 // No implicit callback, and expiry cannot be resumed by a delayed host key.
 CHECK(consent.confirm(now+std::chrono::seconds(8))&&!consent.dispatch(now+std::chrono::seconds(8))&&!scripts);
 CHECK(consent.submit(*lease,*member,target,now)==q::Admission::accepted);
 CHECK(consent.confirm(now)&&!consent.dispatch(now+q::Consent::dispatch_window)); // a suspended frame cannot replay a confirmed key
 CHECK(consent.submit(*lease,*member,target,now)==q::Admission::accepted);
 CHECK(!consent.dispatch(now)&&consent.confirm(now));auto rejected=consent.dispatch(now);auto moved=target;++moved.agent;
 CHECK(rejected&&!rejected->matches(*lease,*member,moved)&&!rejected->matches(*lease,*other,target)&&!consent.dispatch(now)&&!scripts);
#ifdef OXRMP_TEST_PAIRED_E
 // Real paired-observer typed E receipt through the native host bridge.
 // Local NPC contact and host reach are fixture values; actual CDB/native
 // identity verification is covered separately. Nothing runs stock CUI
 // until the host explicitly consumes the consent below.
 CHECK(guest.request_observer_pairing(exact,*member)&&wait([&]{return guest.observer_pairing_ready(exact);}));
 CHECK(guest.submit_observer_action(exact,observer_action::Kind::use_nearby));
 CHECK(wait([&]{auto reply=guest.observer_action_receipt(exact);return reply&&reply->result==observer_action::Result::host_too_far;}));
 CHECK(pulses==1&&!consent.raw()&&!scripts);
 const auto cooldown=Clock::now()+std::chrono::milliseconds(350);while(Clock::now()<cooldown)tick();
 host_near=true;CHECK(guest.submit_observer_action(exact,observer_action::Kind::use_nearby));
 CHECK(wait([&]{auto reply=guest.observer_action_receipt(exact);return reply&&reply->result==observer_action::Result::talk_requested;}));
 CHECK(pulses==2&&consent.pending(Clock::now())&&!scripts&&!actor.talking);
#else
 CHECK(consent.submit(*lease,*member,target,now)==q::Admission::accepted);
#endif
 CHECK(!consent.dispatch(Clock::now())&&consent.confirm(Clock::now())&&consent.confirm(Clock::now()));
 const auto granted=consent.dispatch(Clock::now());CHECK(granted&&granted->matches(*lease,*member,target)&&!consent.dispatch(Clock::now())&&!scripts);
 // Fixture host's explicit acceptance opens the ORIGINAL native CUI path;
 // local AskQuestion goes through production dialogue_native.inc, not a
 // separate quest command. The only fixture substitute is stock scene/Lua
 // data and the RunTalkDialog open, as in shared_quest_native_fixture.
 actor.talking=true;ui.rows();ui.OXRMP_Update();ui.box.m_ClickedQuestionID="accept";ui.AskQuestion();
 CHECK(scripts==1&&!rewards&&native::journal()&&native::journal()->rows.front().phase==QuestPhase::active);
 CHECK(wait([&]{const auto journal=guest.dropin_journal_view(exact);return journal&&journal->rows.size()==1&&journal->rows[0].phase==QuestPhase::active;}));
 CHECK(!guest.id()&&!guest.is_ready()&&native::peer_identities().size()==1);
 // Revoked controlled body never satisfies the old pending consent.
 CHECK(consent.submit(*lease,*member,target,Clock::now())==q::Admission::accepted);
 native::ordinary_load_begin();CHECK(wait([&]{return !guest.dropin_offer();}));
 CHECK(consent.confirm(Clock::now())&&!consent.dispatch(Clock::now())&&!guest.dropin_journal_view(exact)&&scripts==1&&!rewards);
 native::stop();guest.close();std::cout<<"OBSERVED_STOCK_QUEST_CONSENT_ONLY: host explicit native CUI choice, common journal, no admitted guest or replay\n";
#ifdef OXRMP_TEST_PAIRED_E
 std::cout<<"PAIRED_E_TO_STOCK_HOST_DIALOGUE_OK\n";
#endif
}
