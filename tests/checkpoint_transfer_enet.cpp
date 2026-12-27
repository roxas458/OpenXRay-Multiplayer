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
    // A second independent stable member proves that retirement, approval
    // and heartbeat state do not alias the first socket or installation.
    auto other_invitation=ra::enroll_host(profile,campaign,true);CHECK(other_invitation);
    Cleanup cleanup_other{profile,campaign,other_invitation->member};
    auto other_host_credential=ra::load(ra::Role::host,profile,campaign,other_invitation->member,true);
    auto other_code=ra::export_invitation(*other_invitation,true);CHECK(other_host_credential&&other_code);
    auto other_guest_credential=ra::import_invitation(profile,campaign,*other_code,true);
    for(auto& c:*other_code)c=0;other_code.reset();CHECK(other_guest_credential);
    auto mutable_image=std::make_shared<Bytes>(24589,0x44);
    auto& image=*mutable_image;image[0]=image[1]=image[2]=image[3]=0xff;image[4]=1;image[5]=image[6]=image[7]=0;
    image[8]=24;image[9]=image[10]=image[11]=0;
    std::shared_ptr<const Bytes> immutable=mutable_image;mutable_image.reset();
    const bootstrap::BaselineId base{71,campaign_level_id(profile.adapter),ct::fingerprint(image.data(),image.size()),image.size(),1};
    const auto content=checkpoint_digest::sha256("fixture mounted",15);lifetime::Owner source;
    Endpoint host,guest,other_guest;std::uint16_t port=47400;
    while(port<47440&&!host.listen_checkpoint_transfer(port,profile,872,"127.0.0.1",{host_credential,other_host_credential},true))++port;
    CHECK(port<47440&&host.publish_checkpoint_transfer(profile,campaign,base,content,immutable,source.mark()));
    CHECK(guest.connect_checkpoint_transfer(port,"127.0.0.1",world,true)&&other_guest.connect_checkpoint_transfer(port,"127.0.0.1",world,true));
    auto wait=[&](auto condition){const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(7);
        while(std::chrono::steady_clock::now()<end){host.poll();guest.poll();other_guest.poll();if(condition())return true;std::this_thread::sleep_for(std::chrono::milliseconds(2));}return false;};
    CHECK(wait([&]{return guest.checkpoint_transfer_selection()&&other_guest.checkpoint_transfer_selection();}));
    const auto selected=guest.checkpoint_transfer_selection();CHECK(selected&&!guest.checkpoint_transfer_offer()&&!guest.received_checkpoint_transfer());
    auto wrong=content;wrong[0]^=1;CHECK(!guest.authorize_checkpoint_transfer(*selected,wrong,guest_credential,true)&&!guest.received_checkpoint_transfer());
    const auto other_selected=other_guest.checkpoint_transfer_selection();CHECK(other_selected&&!ct::same(*selected,*other_selected));
    CHECK(guest.authorize_checkpoint_transfer(*selected,content,guest_credential,true)&&
          other_guest.authorize_checkpoint_transfer(*other_selected,content,other_guest_credential,true));
    CHECK(wait([&]{return guest.received_checkpoint_transfer()&&other_guest.received_checkpoint_transfer();}));
    const auto original_complete=guest.received_checkpoint_transfer();CHECK(original_complete&&original_complete->live()&&original_complete->member().player()==invitation->member&&
        ct::verify_image(original_complete->offer(),*original_complete->image(),original_complete->digest())&&*original_complete->image()==image&&original_complete->content_digest()==content);
    CHECK(!host.ready()&&!host.id()&&!host.is_ready()&&!guest.ready()&&!guest.id()&&!guest.is_ready()&&host.sync_members().empty());
    CHECK(!guest.request_observer_control(original_complete->offer())&&!host.enable_native_guest_actor_host());
    CHECK(guest.checkpoint_transfer_selection()&&ct::same(*selected,*guest.checkpoint_transfer_selection()));
    // A verified image is not a native static owner or a host approval.
    CHECK(host.checkpoint_native_guest_requests().empty()&&!guest.checkpoint_native_guest_receipt()&&
          host.checkpoint_native_host_receipts().empty());
    lifetime::Owner actual_install,host_member_owner,other_install,other_host_owner;
    const auto other_complete=other_guest.received_checkpoint_transfer();CHECK(other_complete);
    lifetime::Owner route_owner;
    CHECK(!guest.reserve_checkpoint_native_load(*original_complete,{},true)&&
          !guest.reserve_checkpoint_native_load(*other_complete,route_owner.mark(),true)&&
          !guest.reserve_checkpoint_native_load(*original_complete,route_owner.mark(),false));
    CHECK(guest.reserve_checkpoint_native_load(*original_complete,route_owner.mark(),true)&&
          !guest.reserve_checkpoint_native_load(*original_complete,route_owner.mark(),true));
    CHECK(wait([&]{return guest.checkpoint_native_load_reservation().has_value();}));
    const auto reserved=guest.checkpoint_native_load_reservation();
    CHECK(reserved&&reserved->live()&&reserved->owner_lifetime().same(route_owner.mark())&&
          bootstrap::same(reserved->offer(),original_complete->offer())&&reserved->digest()==original_complete->digest()&&
          observer_action::same(reserved->member(),original_complete->member())&&original_complete->live());
    CHECK(!other_guest.begin_checkpoint_native_load(*reserved,true)&&!guest.begin_checkpoint_native_load(*reserved,false)&&
          !guest.resume_checkpoint_native_load(*reserved,actual_install.mark(),true));
    CHECK(guest.begin_checkpoint_native_load(*reserved,true)&&!original_complete->live()&&
          !guest.received_checkpoint_transfer()&&!guest.begin_checkpoint_native_load(*reserved,true)&&
          !guest.prepare_checkpoint_native_guest(*original_complete,actual_install.mark(),true));
    // Simulate an actual owner thread blocked in stock map/texture loading.
    // Only the host and unrelated guest process network events. The ordinary
    // 2.5s proof expires; it must never be refreshed by queued old pulses.
    const auto stalled_until=std::chrono::steady_clock::now()+std::chrono::milliseconds(ct::proof_ms+500);
    while(std::chrono::steady_clock::now()<stalled_until){
        host.poll();other_guest.poll();std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(guest.active()&&reserved->live()&&!original_complete->live()&&!guest.received_checkpoint_transfer()&&
          other_complete->live()&&host.checkpoint_native_guest_requests().empty()&&
          guest.checkpoint_transfer_selection()&&ct::same(*selected,*guest.checkpoint_transfer_selection()));
    const auto still_reserved=guest.checkpoint_native_load_reservation();
    CHECK(still_reserved&&still_reserved->same(*reserved));
    CHECK(!guest.resume_checkpoint_native_load(*reserved,route_owner.mark(),true)&&
          !other_guest.resume_checkpoint_native_load(*reserved,other_install.mark(),true)&&
          !guest.resume_checkpoint_native_load(*reserved,actual_install.mark(),false));
    CHECK(guest.resume_checkpoint_native_load(*reserved,actual_install.mark(),true)&&!guest.received_checkpoint_transfer()&&
          !guest.resume_checkpoint_native_load(*reserved,actual_install.mark(),true));
    CHECK(wait([&]{return guest.received_checkpoint_transfer().has_value();}));
    const auto complete=guest.received_checkpoint_transfer();
    CHECK(complete&&complete->live()&&!original_complete->live()&&!reserved->live()&&
          !guest.checkpoint_native_load_reservation()&&bootstrap::same(complete->offer(),original_complete->offer())&&
          complete->image()==original_complete->image()&&complete->digest()==original_complete->digest()&&
          observer_action::same(complete->member(),original_complete->member()));
    CHECK(!guest.reserve_checkpoint_native_load(*complete,route_owner.mark(),true)&&
          !guest.prepare_checkpoint_native_guest(*complete,other_install.mark(),true));

    CHECK(!guest.prepare_checkpoint_native_guest(*complete,{},true)&&
          !guest.prepare_checkpoint_native_guest(*complete,actual_install.mark(),false));
    CHECK(!other_guest.prepare_checkpoint_native_guest(*complete,other_install.mark(),true));
    CHECK(guest.prepare_checkpoint_native_guest(*complete,actual_install.mark(),true)&&
          !guest.prepare_checkpoint_native_guest(*complete,actual_install.mark(),true)&&
          other_guest.prepare_checkpoint_native_guest(*other_complete,other_install.mark(),true));
    CHECK(wait([&]{return host.checkpoint_native_guest_requests().size()==2;}));
    const auto requests=host.checkpoint_native_guest_requests();
    const auto request=requests[requests.front().member().player()==invitation->member?0:1];
    const auto other_request=requests[requests.front().member().player()==invitation->member?1:0];
    CHECK(other_request.live()&&other_request.member().player()==other_invitation->member&&
          !other_request.link_lifetime().same(request.link_lifetime()));
    CHECK(request.live()&&request.member().player()==invitation->member&&bootstrap::same(request.offer(),complete->offer())&&
          request.digest()==complete->digest()&&request.content_digest()==complete->content_digest());
    CHECK(!host.approve_checkpoint_native_guest(request,{},true)&&!host.approve_checkpoint_native_guest(request,source.mark(),true)&&
          !host.approve_checkpoint_native_guest(request,request.link_lifetime(),true)&&
          !host.approve_checkpoint_native_guest(request,host_member_owner.mark(),false));
    CHECK(!guest.checkpoint_native_guest_receipt()&&host.checkpoint_native_host_receipts().empty());
    CHECK(host.approve_checkpoint_native_guest(request,host_member_owner.mark(),true)&&!request.live()&&
          !host.approve_checkpoint_native_guest(request,host_member_owner.mark(),true)&&
          host.checkpoint_native_guest_requests().size()==1&&host.checkpoint_native_host_receipts().empty());
    CHECK(!host.approve_checkpoint_native_guest(other_request,host_member_owner.mark(),true)&&
          host.approve_checkpoint_native_guest(other_request,other_host_owner.mark(),true)&&!other_request.live());
    CHECK(wait([&]{return guest.checkpoint_native_guest_receipt()&&other_guest.checkpoint_native_guest_receipt()&&host.checkpoint_native_host_receipts().size()==2;}));
    const auto receipts=host.checkpoint_native_host_receipts();
    const auto guest_receipt=guest.checkpoint_native_guest_receipt();
    const auto host_receipt=receipts[receipts.front().member().player()==invitation->member?0:1];
    const auto other_receipt=receipts[receipts.front().member().player()==invitation->member?1:0];
    const auto other_guest_receipt=other_guest.checkpoint_native_guest_receipt();
    CHECK(other_receipt.live()&&other_guest_receipt&&other_guest_receipt->live()&&
          other_receipt.member().player()==other_invitation->member&&other_receipt.owner_lifetime().same(other_host_owner.mark())&&
          other_guest_receipt->install_lifetime().same(other_install.mark()));
    CHECK(guest_receipt&&guest_receipt->live()&&host_receipt.live()&&
          guest_receipt->side()==ct::NativeSide::guest&&host_receipt.side()==ct::NativeSide::host&&
          guest_receipt->request_serial()==request.request_serial()&&host_receipt.request_serial()==request.request_serial()&&
          observer_action::same(guest_receipt->member(),host_receipt.member())&&
          guest_receipt->install_lifetime().same(actual_install.mark())&&host_receipt.owner_lifetime().same(host_member_owner.mark()));
    CHECK(!host.ready()&&!host.id()&&!host.is_ready()&&!guest.ready()&&!guest.id()&&!guest.is_ready()&&host.sync_members().empty());
    CHECK(!guest.request_observer_control(complete->offer())&&!host.enable_native_guest_actor_host());
    // The local native owner is independent of the still-live source file.
    host_member_owner.retire();CHECK(!host_receipt.live()&&host.checkpoint_native_host_receipts().size()==1&&other_receipt.live());
    CHECK(wait([&]{return (!guest.active()||!guest_receipt->live())&&other_guest.checkpoint_native_guest_receipt();}));
    CHECK(!guest.checkpoint_native_guest_receipt()&&other_receipt.live()&&other_guest_receipt->live());
    source.retire();CHECK(!other_receipt.live()&&host.checkpoint_native_host_receipts().empty());
    CHECK(wait([&]{return (!guest.active()||!complete->live())&&(!other_guest.active()||!other_complete->live());}));
    CHECK(!guest.received_checkpoint_transfer()&&!complete->live()&&!other_guest.received_checkpoint_transfer()&&!other_complete->live());
    std::cout<<"CHECKPOINT_TRANSFER_ENET_OK authenticated distinct exact immutable bytes, live revocation, no Ready\n";
#endif
}
