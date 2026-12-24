// Real pinned stock CSE_ALifeItem constructors, no stock object factory method,
// xrServer registration, frontend, ALife, Lua, or remote inventory mutation.
#include "StdAfx.h"
#include "resident_medkit.hpp"
#include "resident_inventory.hpp"
#include "oxrmp/personal_profile_store.hpp"
#include "oxrmp/campaign.hpp"
#include <chrono>
#include <filesystem>
#include <cstdio>
#ifndef MASTER_GOLD
extern SFillPropData fp_data;
#endif
using namespace oxrmp;
namespace ri=resident_inventory;
namespace {
struct NoSpawn final:CObjectItemAbstract{
    NoSpawn():CObjectItemAbstract(CLSID_IITEM_MEDKIT,"resident_test_medkit"){}
    ObjectFactory::ClientObjectBaseClass* client_object()const override{std::abort();}
    CSE_Abstract* server_object(LPCSTR)const override{std::abort();}
};
struct Catalog final:CObjectFactory{void enable(){
    const auto it=std::find_if(m_clsids.begin(),m_clsids.end(),[](auto* item){return item->clsid()==CLSID_IITEM_MEDKIT;});
    if(it==m_clsids.end())std::abort();
    auto* prior=*it;m_clsids.erase(it);xr_delete(prior);m_actual=false;add(xr_new<NoSpawn>());
}};
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"resident inventory line %d: %s\n",__LINE__,#x);return 1;}}while(false)
unsigned medkits(const personal::State& s){unsigned n=0;for(auto& i:s.items)if(i.kind==personal::Kind::medkit)n+=i.count;return n;}
int run(){
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"resident-inventory"),wire_version};
    const personal::Guid campaign{5,6};auto a=personal::bind_guest(profile,campaign,{10,11}),b=personal::bind_guest(profile,campaign,{12,13});CHECK(a&&b);
    lifetime::Owner one,two;const resident::Link alice{2,one.mark()},bob{3,two.mark()};
    auto peer2=ri::Point{3,0,0};bool open=true,changes=true,reachable=true;
    auto guard=[&](const ri::Scope& s){return open&&s.world==1&&s.session==9;};
    auto allowed=[&](const ri::Scope& s){return guard(s)&&changes;};
    auto pose=[&](const resident::Link& link)->std::optional<ri::Point>{
        if(link.id==2&&link.socket.same(one.mark()))return ri::Point{1,0,0};
        if(link.id==3&&link.socket.same(two.mark()))return peer2;
        return {};
    };
    using Book=ri::NativeBook;
    auto source=personal::starter(),dest=personal::starter();
    dest.items.erase(std::find_if(dest.items.begin(),dest.items.end(),[](auto& i){return i.kind==personal::Kind::medkit;}));
    CHECK(personal::valid(dest));
    // An entirely separate stock item exists. Private inventory cannot refer
    // to it, and constructor/move operations never register or mutate it.
    CSE_ALifeItem untouched("medkit");untouched.init();untouched.ID=77;untouched.ID_Parent=88;
    auto alice_record=personal::Record{7,source},bob_record=personal::Record{8,dest};
    // Real private files, synthetic checkpoint keys: no retail world save is
    // created here. Both participants start at independently witnessed revisions.
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("oxrmp-native-group-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{dir};
    personal::Store store(dir);
    CHECK(store.join(*a,personal::Arrival::first).status==personal::Status::created&&store.join(*b,personal::Arrival::first).status==personal::Status::created);
    for(std::uint32_t rev=1;rev<7;++rev)CHECK(store.update(*a,rev,source).status==personal::Status::updated);
    for(std::uint32_t rev=1;rev<8;++rev)CHECK(store.update(*b,rev,dest).status==personal::Status::updated);
    const personal::CheckpointKey first{campaign_level_id(profile.adapter),111,500},second{campaign_level_id(profile.adapter),222,600};
    auto reach=[&](const ri::Point&,const ri::Point&){return reachable;};
    Book book({profile,campaign,9,1},guard,allowed,pose,reach);
    Book duplicate({profile,campaign,9,1},guard,allowed,pose,reach);
    auto aa=book.enroll({alice,*a,alice_record}),bb=book.enroll({bob,*b,bob_record});CHECK(aa&&bb&&!duplicate.enroll({alice,*a,alice_record}));
    CHECK(book.inspect(*aa).size()==1&&book.inspect(*bb).empty());
    CHECK(!book.enroll({bob,*a,alice_record})&&!book.enroll({alice,*b,bob_record}));
    auto kit=book.inspect(*aa).front();const auto instance=kit.instance();
    auto baseline=book.snapshot();CHECK(baseline&&book.current(*baseline)&&baseline->members().size()==2);
    peer2={3.001f,0,0};CHECK(!book.transfer(*aa,kit,*bb)&&book.current(*baseline));
    peer2={3,0,0};reachable=false;CHECK(!book.transfer(*aa,kit,*bb));reachable=true;auto delivered=book.transfer(*aa,kit,*bb);CHECK(delivered&&delivered->instance()==instance&&!book.current(*baseline));
    CHECK(!book.transfer(*aa,kit,*bb)&&book.inspect(*aa).empty()&&book.inspect(*bb).size()==1);
    auto sidecar=book.snapshot();CHECK(sidecar&&sidecar->members()[0].expected_revision==7&&sidecar->members()[1].expected_revision==8);
    CHECK(sidecar->members()[0].state==dest&&sidecar->members()[1].state==source);
    CHECK(!book.checkpoint_members<personal::CheckpointMember>(*sidecar));changes=false;
    auto swapped=book.checkpoint_members<personal::CheckpointMember>(*sidecar);CHECK(swapped&&store.seal_checkpoint(profile,campaign,first,*swapped).status==personal::Status::created);
    CHECK(store.load_checkpoint(profile,campaign,first).members[0].state==dest);
    CHECK(store.join(*a,personal::Arrival::returning).record->state==source&&store.join(*b,personal::Arrival::returning).record->state==dest);
    changes=true;
    // Same physical object on ground, private observation/receipt, no mid-drop
    // common snapshot that could silently discard the item on rollback.
    auto ground=book.drop(*bb,*delivered);CHECK(ground&&ground->instance()==instance&&ground->position()==peer2&&!book.snapshot()&&!book.current(*sidecar));
    CHECK(book.inspect(*bb).empty()&&book.visible(*aa).size()==1&&!book.drop(*bb,*delivered));
    peer2={3,0,0};reachable=false;CHECK(!book.pickup(*aa,*ground));reachable=true;auto taken=book.pickup(*aa,*ground);CHECK(taken&&taken->instance()==instance);
    CHECK(!book.pickup(*aa,*ground)&&!book.pickup(*bb,*ground)&&!book.transfer(*aa,kit,*bb));
    // Seal isn't a write authority. The snapshot can still be compared while
    // all mutating operations are fenced; its record contains the original
    // donor state exactly and the empty recipient state exactly.
    auto recovered=book.snapshot();CHECK(recovered&&recovered->members()[0].state==source&&recovered->members()[1].state==dest);
    // No disk or checkpoint member publication without the actual save fence.
    CHECK(!book.checkpoint_members<personal::CheckpointMember>(*recovered));
    changes=false;auto members=book.checkpoint_members<personal::CheckpointMember>(*recovered);
    CHECK(members&&members->size()==2&&(*members)[0].expected_revision==7&&(*members)[0].state==source);
    CHECK(store.seal_checkpoint(profile,campaign,second,*members).status==personal::Status::created);
    const auto old=store.load_checkpoint(profile,campaign,first),now=store.load_checkpoint(profile,campaign,second);
    CHECK(old.status==personal::Status::restored&&now.status==personal::Status::restored&&old.members[0].state==dest&&now.members[0].state==source);
    CHECK(medkits(old.members[0].state)+medkits(old.members[1].state)==1&&medkits(now.members[0].state)+medkits(now.members[1].state)==1);
    CHECK(book.current(*recovered)&&!book.transfer(*aa,*taken,*bb)&&!book.drop(*aa,*taken));changes=true;
    auto final_transfer=book.transfer(*aa,*taken,*bb);CHECK(final_transfer);
    // Offline donor does not recreate starter gear. Explicit re-enrollment with
    // original persisted baseline and a new socket keeps the current bag empty.
    one.retire();CHECK(book.inspect(*aa).empty());one=lifetime::Owner{};
    auto reconnect=book.enroll({resident::Link{2,one.mark()},*a,alice_record});CHECK(reconnect&&book.inspect(*reconnect).empty());
    CHECK(!book.transfer(*aa,kit,*bb)); // old incarnation
    auto pending=book.snapshot();CHECK(pending&&medkits(pending->members()[0].state)==0&&medkits(pending->members()[1].state)==1);
    // Old epoch and old scope never authorize claims even if peer IDs match.
    open=false;CHECK(!book.snapshot()&&!book.current(*pending)&&!book.drop(*bb,*final_transfer));open=true;CHECK(!book.snapshot()&&!book.drop(*bb,*final_transfer));
    CHECK(untouched.ID==77&&untouched.ID_Parent==88&&untouched.m_fCondition==1.f&&untouched.can_save());
    CHECK(!g_actor&&!g_pGameLevel&&!g_ai_space);
    return 0;
}
}
int main(){
    static_assert(!std::is_convertible_v<ri::NativeMedkit*,CSE_Abstract*>);
    Memory._initialize();static char args[]="";Core.Params=args;GEnv.isDedicatedServer=true;
    int rc=0;{
        static char cfg[]="[medkit]\nclass=II_MEDKI\ninv_weight=0.3\ncost=150\nmax_uses=1\n";
        IReader reader(cfg,sizeof(cfg)-1);CInifile settings(&reader);pSettings=&settings;
        auto* cat=xr_new<Catalog>();g_object_factory=cat;cat->enable();
#ifndef MASTER_GOLD
        ++fp_data.counter;
#endif
        rc=run();
        if(!rc){
            // Effective inherited protected metadata disables native additions.
            static char bad[]="[parent]\ncustom_data=blocked.ltx\n[medkit]:parent\nclass=II_MEDKI\ninv_weight=0.3\ncost=150\n";
            IReader r(bad,sizeof(bad)-1);CInifile protected_config(&r);pSettings=&protected_config;
            if(ri::NativeMedkit::create())rc=2;
            pSettings=&settings;
        }
#ifndef MASTER_GOLD
        --fp_data.counter;
#endif
        xr_delete(g_object_factory);pSettings=nullptr;
    }Memory._destroy();
    if(!rc)std::puts("NATIVE_RESIDENT_INVENTORY_OK private real CSE; direct transfer/drop/pickup, custody and checkpoint state; stock unchanged");
    return rc;
}
