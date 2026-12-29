#include "remote_join_flow.hpp"
#include "checkpoint_preflight_recovery.hpp"
#include "remote_worker_drain.hpp"
#include <stdexcept>
#include <iostream>
#include <string>
using namespace oxrmp::remote_join_menu;
#define CHECK(b) do{if(!(b)){std::cerr<<"remote join failure "<<__LINE__<<": " #b "\n";return 1;}}while(false)
struct Fake {
    struct Offer{unsigned serial{};};
    std::optional<Offer> next;
    std::optional<bool> auth,content,transfer,imported;
    Progress reading{};
    std::uint64_t owner{};
    unsigned starts{},stops{},imports{},ip_starts{},retries{};
    bool may_retry{};
    bool up=true;
    bool valid_endpoint(std::string_view h)const{return h=="192.168.1.5";}
    bool begin(std::string_view,std::uint16_t,std::string_view secret,std::uint64_t exact){
        if(secret.size()!=invite_chars)return false;owner=exact;++starts;return true;
    }
    bool begin_saved(std::string_view,std::uint16_t,std::uint64_t exact){owner=exact;++starts;return true;}
    bool begin_ip(std::string_view,std::uint16_t,std::uint64_t exact){owner=exact;++starts;++ip_starts;return true;}
    void stop(){++stops;}
    bool poll(std::uint64_t exact){return up&&owner==exact;}
    bool retry_preflight(std::uint64_t exact){
        if(!may_retry||up||owner!=exact||retries>=3)return false;
        ++retries;next.reset();reading={};auth.reset();return true;
    }
    auto offer(){return next;}
    bool same(const Offer& a,const Offer& b){return a.serial==b.serial;}
    auto authenticated(std::uint64_t,const Offer&){return auth;}
    auto content_matches(std::uint64_t,const Offer&){return content;}
    auto progress(std::uint64_t,const Offer&){return reading;}
    auto transfer_complete(std::uint64_t,const Offer&){return transfer;}
    bool import_busy{};
    std::optional<bool> start_import(std::uint64_t,const Offer&){if(import_busy)return {}; ++imports;return true;}
    auto verified_import(std::uint64_t,const Offer&){return imported;}
};
int main(){
    // A previous cancelled disk operation doesn't block the title, and its
    // obsolete value/error is never returned as the new member's receipt.
    std::promise<unsigned> old;auto work=old.get_future();
    CHECK(!oxrmp::remote_worker::drained(work)&&work.valid());
    old.set_value(42);CHECK(oxrmp::remote_worker::drained(work)&&!work.valid());
    std::promise<unsigned> broken;work=broken.get_future();
    broken.set_exception(std::make_exception_ptr(std::runtime_error("previous copy cancelled")));
    CHECK(oxrmp::remote_worker::drained(work)&&!work.valid());
    using R=Result;
    InviteEntry invite;
    std::string code(invite_chars,'a');
    CHECK(!invite.append("xx")&&invite.size()==0);
    CHECK(invite.append(code)&&invite.complete()&&!invite.append("0"));
    CHECK(invite.backspace()&&invite.append("a")&&invite.complete());
    Fake f;Flow<Fake> ui(f);
    const Request req{true,true,true,"192.168.1.5",29860};
    ui.start(req,invite,1);CHECK(ui.result()==R::connecting&&invite.size()==0);
    f.next=Fake::Offer{1};ui.tick(2);CHECK(ui.result()==R::checking_content);
    f.content=true;f.auth=false;ui.tick(3);CHECK(ui.result()==R::auth_failed); // failed authentication
    CHECK(invite.append(code));ui.start(req,invite,4);f.auth=true;f.content.reset();ui.tick(5);CHECK(ui.result()==R::checking_content);
    f.content=false;ui.tick(6);CHECK(ui.result()==R::content_mismatch); // changed content
    CHECK(invite.append(code));ui.start(req,invite,7);f.content=true;f.reading={4,16};ui.tick(8);
    CHECK(ui.result()==R::transferring&&ui.received()==4);
    f.next=Fake::Offer{2};ui.tick(9);CHECK(ui.result()==R::changed); // wrong offer
    CHECK(invite.append(code));ui.start(req,invite,10);f.reading={16,16};f.transfer=true;ui.tick(11);
    CHECK(ui.result()==R::staging&&f.imports==1&&!ui.verified_only());
    f.imported=true;ui.tick(12);CHECK(ui.verified_only());
    f.auth.reset();ui.tick(13);CHECK(ui.result()==R::changed&&!ui.verified_only());
    CHECK(invite.append(code));ui.start(req,invite,14);ui.cancel();CHECK(invite.size()==0&&ui.result()==R::idle); // cancel wipes
    f.auth=true;f.transfer.reset();f.reading={1,16};CHECK(invite.append(code));ui.start(req,invite,20);ui.tick(21);
    ui.tick(21+idle_ms);CHECK(ui.result()==R::timeout);
    const Request saved{true,true,true,"192.168.1.5",29860,true};
    ui.start(req,invite,22+idle_ms);CHECK(ui.result()==R::invalid_invite);
    ui.start(saved,invite,23+idle_ms);CHECK(ui.result()==R::connecting&&invite.size()==0);
    ui.cancel();CHECK(ui.result()==R::idle); // explicit saved member, never fallback
    // Joining by explicitly approved IP requires no typed invitation,
    // but remains in the same authenticated preflight and never falls
    // back to a saved member or sends a transfer before actual approval.
    const Request ip{true,true,true,"192.168.1.5",29860,false,true};
    f.content=true;f.auth.reset();f.transfer.reset();
    ui.start(ip,invite,1);CHECK(ui.result()==R::connecting&&f.ip_starts==1&&invite.size()==0);
    ui.tick(2);CHECK(ui.result()==R::authenticating&&ui.received()==0);
    ui.tick(3);CHECK(ui.result()==R::authenticating&&f.imports==1);
    ui.cancel();
    auto invalid=ip;invalid.saved_member=true;ui.start(invalid,invite,4);
    CHECK(ui.result()==R::invalid_invite&&f.ip_starts==1);
    f.auth=true;
    f.transfer=true;f.imported.reset();f.reading={16,16};f.import_busy=true;
    ui.start(saved,invite,1);ui.tick(2);ui.tick(3);CHECK(ui.result()==R::transferring&&f.imports==1);
    f.import_busy=false;ui.tick(4);CHECK(ui.result()==R::staging&&f.imports==2);
    f.imported=true;ui.tick(5);CHECK(ui.verified_only());ui.cancel();
    f.import_busy=true;ui.start(saved,invite,6);ui.tick(7);ui.tick(7+idle_ms);
    CHECK(ui.result()==R::timeout&&f.imports==2); // a busy old worker may not renew the idle limit
    f.import_busy=false;f.content.reset();f.auth.reset();f.transfer.reset();
    ui.start(saved,invite,1);ui.tick(2);ui.tick(2+idle_ms);
    CHECK(ui.result()==R::checking_content); // slow local content scan, still within the transport window
    f.content=true;ui.tick(2+selected_ms-1);CHECK(ui.result()==R::authenticating);
    ui.tick(2+selected_ms);CHECK(ui.result()==R::timeout); // same selection deadline, not two extra minutes
    ui.start(saved,invite,1);f.content.reset();ui.tick(2);f.content=true;f.auth=true;
    ui.tick(2+selected_ms-1);CHECK(ui.result()==R::transferring);ui.cancel();
    // A slow sustained checkpoint transfer is bounded by the same absolute
    // budget as the transport, not a second shorter title-only timeout.
    constexpr std::uint64_t start=1000,rate=96*1024,total=96*1024*1024;
    f.content=true;f.auth=true;f.transfer.reset();f.imported.reset();
    f.reading={0,total};ui.start(saved,invite,start);ui.tick(start);
    for(std::uint64_t sec=8;sec<=1024;sec+=8){
        f.reading={sec*rate,total};ui.tick(start+sec*1000);
        CHECK(ui.result()==R::transferring&&ui.received()==sec*rate);
    }
    f.transfer=true;f.imported=true;ui.tick(start+1024001);
    CHECK(ui.verified_only());ui.cancel();

    // Progress is not a renewable lease: the same title attempt must stop
    // precisely at the hard boundary even when bytes keep advancing.
    f.transfer.reset();f.reading={0,total};ui.start(saved,invite,start);ui.tick(start);
    for(std::uint64_t ms=10000;ms<absolute_ms;ms+=10000){
        f.reading={ms,total};ui.tick(start+ms);CHECK(ui.result()==R::transferring);
    }
    f.reading={absolute_ms,total};ui.tick(start+absolute_ms);
    CHECK(ui.result()==R::timeout);
    // Actual Flow must discard an interrupted source buffer, without a
    // second explicit IP Join, and verify/import the new receipt from zero.
    Fake recovery;Flow<Fake> retry(recovery);
    recovery.next=Fake::Offer{11};recovery.content=true;recovery.auth=true;recovery.reading={4,16};
    retry.start(ip,invite,200);retry.tick(201);CHECK(retry.result()==R::transferring&&retry.received()==4);
    recovery.up=false;recovery.may_retry=true;retry.tick(202);
    CHECK(retry.result()==R::connecting&&retry.received()==0&&retry.total()==0&&
          recovery.retries==1&&recovery.ip_starts==1&&recovery.imports==0);
    recovery.up=true;recovery.next=Fake::Offer{12};retry.tick(203);CHECK(retry.result()==R::authenticating);
    recovery.auth=true;recovery.reading={16,16};recovery.transfer=true;retry.tick(204);
    CHECK(retry.result()==R::staging&&recovery.imports==1);
    recovery.up=false;retry.tick(205);CHECK(retry.result()==R::offline&&recovery.retries==1);
    // Loss without retained credential never starts another IP pairing.
    Fake unauth;Flow<Fake> first(unauth);unauth.next=Fake::Offer{1};unauth.content=true;
    first.start(ip,invite,300);first.tick(301);unauth.up=false;first.tick(302);
    CHECK(first.result()==R::offline&&unauth.retries==0&&unauth.ip_starts==1);
    // No retry may extend the ORIGINAL Flow hard budget.
    Fake hard;Flow<Fake> original(hard);hard.next=Fake::Offer{1};hard.content=true;hard.auth=true;
    original.start(ip,invite,100);original.tick(101);hard.may_retry=true;hard.up=false;
    original.tick(102);CHECK(original.result()==R::connecting);
    original.tick(100+absolute_ms);CHECK(original.result()==R::timeout&&hard.retries==1);
    // Real recovery anchor, not a mock policy: exact stable member and
    // complete stock image/content, new one-use socket token only.
    namespace ct=oxrmp::checkpoint_transfer;namespace rec=oxrmp::remote_join_menu::preflight_recovery;
    const oxrmp::party_profile::World world{{31,32},{33,34}};
    const oxrmp::Profile profile{oxrmp::Game::call_of_pripyat,"openxray16:zaton",
        oxrmp::party_profile::manifest(world,"recovery-fixture"),oxrmp::wire_version};
    const oxrmp::personal::Guid campaign{90217,44411},member_id{44412,90218};
    const auto member=oxrmp::personal::bind_guest(profile,campaign,member_id);CHECK(member);
    ct::Selection a{{{1,71,2,1},profile,{71,oxrmp::campaign_level_id(profile.adapter),9876,4096,1},
        0,0,9876,campaign,oxrmp::bootstrap::Basis::checkpoint_bound},{},{}};
    a.digest[0]=7;a.content[0]=9;CHECK(ct::valid(a));
    rec::Scope scoped;
    const auto at=ct::Clock::time_point{}+std::chrono::seconds(5);
    CHECK(scoped.arm(a,*member)&&!scoped.arm(a,*member)&&scoped.current(a,*member));
    CHECK(scoped.interrupt(at)&&!scoped.interrupt(at)&&!scoped.may_connect(at));
    CHECK(scoped.may_connect(at+rec::delay)&&scoped.connecting(at+rec::delay));
    auto b=a;b.offer.token.serial=2;
    CHECK(!scoped.accept(a,*member)); // old token replay
    auto changed=b;changed.digest[0]^=1;CHECK(!scoped.accept(changed,*member));
    changed=b;changed.content[0]^=1;CHECK(!scoped.accept(changed,*member));
    changed=b;changed.offer.campaign[0]^=1;CHECK(!scoped.accept(changed,*member));
    const auto other=oxrmp::personal::bind_guest(profile,campaign,{member_id[0]+1,member_id[1]});CHECK(other);
    CHECK(!scoped.accept(b,*other)&&scoped.accept(b,*member)&&scoped.current(b,*member)&&!scoped.current(a,*member));
    const auto second=at+rec::delay+rec::backoff(2);
    CHECK(scoped.interrupt(at+rec::delay));CHECK(!scoped.may_connect(second-std::chrono::milliseconds(1))&&scoped.connecting(second));
    auto c=b;c.offer.token.serial=3;
    CHECK(!scoped.accept(a,*member)&&!scoped.accept(b,*member)&&scoped.accept(c,*member));
    const auto third=second+rec::backoff(3);
    CHECK(scoped.interrupt(second));CHECK(scoped.may_connect(third)&&scoped.connecting(third));
    auto d=c;d.offer.token.serial=4;CHECK(scoped.accept(d,*member));
    CHECK(!scoped.interrupt(third)); // exact max attempts, no fresh slot
    scoped.clear();CHECK(!scoped.current(d,*member)&&!scoped.interrupt(third+rec::delay));
}
