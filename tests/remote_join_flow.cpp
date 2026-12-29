#include "remote_join_flow.hpp"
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
    unsigned starts{},stops{},imports{},ip_starts{};
    bool up=true;
    bool valid_endpoint(std::string_view h)const{return h=="192.168.1.5";}
    bool begin(std::string_view,std::uint16_t,std::string_view secret,std::uint64_t exact){
        if(secret.size()!=invite_chars)return false;owner=exact;++starts;return true;
    }
    bool begin_saved(std::string_view,std::uint16_t,std::uint64_t exact){owner=exact;++starts;return true;}
    bool begin_ip(std::string_view,std::uint16_t,std::uint64_t exact){owner=exact;++starts;++ip_starts;return true;}
    void stop(){++stops;}
    bool poll(std::uint64_t exact){return up&&owner==exact;}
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
}
