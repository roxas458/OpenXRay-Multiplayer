// Actual production host bridge and a real ENet pending guest. The fixture
// supplies typed host observations, not a retail save or a running CActor.
#include "bridge.hpp"
#include "checkpoint_transport.hpp"
#include "dropin_authority_transport.hpp"
#include "environment_transport.hpp"
#include "menu_session.hpp"
#include "ordinary_load.hpp"
#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace fs=std::filesystem;
#define CHECK(x) do{if(!(x)){std::cerr<<"drop-in journal order "<<__LINE__<<": " #x "\n";return 1;}}while(false)
namespace {
bool set(const char* key,const char* value){
#ifdef _WIN32
    return !_putenv_s(key,value);
#else
    return !setenv(key,value,1);
#endif
}
}
int main(){
    const auto dir=fs::temp_directory_path()/("oxrmp-canonical-journal-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));
    struct Clean {fs::path d;~Clean(){native::stop();std::error_code ec;fs::remove_all(d,ec);}} clean{dir};
    CHECK(set("OXRMP_MANIFEST","canonical-journal-order")&&set("OXRMP_LOCAL_DROPIN","1")&&set("OXRMP_LOCAL_DROPIN_DIR",dir.string().c_str()));
    const party_profile::World world{{31,32},{41,42}};const party_profile::Guid campaign{51,52};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"canonical-journal-order"),wire_version};
    Endpoint finder;std::uint16_t port=43300;while(port<43400&&!finder.listen(port,profile))++port;
    CHECK(port<43400);finder.close();
    menu_session::Settings settings;settings.shared_campaign=true;settings.role=menu_session::Role::host;settings.port=port;menu_session::select(settings);
    const float p[]{0.f,0.f,0.f},look[]{0.f,0.f,1.f};
    auto tick=[&]{native::tick([](const char*){},"zaton",p,look,0,1,Motion::idle,Direction::forward,false,"actors/test",{},1.f,{},world);};
    tick();CHECK(native::is_host()&&native::shared_campaign()&&native::session_ready()&&native::connection_epoch());
    const auto level=native::campaign_level();EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={91,92};
    CHECK(native::observe_environment(sky)&&native::publish_agent_scan(true,{}));
    JournalBook active;active.rows.push_back({{81,90,0},0,QuestPhase::active,true,"Medicine","Return"});
    CHECK(native::observe_journal(active));const auto before=native::journal();CHECK(before&&before->rows==active.rows);
    const bootstrap::BaselineId base{native::connection_epoch(),level,70001,5000,1};
    Endpoint guest;CHECK(guest.connect_dropin(port,profile,"127.0.0.1",true));
    auto until=[&](auto predicate,unsigned ms){
        const auto end=std::chrono::steady_clock::now()+std::chrono::milliseconds(ms);
        do{tick();guest.poll();if(predicate())return true;std::this_thread::sleep_for(std::chrono::milliseconds(2));}while(std::chrono::steady_clock::now()<end);
        return false;
    };
    const auto pre_stage=native::canonical_journal_scope();CHECK(pre_stage);
    native::stage_dropin_base(profile,campaign,base);
    const auto post_stage=native::canonical_journal_scope();CHECK(post_stage&&!(*post_stage==*pre_stage));
    CHECK(native::canonical_journal_due()&&native::journal()==before);
    // RED on original bridge: ordinary tick eagerly publishes the old active
    // same-generation edition despite no verified post-stage native scan.
    CHECK(!until([&]{return bool(guest.dropin_offer());},450));
    CHECK(!native::observe_canonical_journal(*pre_stage,active)); // read began before exact stage
    CHECK(native::journal()==before);
    JournalBook completed=active;completed.rows[0].phase=QuestPhase::completed;
    completed.rows.push_back({{82,91,0},0,QuestPhase::active,true,"Successor","Visit the guide"});
    // A native dialogue proof can publish real shared progress but it is NOT
    // the exact post-stage passive canonical scan required to publish an offer.
    CHECK(native::observe_journal(completed));
    const auto current=native::journal();CHECK(current&&current->rows==completed.rows);
    CHECK(!until([&]{return bool(guest.dropin_offer());},350));
    // Re-stage the same exact native save. The old observation stamp may not
    // be used even though both transport world and BaselineId are identical.
    native::stage_dropin_base(profile,campaign,base);
    CHECK(!native::observe_canonical_journal(*post_stage,completed));
    CHECK(!until([&]{return bool(guest.dropin_offer());},350));
    auto exact=native::canonical_journal_scope();CHECK(exact&&!(*exact==*post_stage));
    CHECK(native::publish_agent_scan(true,{})); // refresh independently verified complete native census
    CHECK(native::observe_canonical_journal(*exact,completed));
    CHECK(!native::canonical_journal_due()&&native::journal()==current);
    CHECK(until([&]{return guest.dropin_snapshot_complete();},2500));
    auto offer=guest.dropin_offer();CHECK(offer&&offer->base==base&&offer->quests==2&&!guest.id()&&!guest.is_ready());
    CHECK(until([&]{auto j=guest.dropin_journal_view(*offer);return j&&j->rows==completed.rows;},2500));
    native::invalidate_journal_observation();CHECK(native::journal()==current); // same last HUD book/revision retained
    CHECK(until([&]{return !guest.dropin_journal_view(*offer)&&guest.dropin_snapshot_complete();},1000));
    auto fresh=native::canonical_journal_scope();CHECK(fresh&&native::observe_canonical_journal(*fresh,completed)&&native::journal()==current);
    CHECK(until([&]{auto j=guest.dropin_journal_view(*offer);return j&&j->revision==current->revision;},2500));
    native::ordinary_load_begin();CHECK(!native::canonical_journal_scope()&&!native::observe_canonical_journal(*exact,completed));
    CHECK(until([&]{return !guest.dropin_offer();},2000)&&!native::journal()&&!guest.is_ready()&&native::sync_members().empty());
    // Free Play uses its original ordinary journal path; neither the canonical
    // host observation route nor the drop-in staging API can modify that HUD.
    native::stop();guest.close();CHECK(set("OXRMP_LOCAL_DROPIN","0"));settings.shared_campaign=false;menu_session::select(settings);tick();
    CHECK(native::is_host()&&!native::shared_campaign()&&native::session_ready());
    CHECK(native::observe_journal(active));const auto free_play=native::journal();CHECK(free_play&&free_play->epoch==0&&free_play->rows==active.rows);
    native::invalidate_journal_observation();native::stage_dropin_base(profile,campaign,base);
    CHECK(native::journal()==free_play&&!native::canonical_journal_scope()&&!native::canonical_journal_due()&&!native::observe_canonical_journal(*exact,completed));
    CHECK(native::journal()==free_play);
    std::cout<<"DROPIN_CANONICAL_JOURNAL_ORDER_OK old stage, dirty observation and stock load fenced; last edition unchanged\n";
    return 0;
}
