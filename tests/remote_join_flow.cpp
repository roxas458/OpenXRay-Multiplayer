#include "remote_join_flow.hpp"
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
    unsigned starts{},stops{},imports{};
    bool up=true;
    bool valid_endpoint(std::string_view h)const{return h=="192.168.1.5";}
    bool begin(std::string_view,std::uint16_t,std::string_view secret,std::uint64_t exact){
        if(secret.size()!=invite_chars)return false;owner=exact;++starts;return true;
    }
    bool begin_saved(std::string_view,std::uint16_t,std::uint64_t exact){owner=exact;++starts;return true;}
    void stop(){++stops;}
    bool poll(std::uint64_t exact){return up&&owner==exact;}
    auto offer(){return next;}
    bool same(const Offer& a,const Offer& b){return a.serial==b.serial;}
    auto authenticated(std::uint64_t,const Offer&){return auth;}
    auto content_matches(std::uint64_t,const Offer&){return content;}
    auto progress(std::uint64_t,const Offer&){return reading;}
    auto transfer_complete(std::uint64_t,const Offer&){return transfer;}
    bool start_import(std::uint64_t,const Offer&){++imports;return true;}
    auto verified_import(std::uint64_t,const Offer&){return imported;}
};
int main(){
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

}
