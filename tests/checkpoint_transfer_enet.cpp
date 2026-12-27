#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace ct=checkpoint_transfer;namespace ra=remote_member_auth;
#define CHECK(x) do{if(!(x)){std::cerr<<"checkpoint transport line "<<__LINE__<<"\n";return 1;}}while(false)
int main(){
#ifndef _WIN32
    return 0; // the authenticated preflight has no portable insecure fallback
#else
    const party_profile::World world{{31,32},{33,34}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"transfer-fixture"),wire_version};
    const personal::Guid campaign{90217,44411};
    // Explicit Windows fixture only. Auth enrollment has a fresh random
    // stable member and deletes only its exact created private test record.
    auto invitation=ra::enroll_host(profile,campaign,true);CHECK(invitation);
    struct Cleanup{const Profile& p;personal::Guid campaign,member;
        ~Cleanup(){(void)ra::revoke(ra::Role::host,p,campaign,member,true);(void)ra::revoke(ra::Role::guest,p,campaign,member,true);}
    } cleanup{profile,campaign,invitation->member};
    auto host_credential=ra::load(ra::Role::host,profile,campaign,invitation->member,true);
    auto code=ra::export_invitation(*invitation,true);CHECK(host_credential&&code);
    auto guest_credential=ra::import_invitation(profile,campaign,*code,true);
    for(auto& c:*code)c=0;code.reset();CHECK(guest_credential);
    auto mutable_image=std::make_shared<Bytes>(24589,0x44);
    auto& image=*mutable_image;image[0]=image[1]=image[2]=image[3]=0xff;image[4]=1;image[5]=image[6]=image[7]=0;
    image[8]=24;image[9]=image[10]=image[11]=0;
    std::shared_ptr<const Bytes> immutable=mutable_image;mutable_image.reset();
    const bootstrap::BaselineId base{71,campaign_level_id(profile.adapter),ct::fingerprint(image.data(),image.size()),image.size(),1};
    const auto content=checkpoint_digest::sha256("fixture mounted",15);lifetime::Owner source;
    Endpoint host,guest;std::uint16_t port=47400;
    while(port<47440&&!host.listen_checkpoint_transfer(port,profile,872,"127.0.0.1",{host_credential},true))++port;
    CHECK(port<47440&&host.publish_checkpoint_transfer(profile,campaign,base,content,immutable,source.mark()));
    CHECK(guest.connect_checkpoint_transfer(port,"127.0.0.1",world,true));
    auto wait=[&](auto condition){const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(7);
        while(std::chrono::steady_clock::now()<end){host.poll();guest.poll();if(condition())return true;std::this_thread::sleep_for(std::chrono::milliseconds(2));}return false;};
    CHECK(wait([&]{return bool(guest.checkpoint_transfer_selection());}));
    const auto selected=guest.checkpoint_transfer_selection();CHECK(selected&&!guest.checkpoint_transfer_offer()&&!guest.received_checkpoint_transfer());
    auto wrong=content;wrong[0]^=1;CHECK(!guest.authorize_checkpoint_transfer(*selected,wrong,guest_credential,true)&&!guest.received_checkpoint_transfer());
    CHECK(guest.authorize_checkpoint_transfer(*selected,content,guest_credential,true));
    CHECK(wait([&]{return bool(guest.received_checkpoint_transfer());}));
    const auto complete=guest.received_checkpoint_transfer();CHECK(complete&&complete->live()&&complete->member().player()==invitation->member&&
        ct::verify_image(complete->offer(),*complete->image(),complete->digest())&&*complete->image()==image&&complete->content_digest()==content);
    CHECK(!host.ready()&&!host.id()&&!host.is_ready()&&!guest.ready()&&!guest.id()&&!guest.is_ready()&&host.sync_members().empty());
    CHECK(!guest.request_observer_control(complete->offer())&&!host.enable_native_guest_actor_host());
    CHECK(guest.checkpoint_transfer_selection()&&ct::same(*selected,*guest.checkpoint_transfer_selection()));
    source.retire();
    CHECK(wait([&]{return !guest.active()||!complete->live();}));CHECK(!guest.received_checkpoint_transfer()&&!complete->live());
    std::cout<<"CHECKPOINT_TRANSFER_ENET_OK authenticated distinct exact immutable bytes, live revocation, no Ready\n";
#endif
}
