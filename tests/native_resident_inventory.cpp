// Real pinned stock CSE_ALifeItem constructors, no stock object factory method,
// xrServer registration, frontend, ALife, Lua, or remote inventory mutation.
#include "StdAfx.h"
#include "resident_medkit.hpp"
#include "resident_inventory.hpp"
#include "pending_inventory_actions.hpp"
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
    std::uint32_t world=1;std::uint64_t session=9;
    auto guard=[&](const ri::Scope& s){return open&&s.world==world&&s.session==session;};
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
    std::optional<Book::Member> old_member;
    std::optional<Book::Carry> old_carried;
    std::optional<Book::Ground> old_ground;
    const auto birth_start=ri::NativeMedkit::creations();CHECK(!ri::NativeMedkit::living());
    {
    Book book({profile,campaign,9,1},guard,allowed,pose,reach,ri::Origin::new_members);
    Book duplicate({profile,campaign,9,1},guard,allowed,pose,reach,ri::Origin::new_members);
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
    old_member=bb;old_carried=final_transfer;old_ground=ground;
    CHECK(ri::NativeMedkit::living()==1&&ri::NativeMedkit::creations()==birth_start+1);
    // Old epoch and old scope never authorize claims even if peer IDs match.
    open=false;CHECK(!book.snapshot()&&!book.current(*pending)&&!book.drop(*bb,*final_transfer));open=true;CHECK(!book.snapshot()&&!book.drop(*bb,*final_transfer));
    } // actual native CSE destructed before restoring a new world
    CHECK(old_member&&old_carried&&old_ground&&!ri::NativeMedkit::living());
    one.retire();two.retire();one=lifetime::Owner{};two=lifetime::Owner{};
    const resident::Link alice_new{2,one.mark()},bob_new{3,two.mark()};
    session=10;world=3;changes=false;
    const personal::CheckpointKey missing{first.level,333,700};
    auto missing_witness=[&](const ri::Scope& s,personal::CheckpointKey k){return guard(s)&&ri::same_checkpoint(k,missing);};
    const std::vector<personal::Binding> roster{*b,*a}; // host-local authorized roster; stored order independent
    {
        Book no_save({profile,campaign,session,world},guard,allowed,pose,reach,ri::Origin::returning_checkpoint);
        CHECK(!no_save.restore_checkpoint(store,missing,roster,missing_witness)&&!no_save.snapshot());
        changes=true;CHECK(!no_save.enroll({alice_new,*a,alice_record})&&!ri::NativeMedkit::living());changes=false;
    }
    auto outsider=personal::bind_guest(profile,campaign,{99,100});CHECK(outsider);
    const auto absent=store.join(*outsider,personal::Arrival::first);CHECK(absent.status==personal::Status::created&&absent.record);
    const auto expected_births=ri::NativeMedkit::creations();
    // Restoring FIRST sealed group, not latest individual profile and not
    // the second checkpoint. At this moment Bob has not connected again.
    Book restored({profile,campaign,session,world},guard,allowed,pose,reach,ri::Origin::returning_checkpoint);
    unsigned receipt_checks=0;bool loaded=true;
    auto witness=[&](const ri::Scope& s,personal::CheckpointKey k){++receipt_checks;return loaded&&guard(s)&&ri::same_checkpoint(k,first);};
    CHECK(!restored.restore_checkpoint(store,second,roster,witness)&&!restored.snapshot());
    CHECK(!restored.restore_checkpoint(store,first,{*a},witness)&&!restored.snapshot()); // missing authorized offline member
    CHECK(!restored.restore_checkpoint(store,first,{*a,*outsider},witness)&&!restored.snapshot());
    CHECK(!restored.restore_checkpoint(store,first,{*a,*a},witness)&&!restored.snapshot());
    CHECK(!ri::NativeMedkit::living()&&ri::NativeMedkit::creations()==expected_births);
    const auto checks=receipt_checks;
    CHECK(restored.restore_checkpoint(store,first,roster,witness)&&receipt_checks==checks+2);
    CHECK(ri::NativeMedkit::living()==1&&ri::NativeMedkit::creations()==expected_births+1); // new actual CSE, old object gone
    auto full=restored.snapshot();CHECK(full&&full->members().size()==2&&full->members()[0].key.player()==a->player()&&
        full->members()[1].key.player()==b->player()&&full->members()[0].state==dest&&full->members()[1].state==source);
    CHECK(full->members()[0].expected_revision==7&&full->members()[1].expected_revision==8&&medkits(full->members()[0].state)+medkits(full->members()[1].state)==1);
    // No implicit initial enrollment or per-profile fallback, even when valid
    // individual gear exists. Current live connection-to-binding proof required.
    auto pairing=[&](const ri::Scope& s,const resident::Link& link,const personal::Binding& who){
        return guard(s)&&((link.id==alice_new.id&&link.socket.same(alice_new.socket)&&ri::same(who,*a))||
                         (link.id==bob_new.id&&link.socket.same(bob_new.socket)&&ri::same(who,*b)));
    };
    CHECK(!restored.enroll_restored(alice_new,*a,pairing)); // common load still fenced
    changes=true;
    CHECK(!restored.enroll({alice_new,*a,alice_record})&&!restored.enroll({alice_new,*outsider,*absent.record}));
    CHECK(!restored.enroll_restored(bob_new,*a,pairing)&&!restored.enroll_restored(alice_new,*outsider,pairing));
    const auto denial=[](const ri::Scope&,const resident::Link&,const personal::Binding&){return false;};
    CHECK(!restored.enroll_restored(alice_new,*a,denial));
    const auto host_pairing_for_absent=[](const ri::Scope&,const resident::Link&,const personal::Binding&){return true;};
    CHECK(!restored.enroll_restored(alice_new,*outsider,host_pairing_for_absent)); // even explicit proof cannot mint missing group gear
    auto new_a=restored.enroll_restored(alice_new,*a,pairing);CHECK(new_a&&restored.inspect(*new_a).empty());
    auto offline_snapshot=restored.snapshot();CHECK(offline_snapshot&&offline_snapshot->members().size()==2&&offline_snapshot->members()[1].state==source);
    auto new_b=restored.enroll_restored(bob_new,*b,pairing);CHECK(new_b&&restored.inspect(*new_b).size()==1);
    CHECK(!restored.drop(*old_member,*old_carried)&&!restored.drop(*new_b,*old_carried)&&!restored.pickup(*new_a,*old_ground));
    const auto fresh_kit=restored.inspect(*new_b).front();auto final=restored.transfer(*new_b,fresh_kit,*new_a);CHECK(final&&restored.inspect(*new_b).empty()&&restored.inspect(*new_a).size()==1);
    // Re-reading the old group within one live epoch cannot duplicate the kit.
    changes=false;CHECK(!restored.restore_checkpoint(store,first,roster,witness));
    auto checked=restored.snapshot();CHECK(checked&&checked->members()[0].state==source&&checked->members()[1].state==dest&&ri::NativeMedkit::living()==1);
    CHECK(untouched.ID==77&&untouched.ID_Parent==88&&untouched.m_fCondition==1.f&&untouched.can_save());
    CHECK(!g_actor&&!g_pGameLevel&&!g_ai_space);
    return 0;
}
int run_activation(){
    using namespace pending_inventory;using observer_action::Kind;using observer_action::Result;
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{4,5},{6,7}},"paired-inventory"),wire_version};
    const personal::Guid campaign{40,50};auto member=personal::bind_guest(profile,campaign,{60,70}),other=personal::bind_guest(profile,campaign,{61,71});CHECK(member&&other);
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("oxrmp-native-activation-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{dir};
    personal::Store store(dir);
    const personal::CheckpointKey exact{campaign_level_id(profile.adapter),1111,500},missing{exact.level,2222,500};
    auto yes=[](){return true;};auto no=[](){return false;};
    CHECK(!prepare(store,profile,campaign,exact,*member,Approval::off,yes));
    CHECK(!prepare(store,profile,campaign,exact,*member,Approval::returning,yes));
    CHECK(!prepare(store,profile,campaign,exact,*member,Approval::first,no));
    CHECK(store.join(*member,personal::Arrival::returning).status==personal::Status::missing);
    // Explicit first choice against exact writer witness publishes initial
    // immutable single-member group BEFORE a CSE can become visible.
    auto group=prepare(store,profile,campaign,exact,*member,Approval::first,yes);
    CHECK(group&&group->size()==1&&medkits(group->front().state)==1&&store.load_checkpoint(profile,campaign,exact).status==personal::Status::restored);
    CHECK(!prepare(store,profile,campaign,missing,*member,Approval::first,yes)); // existing profile isn't a group fallback
    CHECK(!prepare(store,profile,campaign,exact,*other,Approval::first,yes)); // other cannot claim paired group
    unsigned calls=0;auto interrupted=[&](){return ++calls<3;};
    CHECK(!prepare(store,profile,campaign,missing,*other,Approval::first,interrupted)); // after initial record, before seal
    CHECK(store.join(*other,personal::Arrival::returning).status==personal::Status::restored);
    CHECK(!prepare(store,profile,campaign,missing,*other,Approval::first,yes)); // no starter/group from unsealed record
    auto returning=prepare(store,profile,campaign,exact,*member,Approval::returning,yes);CHECK(returning&&returning->front().state==group->front().state);
    bool allowed=false,reachable=true;std::uint64_t session=100;std::uint32_t world=1;
    lifetime::Owner socket;const resident::Link link{2,socket.mark()};
    auto current=[&](const ri::Scope& s){return s.session==session&&s.world==world;};
    auto changes=[&](const ri::Scope& s){return current(s)&&allowed;};
    auto pose=[&](const resident::Link& l)->std::optional<ri::Point>{return l.id==2&&l.socket.same(socket.mark())?std::optional<ri::Point>{{1,2,3}}:std::nullopt;};
    auto proof=[&](const ri::Scope& s,personal::CheckpointKey k){return current(s)&&ri::same_checkpoint(k,exact);};
    auto pairing=[&](const ri::Scope& s,const resident::Link& l,const personal::Binding& b){return current(s)&&l.id==2&&l.socket.same(socket.mark())&&ri::same(b,*member);};
    auto reach=[&](const ri::Point&,const ri::Point&){return reachable;};
    {
        ri::NativeBook book({profile,campaign,session,world},current,changes,pose,reach,ri::Origin::returning_checkpoint);
        CHECK(book.restore_checkpoint(store,exact,{*member},proof));allowed=true;
        auto handle=book.enroll_restored(link,*member,pairing);CHECK(handle);
        const auto initial=action(book,*handle,Kind::inspect,[](const ri::Point&){return false;});
        CHECK(initial.result==Result::inspected&&initial.inventory_known&&initial.medkits==1&&observer_action::valid(Kind::inspect,initial));
        auto accessible=[&](const ri::Point&){return reachable;};
        const auto dropped=action(book,*handle,Kind::drop_medkit,accessible);CHECK(dropped.result==Result::dropped&&dropped.medkits==0&&dropped.inventory_known&&!book.snapshot());
        CHECK(action(book,*handle,Kind::drop_medkit,accessible).result==Result::no_target);
        reachable=false;const auto denied=action(book,*handle,Kind::pickup_medkit,accessible);CHECK(denied.result==Result::no_target&&denied.inventory_known&&!denied.medkits);
        reachable=true;const auto picked=action(book,*handle,Kind::pickup_medkit,accessible);CHECK(picked.result==Result::picked_up&&picked.medkits==1&&picked.inventory_known&&observer_action::valid(Kind::pickup_medkit,picked));
        CHECK(action(book,*handle,Kind::pickup_medkit,accessible).result==Result::denied&&ri::NativeMedkit::living()==1);
        socket.retire();const auto stale=action(book,*handle,Kind::inspect,accessible);CHECK(stale.result==Result::denied&&!stale.inventory_known); // NOT falsely empty
        allowed=false;const auto snap=book.snapshot();CHECK(snap);
        auto members=book.checkpoint_members<personal::CheckpointMember>(*snap);CHECK(members&&members->size()==1&&members->front().state==group->front().state);
        CHECK(store.seal_checkpoint(profile,campaign,{exact.level,3333,500},*members).status==personal::Status::created);
    }
    CHECK(!ri::NativeMedkit::living());return 0;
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
        if(!rc)rc=run_activation();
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
    if(!rc)std::puts("NATIVE_RESIDENT_INVENTORY_OK actual private CSE custody and whole checkpoint restore across scope; stock unchanged");
    return rc;
}
